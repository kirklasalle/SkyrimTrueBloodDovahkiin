#include "Engine/RuntimeDriver.hpp"

#include "Engine/AiMasteryBridge.hpp"
#include "Engine/PluginForms.hpp"
#include "Engine/VanillaWorldBridge.hpp"
#include "Integrations/TrueGazeBridge.hpp"
#include "PCH.h"

#include <Windows.h>

#include <cmath>
#include <filesystem>
#include <utility>

namespace TrueBlood::Engine
{
    namespace
    {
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
    } // namespace

    RuntimeDriver& RuntimeDriver::Get()
    {
        static RuntimeDriver instance;
        return instance;
    }

    std::filesystem::path RuntimeDriver::PluginsRootDir()
    {
        HMODULE hm = nullptr;
        if (::GetModuleHandleExW(
                GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                    GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCWSTR>(&RuntimeDriver::Get),
                &hm) &&
            hm)
        {
            wchar_t buf[MAX_PATH]{};
            const DWORD len = ::GetModuleFileNameW(hm, buf, MAX_PATH);
            if (len > 0 && len < MAX_PATH)
            {
                return std::filesystem::path{buf}.parent_path();
            }
        }
        return std::filesystem::path{"Data"} / "SKSE" / "Plugins";
    }

    void RuntimeDriver::LoadConfigurations()
    {
        std::lock_guard lock(_mutex);
        _config.ResetDefaults();

        const auto profilePath = PluginsRootDir() / "TrueBloodDovahkiin" / "DragonbornProfile.json";
        if (_config.LoadProfileJson(profilePath))
        {
            logger::info("[TrueBlood] Loaded Dragonborn profile '{}' (Lv.{}).",
                         _config.dragonbornName, _config.dragonbornInitialLevel);
        }

        const auto iniPath = PluginsRootDir() / "TrueBloodDovahkiin.ini";
        if (_config.LoadFromIni(iniPath))
        {
            logger::info("[TrueBlood] Loaded INI configuration from {}.", iniPath.string());
        }
        else
        {
            logger::info("[TrueBlood] INI not found at {}; using built-in/profile defaults.", iniPath.string());
        }

        _dm.SetConfig(_config);
        (void)_dm.ApplyGraphOverrides(PluginsRootDir() / "TrueBloodDovahkiin" / "CampaignGraph.json");
        SyncFastAtomics();
    }

    void RuntimeDriver::SyncFastAtomics() noexcept
    {
        _enabledAtomic.store(_config.enabled, std::memory_order_relaxed);
        _dragonbornFormIdAtomic.store(_dm.DragonbornRefFormId(), std::memory_order_relaxed);
        _uninstallPreparedAtomic.store(_dm.IsUninstallPrepared(), std::memory_order_relaxed);
        _helgenExitedOrAdoptedAtomic.store(
            _dm.Campaign().HelgenExited() ||
                _dm.AdoptionKind() != Core::SaveAdoptionKind::FreshNewGame,
            std::memory_order_relaxed);
        _playerHealthStateAtomic.store(
            static_cast<std::uint8_t>(_dm.Mortality().HealthState()),
            std::memory_order_relaxed);
        _preserveShoutsAtomic.store(_dm.PreserveExistingPlayerShouts(), std::memory_order_relaxed);
        _configHotkeyAtomic.store(_config.configPanelHotkey, std::memory_order_relaxed);
        _configModifierAtomic.store(_config.configPanelModifier, std::memory_order_relaxed);
        _squadOrderHotkeyAtomic.store(_config.squadOrderHotkey, std::memory_order_relaxed);
        _squadOrderModifierAtomic.store(_config.squadOrderModifier, std::memory_order_relaxed);
        if (_dm.Campaign().Dragonborn().status != Core::DragonbornStatus::WoundedConvalescing)
        {
            _dragonbornFallInProgress.store(false, std::memory_order_relaxed);
        }
    }

    void RuntimeDriver::ResetSession()
    {
        std::lock_guard lock(_mutex);
        _sessionEpoch.fetch_add(1u, std::memory_order_acq_rel);
        _dm.Reset(_config);
        (void)_dm.ApplyGraphOverrides(PluginsRootDir() / "TrueBloodDovahkiin" / "CampaignGraph.json");
        _hasTickTime = false;
        _frameAccumSec = 0.0f;
        _pendingHudDelaySec = 0.0f;
        _pendingHudMessage.clear();
        _scheduledTasks.clear();
        _lastDistanceToDragonborn = 50000.0;
        _lastGazeRewardNodeIndex = 0xFFFFFFFFu;
        _coSaveLoadedAtomic.store(false, std::memory_order_relaxed);
        _pendingAerialDamageTenths.store(0u, std::memory_order_relaxed);
        _pendingFlankStaggers.store(0u, std::memory_order_relaxed);
        _pendingPotionBurns.store(0u, std::memory_order_relaxed);
        _dragonbornFallInProgress.store(false, std::memory_order_relaxed);
        _pendingAdoption = PendingAdoptionSummary{};
        _lastDetectedSidequest = "Bounty: Dragon Hunting in Whiterun";
        SyncFastAtomics();
        AiMasteryBridge::Get().ResetWatchdogs();
    }

    void RuntimeDriver::DispatchAndCommit(std::vector<Core::DMDirective>& a_directives,
                                          const Core::SeamDecision& a_seam)
    {
        if (a_directives.empty())
        {
            return;
        }

        Core::RuntimeConfig cfgCopy{};
        Core::LastKnownSightingState sightingCopy{};
        std::uint32_t dbRefId = 0u;
        std::uint32_t mirmulnirRefId = 0u;
        std::uint16_t appliedScaledLevel = 0u;
        std::uint32_t mapMarkerRefId = 0u;
        std::uint32_t nodeLandmarkId = 0u;
        {
            std::lock_guard lock(_mutex);
            cfgCopy = _config;
            dbRefId = _dm.DragonbornRefFormId();
            mirmulnirRefId = _dm.MirmulnirRefFormId();
            appliedScaledLevel = _dm.Campaign().Dragonborn().appliedScaledLevel;
            sightingCopy = _dm.LastKnownSighting();
            mapMarkerRefId = sightingCopy.markerRefFormId;
            nodeLandmarkId = _dm.Campaign().CurrentNode().landmarkMarkerFormId;
        }

        std::vector<std::pair<std::uint8_t, std::uint32_t>> boundSlots;
        AiMasteryBridge::Get().ExecuteDirectives(
            a_directives,
            a_seam,
            cfgCopy,
            sightingCopy,
            nodeLandmarkId,
            dbRefId,
            mirmulnirRefId,
            appliedScaledLevel,
            mapMarkerRefId,
            boundSlots);

        {
            std::lock_guard lock(_mutex);
            _dm.SetDragonbornRefFormId(dbRefId);
            _dm.SetMirmulnirRefFormId(mirmulnirRefId);
            _dm.SetDragonbornAppliedScaledLevel(appliedScaledLevel);
            _dm.SetLastKnownMapMarkerRef(mapMarkerRefId);
            for (const auto& [slotIdx, compRefId] : boundSlots)
            {
                _dm.BindCompanionSlotRef(slotIdx, compRefId);
            }
            SyncFastAtomics();
        }
    }

