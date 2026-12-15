#include "Engine/VanillaWorldBridge.hpp"

#include "Core/SaveStateReconciler.hpp"
#include "Core/Types.hpp"
#include "Engine/AiMasteryBridge.hpp"
#include "Engine/AppearanceManager.hpp"
#include "Engine/DungeonAftermathApplier.hpp"
#include "Engine/PluginForms.hpp"
#include "Engine/RuntimeDriver.hpp"
#include "Integrations/ConfigPanel.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_set>

namespace TrueBlood::Engine
{
    namespace
    {
        constexpr RE::FormID kMQ101QuestFormId = 0x0003372Bu;
        constexpr std::uint16_t kMQ101CaveExitStage = 900u;

        constexpr RE::FormID kWhiterunGateStopQuestId = 0x000D1984u;
        constexpr RE::FormID kDragonsReturnedGlobalId = 0x00042851u;
        constexpr RE::FormID kTurnOffRandomDragonsGlobalId = 0x000C65BBu;
        constexpr RE::FormID kMirmulnirBaseId = 0x0001CA05u;
        constexpr RE::FormID kGreybeardCallSoundId = 0x000C3CABu;
        constexpr RE::FormID kGreybeardRumbleSoundId = 0x00000E05u;
        constexpr RE::FormID kDragonDeathExplosionSoundId = 0x0005300Au;
        constexpr RE::FormID kMQKillDragonQuestId = 0x00035D56u;

        constexpr float kSoulRedirectionRadius = 4096.0f;

        std::mutex g_deadDragonMutex;
        std::unordered_set<std::uint32_t> g_handledDeadDragons;

        struct DragonAbsorbAssets
        {
            RE::BGSArtObject* absorbEffect{nullptr};
            RE::BGSArtObject* absorbManEffect{nullptr};
            RE::TESEffectShader* powerAbsorbFXS{nullptr};
            RE::TESEffectShader* hulkFXS{nullptr};
            bool fullyResolved{false};
        };

        [[nodiscard]] RE::BGSArtObject* UnpackVisualEffectArt(const RE::BSScript::Variable* a_var)
        {
            if (!a_var || !a_var->IsObject() || a_var->IsNoneObject())
            {
                return nullptr;
            }
            if (auto* vfx = a_var->Unpack<RE::BGSReferenceEffect*>())
            {
                if (vfx->data.artObject)
                {
                    return vfx->data.artObject;
                }
            }
            return a_var->Unpack<RE::BGSArtObject*>();
        }

        [[nodiscard]] DragonAbsorbAssets ResolveVanillaDragonAbsorbAssets()
        {
            static DragonAbsorbAssets cached{};
            if (cached.fullyResolved)
            {
                return cached;
            }

            if (auto* mqKill = RE::TESForm::LookupByID<RE::TESQuest>(kMQKillDragonQuestId))
            {
                if (auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton())
                {
                    if (auto* policy = vm->GetObjectHandlePolicy1())
                    {
                        const auto handle = policy->GetHandleForObject(RE::TESQuest::FORMTYPE, mqKill);
                        RE::BSTSmartPointer<RE::BSScript::Object> scriptObj;
                        if (vm->FindBoundObject(handle, "MQKillDragonScript", scriptObj) && scriptObj)
                        {
                            if (!cached.absorbEffect)
                            {
                                cached.absorbEffect =
                                    UnpackVisualEffectArt(scriptObj->GetProperty("DragonAbsorbEffect"));
                            }
                            if (!cached.absorbManEffect)
                            {
                                cached.absorbManEffect =
                                    UnpackVisualEffectArt(scriptObj->GetProperty("DragonAbsorbManEffect"));
                            }
                            if (!cached.powerAbsorbFXS)
                            {
                                if (const auto* p = scriptObj->GetProperty("DragonPowerAbsorbFXS");
                                    p && p->IsObject() && !p->IsNoneObject())
                                {
                                    cached.powerAbsorbFXS = p->Unpack<RE::TESEffectShader*>();
                                }
                            }
                            if (!cached.hulkFXS)
                            {
                                if (const auto* p = scriptObj->GetProperty("DragonHulkFXS");
                                    p && p->IsObject() && !p->IsNoneObject())
                                {
                                    cached.hulkFXS = p->Unpack<RE::TESEffectShader*>();
                                }
                            }
                        }
                    }
                }
            }

            if (!cached.absorbEffect)
            {
                if (auto* vfx = RE::TESForm::LookupByEditorID<RE::BGSReferenceEffect>("DragonAbsorbEffect"))
                {
                    cached.absorbEffect = vfx->data.artObject;
                }
            }
            if (!cached.absorbManEffect)
            {
                if (auto* vfx = RE::TESForm::LookupByEditorID<RE::BGSReferenceEffect>("DragonAbsorbManEffect"))
                {
                    cached.absorbManEffect = vfx->data.artObject;
                }
            }
            if (!cached.powerAbsorbFXS)
            {
                cached.powerAbsorbFXS = RE::TESForm::LookupByEditorID<RE::TESEffectShader>("DragonPowerAbsorbFXS");
            }
            if (!cached.powerAbsorbFXS)
            {
                cached.powerAbsorbFXS = PluginForms::LookupDragonPowerAbsorbShader();
            }
            if (!cached.hulkFXS)
            {
                cached.hulkFXS = RE::TESForm::LookupByEditorID<RE::TESEffectShader>("DragonHulkFXS");
            }

            cached.fullyResolved = (cached.absorbEffect != nullptr &&
                                    cached.absorbManEffect != nullptr &&
                                    cached.powerAbsorbFXS != nullptr);
            logger::info("[TrueBlood::Soul] Resolved MQKillDragonScript assets "
                         "(absorbArt={:#x}, manArt={:#x}, powerFXS={:#x}, hulkFXS={:#x}, full={}).",
                         cached.absorbEffect ? cached.absorbEffect->GetFormID() : 0u,
                         cached.absorbManEffect ? cached.absorbManEffect->GetFormID() : 0u,
                         cached.powerAbsorbFXS ? cached.powerAbsorbFXS->GetFormID() : 0u,
                         cached.hulkFXS ? cached.hulkFXS->GetFormID() : 0u,
                         cached.fullyResolved);
            return cached;
        }

