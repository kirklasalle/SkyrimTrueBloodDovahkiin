#pragma once

#include "Core/Config.hpp"
#include "Core/SimulationSeam.hpp"
#include "Core/Types.hpp"
#include "Core/WorldClock.hpp"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace TrueBlood::Core
{
    class CampaignDirector
    {
    public:
        CampaignDirector();

        void Reset(const RuntimeConfig& a_config);
        void ImportFromState(const PersistentState& a_state);
        void ExportToState(PersistentState& a_state) const;

        [[nodiscard]] const std::vector<CampaignNode>& Nodes() const noexcept { return _nodes; }
        [[nodiscard]] std::uint32_t CurrentNodeIndex() const noexcept { return _currentNodeIndex; }
        [[nodiscard]] const CampaignNode& CurrentNode() const noexcept;
        [[nodiscard]] const DragonbornState& Dragonborn() const noexcept { return _dragonborn; }
        [[nodiscard]] DragonbornState& MutableDragonborn() noexcept { return _dragonborn; }
        [[nodiscard]] const AlduinThreatState& AlduinThreat() const noexcept { return _alduinThreat; }

        [[nodiscard]] bool HelgenExited() const noexcept { return _helgenExited; }
        [[nodiscard]] bool WatchtowerTriggered() const noexcept { return _watchtowerTriggered; }
        [[nodiscard]] bool WatchtowerCompleted() const noexcept { return _watchtowerCompleted; }
        [[nodiscard]] bool WhiterunGateUnlocked() const noexcept { return _whiterunGateUnlocked; }
        [[nodiscard]] bool GreybeardThunderFired() const noexcept { return _greybeardThunderFired; }
        [[nodiscard]] bool CivilWarGateLifted() const noexcept { return _civilWarGateLifted; }
        [[nodiscard]] SimulationTier CurrentTier() const noexcept { return _seam.CurrentTier(); }
        [[nodiscard]] const SimulationSeamController& Seam() const noexcept { return _seam; }
        [[nodiscard]] const SeamDecision& LastSeamDecision() const noexcept
        {
            return _seam.LastDecision();
        }

        [[nodiscard]] bool IsInWatchtowerProspectWindow(const WorldClock& a_clock,
                                                        const RuntimeConfig& a_config) const noexcept;

        [[nodiscard]] SimulationTier EvaluateSimulationTier(double a_playerDistanceToDragonborn,
                                                            bool a_playerHasLineOfSight) noexcept;

        void OnHelgenExited(WorldClock& a_clock,
                            const RuntimeConfig& a_config,
                            std::vector<DMDirective>& a_outDirectives);

        /// Evaluates Macro progression, Watchtower prospect, convalescence recovery,
        /// rapid post-Watchtower Shout/armor ascent, and Asymmetric Hero Scaling.
        void EvaluateStep(WorldClock& a_clock,
                          const RuntimeConfig& a_config,
                          std::uint16_t a_playerLevel,
                          std::uint8_t a_activeFollowers,
                          double a_playerDistanceToDragonborn,
                          bool a_playerHasLineOfSight,
                          std::vector<DMDirective>& a_outDirectives);

        /// Handles Dragonborn absorption of a slain dragon soul (live or unclaimed report).
        void GrantDragonSoul(std::vector<DMDirective>& a_outDirectives);

        /// Triggers or resolves the live Western Watchtower Mirmulnir set-piece.
        void TriggerLiveWatchtowerNow(WorldClock& a_clock,
                                      const RuntimeConfig& a_config,
                                      std::vector<DMDirective>& a_outDirectives);
        void CompleteLiveWatchtower(WorldClock& a_clock,
                                    const RuntimeConfig& a_config,
                                    std::vector<DMDirective>& a_outDirectives);

        /// Handles Dragonborn dropping to 0 HP under HeroicRetreat vs HardcoreAlduinEscalation.
        void HandleDragonbornFall(const WorldClock& a_clock,
                                  const RuntimeConfig& a_config,
                                  std::uint8_t a_activeFollowers,
                                  std::vector<DMDirective>& a_outDirectives);

        /// Clears Alduin crisis at Sovngarde or advances Skuldafn Legend Ending / Earned Passage.
        bool LoadGraphOverridesFromJson(const std::filesystem::path& a_path) noexcept;

        void GrantEarnedSkuldafnPassage(std::vector<DMDirective>& a_outDirectives);
        void TriggerLegendEndingClimax(WorldClock& a_clock,
                                       const RuntimeConfig& a_config,
                                       std::vector<DMDirective>& a_outDirectives);
        void JumpToNodeForTest(std::uint32_t a_targetNodeIndex,
                               WorldClock& a_clock,
                               const RuntimeConfig& a_config,
                               std::vector<DMDirective>& a_outDirectives);

        /// Adopts an existing mid-campaign or post-Helgen save onto a_targetNodeIndex
        /// without retroactively clearing pre-mod dungeons or re-triggering past Watchtower.
        void AdoptMidSaveAtNode(std::uint32_t a_targetNodeIndex,
                                bool a_watchtowerDone,
                                bool a_whiterunGateOpen,
                                bool a_alduinDefeated,
                                WorldClock& a_clock,
                                const RuntimeConfig& a_config,
                                std::vector<DMDirective>& a_outDirectives);

        [[nodiscard]] ClimaxOutcome Climax() const noexcept { return _climaxOutcome; }
        [[nodiscard]] bool EarnedSkuldafnPassage() const noexcept { return _earnedSkuldafnPassage; }
        [[nodiscard]] bool LegendEndingTriggered() const noexcept { return _legendEndingTriggered; }
        [[nodiscard]] double SovngardeVictoryDay() const noexcept { return _sovngardeVictoryDay; }
        [[nodiscard]] const std::vector<std::uint32_t>& AppliedAftermathCellIds() const noexcept
        {
            return _appliedAftermathCellIds;
        }
        [[nodiscard]] bool IsAftermathCellApplied(std::uint32_t a_cellId) const noexcept;
        void MarkAftermathCellApplied(std::uint32_t a_cellId);

        [[nodiscard]] std::uint16_t ComputeAsymmetricDragonbornLevel(
            std::uint16_t a_playerLevel,
            const RuntimeConfig& a_config) const noexcept;

        [[nodiscard]] const std::vector<std::string>& ClearedAftermathKeys() const noexcept
        {
            return _clearedAftermathKeys;
        }

    private:
        void BuildDefaultGraph();
        void AdvanceToNextNode(WorldClock& a_clock,
                               const RuntimeConfig& a_config,
                               std::vector<DMDirective>& a_outDirectives,
                               double a_enteredDayOverride = -1.0);
        void SyncProgressionMilestones(double a_currentDay, std::vector<DMDirective>& a_outDirectives);
        void RecordAftermathKey(const std::string& a_key, std::vector<DMDirective>* a_outDirectives = nullptr);

        std::vector<CampaignNode> _nodes;
        std::uint32_t _currentNodeIndex{0};
        SimulationSeamController _seam{};
        PackageIntent _lastAppliedPackage{PackageIntent::None};
        std::uint32_t _lastAppliedLandmark{0};

        bool _helgenExited{false};
        bool _watchtowerTriggered{false};
        bool _watchtowerCompleted{false};
        bool _whiterunGateUnlocked{false};
        bool _greybeardThunderFired{false};
        bool _civilWarGateLifted{false};

        DragonbornState _dragonborn{};
        AlduinThreatState _alduinThreat{};
        std::vector<std::string> _clearedAftermathKeys;

        ClimaxOutcome _climaxOutcome{ClimaxOutcome::Undecided};
        bool _earnedSkuldafnPassage{false};
        bool _legendEndingTriggered{false};
        bool _climaxEmitted{false};
        bool _kynesgroveSoulGranted{false};
        double _sovngardeVictoryDay{0.0};
        std::vector<std::uint32_t> _appliedAftermathCellIds;
    };
} // namespace TrueBlood::Core
