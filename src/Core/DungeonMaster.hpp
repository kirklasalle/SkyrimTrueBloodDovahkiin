#pragma once

#include "Core/CampaignDirector.hpp"
#include "Core/Config.hpp"
#include "Core/DiegeticIntel.hpp"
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
                                      bool a_playerHasLineOfSight);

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
        [[nodiscard]] std::uint16_t PlayerLevel() const noexcept { return _playerLevel; }

    private:
        void ProcessDirectivePostEffects(std::vector<DMDirective>& a_directives);

        RuntimeConfig _config{};
        WorldClock _clock{};
        CampaignDirector _campaign{};
        PartyRosterManager _roster{};
        MortalityController _mortality{};
        DiegeticIntel _intel{};
        std::string _playerName{"Adventurer"};
        std::uint16_t _playerLevel{1};
        std::uint32_t _dragonbornRefFormId{0};
        std::uint32_t _mirmulnirRefFormId{0};
        std::uint32_t _wordsSuppressedCount{0};
        std::uint32_t _soulsRedirectedCount{0};
        std::uint32_t _lastAutoRecruitNodeIndex{0};

        SaveAdoptionKind _adoptionKind{SaveAdoptionKind::FreshNewGame};
        bool _adoptedMidSave{false};
        bool _preserveExistingPlayerShouts{false};
        bool _uninstallPrepared{false};
        std::uint32_t _baselineNodeIndex{0};
        std::vector<VanillaQuestSnapshot> _baselineVanillaQuests;
        std::vector<std::uint32_t> _silencedWordWallRefIds;
    };
} // namespace TrueBlood::Core