    void RuntimeDriver::DispatchAndCommitDeferred(std::vector<Core::DMDirective> a_directives,
                                                   const Core::SeamDecision& a_seam)
    {
        if (a_directives.empty())
        {
            return;
        }
        const auto epoch = _sessionEpoch.load(std::memory_order_acquire);
        if (auto* tasks = SKSE::GetTaskInterface())
        {
            tasks->AddTask([dirs = std::move(a_directives), seam = a_seam, epoch]() mutable {
                auto& drv = RuntimeDriver::Get();
                if (epoch != drv.SessionEpoch())
                {
                    return;
                }
                drv.DispatchAndCommit(dirs, seam);
            });
            return;
        }
        DispatchAndCommit(a_directives, a_seam);
    }

    void RuntimeDriver::OnHelgenExitedFromEngine()
    {
        std::vector<Core::DMDirective> directives;
        Core::SeamDecision seam{};
        {
            std::lock_guard lock(_mutex);
            double daysPassed = 0.0;
            if (auto* cal = RE::Calendar::GetSingleton())
            {
                daysPassed = static_cast<double>(cal->GetDaysPassed());
            }
            std::string playerName = "Adventurer";
            std::uint16_t playerLevel = 1;
            if (auto* player = RE::PlayerCharacter::GetSingleton())
            {
                if (const char* nm = player->GetName())
                {
                    playerName = nm;
                }
                playerLevel = player->GetLevel();
            }
            directives = _dm.OnHelgenExited(daysPassed, playerName, playerLevel);
            seam = _dm.Campaign().LastSeamDecision();
            seam.allowMacroTeleport = true;
        }
        DispatchAndCommit(directives, seam);
    }