        void RunRefCommand(RE::TESObjectREFR* a_ref, std::string_view a_cmd)
        {
            if (!a_ref || a_cmd.empty())
            {
                return;
            }
            if (auto* factory = RE::IFormFactory::GetConcreteFormFactoryByType<RE::Script>())
            {
                if (auto* script = factory->Create())
                {
                    script->SetCommand(a_cmd);
                    script->CompileAndRun(a_ref);
                    delete script;
                }
            }
        }

        [[nodiscard]] bool IsSuppressedQuestIdOrEdid(const RE::TESQuest* a_quest) noexcept
        {
            if (!a_quest)
            {
                return false;
            }
            const auto qid = a_quest->GetFormID();
            if (qid == kMQ101QuestFormId || qid == kWhiterunGateStopQuestId)
            {
                return false;
            }
            if (qid == Core::VanillaMQ::kMS13GoldenClaw)
            {
                return true;
            }
            for (const auto mqId : Core::SaveStateReconciler::CanonicalMainQuestIds())
            {
                if (mqId == qid && mqId != Core::VanillaMQ::kMQ101)
                {
                    return true;
                }
            }
            if (const char* edid = a_quest->GetFormEditorID(); edid && *edid)
            {
                for (const char* supEdid : Core::SaveStateReconciler::SuppressedQuestEditorIds())
                {
                    if (_stricmp(edid, supEdid) == 0)
                    {
                        return true;
                    }
                }
            }
            return false;
        }

        [[nodiscard]] bool IsWildPreyRace(const RE::Actor* a_actor) noexcept
        {
            if (!a_actor)
            {
                return false;
            }
            const auto* race = a_actor->GetRace();
            const char* raceEdid = race ? race->GetFormEditorID() : nullptr;
            if (!raceEdid || !*raceEdid)
            {
                return false;
            }
            const std::string_view sv{raceEdid};
            static constexpr std::array<std::string_view, 7> kPrey = {
                "Deer", "Elk", "Rabbit", "Fox", "Wolf", "Mudcrab", "Horker"
            };
            for (const auto p : kPrey)
            {
                if (sv.find(p) != std::string_view::npos)
                {
                    return true;
                }
            }
            return false;
        }

        [[nodiscard]] bool IsSidequestWorthTracking(const RE::TESQuest* a_quest) noexcept
        {
            if (!a_quest)
            {
                return false;
            }
            const auto qid = a_quest->GetFormID();
            if (qid == 0u || qid == kMQ101QuestFormId || qid == kWhiterunGateStopQuestId)
            {
                return false;
            }
            const auto& forms = PluginForms::Get();
            if ((forms.RumorQuest() && forms.RumorQuest()->GetFormID() == qid) ||
                (forms.DbDialogQuest() && forms.DbDialogQuest()->GetFormID() == qid))
            {
                return false;
            }
            if (IsSuppressedQuestIdOrEdid(a_quest))
            {
                return false;
            }
            const char* name = a_quest->GetName();
            return name && std::strlen(name) >= 3u;
        }

        [[nodiscard]] bool IsQuestActuallyRunning(const RE::TESQuest* a_quest) noexcept
        {
            // CommonLibSSE-NG TESQuest::IsRunning() omits IsEnabled(), returning true for
            // unstarted quests (flags == 0). Always gate on IsEnabled() && !IsStopped().
            return a_quest && a_quest->IsEnabled() && !a_quest->IsStopped() && !a_quest->IsStopping();
        }

        [[nodiscard]] bool AreActorsInSameSpace(const RE::Actor* a_a,
                                                const RE::Actor* a_b) noexcept
        {
            if (!a_a || !a_b)
            {
                return false;
            }
            const auto* wsA = a_a->GetWorldspace();
            const auto* wsB = a_b->GetWorldspace();
            if (wsA || wsB)
            {
                return wsA && wsA == wsB;
            }
            const auto* cellA = a_a->GetParentCell();
            const auto* cellB = a_b->GetParentCell();
            return cellA && cellA == cellB;
        }

        [[nodiscard]] bool IsNonHostileMagicSource(RE::FormID a_sourceFormId) noexcept
        {
            if (a_sourceFormId == 0u)
            {
                return false;
            }
            if (const auto* form = RE::TESForm::LookupByID(a_sourceFormId))
            {
                if (const auto* magic = form->As<RE::MagicItem>())
                {
                    return !magic->IsHostile();
                }
            }
            return false;
        }

