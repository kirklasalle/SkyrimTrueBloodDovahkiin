#pragma once

#include "Core/CampaignDirector.hpp"
#include "Core/Config.hpp"
#include "Core/DiegeticIntel.hpp"
#include "Core/DragonbornAgency.hpp"
#include "Core/MortalityController.hpp"
#include "Core/PartyRosterManager.hpp"
#include "Core/SaveStateReconciler.hpp"
#include "Core/Types.hpp"
#include "Core/WorldClock.hpp"

#include <cstdint>
#include <filesystem>
#include <string_view>
#include <utility>
#include <vector>

namespace TrueBlood::Core
{
    class DungeonMaster
    {
    public:
        DungeonMaster() = default;

        void Reset(const RuntimeConfig& a_config);
        void SetConfig(const RuntimeConfig& a_config) noexcept
        {
            _config = a_config;
            _roster.ApplyConfig(_config);
        }
        [[nodiscard]] const RuntimeConfig& Config() const noexcept { return _config; }

        std::vector<DMDirective> OnHelgenExited(double a_gameDaysPassed,
                                                std::string_view a_playerName,
                                                std::uint16_t a_playerLevel);

        std::vector<DMDirective> Tick(double a_gameDaysPassed,
                                      double a_elapsedRealSeconds,
                                      std::uint16_t a_playerLevel,
                                      double a_playerDistanceToDragonborn,
                                      bool a_playerHasLineOfSight,
                                      double a_gameHour = 10.0);

        std::vector<DMDirective> TriggerWatchtowerLive();
        std::vector<DMDirective> OnWatchtowerParticipated();
        std::vector<DMDirective> OnMirmulnirSlain(bool a_dragonbornPresent);
        std::vector<DMDirective> OnDragonSlain(bool a_dragonbornPresent,
                                               std::string_view a_hold,
                                               std::string_view a_dragonName);
        std::vector<DMDirective> OnWordWallSuppressed(std::string_view a_wordName,
                                                      std::string_view a_location,
                                                      std::string_view a_hold);
        std::vector<DMDirective> OnWordWallDiscovered(std::string_view a_location,
                                                      std::string_view a_hold);
        std::vector<DMDirective> ReportFieldIntelToDragonborn();

        std::vector<DMDirective> OnCombatTelemetrySample(double a_aerialDamage,
                                                         std::uint32_t a_flankStaggers,
                                                         std::uint32_t a_potionsBurned,
                                                         std::uint32_t a_ambushes);

        bool TryRecruitNpcCandidate(const FollowerCandidate& a_candidate,
                                    std::vector<DMDirective>& a_outDirectives);
        bool TryRecruitPlayer(std::string_view a_playerName,
                              FollowerRole a_role,
                              std::vector<DMDirective>& a_outDirectives);
        std::vector<DMDirective> EvaluateAutonomousRecruitment();
        void BindCompanionSlotRef(std::uint8_t a_slotIndex, std::uint32_t a_refFormId) noexcept;
        void AwardPlayerWorthiness(double a_delta, std::string_view a_reason);
        [[nodiscard]] std::optional<std::uint8_t> FindCompanionSlotByRef(
            std::uint32_t a_refFormId) const noexcept;

        std::vector<DMDirective> OnPlayerFriendlyFireHit();
        std::vector<DMDirective> OnCompanionDied(std::uint8_t a_slotIndex);
        std::vector<DMDirective> OnPlayerLethalHit();
        std::vector<DMDirective> OnPlayerRescued();
        std::vector<DMDirective> OnDragonbornFallenInBattle();
        std::vector<DMDirective> JumpToCampaignNode(std::uint32_t a_nodeIndex);
        void MarkAftermathCellApplied(std::uint32_t a_cellFormId, std::string_view a_dungeonName);
        bool ApplyGraphOverrides(const std::filesystem::path& a_path) noexcept;