    void RuntimeDriver::OnPlayerTick()
    {
        const auto now = std::chrono::steady_clock::now();
        std::vector<Core::DMDirective> directives;
        Core::SeamDecision seam{};
        bool shouldCheckRescue = false;
        std::uint32_t dbRefId = 0u;
        std::array<Core::FollowerSlot, 4> slotsCopy{};

        double elapsedSecCopy = 0.0;
        bool inMicroOrSeam = false;
        bool antiBlockEnabled = false;
        bool gazeCoopEnabled = false;
        bool dailyRoutinesEnabled = false;
        bool flyOnWall = false;
        bool wildernessCamping = false;
        bool followerRewardsEnabled = false;
        bool playerInRoster = false;
        Core::DailyRoutineActivity activeRoutine = Core::DailyRoutineActivity::QuestingAndMarch;
        std::uint32_t currentNodeMarkerId = 0u;
        std::string currentNodeHold{"Whiterun"};
        std::uint32_t campFireRefId = 0u;
        std::uint32_t campBedrollRefId = 0u;
        std::uint32_t currentNodeIdx = 0u;
        bool awardGazeWorthiness = false;

        {
            std::lock_guard lock(_mutex);
            if (!_config.enabled)
            {
                return;
            }
            if (!_hasTickTime)
            {
                _lastTickTime = now;
                _hasTickTime = true;
                return;
            }

            const double elapsedSec =
                std::chrono::duration<double>(now - _lastTickTime).count();
            const double minInterval =
                (_dm.Mortality().HealthState() == Core::PlayerHealthState::Bleedout ||
                 _dm.Campaign().CurrentTier() == Core::SimulationTier::Micro)
                    ? 0.45
                    : _config.tickIntervalSeconds;
            if (elapsedSec < minInterval)
            {
                return;
            }
            _lastTickTime = now;
            elapsedSecCopy = elapsedSec;

            double daysPassed = _dm.Clock().State().gameDaysPassed;
            double gameHour = 10.0;
            if (auto* cal = RE::Calendar::GetSingleton())
            {
                daysPassed = static_cast<double>(cal->GetDaysPassed());
                gameHour = static_cast<double>(cal->GetHour());
            }

            std::uint16_t playerLevel = 1;
            double distanceToDb = 50000.0;
            bool hasLos = false;
            dbRefId = _dm.DragonbornRefFormId();

            if (auto* player = RE::PlayerCharacter::GetSingleton())
            {
                playerLevel = player->GetLevel();
                if (dbRefId != 0u)
                {
                    if (auto* dbActor = RE::TESForm::LookupByID<RE::Actor>(dbRefId))
                    {
                        if (AreActorsInSameSpace(player, dbActor))
                        {
                            const auto pPos = player->GetPosition();
                            const auto dPos = dbActor->GetPosition();
                            const float dx = pPos.x - dPos.x;
                            const float dy = pPos.y - dPos.y;
                            const float dz = pPos.z - dPos.z;
                            distanceToDb = std::sqrt(dx * dx + dy * dy + dz * dz);
                            if (distanceToDb < 8000.0 && dbActor->Get3D() != nullptr)
                            {
                                bool losArg = false;
                                hasLos = player->HasLineOfSight(dbActor, losArg);
                            }
                        }
                    }
                }
            }

            const std::uint64_t aerialTenths =
                _pendingAerialDamageTenths.exchange(0u, std::memory_order_relaxed);
            const std::uint32_t flankStag =
                _pendingFlankStaggers.exchange(0u, std::memory_order_relaxed);
            const std::uint32_t potionBurns =
                _pendingPotionBurns.exchange(0u, std::memory_order_relaxed);
            if (aerialTenths > 0u || flankStag > 0u || potionBurns > 0u)
            {
                auto telDirs = _dm.OnCombatTelemetrySample(
                    static_cast<double>(aerialTenths) / 10.0, flankStag, potionBurns, 0u);
                directives.insert(directives.end(), telDirs.begin(), telDirs.end());
            }

            _lastDistanceToDragonborn = distanceToDb;
            auto tickDirs = _dm.Tick(
                daysPassed, elapsedSec, playerLevel, distanceToDb, hasLos, gameHour);
            directives.insert(directives.end(), tickDirs.begin(), tickDirs.end());
            seam = _dm.Campaign().LastSeamDecision();
            SyncFastAtomics();

            inMicroOrSeam = (seam.tier != Core::SimulationTier::Macro);
            antiBlockEnabled = _config.enableCompanyAntiBlocking;
            gazeCoopEnabled = _config.enableTrueGazeCooperation;
            dailyRoutinesEnabled = _config.enableDailyRoutines;
            flyOnWall = _config.flyOnTheWallNarration;
            wildernessCamping = _config.enableWildernessCamping;
            followerRewardsEnabled = _config.enableFollowerRewards;
            playerInRoster = _dm.Roster().IsPlayerInRoster();
            activeRoutine = _dm.Agency().Life().currentActivity;
            currentNodeMarkerId = _dm.Campaign().CurrentNode().landmarkMarkerFormId;
            currentNodeHold = _dm.Campaign().CurrentNode().hold;
            campFireRefId = _dm.CampFireRefFormId();
            campBedrollRefId = _dm.CampBedrollRefFormId();
            currentNodeIdx = _dm.Campaign().CurrentNodeIndex();
            slotsCopy = _dm.Roster().Slots();

            if (_dm.Mortality().HealthState() == Core::PlayerHealthState::Bleedout)
            {
                shouldCheckRescue = true;
            }
        }

        AiMasteryBridge::Get().FlushPendingVisualRefreshes();

        auto* dbActor = dbRefId ? RE::TESForm::LookupByID<RE::Actor>(dbRefId) : nullptr;
        if (dbActor)
        {
            (void)AiMasteryBridge::Get().UpdateStuckWatchdog(dbActor, elapsedSecCopy);
        }
        if (inMicroOrSeam && dbActor)
        {
            if (antiBlockEnabled)
            {
                (void)AiMasteryBridge::Get().ApplyCompanyAntiBlockingNudge(
                    dbActor, slotsCopy, elapsedSecCopy);
            }
            AiMasteryBridge::Get().EvaluateShoutSafetyInCombat(dbActor, slotsCopy);
            AiMasteryBridge::Get().LootNearbyTreasureAndItems(dbActor, elapsedSecCopy);
            if (dailyRoutinesEnabled)
            {
                std::uint32_t updatedFireId = campFireRefId;
                std::uint32_t updatedBedId = campBedrollRefId;
                AiMasteryBridge::Get().DriveDragonbornDailyRoutine(
                    dbActor,
                    activeRoutine,
                    currentNodeMarkerId,
                    currentNodeHold,
                    flyOnWall,
                    wildernessCamping,
                    updatedFireId,
                    updatedBedId,
                    elapsedSecCopy);
                if (updatedFireId != campFireRefId || updatedBedId != campBedrollRefId)
                {
                    std::lock_guard lock(_mutex);
                    _dm.SetCampingRefs(updatedFireId, updatedBedId);
                }
            }
            if (followerRewardsEnabled && playerInRoster)
            {
                AiMasteryBridge::Get().EvaluateGenerousFollowerProvision(
                    dbActor, playerInRoster, elapsedSecCopy);
            }
            VanillaWorldBridge::Get().ScrubPlayerDragonSoulEffects();

            if (gazeCoopEnabled && Integrations::TrueGazeBridge::Get().IsDetected())
            {
                Integrations::TrueGazeTelemetry gaze{};
                if (Integrations::TrueGazeBridge::Get().TryGetActorGaze(dbRefId, gaze))
                {
                    if (gaze.isMutualGaze && gaze.mutualGazeDurationSec >= 2.5f &&
                        currentNodeIdx != _lastGazeRewardNodeIndex)
                    {
                        awardGazeWorthiness = true;
                    }
                    if (shouldCheckRescue && gaze.targetFormId == 0x14u)
                    {
                        Integrations::TrueGazeBridge::Get().OverrideActorMode(
                            dbRefId, Integrations::HcepCognitiveMode::Heart, 4.0f);
                    }
                }
            }
        }

        if (awardGazeWorthiness)
        {
            std::lock_guard lock(_mutex);
            if (_lastGazeRewardNodeIndex != _dm.Campaign().CurrentNodeIndex())
            {
                _lastGazeRewardNodeIndex = _dm.Campaign().CurrentNodeIndex();
                _dm.AwardPlayerWorthiness(
                    5.0, "Earned Dragonborn respect through steady gaze");
                RE::SendHUDMessage::ShowHUDMessage(
                    "TrueGaze: The Dragonborn met your steady gaze (+5 Worthiness).");
            }
        }

        if (shouldCheckRescue)
        {
            if (AiMasteryBridge::Get().TryRescuePlayerFromNearbyAllies(dbActor, slotsCopy))
            {
                OnPlayerRescuedNow();
            }
        }

        DispatchAndCommit(directives, seam);
    }

    void RuntimeDriver::ScheduleDelayedHudMessage(std::string a_message, float a_delaySeconds)
    {
        std::lock_guard lock(_mutex);
        _pendingHudMessage = std::move(a_message);
        _pendingHudDelaySec = std::max(0.1f, a_delaySeconds);
    }

    void RuntimeDriver::ScheduleDelayedTask(float a_delaySeconds, std::function<void()> a_callback)
    {
        if (!a_callback)
        {
            return;
        }
        std::lock_guard lock(_mutex);
        _scheduledTasks.push_back(ScheduledTask{
            std::max(0.05f, a_delaySeconds),
            _sessionEpoch.load(std::memory_order_acquire),
            std::move(a_callback)});
    }

