#include "Engine/VanillaWorldBridge.hpp"

#include "Core/SaveStateReconciler.hpp"
#include "Engine/AiMasteryBridge.hpp"
#include "Engine/DungeonAftermathApplier.hpp"
#include "Engine/PluginForms.hpp"
#include "Engine/RuntimeDriver.hpp"

#include <array>
#include <cmath>
#include <string>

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

        constexpr float kSoulRedirectionRadius = 4096.0f;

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

    void VanillaWorldBridge::SuppressPlayerMainQuest()
    {
        SuppressUncompletedMainQuests(true);
    }

    void VanillaWorldBridge::SuppressUncompletedMainQuests(bool a_zeroDragonSouls)
    {
        for (const auto qid : Core::SaveStateReconciler::CanonicalMainQuestIds())
        {
            if (qid == Core::VanillaMQ::kMQ101)
            {
                continue;
            }
            if (auto* q = RE::TESForm::LookupByID<RE::TESQuest>(qid))
            {
                if (q->IsCompleted() && qid != Core::VanillaMQ::kMQKillDragon)
                {
                    continue;
                }
                if (!q->IsStopped())
                {
                    q->Stop();
                }
                q->SetEnabled(false);
            }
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
        logger::info("[TrueBlood::MQBridge] Suppressed uncompleted vanilla Main Quest lines "
                     "(zeroSouls={}).", a_zeroDragonSouls);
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

    RE::BSEventNotifyControl VanillaWorldBridge::ProcessEvent(
        const RE::TESQuestStageEvent* a_event,
        RE::BSTEventSource<RE::TESQuestStageEvent>*)
    {
        const auto& driver = RuntimeDriver::Get();
        if (!driver.IsEnabledFast() || driver.IsUninstallPreparedFast())
        {
            return RE::BSEventNotifyControl::kContinue;
        }
        if (a_event && a_event->formID == kMQ101QuestFormId && a_event->stage >= kMQ101CaveExitStage)
        {
            logger::info("[TrueBlood] MQ101 Helgen cave exit detected (stage {}); decoupling player "
                         "Main Quest.",
                         a_event->stage);
            RuntimeDriver::Get().OnHelgenExitedFromEngine();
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
            return RE::BSEventNotifyControl::kContinue;
        }

        const auto mirmulnirRefId = RuntimeDriver::Get().MirmulnirFormId();
        const auto* base = actor->GetActorBase();
        const bool isMirmulnir =
            (mirmulnirRefId != 0u && actor->GetFormID() == mirmulnirRefId) ||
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
            if (auto* shader = PluginForms::LookupDragonPowerAbsorbShader())
            {
                actor->ApplyEffectShader(shader, 4.5f, dbActor, true);
                dbActor->ApplyEffectShader(shader, 4.5f, actor, true);
            }
            if (auto* audio = RE::BSAudioManager::GetSingleton())
            {
                audio->Play(kDragonDeathExplosionSoundId);
            }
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
        const auto expectedInfoId = PluginForms::Get().InnRumorInfoFormId();
        if (expectedInfoId != 0u && a_event->topicInfoFormID == expectedInfoId)
        {
            const std::string hold = ResolveLocationHoldName(a_event->speakerRef.get());
            const auto rumor = RuntimeDriver::Get().RequestTavernRumor(hold);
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
                const auto [line1, line2] = RuntimeDriver::Get().FormatRumorHudLines();
                RE::SendHUDMessage::ShowHUDMessage(line1.c_str());
                RuntimeDriver::Get().ScheduleDelayedHudMessage(line2, 2.4f);
            }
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
