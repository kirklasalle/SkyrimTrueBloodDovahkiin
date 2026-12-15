#pragma once

#include "Core/Config.hpp"
#include "Core/DungeonMaster.hpp"
#include "Core/SimulationSeam.hpp"
#include "Core/Types.hpp"

#include <atomic>
#include <chrono>
#include <filesystem>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace TrueBlood::Engine
{
    class RuntimeDriver
    {
    public:
        static RuntimeDriver& Get();
        [[nodiscard]] static std::filesystem::path PluginsRootDir();

        void LoadConfigurations();
        void ResetSession();

        void OnHelgenExitedFromEngine();
        void OnPlayerTick();
        void OnRealTimeFrameDelta(float a_deltaSeconds);
        void ScheduleDelayedHudMessage(std::string a_message, float a_delaySeconds);
        void ScheduleDelayedTask(float a_delaySeconds, std::function<void()> a_callback);
        void IssuePlayerSquadOrder(std::string_view a_order);
        void AdvanceDebugHours(double a_hours);
        void SimulateDragonbornFall();

        std::uint32_t SpawnOrLocateDragonbornNow();
        bool TeleportPlayerNearDragonborn();
        void GrantStarterBooksNow();
        void TriggerWatchtowerLiveNow();
        void ReportFieldIntelNow();

        bool ApplyPlayerForSlotNow(Core::FollowerRole a_role);
        void TriggerAutonomousRecruitNow();
        void OnPlayerLethalHitObserved();
        void OnPlayerRescuedNow();
        void ForceLineageTransitionTestNow();
        void OnCompanionDiedObserved(std::uint8_t a_slotIndex);
        void OnPlayerFriendlyFireObserved();
        void OnDragonbornTelemetryDamage(double a_aerialDamage,
                                         std::uint32_t a_flankStaggers,
                                         std::uint32_t a_potionsBurned);
        void AccumulateDragonbornTelemetryLockFree(double a_aerialDamage,
                                                   std::uint32_t a_flankStaggers,
                                                   std::uint32_t a_potionsBurned) noexcept;
        [[nodiscard]] bool TryBeginDragonbornFall() noexcept;

        void OnWatchtowerHitObserved();
        void OnWordWallSuppressedFromEngine(std::string_view a_wordName,
                                            std::string_view a_location,
                                            std::string_view a_hold);
        void OnDragonDeathObserved(bool a_dragonbornPresent,
                                   std::string_view a_hold,
                                   std::string_view a_dragonName,
                                   bool a_isMirmulnir = false);

        [[nodiscard]] Core::PersistentState SnapshotPersistentState();
        void InitializeFreshState(Core::PersistentState& a_state);
        void RestorePersistentState(const Core::PersistentState& a_state);

        [[nodiscard]] Core::RuntimeConfig GetConfigCopy();
        void UpdateConfigLive(const Core::RuntimeConfig& a_config);
        bool SaveConfigToIni();
        void MarkAftermathCellApplied(std::uint32_t a_cellFormId, std::string_view a_dungeonName);
        bool BoardSkuldafnPassageNow();
        void JumpToNodeNow(std::uint32_t a_nodeIndex);

        enum class AdoptionResult : std::uint8_t
        {
            None = 0,
            Adopted = 1,
            NeedsMidSavePrompt = 2,
            NeedsPostAlduinPrompt = 3
        };

        struct PendingAdoptionSummary
        {
            bool valid{false};
            Core::ReconciliationPlan plan{};
            std::string targetNodeName;
            std::string targetHold;
            std::vector<Core::VanillaQuestSnapshot> snapshots;
        };

        void MarkCoSaveLoaded(bool a_loaded) noexcept
        {
            _coSaveLoadedAtomic.store(a_loaded, std::memory_order_relaxed);
        }
        [[nodiscard]] bool WasCoSaveLoaded() const noexcept
        {
            return _coSaveLoadedAtomic.load(std::memory_order_relaxed);
        }
        [[nodiscard]] bool IsUninstallPreparedFast() const noexcept
        {
            return _uninstallPreparedAtomic.load(std::memory_order_relaxed);
        }
        [[nodiscard]] bool IsHelgenExitedOrAdoptedFast() const noexcept
        {
            return _helgenExitedOrAdoptedAtomic.load(std::memory_order_relaxed);
        }
        void RecordSilencedWordWallRef(std::uint32_t a_refFormId);
        AdoptionResult PreviewExistingSaveOnPostLoad();
        AdoptionResult ConfirmPendingAdoptionNow(bool a_adopt);
        [[nodiscard]] PendingAdoptionSummary SnapshotPendingAdoptionSummary();
        AdoptionResult TryAdoptExistingSaveOnPostLoad(bool a_acceptPostAlduinEpilogue = false);
        bool PrepareCleanUninstallNow();
        [[nodiscard]] std::string RequestTavernRumor(std::string_view a_hold);
        [[nodiscard]] std::pair<std::string, std::string> FormatRumorHudLines();
        [[nodiscard]] std::string FormatTrackersLedger();
        [[nodiscard]] std::string LatestDispatchOrGenerate();
        [[nodiscard]] std::string FormatBroadsheetBookMarkup();
        [[nodiscard]] std::string FormatLedgerBookMarkup();

        [[nodiscard]] Core::SeamTelemetry SnapshotSeamTelemetry();
        [[nodiscard]] double LastDistanceToDragonborn();
        [[nodiscard]] std::uint32_t DragonbornFormId() const noexcept
        {
            return _dragonbornFormIdAtomic.load(std::memory_order_relaxed);
        }
        [[nodiscard]] std::uint32_t MirmulnirFormId();
        [[nodiscard]] bool IsEnabledFast() const noexcept
        {
            return _enabledAtomic.load(std::memory_order_relaxed);
        }
        [[nodiscard]] std::uint64_t SessionEpoch() const noexcept
        {
            return _sessionEpoch.load(std::memory_order_acquire);
        }
        [[nodiscard]] bool PreserveExistingPlayerShoutsFast() const noexcept
        {
            return _preserveShoutsAtomic.load(std::memory_order_relaxed);
        }
        [[nodiscard]] std::uint32_t ConfigPanelHotkeyFast() const noexcept
        {
            return _configHotkeyAtomic.load(std::memory_order_relaxed);
        }
        [[nodiscard]] std::uint32_t ConfigPanelModifierFast() const noexcept
        {
            return _configModifierAtomic.load(std::memory_order_relaxed);
        }
        [[nodiscard]] std::uint32_t SquadOrderHotkeyFast() const noexcept
        {
            return _squadOrderHotkeyAtomic.load(std::memory_order_relaxed);
        }
        [[nodiscard]] std::uint32_t SquadOrderModifierFast() const noexcept
        {
            return _squadOrderModifierAtomic.load(std::memory_order_relaxed);
        }
        void RecordDragonbornLootObserved(std::uint32_t a_gold,
                                          std::uint32_t a_bones,
                                          std::uint32_t a_scales,
                                          bool a_fromChest,
                                          std::string_view a_questItemName = {});
        void SyncDragonbornLiveGoldObserved(std::uint32_t a_liveGold);
        [[nodiscard]] Core::DragonbornEconomyState SnapshotEconomyState();
        Core::SidequestPollResult PollCompanySidequestNow(
            std::string_view a_questTitle,
            std::optional<bool> a_playerVote = std::nullopt);
        void RecordDetectedSidequest(std::string_view a_title);
        [[nodiscard]] std::string LastDetectedSidequest();

        void RecordDragonbornHabitObserved(Core::DailyRoutineActivity a_activity,
                                           std::uint32_t a_potionsBrewed,
                                           std::uint32_t a_poisonsBrewed,
                                           std::uint32_t a_meals,
                                           std::uint32_t a_fish,
                                           std::uint32_t a_gameHunted);
        [[nodiscard]] Core::DragonbornLifeState SnapshotLifeState();
        void SetDragonbornGuildNow(Core::GuildAllegiance a_guild);
        void SetDragonbornWarStanceNow(Core::CivilWarStance a_stance);
        void SetDragonbornRoutineOverrideNow(std::string_view a_override);
        [[nodiscard]] std::string SuggestNextPremierSidequestNow();
        [[nodiscard]] Core::FollowerRewardState SnapshotFollowerRewards();
        [[nodiscard]] Core::LastKnownSightingState SnapshotLastKnownSighting();
        void SyncMapMarkerAfterLoad();
        [[nodiscard]] bool CanOfferNeedProvision();
        void RecordNeedProvisionObserved(std::string_view a_itemLabel);
        [[nodiscard]] Core::PlayerHealthState SnapshotPlayerHealthState() const noexcept
        {
            return static_cast<Core::PlayerHealthState>(
                _playerHealthStateAtomic.load(std::memory_order_relaxed));
        }
        [[nodiscard]] std::optional<std::uint8_t> FindCompanionSlotByRef(std::uint32_t a_refId);

    private:
        RuntimeDriver() = default;

        void SyncFastAtomics() noexcept;
        void DispatchAndCommit(std::vector<Core::DMDirective>& a_directives,
                               const Core::SeamDecision& a_seam);
        void DispatchAndCommitDeferred(std::vector<Core::DMDirective> a_directives,
                                       const Core::SeamDecision& a_seam);

        std::mutex _mutex;
        Core::RuntimeConfig _config{};
        Core::DungeonMaster _dm{};
        std::chrono::steady_clock::time_point _lastTickTime{};
        bool _hasTickTime{false};
        float _frameAccumSec{0.0f};
        float _pendingHudDelaySec{0.0f};
        std::string _pendingHudMessage;
        double _lastDistanceToDragonborn{50000.0};
        std::uint32_t _lastGazeRewardNodeIndex{0xFFFFFFFFu};
        std::atomic<bool> _enabledAtomic{true};
        std::atomic<std::uint32_t> _dragonbornFormIdAtomic{0u};
        std::atomic<bool> _uninstallPreparedAtomic{false};
        std::atomic<bool> _helgenExitedOrAdoptedAtomic{false};
        std::atomic<bool> _coSaveLoadedAtomic{false};
        std::atomic<std::uint8_t> _playerHealthStateAtomic{0u};
        std::atomic<std::uint64_t> _sessionEpoch{1u};
        std::atomic<bool> _preserveShoutsAtomic{false};
        std::atomic<std::uint32_t> _configHotkeyAtomic{66u};
        std::atomic<std::uint32_t> _configModifierAtomic{2u};
        std::atomic<std::uint32_t> _squadOrderHotkeyAtomic{34u};
        std::atomic<std::uint32_t> _squadOrderModifierAtomic{0u};
        std::string _lastDetectedSidequest{"Bounty: Dragon Hunting in Whiterun"};
        std::atomic<std::uint64_t> _pendingAerialDamageTenths{0u};
        std::atomic<std::uint32_t> _pendingFlankStaggers{0u};
        std::atomic<std::uint32_t> _pendingPotionBurns{0u};
        std::atomic<bool> _dragonbornFallInProgress{false};
        PendingAdoptionSummary _pendingAdoption{};

        struct ScheduledTask
        {
            float remainingSec{0.0f};
            std::uint64_t epoch{0u};
            std::function<void()> callback;
        };
        std::vector<ScheduledTask> _scheduledTasks;
    };
} // namespace TrueBlood::Engine