        [[nodiscard]] ReconciliationPlan PreviewExistingSaveAdoption(
            const std::vector<VanillaQuestSnapshot>& a_snapshots) const;
        std::vector<DMDirective> AdoptExistingSave(
            double a_gameDaysPassed,
            std::string_view a_playerName,
            std::uint16_t a_playerLevel,
            const std::vector<VanillaQuestSnapshot>& a_snapshots,
            bool a_acceptPostAlduinEpilogue = false);
        std::vector<DMDirective> PrepareCleanUninstall();
        void RecordSilencedWordWallRef(std::uint32_t a_refFormId);
        [[nodiscard]] bool IsUninstallPrepared() const noexcept { return _uninstallPrepared; }
        [[nodiscard]] bool PreserveExistingPlayerShouts() const noexcept
        {
            return _preserveExistingPlayerShouts;
        }
        [[nodiscard]] SaveAdoptionKind AdoptionKind() const noexcept { return _adoptionKind; }

        [[nodiscard]] std::string RequestTavernRumor(std::string_view a_tavernHold);
        [[nodiscard]] std::pair<std::string, std::string> FormatRumorHudLines() const;
        [[nodiscard]] std::string FormatTrackersLedger() const;
        [[nodiscard]] std::string EnsureLatestBroadsheet();
        [[nodiscard]] std::string FormatBroadsheetBookMarkup();
        [[nodiscard]] std::string FormatLedgerBookMarkup() const;

        [[nodiscard]] std::uint32_t DragonbornRefFormId() const noexcept { return _dragonbornRefFormId; }
        void SetDragonbornRefFormId(std::uint32_t a_formId) noexcept { _dragonbornRefFormId = a_formId; }
        void SetDragonbornAppliedScaledLevel(std::uint16_t a_level) noexcept
        {
            _campaign.MutableDragonborn().appliedScaledLevel = a_level;
        }
        [[nodiscard]] std::uint32_t MirmulnirRefFormId() const noexcept { return _mirmulnirRefFormId; }
        void SetMirmulnirRefFormId(std::uint32_t a_formId) noexcept { _mirmulnirRefFormId = a_formId; }
        [[nodiscard]] std::uint32_t WordsSuppressedCount() const noexcept { return _wordsSuppressedCount; }
        [[nodiscard]] std::uint32_t SoulsRedirectedCount() const noexcept { return _soulsRedirectedCount; }

        [[nodiscard]] PersistentState ExportState() const;
        void ImportState(const PersistentState& a_state);

        [[nodiscard]] const WorldClock& Clock() const noexcept { return _clock; }
        [[nodiscard]] const CampaignDirector& Campaign() const noexcept { return _campaign; }
        [[nodiscard]] const PartyRosterManager& Roster() const noexcept { return _roster; }
        [[nodiscard]] const MortalityController& Mortality() const noexcept { return _mortality; }
        [[nodiscard]] const DiegeticIntel& Intel() const noexcept { return _intel; }
        [[nodiscard]] const DragonbornAgency& Agency() const noexcept { return _agency; }
        [[nodiscard]] std::uint16_t PlayerLevel() const noexcept { return _playerLevel; }

        void RecordDragonbornLoot(std::uint32_t a_gold,
                                  std::uint32_t a_bones,
                                  std::uint32_t a_scales,
                                  bool a_fromChest,
                                  std::string_view a_questItemName = {});
        void SyncDragonbornLiveGold(std::uint32_t a_liveGold) noexcept
        {
            _agency.SyncGoldCount(a_liveGold);
        }
        SidequestPollResult PollCompanySidequest(std::string_view a_questTitle,
                                                 std::optional<bool> a_playerVote = std::nullopt);