        class RumorDismissCallback final : public RE::IMessageBoxCallback
        {
        public:
            void Run(std::uint8_t) override {}
        };

        [[nodiscard]] std::string ResolveLocationHoldName(RE::TESObjectREFR* a_ref)
        {
            if (a_ref)
            {
                if (auto* loc = a_ref->GetCurrentLocation())
                {
                    if (const char* nm = loc->GetName(); nm && *nm)
                    {
                        return nm;
                    }
                }
            }
            return "Skyrim";
        }

        void ScheduleLivingBookRefresh(std::uint32_t a_retriesLeft)
        {
            if (auto* tasks = SKSE::GetTaskInterface())
            {
                tasks->AddTask(
                    [a_retriesLeft]()
                    {
                        auto* book = RE::BookMenu::GetTargetForm();
                        const auto& forms = PluginForms::Get();
                        if (!book)
                        {
                            return;
                        }
                        if (forms.DispatchBook() && book == forms.DispatchBook())
                        {
                            const auto markup = RuntimeDriver::Get().FormatBroadsheetBookMarkup();
                            if (!AiMasteryBridge::Get().TryInjectLivingBookMenu(true, markup) &&
                                a_retriesLeft > 0)
                            {
                                ScheduleLivingBookRefresh(a_retriesLeft - 1);
                            }
                        }
                        else if (forms.LedgerBook() && book == forms.LedgerBook())
                        {
                            const auto markup = RuntimeDriver::Get().FormatLedgerBookMarkup();
                            if (!AiMasteryBridge::Get().TryInjectLivingBookMenu(false, markup) &&
                                a_retriesLeft > 0)
                            {
                                ScheduleLivingBookRefresh(a_retriesLeft - 1);
                            }
                        }
                    });
            }
        }
    } // namespace

    VanillaWorldBridge& VanillaWorldBridge::Get()
    {
        static VanillaWorldBridge instance;
        return instance;
    }

    void VanillaWorldBridge::RegisterEventSinks()
    {
        if (_registered)
        {
            return;
        }

        if (auto* holder = RE::ScriptEventSourceHolder::GetSingleton())
        {
            holder->AddEventSink<RE::TESQuestStageEvent>(this);
            holder->AddEventSink<RE::TESDeathEvent>(this);
            holder->AddEventSink<RE::TESHitEvent>(this);
            holder->AddEventSink<RE::TESTopicInfoEvent>(this);
            holder->AddEventSink<RE::TESCellFullyLoadedEvent>(this);
        }
        if (auto* ui = RE::UI::GetSingleton())
        {
            ui->AddEventSink<RE::MenuOpenCloseEvent>(this);
        }
        if (auto* souls = RE::DragonSoulsGained::GetEventSource())
        {
            souls->AddEventSink(this);
        }

        _registered = true;
        logger::info("[TrueBlood] Registered VanillaWorldBridge event sinks "
                     "(MQ101, Death, Hit, TopicInfo, BookMenu, DragonSouls).");
    }

    void VanillaWorldBridge::ResolveThinPluginForms()
    {
        const auto cfg = RuntimeDriver::Get().GetConfigCopy();
        (void)PluginForms::Get().ResolveAll(cfg);
    }

    void VanillaWorldBridge::ResetSessionState()
    {
        std::lock_guard lock(g_deadDragonMutex);
        g_handledDeadDragons.clear();
    }

    void VanillaWorldBridge::EnsureCustomDialogueQuestsRunning()
    {
        if (RuntimeDriver::Get().IsUninstallPreparedFast())
        {
            return;
        }
        const auto& forms = PluginForms::Get();
        auto ensureQuest = [](RE::TESQuest* a_q, const char* a_tag) {
            if (!a_q)
            {
                return;
            }
            if (!IsQuestActuallyRunning(a_q))
            {
                a_q->SetEnabled(true);
                const bool started = a_q->Start();
                logger::info("[TrueBlood::Dialogue] Ensured '{}' running ({:#x}, ok={}).",
                             a_tag, a_q->GetFormID(), started);
            }
        };
        ensureQuest(forms.RumorQuest(), "TBD_Rumors");
        ensureQuest(forms.DbDialogQuest(), "TBD_DB");
    }

    void VanillaWorldBridge::SuppressPlayerMainQuest()
    {
        SuppressUncompletedMainQuests(true);
    }

    void VanillaWorldBridge::SuppressUncompletedMainQuests(bool a_zeroDragonSouls)
    {
        auto suppressQuest = [](RE::TESQuest* a_q) {
            if (!a_q || a_q->GetFormID() == Core::VanillaMQ::kMQ101)
            {
                return;
            }
            if (a_q->IsCompleted() && a_q->GetFormID() != Core::VanillaMQ::kMQKillDragon)
            {
                return;
            }
            if (!a_q->IsStopped())
            {
                a_q->Stop();
            }
            a_q->SetEnabled(false);
        };

        for (const auto qid : Core::SaveStateReconciler::CanonicalMainQuestIds())
        {
            suppressQuest(RE::TESForm::LookupByID<RE::TESQuest>(qid));
        }
        suppressQuest(RE::TESForm::LookupByID<RE::TESQuest>(Core::VanillaMQ::kMS13GoldenClaw));
        for (const char* edid : Core::SaveStateReconciler::SuppressedQuestEditorIds())
        {
            suppressQuest(RE::TESForm::LookupByEditorID<RE::TESQuest>(edid));
        }
        if (a_zeroDragonSouls)
        {
            if (auto* player = RE::PlayerCharacter::GetSingleton())
            {
                if (auto* avo = player->AsActorValueOwner())
                {
                    avo->SetActorValue(RE::ActorValue::kDragonSouls, 0.0f);
                }
            }
        }
        logger::info("[TrueBlood::MQBridge] Suppressed uncompleted vanilla Main Quest lines & "
                     "Bleak Falls Barrow offers (MQ102/MQ103/MS13, zeroSouls={}).",
                     a_zeroDragonSouls);
    }