    void RuntimeDriver::OnRealTimeFrameDelta(float a_deltaSeconds)
    {
        if (a_deltaSeconds <= 0.0f || !IsEnabledFast() || IsUninstallPreparedFast())
        {
            return;
        }

        std::string hudToShow;
        bool shouldTick = false;
        std::vector<ScheduledTask> dueTasks;
        {
            std::lock_guard lock(_mutex);
            if (!_pendingHudMessage.empty())
            {
                _pendingHudDelaySec -= a_deltaSeconds;
                if (_pendingHudDelaySec <= 0.0f)
                {
                    hudToShow = std::move(_pendingHudMessage);
                    _pendingHudMessage.clear();
                    _pendingHudDelaySec = 0.0f;
                }
            }

            if (!_scheduledTasks.empty())
            {
                const auto curEpoch = _sessionEpoch.load(std::memory_order_acquire);
                std::vector<ScheduledTask> remaining;
                remaining.reserve(_scheduledTasks.size());
                for (auto& st : _scheduledTasks)
                {
                    if (st.epoch != curEpoch)
                    {
                        continue;
                    }
                    st.remainingSec -= a_deltaSeconds;
                    if (st.remainingSec <= 0.0f)
                    {
                        dueTasks.push_back(std::move(st));
                    }
                    else
                    {
                        remaining.push_back(std::move(st));
                    }
                }
                _scheduledTasks = std::move(remaining);
            }

            _frameAccumSec += a_deltaSeconds;
            const float targetPeriod =
                (_dm.Mortality().HealthState() == Core::PlayerHealthState::Bleedout ||
                 _dm.Campaign().CurrentTier() == Core::SimulationTier::Micro)
                    ? 0.50f
                    : static_cast<float>(std::clamp(_config.tickIntervalSeconds, 0.25, 30.0));
            if (_frameAccumSec >= targetPeriod)
            {
                _frameAccumSec = 0.0f;
                shouldTick = true;
            }
        }

        if (!dueTasks.empty())
        {
            if (auto* tasks = SKSE::GetTaskInterface())
            {
                for (auto& due : dueTasks)
                {
                    auto cb = std::move(due.callback);
                    const auto ep = due.epoch;
                    tasks->AddTask([fn = std::move(cb), ep]() {
                        if (ep == RuntimeDriver::Get().SessionEpoch() && fn)
                        {
                            fn();
                        }
                    });
                }
            }
        }

        if (!hudToShow.empty())
        {
            RE::SendHUDMessage::ShowHUDMessage(hudToShow.c_str());
        }
        if (shouldTick)
        {
            OnPlayerTick();
        }
    }

    void RuntimeDriver::IssuePlayerSquadOrder(std::string_view a_order)
    {
        std::uint32_t dbRefId = 0u;
        std::array<Core::FollowerSlot, 4> slotsCopy{};
        {
            std::lock_guard lock(_mutex);
            dbRefId = _dm.DragonbornRefFormId();
            slotsCopy = _dm.Roster().Slots();
        }
        auto* dbActor = dbRefId ? RE::TESForm::LookupByID<RE::Actor>(dbRefId) : nullptr;
        (void)AiMasteryBridge::Get().IssueSquadOrderNow(dbActor, slotsCopy, a_order);
    }

    void RuntimeDriver::AdvanceDebugHours(double a_hours)
    {
        std::vector<Core::DMDirective> directives;
        Core::SeamDecision seam{};
        {
            std::lock_guard lock(_mutex);
            if (!_dm.Campaign().HelgenExited())
            {
                directives = _dm.OnHelgenExited(0.0, "Adventurer", 1);
            }
            const double targetDay = _dm.Clock().State().gameDaysPassed + (a_hours / 24.0);
            const auto stepDirectives =
                _dm.Tick(targetDay, 1.0, _dm.PlayerLevel(), _lastDistanceToDragonborn, false);
            directives.insert(directives.end(), stepDirectives.begin(), stepDirectives.end());
            seam = _dm.Campaign().LastSeamDecision();
        }
        DispatchAndCommit(directives, seam);
    }

    void RuntimeDriver::SimulateDragonbornFall()
    {
        std::vector<Core::DMDirective> directives;
        Core::SeamDecision seam{};
        {
            std::lock_guard lock(_mutex);
            directives = _dm.OnDragonbornFallenInBattle();
            seam = _dm.Campaign().LastSeamDecision();
            SyncFastAtomics();
        }
        DispatchAndCommitDeferred(std::move(directives), seam);
    }

    std::uint32_t RuntimeDriver::SpawnOrLocateDragonbornNow()
    {
        std::uint32_t dbRefId = 0u;
        std::uint32_t landmarkId = 0u;
        Core::PackageIntent intent = Core::PackageIntent::SandboxCurrent;
        {
            std::lock_guard lock(_mutex);
            dbRefId = _dm.DragonbornRefFormId();
            landmarkId = _dm.Campaign().CurrentNode().landmarkMarkerFormId;
            if (_dm.Campaign().LastSeamDecision().desiredPackage != Core::PackageIntent::None)
            {
                intent = _dm.Campaign().LastSeamDecision().desiredPackage;
            }
        }

        if (auto* db = AiMasteryBridge::Get().EnsureDragonbornActor(landmarkId, dbRefId))
        {
            auto* marker = PluginForms::LookupLandmarkRef(landmarkId);
            (void)AiMasteryBridge::Get().ApplyNativePackage(db, marker, intent);
            std::lock_guard lock(_mutex);
            _dm.SetDragonbornRefFormId(dbRefId);
            _dragonbornFormIdAtomic.store(dbRefId, std::memory_order_relaxed);
        }
        return dbRefId;
    }

    bool RuntimeDriver::TeleportPlayerNearDragonborn()
    {
        const auto dbRefId = SpawnOrLocateDragonbornNow();
        auto* player = RE::PlayerCharacter::GetSingleton();
        auto* dbActor = dbRefId ? RE::TESForm::LookupByID<RE::Actor>(dbRefId) : nullptr;
        if (!player || !dbActor)
        {
            return false;
        }
        player->MoveTo(dbActor);
        player->MoveToNearestNavmesh(0.0f);
        return true;
    }

    void RuntimeDriver::GrantStarterBooksNow()
    {
        AiMasteryBridge::Get().GiveStarterIntelBooksIfMissing();
    }

    void RuntimeDriver::TriggerWatchtowerLiveNow()
    {
        std::vector<Core::DMDirective> directives;
        Core::SeamDecision seam{};
        {
            std::lock_guard lock(_mutex);
            directives = _dm.TriggerWatchtowerLive();
            seam = _dm.Campaign().LastSeamDecision();
            seam.allowMacroTeleport = (_lastDistanceToDragonborn >= 6000.0);
        }
        DispatchAndCommit(directives, seam);
    }

    void RuntimeDriver::ReportFieldIntelNow()
    {
        std::vector<Core::DMDirective> directives;
        Core::SeamDecision seam{};
        {
            std::lock_guard lock(_mutex);
            directives = _dm.ReportFieldIntelToDragonborn();
            seam = _dm.Campaign().LastSeamDecision();
        }
        DispatchAndCommit(directives, seam);
    }

