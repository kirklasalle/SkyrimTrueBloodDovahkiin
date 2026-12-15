#include "Engine/AiMasteryBridge.hpp"

#include "Engine/DungeonAftermathApplier.hpp"
#include "Engine/PluginForms.hpp"
#include "Engine/RuntimeDriver.hpp"
#include "Engine/VanillaWorldBridge.hpp"
#include "Integrations/TrueGazeBridge.hpp"
#include "PCH.h"

#include <array>
#include <cctype>
#include <cmath>
#include <functional>

namespace TrueBlood::Engine
{
    namespace
    {
        [[nodiscard]] std::string ProcessLevelToString(RE::PROCESS_TYPE a_type)
        {
            switch (a_type)
            {
            case RE::PROCESS_TYPE::kHigh:
                return "kHigh";
            case RE::PROCESS_TYPE::kMiddleHigh:
                return "kMiddleHigh";
            case RE::PROCESS_TYPE::kMiddleLow:
                return "kMiddleLow";
            case RE::PROCESS_TYPE::kLow:
                return "kLow";
            default:
                return "kNone";
            }
        }

        [[nodiscard]] Core::ShoutId ParseShoutByName(std::string_view a_name) noexcept
        {
            if (a_name == Core::ToString(Core::ShoutId::WhirlwindSprint))
            {
                return Core::ShoutId::WhirlwindSprint;
            }
            if (a_name == Core::ToString(Core::ShoutId::FireBreath))
            {
                return Core::ShoutId::FireBreath;
            }
            if (a_name == Core::ToString(Core::ShoutId::BecomeEthereal))
            {
                return Core::ShoutId::BecomeEthereal;
            }
            if (a_name == Core::ToString(Core::ShoutId::ClearSkies))
            {
                return Core::ShoutId::ClearSkies;
            }
            if (a_name == Core::ToString(Core::ShoutId::Dragonrend))
            {
                return Core::ShoutId::Dragonrend;
            }
            if (a_name == Core::ToString(Core::ShoutId::CallDragon))
            {
                return Core::ShoutId::CallDragon;
            }
            return Core::ShoutId::UnrelentingForce;
        }

        [[nodiscard]] Core::ArmorTier ParseArmorTierByName(std::string_view a_name) noexcept
        {
            if (a_name == Core::ToString(Core::ArmorTier::SteelPlate))
            {
                return Core::ArmorTier::SteelPlate;
            }
            if (a_name == Core::ToString(Core::ArmorTier::NordicCarved))
            {
                return Core::ArmorTier::NordicCarved;
            }
            if (a_name == Core::ToString(Core::ArmorTier::Dragonbone))
            {
                return Core::ArmorTier::Dragonbone;
            }
            return Core::ArmorTier::IronAndStudded;
        }
    } // namespace

    AiMasteryBridge& AiMasteryBridge::Get()
    {
        static AiMasteryBridge instance;
        return instance;
    }

    ActorAiSnapshot AiMasteryBridge::InspectActorAI(RE::Actor* a_actor)
    {
        ActorAiSnapshot snap{};
        if (!a_actor)
        {
            return snap;
        }

        snap.valid = true;
        snap.formId = a_actor->GetFormID();
        if (const char* nm = a_actor->GetName())
        {
            snap.name = nm;
        }

        const auto pos = a_actor->GetPosition();
        snap.posX = pos.x;
        snap.posY = pos.y;
        snap.posZ = pos.z;

        snap.inCombat = a_actor->IsInCombat();
        snap.bleedingOut = a_actor->IsInBleedout();

        if (const auto* proc = a_actor->GetActorRuntimeData().currentProcess)
        {
            snap.processLevel = ProcessLevelToString(proc->processLevel.get());
            if (proc->currentPackage.package)
            {
                snap.currentPackageFormId = proc->currentPackage.package->GetFormID();
            }
        }

        if (auto* linked = a_actor->GetLinkedRef(nullptr))
        {
            snap.linkedRefFormId = linked->GetFormID();
        }

        if (auto* baseNpc = a_actor->GetActorBase())
        {
            if (auto* cs = baseNpc->GetCombatStyle())
            {
                snap.combatStyleFormId = cs->GetFormID();
            }
            snap.aggression = static_cast<std::uint8_t>(baseNpc->GetAggressionLevel());
            snap.confidence = static_cast<std::uint8_t>(baseNpc->GetConfidenceLevel());
            snap.assistance = static_cast<std::uint8_t>(baseNpc->GetAssistanceLevel());
        }

        {
            std::lock_guard lock(_stateMutex);
            const auto it = _watchdogs.find(snap.formId);
            if (it != _watchdogs.end())
            {
                snap.stuckFlagged = it->second.stalledSeconds >= 4.5;
            }
        }
        return snap;
    }

    bool AiMasteryBridge::IsForwardConeClearOfAllies(RE::Actor* a_caster,
                                                     const std::vector<RE::Actor*>& a_allies,
                                                     float a_maxRange,
                                                     float a_halfAngleDegrees) const noexcept
    {
        if (!a_caster)
        {
            return true;
        }

        const auto origin = a_caster->GetPosition();
        const float yaw = a_caster->GetAngleZ();
        const float fwdX = std::sin(yaw);
        const float fwdY = std::cos(yaw);
        const float cosThreshold = std::cos(a_halfAngleDegrees * 0.0174532925f);
        const float maxRangeSq = a_maxRange * a_maxRange;

        for (const auto* ally : a_allies)
        {
            if (!ally || ally == a_caster || ally->IsDead())
            {
                continue;
            }
            const auto p = ally->GetPosition();
            const float dx = p.x - origin.x;
            const float dy = p.y - origin.y;
            const float dz = p.z - origin.z;
            const float distSq = dx * dx + dy * dy + dz * dz;
            if (distSq < 1.0f || distSq > maxRangeSq)
            {
                continue;
            }
            const float planarLen = std::sqrt(dx * dx + dy * dy);
            if (planarLen < 1.0f)
            {
                continue;
            }
            const float dot = (fwdX * (dx / planarLen)) + (fwdY * (dy / planarLen));
            if (dot >= cosThreshold)
            {
                return false;
            }
        }
        return true;
    }