    std::vector<Core::VanillaQuestSnapshot> VanillaWorldBridge::SnapshotVanillaMainQuests()
    {
        std::vector<Core::VanillaQuestSnapshot> snapshots;
        const auto& ids = Core::SaveStateReconciler::CanonicalMainQuestIds();
        snapshots.reserve(ids.size());

        for (const auto qid : ids)
        {
            Core::VanillaQuestSnapshot snap{};
            snap.formId = qid;
            if (auto* q = RE::TESForm::LookupByID<RE::TESQuest>(qid))
            {
                snap.stage = q->GetCurrentStageID();
                snap.wasRunning = IsQuestActuallyRunning(q);
                snap.wasCompleted = q->IsCompleted();
                snap.wasEnabled = q->IsEnabled();
                if (snap.wasCompleted || snap.wasRunning || snap.stage > 0u)
                {
                    logger::info("[TrueBlood::Reconcile] Snapshot MQ {:#010x} ('{}'): stage={}, "
                                 "enabled={}, running={}, completed={}.",
                                 qid,
                                 q->GetFormEditorID() ? q->GetFormEditorID() : "",
                                 snap.stage,
                                 snap.wasEnabled,
                                 snap.wasRunning,
                                 snap.wasCompleted);
                }
            }
            snapshots.push_back(snap);
        }
        return snapshots;
    }

    void VanillaWorldBridge::RestoreVanillaMainQuestsForUninstall(
        const std::vector<Core::VanillaQuestSnapshot>& a_baseline,
        std::uint32_t a_resumeQuestId)
    {
        for (const auto qid : Core::SaveStateReconciler::CanonicalMainQuestIds())
        {
            if (auto* q = RE::TESForm::LookupByID<RE::TESQuest>(qid))
            {
                bool shouldEnable = true;
                bool wasRunning = false;
                for (const auto& b : a_baseline)
                {
                    if (b.formId == qid)
                    {
                        shouldEnable = b.wasEnabled || (qid == a_resumeQuestId);
                        wasRunning = b.wasRunning;
                        break;
                    }
                }
                q->SetEnabled(shouldEnable);
                if (!q->IsCompleted() && (wasRunning || qid == a_resumeQuestId) &&
                    !IsQuestActuallyRunning(q))
                {
                    (void)q->Start();
                }
            }
        }
        if (auto* ms13 = RE::TESForm::LookupByID<RE::TESQuest>(Core::VanillaMQ::kMS13GoldenClaw);
            ms13 && !ms13->IsCompleted())
        {
            ms13->SetEnabled(true);
        }
        logger::info("[TrueBlood::MQBridge] Restored vanilla Main Quest state (resumeQuest={:#x}).",
                     a_resumeQuestId);
    }

    void VanillaWorldBridge::UnlockWhiterunGate()
    {
        if (auto* gateStop = RE::TESForm::LookupByID<RE::TESQuest>(kWhiterunGateStopQuestId))
        {
            if (!gateStop->IsStopped())
            {
                gateStop->Stop();
            }
            gateStop->SetEnabled(false);
            logger::info("[TrueBlood::MQBridge] Stopped DialogueWhiterunGuardGateStop (0x000D1984); "
                         "Whiterun gates unlocked cleanly.");
        }
    }

    void VanillaWorldBridge::EnableWorldDragonsAndLiftCivilWar()
    {
        const bool preserveShouts = RuntimeDriver::Get().PreserveExistingPlayerShoutsFast();
        SuppressUncompletedMainQuests(!preserveShouts);
        UnlockWhiterunGate();

        if (auto* gReturned = RE::TESForm::LookupByID<RE::TESGlobal>(kDragonsReturnedGlobalId))
        {
            gReturned->value = 1.0f;
        }
        if (auto* gTurnOff = RE::TESForm::LookupByID<RE::TESGlobal>(kTurnOffRandomDragonsGlobalId))
        {
            gTurnOff->value = 0.0f;
        }
        logger::info("[TrueBlood::MQBridge] Enabled world dragons (DragonsReturned=1) & kept "
                     "Civil War (CW03) unblocked without advancing player MQ.");
    }

    void VanillaWorldBridge::PlayGreybeardThunder()
    {
        if (auto* audio = RE::BSAudioManager::GetSingleton())
        {
            audio->Play(kGreybeardCallSoundId);
            audio->Play(kGreybeardRumbleSoundId);
        }
        RE::SendHUDMessage::ShowHUDMessage(
            "Thunder shakes High Hrothgar -- Greybeards call!");
        logger::info("[TrueBlood::MQBridge] Fired Greybeard thunder call toward High Hrothgar.");
    }