    bool RuntimeDriver::ApplyPlayerForSlotNow(Core::FollowerRole a_role)
    {
        std::string playerName = "Adventurer";
        if (auto* player = RE::PlayerCharacter::GetSingleton())
        {
            if (const char* nm = player->GetName(); nm && *nm)
            {
                playerName = nm;
            }
        }

        bool recruited = false;
        std::vector<Core::DMDirective> directives;
        Core::SeamDecision seam{};
        {
            std::lock_guard lock(_mutex);
            recruited = _dm.TryRecruitPlayer(playerName, a_role, directives);
            seam = _dm.Campaign().LastSeamDecision();
        }
        DispatchAndCommit(directives, seam);
        return recruited;
    }

    void RuntimeDriver::TriggerAutonomousRecruitNow()
    {
        std::vector<Core::DMDirective> directives;
        Core::SeamDecision seam{};
        {
            std::lock_guard lock(_mutex);
            directives = _dm.EvaluateAutonomousRecruitment();
            seam = _dm.Campaign().LastSeamDecision();
        }
        DispatchAndCommit(directives, seam);
    }

    void RuntimeDriver::OnPlayerLethalHitObserved()
    {
        std::vector<Core::DMDirective> directives;
        Core::SeamDecision seam{};
        {
            std::lock_guard lock(_mutex);
            directives = _dm.OnPlayerLethalHit();
            seam = _dm.Campaign().LastSeamDecision();
            SyncFastAtomics();
        }
        DispatchAndCommitDeferred(std::move(directives), seam);
    }

    void RuntimeDriver::OnPlayerRescuedNow()
    {
        std::vector<Core::DMDirective> directives;
        Core::SeamDecision seam{};
        {
            std::lock_guard lock(_mutex);
            directives = _dm.OnPlayerRescued();
            seam = _dm.Campaign().LastSeamDecision();
            SyncFastAtomics();
        }
        DispatchAndCommit(directives, seam);
    }

    void RuntimeDriver::ForceLineageTransitionTestNow()
    {
        std::vector<Core::DMDirective> directives;
        Core::SeamDecision seam{};
        {
            std::lock_guard lock(_mutex);
            _config.mortalityMode = Core::MortalityMode::Lineage;
            _dm.SetConfig(_config);
            if (_dm.Mortality().HealthState() != Core::PlayerHealthState::Bleedout)
            {
                auto enterDirs = _dm.OnPlayerLethalHit();
                directives.insert(directives.end(), enterDirs.begin(), enterDirs.end());
            }
            const auto expireDirs =
                _dm.Tick(_dm.Clock().State().gameDaysPassed,
                         _config.playerBleedoutSeconds + 5.0,
                         _dm.PlayerLevel(),
                         _lastDistanceToDragonborn,
                         false);
            directives.insert(directives.end(), expireDirs.begin(), expireDirs.end());
            seam = _dm.Campaign().LastSeamDecision();
            SyncFastAtomics();
        }
        DispatchAndCommit(directives, seam);
    }

    void RuntimeDriver::OnCompanionDiedObserved(std::uint8_t a_slotIndex)
    {
        std::vector<Core::DMDirective> directives;
        Core::SeamDecision seam{};
        {
            std::lock_guard lock(_mutex);
            directives = _dm.OnCompanionDied(a_slotIndex);
            seam = _dm.Campaign().LastSeamDecision();
        }
        DispatchAndCommitDeferred(std::move(directives), seam);
    }

    void RuntimeDriver::OnPlayerFriendlyFireObserved()
    {
        std::vector<Core::DMDirective> directives;
        Core::SeamDecision seam{};
        {
            std::lock_guard lock(_mutex);
            directives = _dm.OnPlayerFriendlyFireHit();
            seam = _dm.Campaign().LastSeamDecision();
        }
        DispatchAndCommitDeferred(std::move(directives), seam);
    }

    void RuntimeDriver::OnDragonbornTelemetryDamage(double a_aerialDamage,
                                                    std::uint32_t a_flankStaggers,
                                                    std::uint32_t a_potionsBurned)
    {
        if (a_aerialDamage <= 0.0 && a_flankStaggers == 0u && a_potionsBurned == 0u)
        {
            return;
        }
        std::vector<Core::DMDirective> directives;
        Core::SeamDecision seam{};
        {
            std::lock_guard lock(_mutex);
            directives = _dm.OnCombatTelemetrySample(
                a_aerialDamage, a_flankStaggers, a_potionsBurned, 0u);
            seam = _dm.Campaign().LastSeamDecision();
        }
        DispatchAndCommitDeferred(std::move(directives), seam);
    }

    void RuntimeDriver::AccumulateDragonbornTelemetryLockFree(double a_aerialDamage,
                                                              std::uint32_t a_flankStaggers,
                                                              std::uint32_t a_potionsBurned) noexcept
    {
        if (a_aerialDamage > 0.0)
        {
            const auto tenths = static_cast<std::uint64_t>(
                std::clamp(a_aerialDamage * 10.0, 0.0, 1000000.0));
            if (tenths > 0u)
            {
                _pendingAerialDamageTenths.fetch_add(tenths, std::memory_order_relaxed);
            }
        }
        if (a_flankStaggers > 0u)
        {
            _pendingFlankStaggers.fetch_add(a_flankStaggers, std::memory_order_relaxed);
        }
        if (a_potionsBurned > 0u)
        {
            _pendingPotionBurns.fetch_add(a_potionsBurned, std::memory_order_relaxed);
        }
    }

    bool RuntimeDriver::TryBeginDragonbornFall() noexcept
    {
        return !_dragonbornFallInProgress.exchange(true, std::memory_order_acq_rel);
    }

    void RuntimeDriver::OnWatchtowerHitObserved()
    {
        std::vector<Core::DMDirective> directives;
        Core::SeamDecision seam{};
        {
            std::lock_guard lock(_mutex);
            if (_dm.Roster().BattleWitnessedWatchtower())
            {
                return;
            }
            directives = _dm.OnWatchtowerParticipated();
            seam = _dm.Campaign().LastSeamDecision();
        }
        DispatchAndCommitDeferred(std::move(directives), seam);
    }

    void RuntimeDriver::OnWordWallSuppressedFromEngine(std::string_view a_wordName,
                                                       std::string_view a_location,
                                                       std::string_view a_hold)
    {
        std::lock_guard lock(_mutex);
        (void)_dm.OnWordWallSuppressed(a_wordName, a_location, a_hold);
    }