        void RecordHabitActivity(DailyRoutineActivity a_activity,
                                 std::uint32_t a_potionsBrewed,
                                 std::uint32_t a_poisonsBrewed,
                                 std::uint32_t a_meals,
                                 std::uint32_t a_fish,
                                 std::uint32_t a_gameHunted);
        [[nodiscard]] std::string SuggestNextPremierSidequest() const;
        void SetDragonbornGuild(GuildAllegiance a_guild) noexcept { _agency.SetGuildAllegiance(a_guild); }
        void SetDragonbornWarStance(CivilWarStance a_stance) noexcept { _agency.SetCivilWarStance(a_stance); }
        void SetDragonbornRoutineOverride(std::string_view a_override) { _agency.SetRoutineOverride(a_override); }

        void SetCampingRefs(std::uint32_t a_fireRefId, std::uint32_t a_bedrollRefId) noexcept
        {
            _campFireRefFormId = a_fireRefId;
            _campBedrollRefFormId = a_bedrollRefId;
        }
        [[nodiscard]] std::uint32_t CampFireRefFormId() const noexcept { return _campFireRefFormId; }
        [[nodiscard]] std::uint32_t CampBedrollRefFormId() const noexcept { return _campBedrollRefFormId; }
        void SetLastKnownMapMarkerRef(std::uint32_t a_markerRefId) noexcept
        {
            _lastKnownSighting.markerRefFormId = a_markerRefId;
        }
        [[nodiscard]] const LastKnownSightingState& LastKnownSighting() const noexcept
        {
            return _lastKnownSighting;
        }
        [[nodiscard]] const FollowerRewardState& FollowerRewards() const noexcept
        {
            return _agency.Rewards();
        }
        [[nodiscard]] bool CanOfferNeedProvision() const noexcept
        {
            return _config.enableFollowerRewards &&
                   _agency.CanOfferNeedProvision(_clock.State().gameDaysPassed);
        }
        void RecordNeedProvisionGiven(std::string_view a_itemLabel)
        {
            _agency.RecordNeedProvision(_clock.State().gameDaysPassed, a_itemLabel);
            _intel.AppendLedgerEntry(_clock.State().gameDaysPassed,
                                     _campaign.CurrentNode().hold,
                                     "Companion Provision",
                                     _campaign.Dragonborn().name + " shared " + std::string{a_itemLabel} + " with you.");
        }

    private:
        [[nodiscard]] std::string FormatLifeSummary() const;
        void RecordDiegeticSighting(std::string_view a_source,
                                    std::vector<DMDirective>* a_outDirectives = nullptr);
        void ProcessDirectivePostEffects(std::vector<DMDirective>& a_directives);

        RuntimeConfig _config{};
        WorldClock _clock{};
        CampaignDirector _campaign{};
        PartyRosterManager _roster{};
        MortalityController _mortality{};
        DiegeticIntel _intel{};
        DragonbornAgency _agency{};
        std::string _playerName{"Adventurer"};
        std::uint16_t _playerLevel{1};
        std::uint32_t _dragonbornRefFormId{0};
        std::uint32_t _mirmulnirRefFormId{0};
        std::uint32_t _wordsSuppressedCount{0};
        std::uint32_t _soulsRedirectedCount{0};
        std::uint32_t _lastAutoRecruitNodeIndex{0};
        double _watchtowerCompletedDay{0.0};
        std::uint32_t _campFireRefFormId{0u};
        std::uint32_t _campBedrollRefFormId{0u};
        std::uint32_t _milestoneAutosaveMask{0u};
        LastKnownSightingState _lastKnownSighting{};

        SaveAdoptionKind _adoptionKind{SaveAdoptionKind::FreshNewGame};
        bool _adoptedMidSave{false};
        bool _preserveExistingPlayerShouts{false};
        bool _uninstallPrepared{false};
        std::uint32_t _baselineNodeIndex{0};
        std::vector<VanillaQuestSnapshot> _baselineVanillaQuests;
        std::vector<std::uint32_t> _silencedWordWallRefIds;
    };
} // namespace TrueBlood::Core