    void VanillaWorldBridge::ScrubPlayerDragonSoulEffects()
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        auto* lists = RE::ProcessLists::GetSingleton();
        if (!player || !lists)
        {
            return;
        }
        const auto assets = ResolveVanillaDragonAbsorbAssets();
        const auto* fallbackShader = PluginForms::LookupDragonPowerAbsorbShader();

        lists->ForEachShaderEffect([&](RE::ShaderReferenceEffect* a_fx) {
            if (a_fx && !a_fx->finished && a_fx->target.get().get() == player &&
                ((assets.powerAbsorbFXS && a_fx->effectData == assets.powerAbsorbFXS) ||
                 (fallbackShader && a_fx->effectData == fallbackShader)))
            {
                a_fx->finished = true;
                a_fx->ClearTarget();
                a_fx->Detach();
            }
            return RE::BSContainer::ForEachResult::kContinue;
        });

        lists->ForEachModelEffect([&](RE::ModelReferenceEffect* a_fx) {
            if (a_fx && !a_fx->finished &&
                (a_fx->target.get().get() == player || a_fx->aimAtTarget.get().get() == player) &&
                ((assets.absorbEffect && a_fx->artObject == assets.absorbEffect) ||
                 (assets.absorbManEffect && a_fx->artObject == assets.absorbManEffect)))
            {
                a_fx->finished = true;
                a_fx->ClearTarget();
                a_fx->Detach();
            }
            return RE::BSContainer::ForEachResult::kContinue;
        });
    }

    void VanillaWorldBridge::WarmDragonAbsorbAssets()
    {
        (void)ResolveVanillaDragonAbsorbAssets();
    }

    RE::BSEventNotifyControl VanillaWorldBridge::ProcessEvent(
        const RE::TESQuestStageEvent* a_event,
        RE::BSTEventSource<RE::TESQuestStageEvent>*)
    {
        auto& driver = RuntimeDriver::Get();
        if (!driver.IsEnabledFast() || driver.IsUninstallPreparedFast())
        {
            return RE::BSEventNotifyControl::kContinue;
        }
        if (a_event && a_event->formID == kMQ101QuestFormId && a_event->stage >= kMQ101CaveExitStage)
        {
            logger::info("[TrueBlood] MQ101 Helgen cave exit detected (stage {}); decoupling player "
                         "Main Quest.",
                         a_event->stage);
            driver.OnHelgenExitedFromEngine();
        }
        else if (a_event && a_event->formID != 0u)
        {
            auto* q = RE::TESForm::LookupByID<RE::TESQuest>(a_event->formID);
            if (q && driver.IsHelgenExitedOrAdoptedFast() && IsSuppressedQuestIdOrEdid(q))
            {
                const auto qFormId = q->GetFormID();
                const auto epoch = driver.SessionEpoch();
                if (auto* tasks = SKSE::GetTaskInterface())
                {
                    tasks->AddTask([qFormId, epoch]() {
                        if (epoch != RuntimeDriver::Get().SessionEpoch())
                        {
                            return;
                        }
                        if (auto* targetQ = RE::TESForm::LookupByID<RE::TESQuest>(qFormId);
                            targetQ && !(targetQ->IsCompleted() &&
                                         qFormId != Core::VanillaMQ::kMQKillDragon))
                        {
                            if (!targetQ->IsStopped())
                            {
                                targetQ->Stop();
                            }
                            targetQ->SetEnabled(false);
                        }
                    });
                }
            }
            else if (IsSidequestWorthTracking(q))
            {
                driver.RecordDetectedSidequest(q->GetName());
            }
        }
        return RE::BSEventNotifyControl::kContinue;
    }

    RE::BSEventNotifyControl VanillaWorldBridge::ProcessEvent(
        const RE::TESDeathEvent* a_event,
        RE::BSTEventSource<RE::TESDeathEvent>*)
    {
        const auto& driver = RuntimeDriver::Get();
        if (!driver.IsEnabledFast() || driver.IsUninstallPreparedFast())
        {
            return RE::BSEventNotifyControl::kContinue;
        }
        if (!a_event || !a_event->actorDying)
        {
            return RE::BSEventNotifyControl::kContinue;
        }
        auto* actor = a_event->actorDying->As<RE::Actor>();
        if (!actor)
        {
            return RE::BSEventNotifyControl::kContinue;
        }

        if (const auto slotIdx = RuntimeDriver::Get().FindCompanionSlotByRef(actor->GetFormID());
            slotIdx.has_value())
        {
            RuntimeDriver::Get().OnCompanionDiedObserved(*slotIdx);
            return RE::BSEventNotifyControl::kContinue;
        }

        bool isDragon = false;
        if (auto* race = actor->GetRace())
        {
            if (const char* raceEdid = race->GetFormEditorID();
                raceEdid && std::string_view{raceEdid}.find("Dragon") != std::string_view::npos)
            {
                isDragon = true;
            }
        }
        if (!isDragon)
        {
            if (!a_event->dead && IsWildPreyRace(actor))
            {
                const auto dbFormId = RuntimeDriver::Get().DragonbornFormId();
                auto* dbActor = dbFormId ? RE::TESForm::LookupByID<RE::Actor>(dbFormId) : nullptr;
                if (dbActor && !dbActor->IsDead() && AreActorsInSameSpace(dbActor, actor) &&
                    dbActor->GetPosition().GetDistance(actor->GetPosition()) <= 1200.0f)
                {
                    const auto preyId = actor->GetFormID();
                    const auto epoch = driver.SessionEpoch();
                    if (auto* tasks = SKSE::GetTaskInterface())
                    {
                        tasks->AddTask([preyId, dbFormId, epoch]() {
                            if (epoch != RuntimeDriver::Get().SessionEpoch())
                            {
                                return;
                            }
                            auto* prey = RE::TESForm::LookupByID<RE::Actor>(preyId);
                            auto* db = RE::TESForm::LookupByID<RE::Actor>(dbFormId);
                            if (!prey || !db || db->IsDead())
                            {
                                return;
                            }
                            const auto inv = prey->GetInventory();
                            for (const auto& [obj, pairData] : inv)
                            {
                                if (obj && pairData.first > 0)
                                {
                                    (void)prey->RemoveItem(
                                        obj, pairData.first,
                                        RE::ITEM_REMOVE_REASON::kStoreInContainer, nullptr, db);
                                }
                            }
                            if (auto* venison = PluginForms::LookupRawVenison())
                            {
                                db->AddObjectToContainer(venison, nullptr, 1, nullptr);
                            }
                            RuntimeDriver::Get().RecordDragonbornHabitObserved(
                                Core::DailyRoutineActivity::Hunting, 0u, 0u, 0u, 0u, 1u);
                        });
                    }
                }
            }
            return RE::BSEventNotifyControl::kContinue;
        }

        // Immediately mark dying dragon with MQKillDragonFaction + MQNoDragonAbsorb so
        // vanilla dragonActorScript/MQKillDragonScript does not stream a soul beam to Player.
        if (auto* killFac = PluginForms::LookupMQKillDragonFaction())
        {
            actor->AddToFaction(killFac, 0);
        }
        if (auto* noAbsorbFac = PluginForms::LookupMQNoDragonAbsorbFaction())
        {
            actor->AddToFaction(noAbsorbFac, 0);
        }

        if (a_event->dead)
        {
            return RE::BSEventNotifyControl::kContinue;
        }

        const auto dragonFormId = actor->GetFormID();
        {
            std::lock_guard lock(g_deadDragonMutex);
            if (!g_handledDeadDragons.insert(dragonFormId).second)
            {
                return RE::BSEventNotifyControl::kContinue;
            }
        }

        ScrubPlayerDragonSoulEffects();

        const auto mirmulnirRefId = RuntimeDriver::Get().MirmulnirFormId();
        const auto* base = actor->GetActorBase();
        const bool isMirmulnir =
            (mirmulnirRefId != 0u && dragonFormId == mirmulnirRefId) ||
            (base && base->GetFormID() == kMirmulnirBaseId);

        const auto dbFormId = RuntimeDriver::Get().DragonbornFormId();
        auto* dbActor = dbFormId ? RE::TESForm::LookupByID<RE::Actor>(dbFormId) : nullptr;
        bool dbPresent = false;
        if (dbActor && !dbActor->IsDead() && AreActorsInSameSpace(dbActor, actor))
        {
            const auto dPos = dbActor->GetPosition();
            const auto kPos = actor->GetPosition();
            const float dx = dPos.x - kPos.x;
            const float dy = dPos.y - kPos.y;
            const float dz = dPos.z - kPos.z;
            const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
            dbPresent = (dist <= kSoulRedirectionRadius);
        }

        if (dbPresent)
        {
            const auto assets = ResolveVanillaDragonAbsorbAssets();
            if (assets.absorbEffect)
            {
                (void)actor->ApplyArtObject(assets.absorbEffect, 8.0f, dbActor, true);
            }
            if (assets.absorbManEffect)
            {
                (void)dbActor->ApplyArtObject(assets.absorbManEffect, 8.0f, actor, true);
            }
            if (assets.powerAbsorbFXS)
            {
                (void)actor->ApplyEffectShader(assets.powerAbsorbFXS, 8.0f, dbActor, true);
                (void)dbActor->ApplyEffectShader(assets.powerAbsorbFXS, 4.5f, actor, true);
            }
            if (auto* audio = RE::BSAudioManager::GetSingleton())
            {
                audio->Play(kDragonDeathExplosionSoundId);
            }

            const auto epoch = driver.SessionEpoch();
            if (auto* tasks = SKSE::GetTaskInterface())
            {
                tasks->AddTask([dragonFormId, epoch]() {
                    if (epoch != RuntimeDriver::Get().SessionEpoch())
                    {
                        return;
                    }
                    if (auto* drg = RE::TESForm::LookupByID<RE::Actor>(dragonFormId))
                    {
                        RunRefCommand(drg, "SetCriticalStage 3");
                    }
                });
            }

            RuntimeDriver::Get().ScheduleDelayedTask(2.5f, [dragonFormId, dbFormId]() {
                auto* drg = RE::TESForm::LookupByID<RE::Actor>(dragonFormId);
                auto* db = RE::TESForm::LookupByID<RE::Actor>(dbFormId);
                if (drg && db)
                {
                    AiMasteryBridge::Get().LootDragonCorpse(drg, db);
                }
            });

            RuntimeDriver::Get().ScheduleDelayedTask(5.0f, [dragonFormId]() {
                if (auto* drg = RE::TESForm::LookupByID<RE::Actor>(dragonFormId))
                {
                    const auto delayedAssets = ResolveVanillaDragonAbsorbAssets();
                    if (delayedAssets.hulkFXS)
                    {
                        (void)drg->ApplyEffectShader(delayedAssets.hulkFXS, 15.0f, nullptr, true);
                    }
                    RunRefCommand(drg, "SetCriticalStage 4");
                }
                ScrubPlayerDragonSoulEffects();
            });
        }

        const std::string hold = ResolveLocationHoldName(actor);
        const char* name = actor->GetName();
        RuntimeDriver::Get().OnDragonDeathObserved(
            dbPresent, hold, name ? name : "Dragon", isMirmulnir);
        return RE::BSEventNotifyControl::kContinue;
    }

    RE::BSEventNotifyControl VanillaWorldBridge::ProcessEvent(
        const RE::TESHitEvent* a_event,
        RE::BSTEventSource<RE::TESHitEvent>*)
    {
        const auto& driver = RuntimeDriver::Get();
        if (!driver.IsEnabledFast() || driver.IsUninstallPreparedFast())
        {
            return RE::BSEventNotifyControl::kContinue;
        }
        if (!a_event || !a_event->target || !a_event->cause)
        {
            return RE::BSEventNotifyControl::kContinue;
        }
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player)
        {
            return RE::BSEventNotifyControl::kContinue;
        }
        const auto playerId = player->GetFormID();
        const auto targetId = a_event->target->GetFormID();
        const auto causeId = a_event->cause->GetFormID();

        // Detect player friendly fire against Dragonborn or any TBD_CompanyFaction companion
        if (causeId == playerId && targetId != playerId)
        {
            if (IsNonHostileMagicSource(a_event->source))
            {
                return RE::BSEventNotifyControl::kContinue;
            }
            const auto dbId = RuntimeDriver::Get().DragonbornFormId();
            bool isCompanyAlly = (dbId != 0u && targetId == dbId) ||
                                 RuntimeDriver::Get().FindCompanionSlotByRef(targetId).has_value();
            if (!isCompanyAlly)
            {
                if (auto* targetActor = a_event->target->As<RE::Actor>())
                {
                    if (auto* fac = PluginForms::Get().CompanyFaction();
                        fac && targetActor->IsInFaction(fac))
                    {
                        isCompanyAlly = true;
                    }
                }
            }
            if (isCompanyAlly)
            {
                RuntimeDriver::Get().OnPlayerFriendlyFireObserved();
                return RE::BSEventNotifyControl::kContinue;
            }
        }

        const auto mirmulnirId = RuntimeDriver::Get().MirmulnirFormId();
        if (mirmulnirId == 0u)
        {
            return RE::BSEventNotifyControl::kContinue;
        }
        if ((causeId == playerId && targetId == mirmulnirId) ||
            (causeId == mirmulnirId && targetId == playerId))
        {
            RuntimeDriver::Get().OnWatchtowerHitObserved();
        }
        return RE::BSEventNotifyControl::kContinue;
    }

    RE::BSEventNotifyControl VanillaWorldBridge::ProcessEvent(
        const RE::TESTopicInfoEvent* a_event,
        RE::BSTEventSource<RE::TESTopicInfoEvent>*)
    {
        auto& driver = RuntimeDriver::Get();
        if (!driver.IsEnabledFast() || driver.IsUninstallPreparedFast())
        {
            return RE::BSEventNotifyControl::kContinue;
        }
        if (!a_event || a_event->type != RE::TESTopicInfoEvent::TopicInfoEventType::kTopicEnd)
        {
            return RE::BSEventNotifyControl::kContinue;
        }
        const auto& forms = PluginForms::Get();
        const auto infoId = a_event->topicInfoFormID;
        const auto expectedRumorId = forms.InnRumorInfoFormId();
        if (expectedRumorId != 0u && infoId == expectedRumorId)
        {
            const std::string hold = ResolveLocationHoldName(a_event->speakerRef.get());
            const auto rumor = driver.RequestTavernRumor(hold);
            logger::info("[TrueBlood::Rumor] Innkeeper topic completed in '{}': {}", hold, rumor);

            if (driver.GetConfigCopy().useModalRumorDialog)
            {
                if (auto* tasks = SKSE::GetTaskInterface())
                {
                    tasks->AddTask([hold, rumor]() {
                        RE::BSString body(
                            ("Tavern Rumor -- " + hold + "\n\n" + rumor +
                             "\n\n[Recorded in The Tracker's Ledger]")
                                .c_str());
                        RE::BSTArray<RE::BSString> buttons;
                        buttons.emplace_back("OK");
                        auto cb = RE::make_smart<RumorDismissCallback>();
                        RE::MessageBoxMenu::Create(body, cb, 0u, 25, 10, buttons);
                    });
                }
            }
            else
            {
                const auto [line1, line2] = driver.FormatRumorHudLines();
                RE::SendHUDMessage::ShowHUDMessage(line1.c_str());
                driver.ScheduleDelayedHudMessage(line2, 2.4f);
            }
        }
        else if (forms.DbHelloInfoFormId() != 0u && infoId == forms.DbHelloInfoFormId())
        {
            logger::info("[TrueBlood::Dialogue] Hrolfrik greeted player.");
        }
        else if (forms.DbStatusInfoFormId() != 0u && infoId == forms.DbStatusInfoFormId())
        {
            const auto st = driver.SnapshotPersistentState();
            const std::string goalStr{Core::ToString(st.economy.activeGoal)};
            const std::string msg =
                "Hrolfrik [" + goalStr + "] | Node " +
                std::to_string(st.currentNodeIndex) + "/14 | Gold: " +
                std::to_string(st.economy.goldSeptims) + " | Company: " +
                std::to_string(st.maxUnlockedSlots) + " slots";
            RE::SendHUDMessage::ShowHUDMessage(msg.c_str());
        }
        else if (forms.DbIntelInfoFormId() != 0u && infoId == forms.DbIntelInfoFormId())
        {
            driver.GrantStarterBooksNow();
            driver.ReportFieldIntelNow();
        }
        else if (forms.DbJoinInfoFormId() != 0u && infoId == forms.DbJoinInfoFormId())
        {
            Integrations::ConfigPanel::Get().Open(
                Integrations::ConfigPanel::Page::JoinRolePrompt);
        }
        else if (forms.DbPollInfoFormId() != 0u && infoId == forms.DbPollInfoFormId())
        {
            Integrations::ConfigPanel::Get().Open(
                Integrations::ConfigPanel::Page::SidequestPollPrompt);
        }
        else if (forms.DbOrderInfoFormId() != 0u && infoId == forms.DbOrderInfoFormId())
        {
            driver.IssuePlayerSquadOrder("rally");
        }
        else if (forms.DbRoutineInfoFormId() != 0u && infoId == forms.DbRoutineInfoFormId())
        {
            Integrations::ConfigPanel::Get().Open(
                Integrations::ConfigPanel::Page::RoutineAndInterests);
        }
        else if (forms.DbFactionInfoFormId() != 0u && infoId == forms.DbFactionInfoFormId())
        {
            Integrations::ConfigPanel::Get().Open(
                Integrations::ConfigPanel::Page::FactionAndWar);
        }
        return RE::BSEventNotifyControl::kContinue;
    }

    RE::BSEventNotifyControl VanillaWorldBridge::ProcessEvent(
        const RE::MenuOpenCloseEvent* a_event,
        RE::BSTEventSource<RE::MenuOpenCloseEvent>*)
    {
        const auto& driver = RuntimeDriver::Get();
        if (!a_event || !driver.IsEnabledFast() || driver.IsUninstallPreparedFast())
        {
            return RE::BSEventNotifyControl::kContinue;
        }
        if (a_event->opening && a_event->menuName == RE::BookMenu::MENU_NAME)
        {
            ScheduleLivingBookRefresh(4u);
        }
        else if (!a_event->opening)
        {
            if (a_event->menuName == RE::RaceSexMenu::MENU_NAME)
            {
                AppearanceManager::Get().OnRaceSexMenuClosed();
            }
            RuntimeDriver::Get().OnPlayerTick();
        }
        return RE::BSEventNotifyControl::kContinue;
    }

    RE::BSEventNotifyControl VanillaWorldBridge::ProcessEvent(
        const RE::DragonSoulsGained::Event* a_event,
        RE::BSTEventSource<RE::DragonSoulsGained::Event>*)
    {
        const auto& driver = RuntimeDriver::Get();
        if (!driver.IsEnabledFast() || driver.IsUninstallPreparedFast())
        {
            return RE::BSEventNotifyControl::kContinue;
        }
        ScrubPlayerDragonSoulEffects();
        if (a_event && a_event->souls > 0.0f)
        {
            if (auto* player = RE::PlayerCharacter::GetSingleton())
            {
                if (auto* avo = player->AsActorValueOwner())
                {
                    const float newSouls = driver.PreserveExistingPlayerShoutsFast()
                                               ? std::max(0.0f, avo->GetActorValue(RE::ActorValue::kDragonSouls) -
                                                                    a_event->souls)
                                               : 0.0f;
                    avo->SetActorValue(RE::ActorValue::kDragonSouls, newSouls);
                    logger::info("[TrueBlood::Soul] Intercepted DragonSoulsGained ({:.1f}); "
                                 "player souls={:.1f} (preserveExisting={}).",
                                 a_event->souls,
                                 newSouls,
                                 driver.PreserveExistingPlayerShoutsFast());
                }
            }
        }
        return RE::BSEventNotifyControl::kContinue;
    }

    RE::BSEventNotifyControl VanillaWorldBridge::ProcessEvent(
        const RE::TESCellFullyLoadedEvent* a_event,
        RE::BSTEventSource<RE::TESCellFullyLoadedEvent>*)
    {
        const auto& driver = RuntimeDriver::Get();
        if (!driver.IsEnabledFast() || driver.IsUninstallPreparedFast())
        {
            return RE::BSEventNotifyControl::kContinue;
        }
        if (a_event && a_event->cell)
        {
            const auto cellFormId = a_event->cell->GetFormID();
            if (cellFormId != 0u)
            {
                const auto epoch = driver.SessionEpoch();
                if (auto* tasks = SKSE::GetTaskInterface())
                {
                    tasks->AddTask([cellFormId, epoch]() {
                        if (epoch != RuntimeDriver::Get().SessionEpoch())
                        {
                            return;
                        }
                        if (auto* cell = RE::TESForm::LookupByID<RE::TESObjectCELL>(cellFormId))
                        {
                            DungeonAftermathApplier::Get().ApplyToLoadedCell(cell);
                        }
                    });
                }
            }
        }
        return RE::BSEventNotifyControl::kContinue;
    }
} // namespace TrueBlood::Engine