    void RuntimeDriver::OnDragonDeathObserved(bool a_dragonbornPresent,
                                              std::string_view a_hold,
                                              std::string_view a_dragonName,
                                              bool a_isMirmulnir)
    {
        std::vector<Core::DMDirective> directives;
        Core::SeamDecision seam{};
        {
            std::lock_guard lock(_mutex);
            if (a_isMirmulnir)
            {
                directives = _dm.OnMirmulnirSlain(a_dragonbornPresent);
            }
            else
            {
                directives = _dm.OnDragonSlain(a_dragonbornPresent, a_hold, a_dragonName);
            }
            seam = _dm.Campaign().LastSeamDecision();
        }
        DispatchAndCommitDeferred(std::move(directives), seam);
    }

    Core::PersistentState RuntimeDriver::SnapshotPersistentState()
    {
        std::lock_guard lock(_mutex);
        return _dm.ExportState();
    }

    void RuntimeDriver::InitializeFreshState(Core::PersistentState& a_state)
    {
        std::lock_guard lock(_mutex);
        Core::DungeonMaster temp;
        temp.Reset(_config);
        a_state = temp.ExportState();
    }

    void RuntimeDriver::RestorePersistentState(const Core::PersistentState& a_state)
    {
        std::lock_guard lock(_mutex);
        _sessionEpoch.fetch_add(1u, std::memory_order_acq_rel);
        _scheduledTasks.clear();
        _dm.ImportState(a_state);
        _dm.SetConfig(_config);
        (void)_dm.ApplyGraphOverrides(PluginsRootDir() / "TrueBloodDovahkiin" / "CampaignGraph.json");
        _lastGazeRewardNodeIndex = 0xFFFFFFFFu;
        _pendingAerialDamageTenths.store(0u, std::memory_order_relaxed);
        _pendingFlankStaggers.store(0u, std::memory_order_relaxed);
        _pendingPotionBurns.store(0u, std::memory_order_relaxed);
        _dragonbornFallInProgress.store(
            _dm.Campaign().Dragonborn().status == Core::DragonbornStatus::WoundedConvalescing,
            std::memory_order_relaxed);
        SyncFastAtomics();
    }

    Core::RuntimeConfig RuntimeDriver::GetConfigCopy()
    {
        std::lock_guard lock(_mutex);
        return _config;
    }

    void RuntimeDriver::UpdateConfigLive(const Core::RuntimeConfig& a_config)
    {
        std::lock_guard lock(_mutex);
        _config = a_config;
        _dm.SetConfig(_config);
        SyncFastAtomics();
    }

    bool RuntimeDriver::SaveConfigToIni()
    {
        std::lock_guard lock(_mutex);
        return _config.SaveToIni(PluginsRootDir() / "TrueBloodDovahkiin.ini");
    }

    void RuntimeDriver::MarkAftermathCellApplied(std::uint32_t a_cellFormId,
                                                 std::string_view a_dungeonName)
    {
        std::lock_guard lock(_mutex);
        _dm.MarkAftermathCellApplied(a_cellFormId, a_dungeonName);
    }

    bool RuntimeDriver::BoardSkuldafnPassageNow()
    {
        std::uint32_t dbRefId = 0u;
        std::array<Core::FollowerSlot, 4> slotsCopy{};
        std::vector<Core::DMDirective> directives;
        Core::SeamDecision seam{};
        {
            std::lock_guard lock(_mutex);
            if (!_dm.Campaign().EarnedSkuldafnPassage())
            {
                return false;
            }
            if (_dm.Campaign().CurrentNodeIndex() < 13u)
            {
                directives = _dm.JumpToCampaignNode(13u);
            }
            dbRefId = _dm.DragonbornRefFormId();
            slotsCopy = _dm.Roster().Slots();
            seam = _dm.Campaign().LastSeamDecision();
        }
        DispatchAndCommit(directives, seam);
        auto* db = AiMasteryBridge::Get().EnsureDragonbornActor(0u, dbRefId);
        if (dbRefId != 0u)
        {
            std::lock_guard lock(_mutex);
            _dm.SetDragonbornRefFormId(dbRefId);
            SyncFastAtomics();
        }
        return AiMasteryBridge::Get().TravelToSkuldafnWithCompany(db, slotsCopy);
    }

    void RuntimeDriver::JumpToNodeNow(std::uint32_t a_nodeIndex)
    {
        std::vector<Core::DMDirective> directives;
        Core::SeamDecision seam{};
        {
            std::lock_guard lock(_mutex);
            directives = _dm.JumpToCampaignNode(a_nodeIndex);
            seam = _dm.Campaign().LastSeamDecision();
            seam.allowMacroTeleport = (_lastDistanceToDragonborn >= 6000.0);
        }
        DispatchAndCommit(directives, seam);
    }

    void RuntimeDriver::RecordSilencedWordWallRef(std::uint32_t a_refFormId)
    {
        std::lock_guard lock(_mutex);
        _dm.RecordSilencedWordWallRef(a_refFormId);
    }

    RuntimeDriver::AdoptionResult RuntimeDriver::PreviewExistingSaveOnPostLoad()
    {
        {
            std::lock_guard lock(_mutex);
            if (!_config.enabled || !_config.enableMidSaveAdoption || _uninstallPreparedAtomic.load() ||
                _coSaveLoadedAtomic.load(std::memory_order_relaxed) || _dm.Campaign().HelgenExited())
            {
                _pendingAdoption = PendingAdoptionSummary{};
                return AdoptionResult::None;
            }
        }

        const auto snapshots = VanillaWorldBridge::SnapshotVanillaMainQuests();
        std::lock_guard lock(_mutex);
        if (_coSaveLoadedAtomic.load(std::memory_order_relaxed) || _dm.Campaign().HelgenExited())
        {
            _pendingAdoption = PendingAdoptionSummary{};
            return AdoptionResult::None;
        }

        const auto plan = _dm.PreviewExistingSaveAdoption(snapshots);
        if (plan.kind == Core::SaveAdoptionKind::FreshNewGame)
        {
            _pendingAdoption = PendingAdoptionSummary{};
            return AdoptionResult::None;
        }

        const auto& nodes = _dm.Campaign().Nodes();
        const auto safeIdx = std::min<std::uint32_t>(
            plan.targetNodeIndex, static_cast<std::uint32_t>(nodes.size() - 1));

        _pendingAdoption.valid = true;
        _pendingAdoption.plan = plan;
        _pendingAdoption.targetNodeName = nodes[safeIdx].id;
        _pendingAdoption.targetHold = nodes[safeIdx].hold;
        _pendingAdoption.snapshots = snapshots;

        logger::info("[TrueBlood::Reconcile] Detected {} (completed={}/14, remaining={}, target='{}').",
                     Core::ToString(plan.kind),
                     plan.completedMilestonesCount,
                     plan.remainingQuestsCount,
                     _pendingAdoption.targetNodeName);

        return (plan.kind == Core::SaveAdoptionKind::PostAlduinEpilogue)
                   ? AdoptionResult::NeedsPostAlduinPrompt
                   : AdoptionResult::NeedsMidSavePrompt;
    }

