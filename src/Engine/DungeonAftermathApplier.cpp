#include "Engine/DungeonAftermathApplier.hpp"

#include "Core/DungeonAftermath.hpp"
#include "Engine/PluginForms.hpp"
#include "Engine/RuntimeDriver.hpp"

#include <string>

namespace TrueBlood::Engine
{
    DungeonAftermathApplier& DungeonAftermathApplier::Get()
    {
        static DungeonAftermathApplier instance;
        return instance;
    }

    void DungeonAftermathApplier::ApplyToLoadedCell(RE::TESObjectCELL* a_cell)
    {
        if (!a_cell)
        {
            return;
        }

        const auto cfg = RuntimeDriver::Get().GetConfigCopy();
        if (!cfg.enabled || !cfg.enableDungeonAftermath ||
            RuntimeDriver::Get().IsUninstallPreparedFast())
        {
            return;
        }

        const auto st = RuntimeDriver::Get().SnapshotPersistentState();
        if (st.clearedAftermathKeys.empty())
        {
            return;
        }

        const auto cellId = a_cell->GetFormID();
        if (cellId == 0u)
        {
            return;
        }
        for (const auto appliedId : st.appliedAftermathCellIds)
        {
            if (appliedId == cellId)
            {
                return;
            }
        }

        std::string cellEdidOrName;
        if (const char* nm = a_cell->GetName(); nm && *nm)
        {
            cellEdidOrName = nm;
        }
        else if (const char* edid = a_cell->GetFormEditorID(); edid && *edid)
        {
            cellEdidOrName = edid;
        }

        auto* loc = a_cell->GetLocation();
        const std::uint32_t locId = loc ? loc->GetFormID() : 0u;
        std::string locName;
        if (loc)
        {
            if (const char* lnm = loc->GetName(); lnm && *lnm)
            {
                locName = lnm;
            }
        }

        const auto profile = Core::DungeonAftermathRegistry::FindProfileForCell(
            cellId, locId, cellEdidOrName, locName, st.clearedAftermathKeys);
        if (!profile.has_value())
        {
            return;
        }

        if (loc)
        {
            loc->cleared = true;
            loc->everCleared = true;
        }

        auto* player = RE::PlayerCharacter::GetSingleton();
        auto* companyFac = PluginForms::Get().CompanyFaction();
        auto* vanillaFollowerFac = PluginForms::LookupVanillaCurrentFollowerFaction();
        const auto dbId = RuntimeDriver::Get().DragonbornFormId();

        std::uint32_t doorsOpened = 0;
        std::uint32_t trapsDisarmed = 0;
        std::uint32_t hostilesCulled = 0;
        std::uint32_t wallsSilenced = 0;

        a_cell->ForEachReference([&](RE::TESObjectREFR* a_ref) {
            if (!a_ref || a_ref->IsDisabled())
            {
                return RE::BSContainer::ForEachResult::kContinue;
            }

            const auto* base = a_ref->GetBaseObject();
            const std::string_view baseEdid =
                (base && base->GetFormEditorID()) ? base->GetFormEditorID() : "";
            const std::string_view refEdid =
                a_ref->GetFormEditorID() ? a_ref->GetFormEditorID() : "";
            const std::string_view edid = !refEdid.empty() ? refEdid : baseEdid;
            const std::string_view baseName = a_ref->GetName() ? a_ref->GetName() : "";

            auto* actor = a_ref->As<RE::Actor>();
            const bool isDoor = base && base->Is(RE::FormType::Door);
            if (isDoor && a_ref->extraList.HasType<RE::ExtraTeleport>())
            {
                return RE::BSContainer::ForEachResult::kContinue;
            }
            const bool isActivator = base && base->Is(RE::FormType::Activator);
            const bool isWordWall = base && base->Is(RE::FormType::WordOfPower);
            bool isHostileNpc = false;

            if (actor)
            {
                if (actor->IsPlayerRef() || actor->IsDead() || actor->IsEssential() ||
                    actor->IsProtected() || actor->GetFormID() == dbId)
                {
                    return RE::BSContainer::ForEachResult::kContinue;
                }
                if ((companyFac && actor->IsInFaction(companyFac)) ||
                    (vanillaFollowerFac && actor->IsInFaction(vanillaFollowerFac)))
                {
                    return RE::BSContainer::ForEachResult::kContinue;
                }
                isHostileNpc = !player || actor->IsHostileToActor(player);
            }

            const auto kind = Core::DungeonAftermathRegistry::ClassifyReference(
                edid, baseName, isDoor, isActivator, isHostileNpc, isWordWall);

            switch (kind)
            {
            case Core::AftermathTargetKind::ClawOrPuzzleDoor:
                if (profile->unlockClawAndPuzzleDoors)
                {
                    if (auto* lock = a_ref->GetLock())
                    {
                        lock->SetLocked(false);
                    }
                    if (player)
                    {
                        (void)a_ref->ActivateRef(player, 0u, nullptr, 1, false);
                    }
                    ++doorsOpened;
                }
                break;

            case Core::AftermathTargetKind::Trap:
                if (profile->disarmTraps)
                {
                    a_ref->Disable();
                    ++trapsDisarmed;
                }
                break;

            case Core::AftermathTargetKind::DungeonHostile:
                if (actor && profile->cullHostiles &&
                    Core::DungeonAftermathRegistry::ShouldCullHostileDeterministic(
                        actor->GetFormID(), profile->hostileCullPercent))
                {
                    actor->KillImmediate();
                    ++hostilesCulled;
                }
                break;

            case Core::AftermathTargetKind::WordWall:
                if (profile->silenceWordWalls)
                {
                    RuntimeDriver::Get().RecordSilencedWordWallRef(a_ref->GetFormID());
                    a_ref->Disable();
                    ++wallsSilenced;
                }
                break;

            default:
                break;
            }

            return RE::BSContainer::ForEachResult::kContinue;
        });

        RuntimeDriver::Get().MarkAftermathCellApplied(cellId, profile->displayName);

        const std::string banner =
            "Aftermath of the Dovahkiin: " + profile->displayName + " was stormed ahead of you.";
        RE::SendHUDMessage::ShowHUDMessage(banner.c_str());

        logger::info("[TrueBlood::Aftermath] Applied '{}' to cell {:#x} "
                     "(doors={}, traps={}, hostiles={}, walls={}).",
                     profile->displayName, cellId,
                     doorsOpened, trapsDisarmed, hostilesCulled, wallsSilenced);
    }
} // namespace TrueBlood::Engine