    bool AiMasteryBridge::UpdateStuckWatchdog(RE::Actor* a_actor, double a_elapsedSeconds)
    {
        if (!a_actor || a_actor->IsDead() || a_elapsedSeconds <= 0.0)
        {
            return false;
        }
        const auto fid = a_actor->GetFormID();
        const auto pos = a_actor->GetPosition();
        bool shouldReeval = false;
        {
            std::lock_guard lock(_stateMutex);
            auto& entry = _watchdogs[fid];

            if (!entry.initialized)
            {
                entry.lastX = pos.x;
                entry.lastY = pos.y;
                entry.lastZ = pos.z;
                entry.stalledSeconds = 0.0;
                entry.initialized = true;
                return false;
            }

            const float dx = pos.x - entry.lastX;
            const float dy = pos.y - entry.lastY;
            const float dz = pos.z - entry.lastZ;
            const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);

            entry.lastX = pos.x;
            entry.lastY = pos.y;
            entry.lastZ = pos.z;

            const bool activelyMoving =
                a_actor->IsInCombat() ||
                (a_actor->GetActorRuntimeData().currentProcess &&
                 a_actor->GetActorRuntimeData().currentProcess->currentPackage.package != nullptr);
            if (activelyMoving && dist < 12.0f)
            {
                entry.stalledSeconds += a_elapsedSeconds;
                shouldReeval = (entry.stalledSeconds >= 4.5);
            }
            else
            {
                entry.stalledSeconds = 0.0;
            }
        }
        if (shouldReeval)
        {
            a_actor->EvaluatePackage(true, false);
            return true;
        }
        return false;
    }

    RE::Actor* AiMasteryBridge::EnsureDragonbornActor(std::uint32_t a_landmarkFormId,
                                                      std::uint32_t& a_inOutRefFormId)
    {
        if (a_inOutRefFormId != 0u)
        {
            if (auto* existing = RE::TESForm::LookupByID<RE::Actor>(a_inOutRefFormId))
            {
                return existing;
            }
        }

        auto& forms = PluginForms::Get();
        auto* dbBase = forms.DragonbornBase();
        if (!dbBase)
        {
            return nullptr;
        }

        auto* anchor = PluginForms::LookupLandmarkRef(a_landmarkFormId ? a_landmarkFormId : 0x000162A4u);
        if (!anchor)
        {
            anchor = RE::PlayerCharacter::GetSingleton();
        }
        if (!anchor)
        {
            return nullptr;
        }

        auto spawned = anchor->PlaceObjectAtMe(dbBase, true);
        auto* dbActor = spawned ? spawned->As<RE::Actor>() : nullptr;
        if (!dbActor)
        {
            return nullptr;
        }

        a_inOutRefFormId = dbActor->GetFormID();
        if (auto* fac = forms.CompanyFaction(); fac && !dbActor->IsInFaction(fac))
        {
            dbActor->AddToFaction(fac, 1);
        }
        dbActor->MoveToNearestNavmesh(0.0f);

        logger::info("[TrueBlood::AI] Spawned physical Nord Dragonborn ref={:#x} at landmark={:#x}.",
                     a_inOutRefFormId, anchor->GetFormID());
        return dbActor;
    }

    bool AiMasteryBridge::ApplyNativePackage(RE::Actor* a_actor,
                                             RE::TESObjectREFR* a_targetMarker,
                                             Core::PackageIntent a_intent)
    {
        if (!a_actor || a_intent == Core::PackageIntent::None)
        {
            return false;
        }

        auto& forms = PluginForms::Get();
        RE::TESPackage* pkg = nullptr;
        switch (a_intent)
        {
        case Core::PackageIntent::TravelToNode:
            pkg = forms.TravelPackage();
            break;
        case Core::PackageIntent::HoldPosition:
            pkg = forms.HoldPositionPackage();
            break;
        case Core::PackageIntent::SandboxCurrent:
            pkg = forms.SandboxPackage();
            break;
        default:
            break;
        }
        if (!pkg)
        {
            return false;
        }

        if (a_targetMarker)
        {
            a_actor->extraList.SetLinkedRef(a_targetMarker, nullptr);
        }

        if (auto* proc = a_actor->GetActorRuntimeData().currentProcess)
        {
            proc->SetRunOncePackage(pkg, a_actor);
        }
        a_actor->EvaluatePackage(true, false);

        logger::info("[TrueBlood::AI] Applied native package '{}' ({:#x}) -> target={:#x} on '{:s}'.",
                     Core::ToString(a_intent),
                     pkg->GetFormID(),
                     a_targetMarker ? a_targetMarker->GetFormID() : 0u,
                     a_actor->GetName() ? a_actor->GetName() : "Dragonborn");
        return true;
    }

    bool AiMasteryBridge::ApplyMacroMoveIfSafe(RE::Actor* a_actor,
                                               RE::TESObjectREFR* a_targetMarker,
                                               const Core::SeamDecision& a_seam)
    {
        if (!a_actor || !a_targetMarker || !a_seam.allowMacroTeleport)
        {
            return false;
        }
        a_actor->MoveTo(a_targetMarker);
        a_actor->MoveToNearestNavmesh(0.0f);
        logger::info("[TrueBlood::Seam] Macro off-screen transit -> landmark={:#x}.",
                     a_targetMarker->GetFormID());
        return true;
    }

    void AiMasteryBridge::ApplyShoutUnlock(RE::Actor* a_actor, Core::ShoutId a_shout)
    {
        if (!a_actor)
        {
            return;
        }
        if (auto* shout = PluginForms::LookupVanillaShout(a_shout))
        {
            a_actor->AddShout(shout);
            logger::info("[TrueBlood::AI] Granted Shout '{}' ({:#x}) to Dragonborn.",
                         Core::ToString(a_shout), shout->GetFormID());
        }
    }

    void AiMasteryBridge::ApplyArmorTier(RE::Actor* a_actor, Core::ArmorTier a_tier)
    {
        if (!a_actor || a_actor->IsInCombat())
        {
            return;
        }
        auto* outfit = PluginForms::LookupVanillaOutfit(a_tier);
        auto* base = a_actor->GetActorBase();
        if (outfit && base)
        {
            base->SetDefaultOutfit(outfit);
            if (a_actor->Is3DLoaded() && a_actor->Get3D())
            {
                a_actor->Update3DModel();
                std::lock_guard lock(_stateMutex);
                _pendingVisualRefreshIds.erase(a_actor->GetFormID());
            }
            else
            {
                std::lock_guard lock(_stateMutex);
                _pendingVisualRefreshIds.insert(a_actor->GetFormID());
            }
            logger::info("[TrueBlood::AI] Updated Dragonborn outfit tier -> '{}' ({:#x}, 3dLoaded={}).",
                         Core::ToString(a_tier), outfit->GetFormID(), a_actor->Is3DLoaded());
        }
    }

    void AiMasteryBridge::ApplyHeroLevelScaling(RE::Actor* a_actor,
                                                std::uint16_t a_targetLevel,
                                                std::uint16_t& a_inOutAppliedLevel)
    {
        if (!a_actor || a_actor->IsDead() || a_targetLevel == 0u)
        {
            return;
        }
        const auto fid = a_actor->GetFormID();
        const std::uint16_t currentApplied =
            (a_inOutAppliedLevel > 0u) ? a_inOutAppliedLevel : a_actor->GetLevel();
        if (a_targetLevel <= currentApplied)
        {
            return;
        }
        const float levelDelta = static_cast<float>(a_targetLevel - currentApplied);
        if (auto* avo = a_actor->AsActorValueOwner())
        {
            avo->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kPermanent,
                               RE::ActorValue::kHealth,
                               levelDelta * 12.0f);
            avo->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kPermanent,
                               RE::ActorValue::kStamina,
                               levelDelta * 6.0f);
            avo->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kPermanent,
                               RE::ActorValue::kMagicka,
                               levelDelta * 6.0f);
            avo->RestoreActorValue(RE::ActorValue::kHealth, levelDelta * 12.0f);
        }
        a_inOutAppliedLevel = a_targetLevel;
        logger::info("[TrueBlood::Scaling] Scaled Dragonborn ref={:#x} to Lv.{} (+{} levels).",
                     fid, a_targetLevel, static_cast<unsigned>(a_targetLevel - currentApplied));
    }

    void AiMasteryBridge::FlushPendingVisualRefreshes()
    {
        std::vector<std::uint32_t> readyIds;
        {
            std::lock_guard lock(_stateMutex);
            readyIds.assign(_pendingVisualRefreshIds.begin(), _pendingVisualRefreshIds.end());
        }
        for (const auto fid : readyIds)
        {
            if (auto* actor = RE::TESForm::LookupByID<RE::Actor>(fid);
                actor && actor->Is3DLoaded() && actor->Get3D() && !actor->IsInCombat())
            {
                actor->Update3DModel();
                logger::debug("[TrueBlood::AI] Flushed deferred Update3DModel for loaded actor {:#x}.",
                              fid);
                std::lock_guard lock(_stateMutex);
                _pendingVisualRefreshIds.erase(fid);
            }
        }
    }

    bool AiMasteryBridge::ApplyCompanyAntiBlockingNudge(
        RE::Actor* a_dragonborn,
        const std::array<Core::FollowerSlot, 4>& a_slots,
        double a_elapsedSeconds)
    {
        {
            std::lock_guard lock(_stateMutex);
            if (a_elapsedSeconds > 0.0)
            {
                _antiBlockCooldownSec = std::max(0.0, _antiBlockCooldownSec - a_elapsedSeconds);
            }
            if (_antiBlockCooldownSec > 0.0)
            {
                return false;
            }
        }
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player || player->IsInCombat())
        {
            return false;
        }
        auto* cell = player->GetParentCell();
        if (!cell || !cell->IsInteriorCell())
        {
            return false;
        }

        const auto pPos = player->GetPosition();
        auto tryNudge = [&](RE::Actor* a_ally) -> bool {
            if (!a_ally || a_ally->IsDead() || a_ally->IsInCombat() || !a_ally->Is3DLoaded())
            {
                return false;
            }
            const auto pos = a_ally->GetPosition();
            const float dx = pPos.x - pos.x;
            const float dy = pPos.y - pos.y;
            const float dz = pPos.z - pos.z;
            if (std::abs(dz) > 90.0f)
            {
                return false;
            }
            const float distSq = dx * dx + dy * dy;
            if (distSq <= (85.0f * 85.0f))
            {
                a_ally->MoveToNearestNavmesh(110.0f);
                a_ally->EvaluatePackage(true, false);
                {
                    std::lock_guard lock(_stateMutex);
                    _antiBlockCooldownSec = 2.0;
                }
                logger::debug("[TrueBlood::AI] Anti-blocking nudge applied to '{}' ({:#x}).",
                              a_ally->GetName() ? a_ally->GetName() : "Ally",
                              a_ally->GetFormID());
                return true;
            }
            return false;
        };

        if (tryNudge(a_dragonborn))
        {
            return true;
        }
        for (const auto& s : a_slots)
        {
            if (s.occupied && !s.isPlayer && s.alive && s.actorFormId != 0u)
            {
                if (auto* comp = RE::TESForm::LookupByID<RE::Actor>(s.actorFormId); tryNudge(comp))
                {
                    return true;
                }
            }
        }
        return false;
    }

    bool AiMasteryBridge::IssueSquadOrderNow(
        RE::Actor* a_dragonborn,
        const std::array<Core::FollowerSlot, 4>& a_slots,
        std::string_view a_order)
    {
        Core::PackageIntent intent = Core::PackageIntent::HoldPosition;
        std::string hud = "Company Order: Hold Position!";
        if (a_order == "follow" || a_order == "rally")
        {
            intent = Core::PackageIntent::SandboxCurrent;
            hud = (a_order == "rally") ? "Company Order: Rally to the Dragonborn!"
                                       : "Company Order: Move Out & Follow!";
        }
        else if (a_order == "flank" || a_order == "Ranged" || a_order == "Scout")
        {
            intent = Core::PackageIntent::SandboxCurrent;
            hud = "Company Order: Spread & Flank!";
        }

        auto& forms = PluginForms::Get();
        for (const auto& s : a_slots)
        {
            if (!s.occupied || s.isPlayer || !s.alive || s.actorFormId == 0u)
            {
                continue;
            }
            if (auto* comp = RE::TESForm::LookupByID<RE::Actor>(s.actorFormId))
            {
                if (a_order == "follow" || a_order == "rally")
                {
                    if (auto* followPkg = forms.FollowPackage())
                    {
                        if (a_dragonborn)
                        {
                            comp->extraList.SetLinkedRef(a_dragonborn, nullptr);
                        }
                        if (auto* proc = comp->GetActorRuntimeData().currentProcess)
                        {
                            proc->SetRunOncePackage(followPkg, comp);
                        }
                        comp->EvaluatePackage(true, false);
                    }
                }
                else
                {
                    (void)ApplyNativePackage(comp, a_dragonborn, intent);
                }
            }
        }
        RE::SendHUDMessage::ShowHUDMessage(hud.c_str());
        logger::info("[TrueBlood::Tactics] {}", hud);
        return true;
    }

    void AiMasteryBridge::EvaluateShoutSafetyInCombat(
        RE::Actor* a_dragonborn,
        const std::array<Core::FollowerSlot, 4>& a_slots)
    {
        if (!a_dragonborn || !a_dragonborn->IsInCombat())
        {
            return;
        }
        std::vector<RE::Actor*> allies;
        if (auto* player = RE::PlayerCharacter::GetSingleton())
        {
            allies.push_back(player);
        }
        for (const auto& s : a_slots)
        {
            if (s.occupied && !s.isPlayer && s.alive && s.actorFormId != 0u)
            {
                if (auto* comp = RE::TESForm::LookupByID<RE::Actor>(s.actorFormId))
                {
                    allies.push_back(comp);
                }
            }
        }
        if (!IsForwardConeClearOfAllies(a_dragonborn, allies, 1200.0f, 26.0f))
        {
            a_dragonborn->EvaluatePackage(true, false);
            logger::debug("[TrueBlood::AI] Shout cone blocked by allies; nudged Dragonborn package evaluation.");
        }
    }

    void AiMasteryBridge::GiveStarterIntelBooksIfMissing()
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        auto& forms = PluginForms::Get();
        if (!player || !forms.IsPluginLoaded())
        {
            return;
        }

        const auto counts = player->GetInventoryCounts();
        auto grantIfMissing = [&](RE::TESObjectBOOK* a_book, const char* a_label)
        {
            if (!a_book)
            {
                return;
            }
            const auto it = counts.find(a_book);
            if (it == counts.end() || it->second <= 0)
            {
                player->AddObjectToContainer(a_book, nullptr, 1, nullptr);
                logger::info("[TrueBlood::Intel] Added '{}' ({:#x}) to player inventory.",
                             a_label, a_book->GetFormID());
            }
        };

        grantIfMissing(forms.DispatchBook(), "The Dovahkiin Dispatch");
        grantIfMissing(forms.LedgerBook(), "The Tracker's Ledger");
    }

    RE::Actor* AiMasteryBridge::SpawnOrLocateMirmulnir(std::uint32_t& a_inOutMirmulnirRefId,
                                                       RE::Actor* a_dragonborn)
    {
        if (a_inOutMirmulnirRefId != 0u)
        {
            if (auto* existing = RE::TESForm::LookupByID<RE::Actor>(a_inOutMirmulnirRefId))
            {
                if (!existing->IsDead())
                {
                    if (a_dragonborn && !a_dragonborn->IsInCombat())
                    {
                        a_dragonborn->StartCombat(existing);
                    }
                    return existing;
                }
            }
        }

        auto* mirmulnirBase = PluginForms::LookupMirmulnirBase();
        auto* watchtowerMarker = PluginForms::LookupLandmarkRef(0x000DB889u);
        if (!mirmulnirBase || !watchtowerMarker)
        {
            return nullptr;
        }

        auto spawned = watchtowerMarker->PlaceObjectAtMe(mirmulnirBase, true);
        auto* dragon = spawned ? spawned->As<RE::Actor>() : nullptr;
        if (!dragon)
        {
            return nullptr;
        }

        a_inOutMirmulnirRefId = dragon->GetFormID();
        if (a_dragonborn && !a_dragonborn->IsDead())
        {
            a_dragonborn->StartCombat(dragon);
            dragon->StartCombat(a_dragonborn);
        }

        RE::SendHUDMessage::ShowHUDMessage(
            "Mirmulnir circles the Western Watchtower!");
        logger::info("[TrueBlood::Watchtower] Spawned Mirmulnir ref={:#x} at 0x000DB889.",
                     a_inOutMirmulnirRefId);
        return dragon;
    }

    void AiMasteryBridge::DeliverCourierDispatchNotice()
    {
        GiveStarterIntelBooksIfMissing();
        if (auto* audio = RE::BSAudioManager::GetSingleton())
        {
            audio->Play(0x000C7A54u); // ITMNoteUpSD
        }
        RE::SendHUDMessage::ShowHUDMessage(
            "Courier Update: The Dovahkiin Dispatch has a new entry.");
    }

    bool AiMasteryBridge::TryInjectLivingBookMenu(bool a_isNote, const std::string& a_markup) noexcept
    {
        auto* ui = RE::UI::GetSingleton();
        if (!ui || !ui->IsMenuOpen(RE::BookMenu::MENU_NAME))
        {
            return false;
        }
        auto bookMenu = ui->GetMenu<RE::BookMenu>();
        if (!bookMenu)
        {
            return false;
        }
        auto& rt = bookMenu->GetRuntimeData();
        if (!rt.book || !rt.bookInitialized)
        {
            return false;
        }
        rt.isNote = a_isNote;
        std::array<RE::GFxValue, 2> args{RE::GFxValue(a_markup.c_str()), RE::GFxValue(a_isNote)};
        const bool ok =
            rt.book->Invoke("_root.BookMenuInstance.SetBookText", nullptr, args.data(),
                            static_cast<std::uint32_t>(args.size())) ||
            rt.book->Invoke("_root.BookMenu_mc.SetBookText", nullptr, args.data(),
                            static_cast<std::uint32_t>(args.size()));
        if (ok)
        {
            logger::info("[TrueBlood::BookMenu] Injected live {} markup ({} bytes).",
                         a_isNote ? "Dispatch" : "Ledger", a_markup.size());
        }
        return ok;
    }

    RE::Actor* AiMasteryBridge::SpawnOrLocateCompanion(RE::TESNPC* a_baseNpc,
                                                       RE::Actor* a_dragonborn,
                                                       std::uint32_t& a_inOutRefId)
    {
        if (a_inOutRefId != 0u)
        {
            if (auto* existing = RE::TESForm::LookupByID<RE::Actor>(a_inOutRefId))
            {
                if (!existing->IsDead())
                {
                    return existing;
                }
            }
        }

        if (!a_baseNpc || !a_dragonborn)
        {
            return nullptr;
        }

        auto spawned = a_dragonborn->PlaceObjectAtMe(a_baseNpc, true);
        auto* comp = spawned ? spawned->As<RE::Actor>() : nullptr;
        if (!comp)
        {
            return nullptr;
        }

        a_inOutRefId = comp->GetFormID();
        auto& forms = PluginForms::Get();
        if (auto* fac = forms.CompanyFaction(); fac && !comp->IsInFaction(fac))
        {
            comp->AddToFaction(fac, 0);
        }
        comp->extraList.SetLinkedRef(a_dragonborn, nullptr);
        if (auto* followPkg = forms.FollowPackage())
        {
            if (auto* proc = comp->GetActorRuntimeData().currentProcess)
            {
                proc->SetRunOncePackage(followPkg, comp);
            }
        }
        comp->EvaluatePackage(true, false);
        comp->MoveToNearestNavmesh(0.0f);

        logger::info("[TrueBlood::Roster] Spawned companion '{}' (ref={:#x}) following Dragonborn.",
                     comp->GetName() ? comp->GetName() : "Companion", a_inOutRefId);
        return comp;
    }

    bool AiMasteryBridge::TryRescuePlayerFromNearbyAllies(
        RE::Actor* a_dragonborn,
        const std::array<Core::FollowerSlot, 4>& a_slots)
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player)
        {
            return false;
        }
        const auto pPos = player->GetPosition();
        auto canRescue = [&pPos](RE::Actor* a_ally) -> bool
        {
            if (!a_ally || a_ally->IsDead() || a_ally->IsInBleedout() || a_ally->IsInCombat())
            {
                return false;
            }
            const auto pos = a_ally->GetPosition();
            const float dx = pPos.x - pos.x;
            const float dy = pPos.y - pos.y;
            const float dz = pPos.z - pos.z;
            return (dx * dx + dy * dy + dz * dz) <= (600.0f * 600.0f);
        };

        if (canRescue(a_dragonborn))
        {
            return true;
        }

        for (const auto& s : a_slots)
        {
            if (s.occupied && !s.isPlayer && s.alive && s.actorFormId != 0u)
            {
                if (auto* comp = RE::TESForm::LookupByID<RE::Actor>(s.actorFormId); canRescue(comp))
                {
                    return true;
                }
            }
        }

        // Also honor the player's own personal vanilla/modded follower (read-only CurrentFollowerFaction check)
        bool personalFollowerRescued = false;
        if (auto* vanillaFollowerFac = PluginForms::LookupVanillaCurrentFollowerFaction())
        {
            if (auto* procLists = RE::ProcessLists::GetSingleton())
            {
                procLists->ForEachHighActor(
                    [&](RE::Actor* a_actor)
                    {
                        if (a_actor && a_actor != player && a_actor->IsInFaction(vanillaFollowerFac) &&
                            canRescue(a_actor))
                        {
                            personalFollowerRescued = true;
                            return RE::BSContainer::ForEachResult::kStop;
                        }
                        return RE::BSContainer::ForEachResult::kContinue;
                    });
            }
        }
        return personalFollowerRescued;
    }

    void AiMasteryBridge::ApplyPlayerBleedoutVisuals(bool a_enter)
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player)
        {
            return;
        }
        if (a_enter)
        {
            player->StopCombat();
            (void)player->NotifyAnimationGraph("BleedoutStart");
            if (auto* avo = player->AsActorValueOwner())
            {
                const float hp = avo->GetActorValue(RE::ActorValue::kHealth);
                if (hp < 1.0f)
                {
                    avo->RestoreActorValue(RE::ActorValue::kHealth, 1.0f - hp);
                }
            }
        }
        else
        {
            (void)player->NotifyAnimationGraph("BleedoutStop");
            if (auto* avo = player->AsActorValueOwner())
            {
                avo->RestoreActorValue(RE::ActorValue::kHealth, 35.0f);
            }
        }
    }

    void AiMasteryBridge::ApplyPlayerTraumaSpell(bool a_apply)
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        auto* spell = PluginForms::Get().TraumaSpell();
        if (!player || !spell)
        {
            return;
        }
        if (a_apply)
        {
            (void)player->AddSpell(spell);
        }
        else
        {
            (void)player->RemoveSpell(spell);
        }
    }

    void AiMasteryBridge::ExecutePlayerStandardTrueDeath()
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player)
        {
            return;
        }
        (void)player->NotifyAnimationGraph("BleedoutStop");
        if (auto* avo = player->AsActorValueOwner())
        {
            const float hp = avo->GetActorValue(RE::ActorValue::kHealth);
            if (hp > 0.0f)
            {
                (void)player->DoDamage(hp + 50.0f, nullptr, true);
            }
        }
    }

    void AiMasteryBridge::ExecuteLineageModeReset(const std::string& a_fallenName,
                                                  double a_advanceDays)
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player)
        {
            return;
        }

        // 1. Spawn persistent Fallen Memorial chest at death coordinates & store non-quest gear
        if (auto* chestBase = PluginForms::LookupFallenMemorialChestBase())
        {
            if (auto spawned = player->PlaceObjectAtMe(chestBase, true))
            {
                const std::string label = "Fallen Remains: " + a_fallenName;
                (void)spawned->SetDisplayName(label.c_str(), true);

                auto* dispatchBook = PluginForms::Get().DispatchBook();
                auto* ledgerBook = PluginForms::Get().LedgerBook();
                auto inv = player->GetInventory();
                for (auto& [obj, entry] : inv)
                {
                    if (!obj || entry.first <= 0)
                    {
                        continue;
                    }
                    if (obj == dispatchBook || obj == ledgerBook)
                    {
                        continue;
                    }
                    if (entry.second && entry.second->IsQuestObject())
                    {
                        continue;
                    }
                    (void)player->RemoveItem(obj, entry.first,
                                             RE::ITEM_REMOVE_REASON::kStoreInContainer,
                                             nullptr, spawned.get());
                }
                logger::info("[TrueBlood::Lineage] Created Fallen Memorial '{:s}' (ref={:#x}).",
                             label, spawned->GetFormID());
            }
        }

        // 2. Clear bleedout & trauma, restore vital bars
        ApplyPlayerBleedoutVisuals(false);
        ApplyPlayerTraumaSpell(false);
        if (auto* avo = player->AsActorValueOwner())
        {
            avo->RestoreActorValue(RE::ActorValue::kHealth, 1000.0f);
            avo->RestoreActorValue(RE::ActorValue::kStamina, 1000.0f);
            avo->RestoreActorValue(RE::ActorValue::kMagicka, 1000.0f);
            avo->SetActorValue(RE::ActorValue::kDragonSouls, 0.0f);
        }

        // 3. Advance world calendar clock (the Dragonborn marches on!)
        if (auto* daysGlobal = PluginForms::LookupGameDaysPassedGlobal())
        {
            daysGlobal->value += static_cast<float>(a_advanceDays);

            // Reset Creation Club Survival Mode needs on successor rollover so new recruit doesn't spawn starving/freezing
            const std::array<const char*, 3> zeroGlobals = {
                "Survival_HungerNeedValue",
                "Survival_ExhaustionNeedValue",
                "Survival_ColdNeedValue"};
            for (const auto* edid : zeroGlobals)
            {
                if (auto* g = RE::TESForm::LookupByEditorID<RE::TESGlobal>(edid))
                {
                    g->value = 0.0f;
                }
            }
            const std::array<const char*, 2> syncTimestampGlobals = {
                "Survival_HungerNeedLastUpdate",
                "Survival_ExhaustionNeedLastUpdate"};
            for (const auto* edid : syncTimestampGlobals)
            {
                if (auto* g = RE::TESForm::LookupByEditorID<RE::TESGlobal>(edid))
                {
                    g->value = daysGlobal->value;
                }
            }
        }

        // 4. Relocate to Riverwood Inn / Entry marker and open RaceSexMenu for new recruit
        if (auto* riverwood = PluginForms::LookupLandmarkRef(0x000162A4u))
        {
            player->MoveTo(riverwood);
            player->MoveToNearestNavmesh(0.0f);
        }

        if (auto* uiQueue = RE::UIMessageQueue::GetSingleton())
        {
            uiQueue->AddMessage(RE::RaceSexMenu::MENU_NAME, RE::UI_MESSAGE_TYPE::kShow, nullptr);
        }
        RE::SendHUDMessage::ShowHUDMessage(
            "Fallen soul logged. A new recruit steps forth.");
    }

    void AiMasteryBridge::ExecuteLegendEndingVisuals(std::uint32_t& a_inOutDragonbornRefFormId)
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player)
        {
            return;
        }

        ApplyPlayerBleedoutVisuals(false);
        ApplyPlayerTraumaSpell(false);
        if (auto* avo = player->AsActorValueOwner())
        {
            avo->RestoreActorValue(RE::ActorValue::kHealth, 1000.0f);
            avo->RestoreActorValue(RE::ActorValue::kStamina, 1000.0f);
            avo->RestoreActorValue(RE::ActorValue::kMagicka, 1000.0f);
        }

        if (auto* ghost = PluginForms::LookupGhostEffectShader())
        {
            player->ApplyEffectShader(ghost, 60.0f, nullptr, true);
        }
        else if (auto* absorb = PluginForms::LookupDragonPowerAbsorbShader())
        {
            player->ApplyEffectShader(absorb, 8.0f, nullptr, true);
        }

        (void)EnsureDragonbornActor(0u, a_inOutDragonbornRefFormId);
        const std::uint32_t dbRefId = a_inOutDragonbornRefFormId;
        const auto epoch = RuntimeDriver::Get().SessionEpoch();
        const bool movedCell = player->CenterOnCell("Sovngarde01");
        if (movedCell)
        {
            if (auto* tasks = SKSE::GetTaskInterface())
            {
                tasks->AddTask([dbRefId, epoch]() {
                    if (epoch != RuntimeDriver::Get().SessionEpoch())
                    {
                        return;
                    }
                    auto* p = RE::PlayerCharacter::GetSingleton();
                    auto* db = dbRefId ? RE::TESForm::LookupByID<RE::Actor>(dbRefId) : nullptr;
                    if (p && db)
                    {
                        db->MoveTo(p);
                        db->MoveToNearestNavmesh(0.0f);
                    }
                });
            }
        }
        else if (auto* db = dbRefId ? RE::TESForm::LookupByID<RE::Actor>(dbRefId) : nullptr)
        {
            player->MoveTo(db);
            player->MoveToNearestNavmesh(0.0f);
        }

        RE::SendHUDMessage::ShowHUDMessage(
            "THE LEGEND ENDING: You awaken in Sovngarde!");
    }

    bool AiMasteryBridge::TravelToSkuldafnWithCompany(RE::Actor* a_dragonborn,
                                                     const std::array<Core::FollowerSlot, 4>& a_slots)
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player || !player->CenterOnCell("Skuldafn01"))
        {
            RE::SendHUDMessage::ShowHUDMessage(
                "Odahviing circles above, ready to carry the company toward Skuldafn.");
            return false;
        }

        const std::uint32_t dbRefId = a_dragonborn ? a_dragonborn->GetFormID() : 0u;
        const auto epoch = RuntimeDriver::Get().SessionEpoch();
        if (auto* tasks = SKSE::GetTaskInterface())
        {
            tasks->AddTask([dbRefId, slots = a_slots, epoch]() {
                if (epoch != RuntimeDriver::Get().SessionEpoch())
                {
                    return;
                }
                auto* p = RE::PlayerCharacter::GetSingleton();
                if (!p)
                {
                    return;
                }
                if (auto* db = dbRefId ? RE::TESForm::LookupByID<RE::Actor>(dbRefId) : nullptr)
                {
                    db->MoveTo(p);
                    db->MoveToNearestNavmesh(0.0f);
                }
                for (const auto& slot : slots)
                {
                    if (slot.occupied && !slot.isPlayer && slot.alive && slot.actorFormId != 0u)
                    {
                        if (auto* comp = RE::TESForm::LookupByID<RE::Actor>(slot.actorFormId))
                        {
                            comp->MoveTo(p);
                            comp->MoveToNearestNavmesh(0.0f);
                        }
                    }
                }
            });
        }

        RE::SendHUDMessage::ShowHUDMessage(
            "Odahviing lands at Skuldafn's temple steps -- stand fast with the Dovahkiin!");
        return true;
    }

    void AiMasteryBridge::ExecuteCleanUninstallTeardown(const Core::PersistentState& a_state,
                                                        std::uint32_t a_resumeQuestId)
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        auto& forms = PluginForms::Get();

        ApplyPlayerBleedoutVisuals(false);
        ApplyPlayerTraumaSpell(false);

        if (player)
        {
            if (auto* fac = forms.CompanyFaction(); fac && player->IsInFaction(fac))
            {
                player->RemoveFromFaction(fac);
            }
            const auto counts = player->GetInventoryCounts();
            auto removeBook = [&](RE::TESObjectBOOK* a_book) {
                if (!a_book)
                {
                    return;
                }
                const auto it = counts.find(a_book);
                if (it != counts.end() && it->second > 0)
                {
                    (void)player->RemoveItem(a_book, it->second,
                                             RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);
                }
            };
            removeBook(forms.DispatchBook());
            removeBook(forms.LedgerBook());
        }

        if (auto* rumorQ = forms.RumorQuest(); rumorQ && !rumorQ->IsStopped())
        {
            rumorQ->Stop();
        }
        if (auto* dbQ = forms.DbDialogQuest(); dbQ && !dbQ->IsStopped())
        {
            dbQ->Stop();
        }

        auto disableAndMarkDelete = [](std::uint32_t a_refId) {
            if (a_refId == 0u)
            {
                return;
            }
            if (auto* ref = RE::TESForm::LookupByID<RE::TESObjectREFR>(a_refId))
            {
                if (!ref->IsDisabled())
                {
                    ref->Disable();
                }
                ref->SetDelete(true);
            }
        };

        disableAndMarkDelete(a_state.dragonbornRefFormId);
        disableAndMarkDelete(a_state.mirmulnirRefFormId);
        disableAndMarkDelete(a_state.campFireRefFormId);
        disableAndMarkDelete(a_state.campBedrollRefFormId);
        disableAndMarkDelete(a_state.lastKnownSighting.markerRefFormId);
        for (const auto& slot : a_state.slots)
        {
            if (slot.occupied && !slot.isPlayer && slot.actorFormId != 0u)
            {
                disableAndMarkDelete(slot.actorFormId);
            }
        }

        for (const auto wallRefId : a_state.silencedWordWallRefIds)
        {
            if (wallRefId != 0u)
            {
                if (auto* wall = RE::TESForm::LookupByID<RE::TESObjectREFR>(wallRefId))
                {
                    if (wall->IsDisabled())
                    {
                        wall->Enable(false);
                    }
                }
            }
        }

        VanillaWorldBridge::RestoreVanillaMainQuestsForUninstall(
            a_state.baselineVanillaQuests, a_resumeQuestId);

        RE::SendHUDMessage::ShowHUDMessage(
            "True Blood Dovahkiin: Safe Uninstall ready! Save your game, exit Skyrim, and run Clean Uninstall.");
        logger::info("[TrueBlood::Uninstall] Teardown complete (resumeQuest={:#x}, wordWallsRestored={}).",
                     a_resumeQuestId, a_state.silencedWordWallRefIds.size());
    }

        [[nodiscard]] bool IsAllowlistedMainQuestItem(RE::FormID a_baseId) noexcept
        {
            return a_baseId == 0x000DF202u || // Dragonstone
                   a_baseId == 0x00099901u || // Golden Claw (base variant)
                   a_baseId == 0x00039647u || // MS13 Golden Claw
                   a_baseId == 0x0003292Fu;   // Horn of Jurgen Windcaller
        }

        [[nodiscard]] bool IsBetterTwoHandedUpgrade(const RE::TESBoundObject* a_candObj,
                                                    RE::Actor* a_dragonborn) noexcept
        {
            if (!a_candObj || !a_dragonborn || a_candObj->GetFormType() != RE::FormType::Weapon)
            {
                return false;
            }
            const auto* candWeap = a_candObj->As<RE::TESObjectWEAP>();
            if (!candWeap)
            {
                return false;
            }
            const auto wt = candWeap->GetWeaponType();
            if (wt != RE::WEAPON_TYPE::kTwoHandSword && wt != RE::WEAPON_TYPE::kTwoHandAxe)
            {
                return false;
            }
            std::uint16_t currentDmg = 0u;
            if (const auto* equipped = a_dragonborn->GetEquippedObject(false))
            {
                if (const auto* curWeap = equipped->As<RE::TESObjectWEAP>())
                {
                    currentDmg = curWeap->attackDamage;
                }
            }
            return candWeap->attackDamage > currentDmg;
        }

        void RequestSafeMilestoneAutosave(std::string a_milestoneKey,
                                          std::string a_hudDetail,
                                          int a_retriesLeft)
        {
            const auto epoch = RuntimeDriver::Get().SessionEpoch();
            if (auto* tasks = SKSE::GetTaskInterface())
            {
                tasks->AddTask([key = std::move(a_milestoneKey),
                                hud = std::move(a_hudDetail),
                                retries = a_retriesLeft,
                                epoch]() mutable {
                    auto& drv = RuntimeDriver::Get();
                    if (epoch != drv.SessionEpoch())
                    {
                        return;
                    }
                    auto* player = RE::PlayerCharacter::GetSingleton();
                    auto* ui = RE::UI::GetSingleton();
                    const bool isBleedout =
                        drv.SnapshotPlayerHealthState() == Core::PlayerHealthState::Bleedout;
                    const bool isSafe =
                        player && !player->IsDead() && !player->IsInCombat() && !isBleedout &&
                        (!ui || (!ui->GameIsPaused() && !ui->IsMenuOpen(RE::MessageBoxMenu::MENU_NAME)));
                    if (!isSafe)
                    {
                        if (retries > 0)
                        {
                            drv.ScheduleDelayedTask(
                                4.0f,
                                [k = std::move(key), h = std::move(hud), r = retries - 1]() mutable {
                                    RequestSafeMilestoneAutosave(std::move(k), std::move(h), r);
                                });
                        }
                        return;
                    }

                    std::string charPrefix = "Hero";
                    if (const char* nm = player->GetName(); nm && *nm)
                    {
                        charPrefix.clear();
                        for (const char* p = nm; *p && charPrefix.size() < 20u; ++p)
                        {
                            const unsigned char ch = static_cast<unsigned char>(*p);
                            charPrefix.push_back(std::isalnum(ch) ? static_cast<char>(ch) : '_');
                        }
                        if (charPrefix.empty())
                        {
                            charPrefix = "Hero";
                        }
                    }

                    if (auto* saveMgr = RE::BGSSaveLoadManager::GetSingleton())
                    {
                        const std::string saveName = "TrueBlood_" + charPrefix + "_" + key;
                        saveMgr->Save(saveName.c_str());
                        logger::info("[TrueBlood::Autosave] Saved '{}'", saveName);
                    }
                    RE::SendHUDMessage::ShowHUDMessage(hud.c_str());
                });
            }
        }

        void AiMasteryBridge::LootDragonCorpse(RE::Actor* a_dragon, RE::Actor* a_dragonborn)
    {
        if (!a_dragon || !a_dragonborn || a_dragonborn->IsDead())
        {
            return;
        }

        auto* goldForm = PluginForms::LookupGoldCoin();
        auto* boneForm = PluginForms::LookupDragonBone();
        auto* scaleForm = PluginForms::LookupDragonScale();

        std::uint32_t lootGold = 0u;
        std::uint32_t lootBones = 0u;
        std::uint32_t lootScales = 0u;
        std::string firstQuestItem;
        std::vector<std::pair<RE::TESBoundObject*, std::int32_t>> toTransfer;
        std::vector<RE::TESBoundObject*> toEquip;

        auto inv = a_dragon->GetInventory();
        for (const auto& [obj, pairData] : inv)
        {
            if (!obj || pairData.first <= 0)
            {
                continue;
            }
            const std::int32_t count = pairData.first;
            const bool isQuest = pairData.second && pairData.second->IsQuestObject();
            const bool isDragonLoot = (obj == goldForm || obj == boneForm || obj == scaleForm);
            const bool isValuable =
                (obj->GetFormType() == RE::FormType::AlchemyItem) ||
                (obj->GetFormType() == RE::FormType::SoulGem) ||
                (obj->GetFormType() == RE::FormType::Scroll) ||
                (obj->GetFormType() == RE::FormType::Book) ||
                ((obj->GetFormType() == RE::FormType::Misc ||
                  obj->GetFormType() == RE::FormType::Weapon ||
                  obj->GetFormType() == RE::FormType::Armor) &&
                 obj->GetGoldValue() >= 80);

            if (isQuest && !IsAllowlistedMainQuestItem(obj->GetFormID()))
            {
                continue;
            }
            if (!isQuest && !isDragonLoot && !isValuable)
            {
                continue;
            }
            if (obj == goldForm)
            {
                lootGold += static_cast<std::uint32_t>(count);
            }
            else if (obj == boneForm)
            {
                lootBones += static_cast<std::uint32_t>(count);
            }
            else if (obj == scaleForm)
            {
                lootScales += static_cast<std::uint32_t>(count);
            }
            if (isQuest && firstQuestItem.empty())
            {
                if (const char* nm = obj->GetName(); nm && *nm)
                {
                    firstQuestItem = nm;
                }
            }
            if (IsBetterTwoHandedUpgrade(obj, a_dragonborn))
            {
                toEquip.push_back(obj);
            }
            toTransfer.emplace_back(obj, count);
        }

        if (toTransfer.empty())
        {
            return;
        }

        for (const auto& [obj, count] : toTransfer)
        {
            (void)a_dragon->RemoveItem(
                obj, count, RE::ITEM_REMOVE_REASON::kStoreInContainer, nullptr, a_dragonborn);
        }
        if (auto* equipMgr = RE::ActorEquipManager::GetSingleton())
        {
            for (auto* eq : toEquip)
            {
                equipMgr->EquipObject(a_dragonborn, eq);
            }
        }

        RuntimeDriver::Get().RecordDragonbornLootObserved(
            lootGold, lootBones, lootScales, false, firstQuestItem);
        if (goldForm)
        {
            const auto counts = a_dragonborn->GetInventoryCounts();
            if (const auto it = counts.find(goldForm); it != counts.end() && it->second > 0)
            {
                RuntimeDriver::Get().SyncDragonbornLiveGoldObserved(
                    static_cast<std::uint32_t>(it->second));
            }
        }

        RE::SendHUDMessage::ShowHUDMessage(
            "Hrolfrik harvested the fallen dragon's spoils.");
        logger::info("[TrueBlood::Loot] Dragonborn looted dragon (gold={}, bones={}, scales={}, quest='{}').",
                     lootGold, lootBones, lootScales, firstQuestItem);
    }

    void AiMasteryBridge::LootNearbyTreasureAndItems(RE::Actor* a_dragonborn,
                                                     double a_elapsedSeconds)
    {
        if (!a_dragonborn || a_dragonborn->IsDead() || a_dragonborn->IsInCombat())
        {
            return;
        }
        auto* cell = a_dragonborn->GetParentCell();
        if (!cell || cell->GetOwner() != nullptr)
        {
            return;
        }
        if (auto* loc = a_dragonborn->GetCurrentLocation();
            loc && loc->HasKeywordID(0x000FC1A3u)) // LocTypePlayerHouse
        {
            return;
        }

        {
            std::lock_guard lock(_stateMutex);
            _lootCooldownSec = std::max(0.0, _lootCooldownSec - a_elapsedSeconds);
            if (_lootCooldownSec > 0.0)
            {
                return;
            }
            _lootCooldownSec = 8.0;
        }

        auto* goldForm = PluginForms::LookupGoldCoin();
        auto* memorialBase = PluginForms::LookupFallenMemorialChestBase();

        auto containsLower = [](std::string_view a_haystack, std::string_view a_needle) -> bool {
            if (a_needle.empty() || a_haystack.size() < a_needle.size())
            {
                return false;
            }
            for (std::size_t i = 0; i + a_needle.size() <= a_haystack.size(); ++i)
            {
                bool match = true;
                for (std::size_t j = 0; j < a_needle.size(); ++j)
                {
                    if (std::tolower(static_cast<unsigned char>(a_haystack[i + j])) !=
                        std::tolower(static_cast<unsigned char>(a_needle[j])))
                    {
                        match = false;
                        break;
                    }
                }
                if (match)
                {
                    return true;
                }
            }
            return false;
        };

        std::vector<RE::TESObjectREFR*> chestTargets;
        std::vector<RE::TESObjectREFR*> looseTargets;

        cell->ForEachReferenceInRange(
            a_dragonborn->GetPosition(),
            900.0f,
            [&](RE::TESObjectREFR* a_ref)
            {
                if (!a_ref || a_ref->IsDeleted() || a_ref->IsDisabled() || a_ref->IsCrimeToActivate())
                {
                    return RE::BSContainer::ForEachResult::kContinue;
                }
                const auto* owner = a_ref->GetOwner();
                if (owner)
                {
                    // Respect NPC/faction/player-owned property (never steal citizen or player belongings)
                    return RE::BSContainer::ForEachResult::kContinue;
                }

                auto* base = a_ref->GetBaseObject();
                if (!base)
                {
                    return RE::BSContainer::ForEachResult::kContinue;
                }

                const float dz = std::abs(a_ref->GetPosition().z - a_dragonborn->GetPosition().z);

                if (base->GetFormType() == RE::FormType::Container)
                {
                    if (dz > 220.0f || a_ref->IsLocked() || base == memorialBase)
                    {
                        return RE::BSContainer::ForEachResult::kContinue;
                    }
                    const char* rawName = base->GetName();
                    const std::string_view containerName = rawName ? std::string_view{rawName} : std::string_view{};
                    const bool hasTreasureWord =
                        containsLower(containerName, "chest") ||
                        containsLower(containerName, "strongbox") ||
                        containsLower(containerName, "safe") ||
                        containsLower(containerName, "reliquary") ||
                        containsLower(containerName, "cache") ||
                        containsLower(containerName, "coffer") ||
                        containsLower(containerName, "urn");
                    const bool hasBlockedWord =
                        containsLower(containerName, "merchant") ||
                        containsLower(containerName, "vendor") ||
                        containsLower(containerName, "fallen") ||
                        containsLower(containerName, "player");
                    if (!hasTreasureWord || hasBlockedWord)
                    {
                        return RE::BSContainer::ForEachResult::kContinue;
                    }
                    std::lock_guard lock(_stateMutex);
                    if (_lootedContainers.contains(a_ref->GetFormID()))
                    {
                        return RE::BSContainer::ForEachResult::kContinue;
                    }
                    chestTargets.push_back(a_ref);
                }
                else if (dz <= 180.0f &&
                         a_dragonborn->GetPosition().GetDistance(a_ref->GetPosition()) <= 450.0f)
                {
                    const bool isLooseQuest = a_ref->extraList.HasType<RE::ExtraAliasInstanceArray>();
                    if (isLooseQuest && !IsAllowlistedMainQuestItem(base->GetFormID()))
                    {
                        return RE::BSContainer::ForEachResult::kContinue;
                    }
                    const auto ft = base->GetFormType();
                    const bool isAppropriateLoose =
                        isLooseQuest ||
                        (base == goldForm) ||
                        (ft == RE::FormType::AlchemyItem) ||
                        (ft == RE::FormType::SoulGem) ||
                        ((ft == RE::FormType::Weapon || ft == RE::FormType::Armor ||
                          ft == RE::FormType::Misc) &&
                         base->GetGoldValue() >= 80);
                    if (isAppropriateLoose)
                    {
                        looseTargets.push_back(a_ref);
                    }
                }
                return RE::BSContainer::ForEachResult::kContinue;
            });

        std::uint32_t totalGold = 0u;
        std::string questItemName;
        bool lootedChest = false;
        std::vector<RE::TESBoundObject*> equipUpgrades;

        for (auto* chest : chestTargets)
        {
            if (lootedChest)
            {
                break; // 1 chest per sweep for natural pacing
            }
            const auto inv = chest->GetInventory();
            std::vector<std::pair<RE::TESBoundObject*, std::int32_t>> items;
            for (const auto& [obj, pairData] : inv)
            {
                if (!obj || pairData.first <= 0)
                {
                    continue;
                }
                const bool isQuest = pairData.second && pairData.second->IsQuestObject();
                if (isQuest && !IsAllowlistedMainQuestItem(obj->GetFormID()))
                {
                    continue;
                }
                const auto ft = obj->GetFormType();
                const bool take =
                    isQuest ||
                    (obj == goldForm) ||
                    (ft == RE::FormType::AlchemyItem) ||
                    (ft == RE::FormType::SoulGem) ||
                    ((ft == RE::FormType::Weapon || ft == RE::FormType::Armor ||
                      ft == RE::FormType::Misc) &&
                     obj->GetGoldValue() >= 50);
                if (!take)
                {
                    continue;
                }
                if (obj == goldForm)
                {
                    totalGold += static_cast<std::uint32_t>(pairData.first);
                }
                if (isQuest && questItemName.empty())
                {
                    if (const char* nm = obj->GetName(); nm && *nm)
                    {
                        questItemName = nm;
                    }
                }
                if (IsBetterTwoHandedUpgrade(obj, a_dragonborn))
                {
                    equipUpgrades.push_back(obj);
                }
                items.emplace_back(obj, pairData.first);
            }

            {
                std::lock_guard lock(_stateMutex);
                _lootedContainers.insert(chest->GetFormID());
            }

            if (!items.empty())
            {
                for (const auto& [obj, count] : items)
                {
                    (void)chest->RemoveItem(
                        obj, count, RE::ITEM_REMOVE_REASON::kStoreInContainer, nullptr, a_dragonborn);
                }
                lootedChest = true;
            }
        }

        std::uint32_t loosePicked = 0u;
        for (auto* itemRef : looseTargets)
        {
            if (loosePicked >= 3u)
            {
                break;
            }
            if (auto* base = itemRef->GetBaseObject())
            {
                const bool isLooseQuest = itemRef->extraList.HasType<RE::ExtraAliasInstanceArray>();
                const std::int32_t qty = std::max<std::int32_t>(1, itemRef->extraList.GetCount());
                if (base == goldForm)
                {
                    totalGold += static_cast<std::uint32_t>(qty);
                }
                if (isLooseQuest && questItemName.empty())
                {
                    if (const char* nm = base->GetName(); nm && *nm)
                    {
                        questItemName = nm;
                    }
                }
                a_dragonborn->PickUpObject(itemRef, qty, false, true);
                ++loosePicked;
            }
        }

        if (auto* equipMgr = RE::ActorEquipManager::GetSingleton())
        {
            for (auto* eq : equipUpgrades)
            {
                equipMgr->EquipObject(a_dragonborn, eq);
            }
        }

        if (lootedChest || loosePicked > 0u)
        {
            RuntimeDriver::Get().RecordDragonbornLootObserved(
                totalGold, 0u, 0u, lootedChest, questItemName);
            if (!questItemName.empty())
            {
                const std::string msg = "Hrolfrik secured quest item: " + questItemName;
                RE::SendHUDMessage::ShowHUDMessage(msg.c_str());
            }
            else if (lootedChest)
            {
                RE::SendHUDMessage::ShowHUDMessage(
                    "Hrolfrik searched a nearby chest for supplies.");
            }
        }
    }

    void AiMasteryBridge::ApplyGoldSpendInWorld(RE::Actor* a_dragonborn,
                                                std::uint32_t a_goldCost,
                                                std::uint32_t a_potionsToAdd,
                                                std::string_view a_purpose)
    {
        if (!a_dragonborn || a_dragonborn->IsDead())
        {
            return;
        }
        if (auto* goldForm = PluginForms::LookupGoldCoin(); goldForm && a_goldCost > 0u)
        {
            const auto counts = a_dragonborn->GetInventoryCounts();
            if (const auto it = counts.find(goldForm); it != counts.end() && it->second > 0)
            {
                const auto removeAmt = std::min<std::int32_t>(
                    it->second, static_cast<std::int32_t>(a_goldCost));
                if (removeAmt > 0)
                {
                    (void)a_dragonborn->RemoveItem(
                        goldForm, removeAmt, RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);
                }
            }
        }
        if (a_potionsToAdd > 0u)
        {
            if (auto* hp = PluginForms::LookupRestoreHealthPotion())
            {
                a_dragonborn->AddObjectToContainer(
                    hp, nullptr, static_cast<std::int32_t>(a_potionsToAdd), nullptr);
            }
            if (auto* sp = PluginForms::LookupRestoreStaminaPotion())
            {
                a_dragonborn->AddObjectToContainer(sp, nullptr, 1, nullptr);
            }
        }
        logger::info("[TrueBlood::Gold] {} ({} Septims, +{} potions).",
                     a_purpose, a_goldCost, a_potionsToAdd);
    }

    void AiMasteryBridge::ExecuteDirectives(
        const std::vector<Core::DMDirective>& a_directives,
        const Core::SeamDecision& a_seam,
        const Core::RuntimeConfig& a_config,
        const Core::LastKnownSightingState& a_lastKnownSighting,
        std::uint32_t a_nodeLandmarkFormId,
        std::uint32_t& a_inOutDragonbornRefFormId,
        std::uint32_t& a_inOutMirmulnirRefFormId,
        std::uint16_t& a_inOutAppliedScaledLevel,
        std::uint32_t& a_inOutMapMarkerRefId,
        std::vector<std::pair<std::uint8_t, std::uint32_t>>& a_outBoundSlots)
    {
        for (const auto& d : a_directives)
        {
            switch (d.type)
            {
            case Core::DirectiveType::SpawnOrSyncDragonborn:
                (void)EnsureDragonbornActor(d.numericValue, a_inOutDragonbornRefFormId);
                break;

            case Core::DirectiveType::GiveStarterBooks:
                GiveStarterIntelBooksIfMissing();
                break;

            case Core::DirectiveType::SuppressPlayerMainQuest:
                VanillaWorldBridge::SuppressUncompletedMainQuests(d.numericValue == 0u);
                break;

            case Core::DirectiveType::UnlockWhiterunGate:
                VanillaWorldBridge::UnlockWhiterunGate();
                break;

            case Core::DirectiveType::EnableWorldDragonsAndCivilWar:
                VanillaWorldBridge::EnableWorldDragonsAndLiftCivilWar();
                if (a_config.enableTrueGazeCooperation && a_inOutDragonbornRefFormId != 0u)
                {
                    Integrations::TrueGazeBridge::Get().OverrideActorMode(
                        a_inOutDragonbornRefFormId, Integrations::HcepCognitiveMode::Spirit, 8.0f);
                }
                break;

            case Core::DirectiveType::ApplyAsymmetricLevel:
            {
                auto* db = EnsureDragonbornActor(0u, a_inOutDragonbornRefFormId);
                ApplyHeroLevelScaling(
                    db, static_cast<std::uint16_t>(d.numericValue), a_inOutAppliedScaledLevel);
                break;
            }

            case Core::DirectiveType::IssueSquadOrder:
                logger::info("[TrueBlood::Tactics] {} ({})", d.targetId, d.detail);
                break;

            case Core::DirectiveType::PlayGreybeardThunder:
                VanillaWorldBridge::PlayGreybeardThunder();
                break;

            case Core::DirectiveType::TriggerWatchtowerEvent:
            {
                auto* db = EnsureDragonbornActor(d.numericValue ? d.numericValue : 0x000DB889u,
                                                 a_inOutDragonbornRefFormId);
                auto* marker = PluginForms::LookupLandmarkRef(d.numericValue ? d.numericValue
                                                                             : 0x000DB889u);
                if (db && marker)
                {
                    (void)ApplyMacroMoveIfSafe(db, marker, a_seam);
                }
                (void)SpawnOrLocateMirmulnir(a_inOutMirmulnirRefFormId, db);
                logger::info("[TrueBlood::DM] [{}] {}", d.targetId, d.detail);
                break;
            }

            case Core::DirectiveType::DispatchCourierBrief:
                DeliverCourierDispatchNotice();
                logger::info("[TrueBlood::DM] [{}] {}", d.targetId, d.detail);
                break;

            case Core::DirectiveType::RedirectDragonSoulVfx:
                RE::SendHUDMessage::ShowHUDMessage(d.detail.c_str());
                logger::info("[TrueBlood::Soul] {}", d.detail);
                break;

            case Core::DirectiveType::RecruitFollower:
            {
                const auto baseLocalId = static_cast<std::uint32_t>(d.scalarValue);
                if (baseLocalId == 0u)
                {
                    if (auto* player = RE::PlayerCharacter::GetSingleton())
                    {
                        if (auto* fac = PluginForms::Get().CompanyFaction();
                            fac && !player->IsInFaction(fac))
                        {
                            player->AddToFaction(fac, 0);
                        }
                    }
                }
                else if (d.numericValue >= 1u && d.numericValue <= 4u)
                {
                    auto& forms = PluginForms::Get();
                    RE::TESNPC* npcBase = nullptr;
                    if (baseLocalId == a_config.candidateVanguardLocalId)
                    {
                        npcBase = forms.CandidateVanguard();
                    }
                    else if (baseLocalId == a_config.candidateRangedLocalId)
                    {
                        npcBase = forms.CandidateRanged();
                    }
                    else if (baseLocalId == a_config.candidateHealerLocalId)
                    {
                        npcBase = forms.CandidateHealer();
                    }
                    else if (baseLocalId == a_config.candidateScoutLocalId)
                    {
                        npcBase = forms.CandidateScout();
                    }
                    if (npcBase)
                    {
                        auto* db = EnsureDragonbornActor(0u, a_inOutDragonbornRefFormId);
                        std::uint32_t compRefId = 0u;
                        if (SpawnOrLocateCompanion(npcBase, db, compRefId) && compRefId != 0u)
                        {
                            a_outBoundSlots.emplace_back(
                                static_cast<std::uint8_t>(d.numericValue - 1u), compRefId);
                        }
                    }
                }
                if (a_config.enableTrueGazeCooperation && a_inOutDragonbornRefFormId != 0u)
                {
                    Integrations::TrueGazeBridge::Get().OverrideActorMode(
                        a_inOutDragonbornRefFormId, Integrations::HcepCognitiveMode::Spirit, 6.0f);
                }
                RE::SendHUDMessage::ShowHUDMessage(d.detail.c_str());
                logger::info("[TrueBlood::DM] [{}] {}", d.targetId, d.detail);
                break;
            }

            case Core::DirectiveType::EnterPlayerBleedout:
                ApplyPlayerBleedoutVisuals(true);
                break;

            case Core::DirectiveType::ApplyPlayerTraumaDebuff:
                ApplyPlayerBleedoutVisuals(false);
                ApplyPlayerTraumaSpell(true);
                break;

            case Core::DirectiveType::ClearPlayerTraumaDebuff:
                ApplyPlayerTraumaSpell(false);
                RE::SendHUDMessage::ShowHUDMessage(d.detail.c_str());
                break;

            case Core::DirectiveType::ExecutePlayerTrueDeath:
                ExecutePlayerStandardTrueDeath();
                break;

            case Core::DirectiveType::TriggerLineageReset:
                ExecuteLineageModeReset(d.targetId, d.scalarValue);
                break;

            case Core::DirectiveType::ApplyDungeonAftermath:
                if (auto* player = RE::PlayerCharacter::GetSingleton())
                {
                    if (auto* cell = player->GetParentCell())
                    {
                        DungeonAftermathApplier::Get().ApplyToLoadedCell(cell);
                    }
                }
                logger::info("[TrueBlood::Aftermath] [{}] {}", d.targetId, d.detail);
                break;

            case Core::DirectiveType::GrantSkuldafnPassage:
                RE::SendHUDMessage::ShowHUDMessage(
                    "Earned Passage to Skuldafn! Press Ctrl+F8 to board.");
                logger::info("[TrueBlood::Climax] {}", d.detail);
                break;

            case Core::DirectiveType::SpendDragonbornGold:
            {
                auto* db = EnsureDragonbornActor(0u, a_inOutDragonbornRefFormId);
                ApplyGoldSpendInWorld(db,
                                      d.numericValue,
                                      static_cast<std::uint32_t>(d.scalarValue),
                                      d.detail);
                break;
            }

            case Core::DirectiveType::TriggerLegendEnding:
                ExecuteLegendEndingVisuals(a_inOutDragonbornRefFormId);
                logger::info("[TrueBlood::Climax] [LegendEnding] {}", d.detail);
                break;

            case Core::DirectiveType::CompleteCampaignClimax:
                RE::SendHUDMessage::ShowHUDMessage(d.detail.c_str());
                logger::info("[TrueBlood::Climax] [Victory] {}", d.detail);
                break;

            case Core::DirectiveType::PrepareCleanUninstall:
            case Core::DirectiveType::PromptPostAlduinEpilogue:
                logger::info("[TrueBlood::Lifecycle] [{}] {}", d.targetId, d.detail);
                break;

            case Core::DirectiveType::SyncCampaignNode:
            {
                auto* db = EnsureDragonbornActor(d.numericValue, a_inOutDragonbornRefFormId);
                auto* marker = PluginForms::LookupLandmarkRef(d.numericValue);
                if (db && marker)
                {
                    (void)ApplyMacroMoveIfSafe(db, marker, a_seam);
                }
                logger::info("[TrueBlood::DM] [{}] {}", d.targetId, d.detail);
                break;
            }

            case Core::DirectiveType::ApplyNativePackage:
            {
                auto* db = EnsureDragonbornActor(d.numericValue, a_inOutDragonbornRefFormId);
                auto* marker = PluginForms::LookupLandmarkRef(d.numericValue);
                const auto intent = static_cast<Core::PackageIntent>(static_cast<int>(d.scalarValue));
                if (db)
                {
                    (void)ApplyNativePackage(db, marker, intent);
                }
                break;
            }

            case Core::DirectiveType::UnlockDragonbornShout:
            {
                auto* db = EnsureDragonbornActor(0u, a_inOutDragonbornRefFormId);
                ApplyShoutUnlock(db, ParseShoutByName(d.targetId));
                logger::info("[TrueBlood::DM] [{}] {}", d.targetId, d.detail);
                break;
            }

            case Core::DirectiveType::UpgradeDragonbornGear:
            {
                auto* db = EnsureDragonbornActor(0u, a_inOutDragonbornRefFormId);
                ApplyArmorTier(db, ParseArmorTierByName(d.targetId));
                logger::info("[TrueBlood::DM] [{}] {}", d.targetId, d.detail);
                break;
            }

            case Core::DirectiveType::ExecuteHeroicRetreat:
            {
                auto* db = EnsureDragonbornActor(d.numericValue, a_inOutDragonbornRefFormId);
                auto* marker = PluginForms::LookupLandmarkRef(d.numericValue);
                if (db && marker)
                {
                    (void)ApplyMacroMoveIfSafe(db, marker, a_seam);
                    (void)ApplyNativePackage(db, marker, Core::PackageIntent::HoldPosition);
                }
                if (a_config.enableTrueGazeCooperation && a_inOutDragonbornRefFormId != 0u)
                {
                    Integrations::TrueGazeBridge::Get().OverrideActorMode(
                        a_inOutDragonbornRefFormId, Integrations::HcepCognitiveMode::Think, 8.0f);
                }
                logger::info("[TrueBlood::DM] [{}] {}", d.targetId, d.detail);
                break;
            }

            case Core::DirectiveType::EscalateAlduinThreat:
                if (a_config.enableTrueGazeCooperation && a_inOutDragonbornRefFormId != 0u)
                {
                    Integrations::TrueGazeBridge::Get().OverrideActorMode(
                        a_inOutDragonbornRefFormId, Integrations::HcepCognitiveMode::Spirit, 6.0f);
                }
                RE::SendHUDMessage::ShowHUDMessage(d.detail.c_str());
                logger::info("[TrueBlood::DM] [{}] {}", d.targetId, d.detail);
                break;

            case Core::DirectiveType::DismissFollower:
            {
                const auto dismissedRefId = static_cast<std::uint32_t>(d.scalarValue);
                if (dismissedRefId == 0x14u)
                {
                    if (auto* player = RE::PlayerCharacter::GetSingleton())
                    {
                        if (auto* fac = PluginForms::Get().CompanyFaction();
                            fac && player->IsInFaction(fac))
                        {
                            player->RemoveFromFaction(fac);
                        }
                    }
                }
                else if (dismissedRefId != 0u)
                {
                    if (auto* comp = RE::TESForm::LookupByID<RE::Actor>(dismissedRefId))
                    {
                        if (auto* fac = PluginForms::Get().CompanyFaction();
                            fac && comp->IsInFaction(fac))
                        {
                            comp->RemoveFromFaction(fac);
                        }
                        comp->extraList.SetLinkedRef(nullptr, nullptr);
                        (void)ApplyNativePackage(comp, nullptr, Core::PackageIntent::SandboxCurrent);
                    }
                }
                if (a_config.enableTrueGazeCooperation && a_inOutDragonbornRefFormId != 0u)
                {
                    Integrations::TrueGazeBridge::Get().OverrideActorMode(
                        a_inOutDragonbornRefFormId, Integrations::HcepCognitiveMode::Spirit, 6.0f);
                }
                RE::SendHUDMessage::ShowHUDMessage(d.detail.c_str());
                logger::info("[TrueBlood::DM] [{}] {}", d.targetId, d.detail);
                break;
            }

            case Core::DirectiveType::NotifyPlayer:
                RE::SendHUDMessage::ShowHUDMessage(d.detail.c_str());
                logger::info("[TrueBlood::Notify] {}", d.detail);
                break;

            case Core::DirectiveType::RequestMilestoneAutosave:
                if (a_config.enableMilestoneAutosaves)
                {
                    RequestSafeMilestoneAutosave(d.targetId, d.detail, 5);
                }
                break;

            case Core::DirectiveType::UpdateLastKnownMapMarker:
                if (a_config.enableLastKnownMapMarker)
                {
                    auto* db = a_inOutDragonbornRefFormId
                                   ? RE::TESForm::LookupByID<RE::Actor>(a_inOutDragonbornRefFormId)
                                   : nullptr;
                    (void)UpdateLastKnownMapMarker(
                        a_lastKnownSighting, a_inOutMapMarkerRefId, db, a_nodeLandmarkFormId);
                }
                break;

            case Core::DirectiveType::GrantFollowerReward:
                if (a_config.enableFollowerRewards)
                {
                    if (auto* player = RE::PlayerCharacter::GetSingleton())
                    {
                        if (auto* item = PluginForms::LookupRewardItem(d.numericValue))
                        {
                            const auto qty = static_cast<std::int32_t>(std::max(1.0, d.scalarValue));
                            player->AddObjectToContainer(item, nullptr, qty, nullptr);
                            RE::SendHUDMessage::ShowHUDMessage(d.detail.c_str());
                            logger::info("[TrueBlood::Reward] Granted '{}' x{} ({:#x})",
                                         d.targetId, qty, d.numericValue);
                        }
                    }
                }
                break;

            default:
                logger::debug("[TrueBlood::DM] Directive {}: {}", static_cast<int>(d.type), d.detail);
                break;
            }
        }
    }

    void AiMasteryBridge::PackUpOutdoorCamp(std::uint32_t& a_inOutCampFireRefId,
                                            std::uint32_t& a_inOutCampBedrollRefId)
    {
        auto packRef = [](std::uint32_t& a_refId) {
            if (a_refId == 0u)
            {
                return;
            }
            if (auto* ref = RE::TESForm::LookupByID<RE::TESObjectREFR>(a_refId))
            {
                if (!ref->IsDisabled())
                {
                    ref->Disable();
                }
                ref->SetDelete(true);
            }
            a_refId = 0u;
        };
        packRef(a_inOutCampFireRefId);
        packRef(a_inOutCampBedrollRefId);
    }

    bool AiMasteryBridge::UpdateLastKnownMapMarker(const Core::LastKnownSightingState& a_sighting,
                                                   std::uint32_t& a_inOutMarkerRefId,
                                                   RE::Actor* a_dragonborn,
                                                   std::uint32_t a_nodeLandmarkFormId)
    {
        if (!a_sighting.known)
        {
            return false;
        }
        auto* player = RE::PlayerCharacter::GetSingleton();
        auto* markerStat = PluginForms::LookupMapMarkerStat();
        if (!player || !markerStat)
        {
            return false;
        }

        const bool dbInTamriel = a_dragonborn &&
                                 a_dragonborn->GetWorldspace() &&
                                 a_dragonborn->GetWorldspace()->GetFormID() == 0x0000003Cu;
        RE::TESObjectREFR* moveAnchor = nullptr;
        if (a_sighting.source == "Direct Sighting" && dbInTamriel)
        {
            moveAnchor = a_dragonborn;
        }
        else if (a_nodeLandmarkFormId != 0u)
        {
            if (auto* lm = PluginForms::LookupLandmarkRef(a_nodeLandmarkFormId);
                lm && lm->GetWorldspace() && lm->GetWorldspace()->GetFormID() == 0x0000003Cu)
            {
                moveAnchor = lm;
            }
        }
        if (!moveAnchor && dbInTamriel)
        {
            moveAnchor = a_dragonborn;
        }

        RE::TESObjectREFR* markerRef =
            a_inOutMarkerRefId ? RE::TESForm::LookupByID<RE::TESObjectREFR>(a_inOutMarkerRefId)
                               : nullptr;
        if (markerRef && markerRef->IsDeleted())
        {
            markerRef = nullptr;
            a_inOutMarkerRefId = 0u;
        }

        if (!markerRef)
        {
            RE::TESObjectREFR* tamrielAnchor = moveAnchor;
            if (!tamrielAnchor)
            {
                tamrielAnchor = PluginForms::LookupLandmarkRef(0x000162A4u);
            }
            if (!tamrielAnchor)
            {
                tamrielAnchor = PluginForms::LookupLandmarkRef(0x00017780u);
            }
            if (!tamrielAnchor)
            {
                return false;
            }
            auto spawned = tamrielAnchor->PlaceObjectAtMe(markerStat, true);
            if (!spawned)
            {
                return false;
            }
            markerRef = spawned.get();
            a_inOutMarkerRefId = markerRef->GetFormID();
        }

        if (moveAnchor)
        {
            markerRef->MoveTo(moveAnchor);
        }
        else
        {
            const RE::NiPoint3 targetPos{a_sighting.worldX, a_sighting.worldY, a_sighting.worldZ};
            if (std::abs(targetPos.x) >= 1.0f || std::abs(targetPos.y) >= 1.0f)
            {
                markerRef->SetPosition(targetPos);
            }
        }

        auto* extra = markerRef->extraList.GetByType<RE::ExtraMapMarker>();
        if (!extra)
        {
            extra = RE::BSExtraData::Create<RE::ExtraMapMarker>();
            if (extra)
            {
                auto* data = RE::calloc<RE::MapMarkerData>(1);
                if (data)
                {
                    *reinterpret_cast<std::uintptr_t*>(&data->locationName) =
                        RE::TESFullName::VTABLE[0].address();
                    data->type = RE::MARKER_TYPE::kCamp;
                    data->flags.set(RE::MapMarkerData::Flag::kVisible);
                    extra->mapData = data;
                    markerRef->extraList.Add(extra);
                }
            }
        }
        if (extra && extra->mapData)
        {
            extra->mapData->locationName.fullName = a_sighting.label.c_str();
            extra->mapData->flags.set(RE::MapMarkerData::Flag::kVisible);
            extra->mapData->flags.reset(RE::MapMarkerData::Flag::kCanTravelTo);
            extra->mapData->type = RE::MARKER_TYPE::kCamp;
        }

        auto handle = markerRef->GetHandle();
        auto& markers = player->GetPlayerRuntimeData().currentMapMarkers;
        bool alreadyListed = false;
        for (const auto& h : markers)
        {
            if (h.native_handle() == handle.native_handle())
            {
                alreadyListed = true;
                break;
            }
        }
        if (!alreadyListed)
        {
            markers.push_back(handle);
        }
        return true;
    }

    void AiMasteryBridge::EvaluateGenerousFollowerProvision(RE::Actor* a_dragonborn,
                                                          bool a_playerInRoster,
                                                          double a_elapsedSeconds)
    {
        if (!a_dragonborn || !a_playerInRoster || a_dragonborn->IsDead() ||
            a_dragonborn->IsInCombat())
        {
            return;
        }
        {
            std::lock_guard lock(_stateMutex);
            _provisionCooldownSec = std::max(0.0, _provisionCooldownSec - a_elapsedSeconds);
            if (_provisionCooldownSec > 0.0)
            {
                return;
            }
            _provisionCooldownSec = 6.0;
        }

        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player || player->IsDead() ||
            player->GetParentCell() != a_dragonborn->GetParentCell() ||
            player->GetPosition().GetDistance(a_dragonborn->GetPosition()) > 900.0f)
        {
            return;
        }
        if (!RuntimeDriver::Get().CanOfferNeedProvision())
        {
            return;
        }

        if (auto* avo = player->AsActorValueOwner())
        {
            const float curHp = avo->GetActorValue(RE::ActorValue::kHealth);
            const float maxHp = std::max(1.0f, avo->GetPermanentActorValue(RE::ActorValue::kHealth));
            if (curHp / maxHp < 0.55f)
            {
                if (auto* pot = PluginForms::LookupVigorousHealthPotion())
                {
                    player->AddObjectToContainer(pot, nullptr, 2, nullptr);
                    RuntimeDriver::Get().RecordNeedProvisionObserved("Vigorous Healing Potions (x2)");
                    RE::SendHUDMessage::ShowHUDMessage(
                        "Hrolfrik hands you Vigorous Healing Potions: 'Keep your shield up!'");
                    return;
                }
            }
        }

        float coldVal = 0.0f;
        float hungerVal = 0.0f;
        if (auto* coldG = RE::TESForm::LookupByEditorID<RE::TESGlobal>("Survival_ColdNeedValue"))
        {
            coldVal = coldG->value;
        }
        if (auto* hungerG = RE::TESForm::LookupByEditorID<RE::TESGlobal>("Survival_HungerNeedValue"))
        {
            hungerVal = hungerG->value;
        }
        if (coldVal >= 180.0f || hungerVal >= 180.0f)
        {
            bool gaveAny = false;
            if (auto* stew = PluginForms::LookupVenisonStew())
            {
                player->AddObjectToContainer(stew, nullptr, 1, nullptr);
                gaveAny = true;
            }
            if (coldVal >= 180.0f)
            {
                if (auto* torch = PluginForms::LookupTorch())
                {
                    player->AddObjectToContainer(torch, nullptr, 1, nullptr);
                    gaveAny = true;
                }
            }
            if (gaveAny)
            {
                RuntimeDriver::Get().RecordNeedProvisionObserved("Hot Venison Stew & Torch");
                RE::SendHUDMessage::ShowHUDMessage(
                    "Hrolfrik shares hot Venison Stew and a Torch against the chill.");
                return;
            }
        }

        float bestWeaponDmg = 0.0f;
        auto inv = player->GetInventory();
        for (const auto& [obj, entry] : inv)
        {
            if (!obj || entry.first <= 0)
            {
                continue;
            }
            if (const auto* weap = obj->As<RE::TESObjectWEAP>())
            {
                bestWeaponDmg = std::max(bestWeaponDmg, static_cast<float>(weap->attackDamage));
            }
        }
        if (bestWeaponDmg > 0.0f && bestWeaponDmg < 12.0f)
        {
            if (auto* sword = PluginForms::LookupRewardItem(0x0009F25Cu))
            {
                player->AddObjectToContainer(sword, nullptr, 1, nullptr);
                RuntimeDriver::Get().RecordNeedProvisionObserved("Skyforge Steel Sword");
                RE::SendHUDMessage::ShowHUDMessage(
                    "Hrolfrik gifts you a spare Skyforge blade: 'No shield-kin fights with scrap.'");
            }
        }
    }

    void AiMasteryBridge::DriveDragonbornDailyRoutine(RE::Actor* a_dragonborn,
                                                      Core::DailyRoutineActivity a_activity,
                                                      std::uint32_t a_nodeMarkerFormId,
                                                      std::string_view a_hold,
                                                      bool a_flyOnWallNarration,
                                                      bool a_enableWildernessCamping,
                                                      std::uint32_t& a_inOutCampFireRefId,
                                                      std::uint32_t& a_inOutCampBedrollRefId,
                                                      double a_elapsedSeconds)
    {
        if (!a_dragonborn || a_dragonborn->IsDead() || a_dragonborn->IsInCombat() ||
            !a_dragonborn->Is3DLoaded())
        {
            return;
        }
        if (const auto* actorState = a_dragonborn->AsActorState();
            actorState && actorState->IsBleedingOut())
        {
            return;
        }

        bool announceTransition = false;
        {
            std::lock_guard lock(_stateMutex);
            _routineCooldownSec = std::max(0.0, _routineCooldownSec - a_elapsedSeconds);
            if (!_hasObservedActivity || _lastObservedActivity != a_activity)
            {
                _hasObservedActivity = true;
                _lastObservedActivity = a_activity;
                announceTransition = a_flyOnWallNarration;
            }
            if (_routineCooldownSec > 0.0 && !announceTransition)
            {
                return;
            }
            _routineCooldownSec = 10.0;
        }

        if (announceTransition)
        {
            const std::string cue =
                "Fly on the Wall: Hrolfrik — " + std::string{Core::ToString(a_activity)};
            RE::SendHUDMessage::ShowHUDMessage(cue.c_str());
        }

        auto* cell = a_dragonborn->GetParentCell();
        if (!cell)
        {
            return;
        }

        auto containsLower = [](std::string_view a_hay, std::string_view a_needle) -> bool {
            if (a_needle.empty() || a_hay.size() < a_needle.size())
            {
                return false;
            }
            for (std::size_t i = 0; i + a_needle.size() <= a_hay.size(); ++i)
            {
                bool ok = true;
                for (std::size_t j = 0; j < a_needle.size(); ++j)
                {
                    if (std::tolower(static_cast<unsigned char>(a_hay[i + j])) !=
                        std::tolower(static_cast<unsigned char>(a_needle[j])))
                    {
                        ok = false;
                        break;
                    }
                }
                if (ok)
                {
                    return true;
                }
            }
            return false;
        };

        auto findNearestFurniture = [&](float a_range,
                                        const std::function<bool(RE::TESObjectREFR*, RE::TESFurniture*)>& a_pred)
            -> RE::TESObjectREFR* {
            RE::TESObjectREFR* best = nullptr;
            float bestDist = a_range + 1.0f;
            const auto origin = a_dragonborn->GetPosition();
            cell->ForEachReferenceInRange(origin, a_range, [&](RE::TESObjectREFR* a_ref) {
                if (!a_ref || a_ref->IsDeleted() || a_ref->IsDisabled() ||
                    a_ref->IsCrimeToActivate() || a_ref->GetOwner() != nullptr)
                {
                    return RE::BSContainer::ForEachResult::kContinue;
                }
                if (std::abs(a_ref->GetPosition().z - origin.z) > 220.0f)
                {
                    return RE::BSContainer::ForEachResult::kContinue;
                }
                auto* base = a_ref->GetBaseObject();
                if (!base || base->GetFormType() != RE::FormType::Furniture)
                {
                    return RE::BSContainer::ForEachResult::kContinue;
                }
                auto* furn = base->As<RE::TESFurniture>();
                if (!furn || !a_pred(a_ref, furn))
                {
                    return RE::BSContainer::ForEachResult::kContinue;
                }
                const float dist = origin.GetDistance(a_ref->GetPosition());
                if (dist < bestDist)
                {
                    bestDist = dist;
                    best = a_ref;
                }
                return RE::BSContainer::ForEachResult::kContinue;
            });
            return best;
        };

        auto walkOrUseRef = [&](RE::TESObjectREFR* a_target) -> bool {
            if (!a_target)
            {
                return false;
            }
            const float dist = a_dragonborn->GetPosition().GetDistance(a_target->GetPosition());
            if (dist > 175.0f)
            {
                (void)ApplyNativePackage(a_dragonborn, a_target, Core::PackageIntent::TravelToNode);
                return false;
            }
            const auto* st = a_dragonborn->AsActorState();
            if (!st || st->GetSitSleepState() == RE::SIT_SLEEP_STATE::kNormal)
            {
                (void)a_target->ActivateRef(a_dragonborn, 0, nullptr, 0, false);
            }
            return true;
        };

        auto* cookKw = PluginForms::LookupCookpotKeyword();
        auto* forgeKw = PluginForms::LookupSmithingForgeKeyword();

        auto isColdOrBlizzard = [&]() -> bool {
            if (containsLower(a_hold, "winterhold") || containsLower(a_hold, "eastmarch") ||
                containsLower(a_hold, "pale") || containsLower(a_hold, "hjaalmarch") ||
                containsLower(a_hold, "hrothgar") || containsLower(a_hold, "skuldafn"))
            {
                return true;
            }
            if (const auto* sky = RE::Sky::GetSingleton();
                sky && sky->currentWeather &&
                sky->currentWeather->data.flags.any(RE::TESWeather::WeatherDataFlag::kSnow))
            {
                return true;
            }
            return false;
        };

        const bool coldOutdoors = !cell->IsInteriorCell() && isColdOrBlizzard();
        if (coldOutdoors)
        {
            if (!a_dragonborn->GetEquippedObject(true))
            {
                if (auto* torch = PluginForms::LookupTorch())
                {
                    if (a_dragonborn->GetInventoryCounts()[torch] <= 0)
                    {
                        a_dragonborn->AddObjectToContainer(torch, nullptr, 1, nullptr);
                    }
                    if (auto* equipMgr = RE::ActorEquipManager::GetSingleton())
                    {
                        equipMgr->EquipObject(a_dragonborn, torch);
                    }
                }
            }
        }

        const bool allowCampNow =
            a_enableWildernessCamping &&
            !cell->IsInteriorCell() &&
            (a_activity == Core::DailyRoutineActivity::Sleeping ||
             a_activity == Core::DailyRoutineActivity::CookingAndEating);
        if (!allowCampNow)
        {
            PackUpOutdoorCamp(a_inOutCampFireRefId, a_inOutCampBedrollRefId);
        }
        else if (a_inOutCampFireRefId != 0u)
        {
            auto* existingFire = RE::TESForm::LookupByID<RE::TESObjectREFR>(a_inOutCampFireRefId);
            if (!existingFire || existingFire->GetParentCell() != cell ||
                existingFire->GetPosition().GetDistance(a_dragonborn->GetPosition()) > 2600.0f)
            {
                PackUpOutdoorCamp(a_inOutCampFireRefId, a_inOutCampBedrollRefId);
            }
        }

        auto pitchOutdoorCamp = [&]() {
            if (!a_enableWildernessCamping || cell->IsInteriorCell())
            {
                return;
            }
            const auto origin = a_dragonborn->GetPosition();
            if (a_inOutCampFireRefId == 0u)
            {
                if (auto* fireBase = PluginForms::LookupCampfireBase())
                {
                    if (auto fireRef = a_dragonborn->PlaceObjectAtMe(fireBase, true))
                    {
                        fireRef->SetPosition(RE::NiPoint3{origin.x + 95.0f, origin.y + 45.0f, origin.z});
                        a_inOutCampFireRefId = fireRef->GetFormID();
                    }
                }
            }
            if (a_activity == Core::DailyRoutineActivity::Sleeping && a_inOutCampBedrollRefId == 0u)
            {
                if (auto* bedBase = PluginForms::LookupCampBedrollBase())
                {
                    if (auto bedRef = a_dragonborn->PlaceObjectAtMe(bedBase, true))
                    {
                        bedRef->SetPosition(RE::NiPoint3{origin.x - 65.0f, origin.y - 35.0f, origin.z});
                        a_inOutCampBedrollRefId = bedRef->GetFormID();
                    }
                }
            }
        };

        switch (a_activity)
        {
        case Core::DailyRoutineActivity::Sleeping:
        {
            auto* bed = findNearestFurniture(2400.0f, [](RE::TESObjectREFR*, RE::TESFurniture* f) {
                return f->furnFlags.any(RE::TESFurniture::ActiveMarker::kCanSleep);
            });
            if (bed)
            {
                (void)walkOrUseRef(bed);
            }
            else if (a_enableWildernessCamping && !cell->IsInteriorCell())
            {
                pitchOutdoorCamp();
                if (auto* campBed = a_inOutCampBedrollRefId
                                        ? RE::TESForm::LookupByID<RE::TESObjectREFR>(a_inOutCampBedrollRefId)
                                        : nullptr)
                {
                    (void)walkOrUseRef(campBed);
                }
                else
                {
                    (void)ApplyNativePackage(a_dragonborn, nullptr, Core::PackageIntent::SandboxCurrent);
                }
            }
            else
            {
                (void)ApplyNativePackage(a_dragonborn, nullptr, Core::PackageIntent::SandboxCurrent);
            }
            break;
        }

        case Core::DailyRoutineActivity::CookingAndEating:
        {
            auto* pot = findNearestFurniture(2200.0f, [&](RE::TESObjectREFR* r, RE::TESFurniture* f) {
                if (cookKw && r->HasKeyword(cookKw))
                {
                    return true;
                }
                const char* nm = f->GetName();
                return nm && (containsLower(nm, "cook") || containsLower(nm, "spit") ||
                              containsLower(nm, "oven"));
            });
            if (!pot && a_enableWildernessCamping && !cell->IsInteriorCell())
            {
                pitchOutdoorCamp();
                pot = findNearestFurniture(600.0f, [&](RE::TESObjectREFR* r, RE::TESFurniture*) {
                    return cookKw && r->HasKeyword(cookKw);
                });
            }
            if (!pot)
            {
                pot = findNearestFurniture(1800.0f, [](RE::TESObjectREFR*, RE::TESFurniture* f) {
                    return f->furnFlags.any(RE::TESFurniture::ActiveMarker::kCanSit);
                });
            }
            if (!pot || walkOrUseRef(pot))
            {
                auto* stew = PluginForms::LookupVenisonStew();
                auto* salmon = PluginForms::LookupSalmonSteak();
                auto* food = stew ? stew : salmon;
                if (food)
                {
                    a_dragonborn->AddObjectToContainer(food, nullptr, 1, nullptr);
                    if (auto* equipMgr = RE::ActorEquipManager::GetSingleton())
                    {
                        equipMgr->EquipObject(a_dragonborn, food);
                    }
                    RuntimeDriver::Get().RecordDragonbornHabitObserved(
                        Core::DailyRoutineActivity::CookingAndEating, 0u, 0u, 1u, 0u, 0u);
                }
            }
            break;
        }

        case Core::DailyRoutineActivity::AlchemyBrewing:
        {
            auto* lab = findNearestFurniture(2400.0f, [](RE::TESObjectREFR*, RE::TESFurniture* f) {
                const auto bt = f->workBenchData.benchType.get();
                return bt == RE::TESFurniture::WorkBenchData::BenchType::kAlchemy ||
                       bt == RE::TESFurniture::WorkBenchData::BenchType::kAlchemyExperiment;
            });
            if (!lab || walkOrUseRef(lab))
            {
                std::uint32_t potCnt = 0u;
                std::uint32_t poiCnt = 0u;
                if (auto* hp = PluginForms::LookupVigorousHealthPotion())
                {
                    a_dragonborn->AddObjectToContainer(hp, nullptr, 1, nullptr);
                    ++potCnt;
                }
                if (auto* rf = PluginForms::LookupResistFirePotion())
                {
                    a_dragonborn->AddObjectToContainer(rf, nullptr, 1, nullptr);
                    ++potCnt;
                }
                if (auto* dp = PluginForms::LookupVirulentPoison())
                {
                    a_dragonborn->AddObjectToContainer(dp, nullptr, 1, nullptr);
                    ++poiCnt;
                }
                if (potCnt > 0u || poiCnt > 0u)
                {
                    RuntimeDriver::Get().RecordDragonbornHabitObserved(
                        Core::DailyRoutineActivity::AlchemyBrewing, potCnt, poiCnt, 0u, 0u, 0u);
                }
            }
            break;
        }

        case Core::DailyRoutineActivity::GearMaintenance:
        {
            auto* forge = findNearestFurniture(2400.0f, [&](RE::TESObjectREFR* r, RE::TESFurniture* f) {
                if (forgeKw && r->HasKeyword(forgeKw))
                {
                    return true;
                }
                const auto bt = f->workBenchData.benchType.get();
                return bt == RE::TESFurniture::WorkBenchData::BenchType::kCreateObject ||
                       bt == RE::TESFurniture::WorkBenchData::BenchType::kSmithingWeapon ||
                       bt == RE::TESFurniture::WorkBenchData::BenchType::kSmithingArmor;
            });
            if (!forge || walkOrUseRef(forge))
            {
                RuntimeDriver::Get().RecordDragonbornHabitObserved(
                    Core::DailyRoutineActivity::GearMaintenance, 0u, 0u, 0u, 0u, 0u);
            }
            break;
        }

        case Core::DailyRoutineActivity::Fishing:
        {
            if (cell->IsInteriorCell())
            {
                (void)ApplyNativePackage(a_dragonborn, nullptr, Core::PackageIntent::SandboxCurrent);
                break;
            }
            RE::TESObjectREFR* fishSpot = nullptr;
            float bestDist = 2400.0f;
            const auto origin = a_dragonborn->GetPosition();
            cell->ForEachReferenceInRange(origin, 2400.0f, [&](RE::TESObjectREFR* a_ref) {
                if (!a_ref || a_ref->IsDeleted() || a_ref->IsDisabled())
                {
                    return RE::BSContainer::ForEachResult::kContinue;
                }
                const auto* base = a_ref->GetBaseObject();
                const char* nm = base ? base->GetName() : nullptr;
                const char* edid = base ? base->GetFormEditorID() : nullptr;
                const bool isWaterSpot =
                    (nm && (containsLower(nm, "fishing") || containsLower(nm, "dock") ||
                            containsLower(nm, "rowboat"))) ||
                    (edid && (containsLower(edid, "fishing") || containsLower(edid, "dock") ||
                              containsLower(edid, "jetty")));
                if (isWaterSpot)
                {
                    const float d = origin.GetDistance(a_ref->GetPosition());
                    if (d < bestDist)
                    {
                        bestDist = d;
                        fishSpot = a_ref;
                    }
                }
                return RE::BSContainer::ForEachResult::kContinue;
            });
            if (fishSpot && origin.GetDistance(fishSpot->GetPosition()) > 260.0f)
            {
                (void)ApplyNativePackage(a_dragonborn, fishSpot, Core::PackageIntent::TravelToNode);
            }
            else
            {
                const std::array<RE::TESBoundObject*, 4> fishes = {
                    PluginForms::LookupSalmonMeat(),
                    PluginForms::LookupAbeceanLongfin(),
                    PluginForms::LookupCyrodilicSpadetail(),
                    PluginForms::LookupHistcarp()
                };
                const auto idx =
                    static_cast<std::size_t>(std::llround(std::abs(origin.x + origin.y))) %
                    fishes.size();
                if (auto* caught = fishes[idx])
                {
                    a_dragonborn->AddObjectToContainer(caught, nullptr, 1, nullptr);
                    RuntimeDriver::Get().RecordDragonbornHabitObserved(
                        Core::DailyRoutineActivity::Fishing, 0u, 0u, 0u, 1u, 0u);
                }
            }
            break;
        }

        case Core::DailyRoutineActivity::Hunting:
        {
            if (cell->IsInteriorCell())
            {
                break;
            }
            RE::Actor* bestPrey = nullptr;
            float bestDist = 2200.0f;
            const auto origin = a_dragonborn->GetPosition();
            cell->ForEachReferenceInRange(origin, 2200.0f, [&](RE::TESObjectREFR* a_ref) {
                auto* cand = a_ref ? a_ref->As<RE::Actor>() : nullptr;
                if (!cand || cand == a_dragonborn || cand->IsDead() || cand->IsEssential() ||
                    cand->IsProtected() || cand->IsPlayerTeammate() ||
                    cand->GetOwner() != nullptr)
                {
                    return RE::BSContainer::ForEachResult::kContinue;
                }
                if (std::abs(cand->GetPosition().z - origin.z) > 260.0f)
                {
                    return RE::BSContainer::ForEachResult::kContinue;
                }
                const auto* race = cand->GetRace();
                const char* rEdid = race ? race->GetFormEditorID() : nullptr;
                if (!rEdid)
                {
                    return RE::BSContainer::ForEachResult::kContinue;
                }
                if (containsLower(rEdid, "horse") || containsLower(rEdid, "dog") ||
                    containsLower(rEdid, "cow") || containsLower(rEdid, "chicken"))
                {
                    return RE::BSContainer::ForEachResult::kContinue;
                }
                const bool isGame = containsLower(rEdid, "deer") || containsLower(rEdid, "elk") ||
                                    containsLower(rEdid, "rabbit") || containsLower(rEdid, "fox") ||
                                    containsLower(rEdid, "wolf") || containsLower(rEdid, "mudcrab") ||
                                    containsLower(rEdid, "horker");
                if (isGame)
                {
                    const float d = origin.GetDistance(cand->GetPosition());
                    if (d < bestDist)
                    {
                        bestDist = d;
                        bestPrey = cand;
                    }
                }
                return RE::BSContainer::ForEachResult::kContinue;
            });
            if (bestPrey)
            {
                (void)a_dragonborn->StartCombat(bestPrey);
            }
            else
            {
                (void)ApplyNativePackage(a_dragonborn, nullptr, Core::PackageIntent::SandboxCurrent);
            }
            break;
        }

        case Core::DailyRoutineActivity::TavernSocializing:
        {
            auto* chair = findNearestFurniture(1800.0f, [](RE::TESObjectREFR*, RE::TESFurniture* f) {
                return f->furnFlags.any(RE::TESFurniture::ActiveMarker::kCanSit);
            });
            if (chair && walkOrUseRef(chair))
            {
                if (auto* mead = PluginForms::LookupNordMead())
                {
                    a_dragonborn->AddObjectToContainer(mead, nullptr, 1, nullptr);
                    if (auto* equipMgr = RE::ActorEquipManager::GetSingleton())
                    {
                        equipMgr->EquipObject(a_dragonborn, mead);
                    }
                }
            }
            break;
        }

        case Core::DailyRoutineActivity::WarAndCouncilPrep:
        case Core::DailyRoutineActivity::QuestingAndMarch:
        default:
        {
            auto* marker = a_nodeMarkerFormId ? PluginForms::LookupLandmarkRef(a_nodeMarkerFormId)
                                              : nullptr;
            if (marker)
            {
                (void)ApplyNativePackage(a_dragonborn, marker, Core::PackageIntent::TravelToNode);
            }
            break;
        }
        }
    }

    void AiMasteryBridge::ResetWatchdogs()
    {
        std::lock_guard lock(_stateMutex);
        _watchdogs.clear();
        _pendingVisualRefreshIds.clear();
        _lootedContainers.clear();
        _antiBlockCooldownSec = 0.0;
        _lootCooldownSec = 0.0;
        _routineCooldownSec = 0.0;
        _provisionCooldownSec = 0.0;
        _hasObservedActivity = false;
        _lastObservedActivity = Core::DailyRoutineActivity::QuestingAndMarch;
    }
} // namespace TrueBlood::Engine