    RuntimeDriver::PendingAdoptionSummary RuntimeDriver::SnapshotPendingAdoptionSummary()
    {
        std::lock_guard lock(_mutex);
        return _pendingAdoption;
    }

    RuntimeDriver::AdoptionResult RuntimeDriver::ConfirmPendingAdoptionNow(bool a_adopt)
    {
        std::vector<Core::VanillaQuestSnapshot> snapshots;
        {
            std::lock_guard lock(_mutex);
            if (!a_adopt)
            {
                _pendingAdoption = PendingAdoptionSummary{};
                _config.enabled = false;
                _enabledAtomic.store(false, std::memory_order_relaxed);
                _dm.SetConfig(_config);
                logger::info("[TrueBlood::Reconcile] User chose to leave True Blood inactive on this save.");
                return AdoptionResult::None;
            }
            snapshots = _pendingAdoption.snapshots;
        }

        if (snapshots.empty())
        {
            snapshots = VanillaWorldBridge::SnapshotVanillaMainQuests();
        }

        double daysPassed = 0.0;
        if (auto* cal = RE::Calendar::GetSingleton())
        {
            daysPassed = static_cast<double>(cal->GetDaysPassed());
        }
        std::string playerName = "Adventurer";
        std::uint16_t playerLevel = 1;
        if (auto* player = RE::PlayerCharacter::GetSingleton())
        {
            if (const char* nm = player->GetName(); nm && *nm)
            {
                playerName = nm;
            }
            playerLevel = player->GetLevel();
        }

        std::vector<Core::DMDirective> directives;
        Core::SeamDecision seam{};
        {
            std::lock_guard lock(_mutex);
            _pendingAdoption = PendingAdoptionSummary{};
            if (_dm.Campaign().HelgenExited())
            {
                return AdoptionResult::None;
            }
            directives = _dm.AdoptExistingSave(
                daysPassed, playerName, playerLevel, snapshots, true);
            if (directives.empty())
            {
                return AdoptionResult::None;
            }
            seam = _dm.Campaign().LastSeamDecision();
            seam.allowMacroTeleport = true;
        }
        DispatchAndCommit(directives, seam);
        return AdoptionResult::Adopted;
    }

    RuntimeDriver::AdoptionResult RuntimeDriver::TryAdoptExistingSaveOnPostLoad(
        bool a_acceptPostAlduinEpilogue)
    {
        const auto preview = PreviewExistingSaveOnPostLoad();
        if (preview == AdoptionResult::None)
        {
            return AdoptionResult::None;
        }
        if (preview == AdoptionResult::NeedsPostAlduinPrompt && !a_acceptPostAlduinEpilogue)
        {
            return AdoptionResult::NeedsPostAlduinPrompt;
        }
        return ConfirmPendingAdoptionNow(true);
    }

    bool RuntimeDriver::PrepareCleanUninstallNow()
    {
        std::vector<Core::DMDirective> directives;
        Core::SeamDecision seam{};
        Core::PersistentState stateSnapshot{};
        std::uint32_t resumeQuestId = 0u;

        {
            std::lock_guard lock(_mutex);
            directives = _dm.PrepareCleanUninstall();
            _config.enabled = false;
            _dm.SetConfig(_config);
            SyncFastAtomics();
            stateSnapshot = _dm.ExportState();
            seam = _dm.Campaign().LastSeamDecision();
            for (const auto& d : directives)
            {
                if (d.type == Core::DirectiveType::PrepareCleanUninstall)
                {
                    resumeQuestId = d.numericValue;
                    break;
                }
            }
        }

        DispatchAndCommit(directives, seam);
        AiMasteryBridge::Get().ExecuteCleanUninstallTeardown(stateSnapshot, resumeQuestId);
        {
            std::lock_guard lock(_mutex);
            _dm.SetCampingRefs(0u, 0u);
            _dm.SetLastKnownMapMarkerRef(0u);
            SyncFastAtomics();
        }
        return true;
    }

    std::string RuntimeDriver::RequestTavernRumor(std::string_view a_hold)
    {
        std::string rumor;
        bool updateMarker = false;
        Core::LastKnownSightingState sighting{};
        std::uint32_t markerRefId = 0u;
        std::uint32_t dbRefId = 0u;
        std::uint32_t nodeLandmarkId = 0u;
        {
            std::lock_guard lock(_mutex);
            rumor = _dm.RequestTavernRumor(a_hold);
            updateMarker = _config.enableLastKnownMapMarker;
            sighting = _dm.LastKnownSighting();
            markerRefId = sighting.markerRefFormId;
            dbRefId = _dm.DragonbornRefFormId();
            nodeLandmarkId = _dm.Campaign().CurrentNode().landmarkMarkerFormId;
        }
        if (updateMarker && sighting.known)
        {
            auto* db = dbRefId ? RE::TESForm::LookupByID<RE::Actor>(dbRefId) : nullptr;
            if (AiMasteryBridge::Get().UpdateLastKnownMapMarker(
                    sighting, markerRefId, db, nodeLandmarkId) &&
                markerRefId != 0u)
            {
                std::lock_guard lock(_mutex);
                _dm.SetLastKnownMapMarkerRef(markerRefId);
            }
        }
        return rumor;
    }

    std::pair<std::string, std::string> RuntimeDriver::FormatRumorHudLines()
    {
        std::lock_guard lock(_mutex);
        return _dm.FormatRumorHudLines();
    }

    std::string RuntimeDriver::FormatTrackersLedger()
    {
        std::lock_guard lock(_mutex);
        return _dm.FormatTrackersLedger();
    }

    std::string RuntimeDriver::LatestDispatchOrGenerate()
    {
        std::lock_guard lock(_mutex);
        return _dm.EnsureLatestBroadsheet();
    }

    std::string RuntimeDriver::FormatBroadsheetBookMarkup()
    {
        std::lock_guard lock(_mutex);
        return _dm.FormatBroadsheetBookMarkup();
    }

    std::string RuntimeDriver::FormatLedgerBookMarkup()
    {
        std::lock_guard lock(_mutex);
        return _dm.FormatLedgerBookMarkup();
    }

    Core::SeamTelemetry RuntimeDriver::SnapshotSeamTelemetry()
    {
        std::lock_guard lock(_mutex);
        return _dm.Campaign().Seam().Telemetry();
    }

    double RuntimeDriver::LastDistanceToDragonborn()
    {
        std::lock_guard lock(_mutex);
        return _lastDistanceToDragonborn;
    }

    std::uint32_t RuntimeDriver::MirmulnirFormId()
    {
        std::lock_guard lock(_mutex);
        return _dm.MirmulnirRefFormId();
    }

    std::optional<std::uint8_t> RuntimeDriver::FindCompanionSlotByRef(std::uint32_t a_refId)
    {
        std::lock_guard lock(_mutex);
        return _dm.FindCompanionSlotByRef(a_refId);
    }

    void RuntimeDriver::RecordDragonbornLootObserved(std::uint32_t a_gold,
                                                     std::uint32_t a_bones,
                                                     std::uint32_t a_scales,
                                                     bool a_fromChest,
                                                     std::string_view a_questItemName)
    {
        std::lock_guard lock(_mutex);
        _dm.RecordDragonbornLoot(a_gold, a_bones, a_scales, a_fromChest, a_questItemName);
    }

    void RuntimeDriver::SyncDragonbornLiveGoldObserved(std::uint32_t a_liveGold)
    {
        std::lock_guard lock(_mutex);
        _dm.SyncDragonbornLiveGold(a_liveGold);
    }

    Core::DragonbornEconomyState RuntimeDriver::SnapshotEconomyState()
    {
        std::lock_guard lock(_mutex);
        return _dm.Agency().State();
    }

    Core::SidequestPollResult RuntimeDriver::PollCompanySidequestNow(
        std::string_view a_questTitle,
        std::optional<bool> a_playerVote)
    {
        Core::SidequestPollResult res{};
        std::string effectiveTitle{a_questTitle};
        {
            std::lock_guard lock(_mutex);
            if (effectiveTitle.empty())
            {
                effectiveTitle = _lastDetectedSidequest;
            }
            res = _dm.PollCompanySidequest(effectiveTitle, a_playerVote);
        }
        return res;
    }

    void RuntimeDriver::RecordDetectedSidequest(std::string_view a_title)
    {
        if (a_title.empty())
        {
            return;
        }
        std::lock_guard lock(_mutex);
        _lastDetectedSidequest = std::string{a_title};
    }

    std::string RuntimeDriver::LastDetectedSidequest()
    {
        std::lock_guard lock(_mutex);
        return _lastDetectedSidequest;
    }

    void RuntimeDriver::RecordDragonbornHabitObserved(Core::DailyRoutineActivity a_activity,
                                                      std::uint32_t a_potionsBrewed,
                                                      std::uint32_t a_poisonsBrewed,
                                                      std::uint32_t a_meals,
                                                      std::uint32_t a_fish,
                                                      std::uint32_t a_gameHunted)
    {
        std::lock_guard lock(_mutex);
        _dm.RecordHabitActivity(
            a_activity, a_potionsBrewed, a_poisonsBrewed, a_meals, a_fish, a_gameHunted);
    }

    Core::DragonbornLifeState RuntimeDriver::SnapshotLifeState()
    {
        std::lock_guard lock(_mutex);
        return _dm.Agency().Life();
    }

    void RuntimeDriver::SetDragonbornGuildNow(Core::GuildAllegiance a_guild)
    {
        std::lock_guard lock(_mutex);
        _dm.SetDragonbornGuild(a_guild);
    }

    void RuntimeDriver::SetDragonbornWarStanceNow(Core::CivilWarStance a_stance)
    {
        std::lock_guard lock(_mutex);
        _dm.SetDragonbornWarStance(a_stance);
    }

    void RuntimeDriver::SetDragonbornRoutineOverrideNow(std::string_view a_override)
    {
        std::lock_guard lock(_mutex);
        _dm.SetDragonbornRoutineOverride(a_override);
    }

    std::string RuntimeDriver::SuggestNextPremierSidequestNow()
    {
        std::lock_guard lock(_mutex);
        return _dm.SuggestNextPremierSidequest();
    }

    Core::FollowerRewardState RuntimeDriver::SnapshotFollowerRewards()
    {
        std::lock_guard lock(_mutex);
        return _dm.FollowerRewards();
    }

    Core::LastKnownSightingState RuntimeDriver::SnapshotLastKnownSighting()
    {
        std::lock_guard lock(_mutex);
        return _dm.LastKnownSighting();
    }

    void RuntimeDriver::SyncMapMarkerAfterLoad()
    {
        bool enabled = false;
        Core::LastKnownSightingState sighting{};
        std::uint32_t markerRefId = 0u;
        std::uint32_t dbRefId = 0u;
        std::uint32_t nodeLandmarkId = 0u;
        {
            std::lock_guard lock(_mutex);
            enabled = _config.enabled && _config.enableLastKnownMapMarker;
            sighting = _dm.LastKnownSighting();
            markerRefId = sighting.markerRefFormId;
            dbRefId = _dm.DragonbornRefFormId();
            nodeLandmarkId = _dm.Campaign().CurrentNode().landmarkMarkerFormId;
        }
        if (enabled && sighting.known)
        {
            auto* db = dbRefId ? RE::TESForm::LookupByID<RE::Actor>(dbRefId) : nullptr;
            if (AiMasteryBridge::Get().UpdateLastKnownMapMarker(
                    sighting, markerRefId, db, nodeLandmarkId) &&
                markerRefId != 0u)
            {
                std::lock_guard lock(_mutex);
                _dm.SetLastKnownMapMarkerRef(markerRefId);
            }
        }
    }

    bool RuntimeDriver::CanOfferNeedProvision()
    {
        std::lock_guard lock(_mutex);
        return _dm.CanOfferNeedProvision();
    }

    void RuntimeDriver::RecordNeedProvisionObserved(std::string_view a_itemLabel)
    {
        std::lock_guard lock(_mutex);
        _dm.RecordNeedProvisionGiven(a_itemLabel);
    }
} // namespace TrueBlood::Engine
