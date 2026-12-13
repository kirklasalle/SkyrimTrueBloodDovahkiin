#pragma once

#include "Core/Config.hpp"
#include "Core/Types.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace TrueBlood::Core
{
    class PartyRosterManager
    {
    public:
        void Reset(const RuntimeConfig& a_config);
        void ApplyConfig(const RuntimeConfig& a_config) noexcept;
        void SetPlayerName(std::string_view a_playerName);
        void ImportFromState(const PersistentState& a_state);
        void ExportToState(PersistentState& a_state) const;

        /// Organic 0 -> 4 growth based on current Campaign Act & live Combat Telemetry.
        void SyncUnlockedSlotCapacity(const CampaignNode& a_node,
                                      bool a_watchtowerCompleted,
                                      const RuntimeConfig& a_config,
                                      std::vector<DMDirective>& a_outDirectives);

        void RecordCombatTelemetry(double a_aerialDamage,
                                   std::uint32_t a_flankStaggers,
                                   std::uint32_t a_potionsBurned,
                                   std::uint32_t a_ambushes,
                                   std::vector<DMDirective>& a_outDirectives);

        [[nodiscard]] FollowerRole DeterminePriorityRoleNeed() const noexcept;

        [[nodiscard]] double ComputeCandidateWorthiness(const FollowerCandidate& a_candidate,
                                                        FollowerRole a_priorityNeed) const noexcept;

        /// Attempts to fill an unlocked empty slot with the best candidate meeting threshold.
        bool TryRecruitCandidate(const FollowerCandidate& a_candidate,
                                 std::vector<DMDirective>& a_outDirectives);

        /// Evaluates player application for an open slot (or challenging a weaker slot if full).
        bool TryRecruitPlayer(std::string_view a_playerName,
                              FollowerRole a_role,
                              std::vector<DMDirective>& a_outDirectives);

        /// Autonomously recruits NPC rivals (Torbjorn, Astrid, Bror, Svenja) into unlocked open slots
        /// driven by live combat telemetry role priorities.
        bool EvaluateAutonomousNpcRecruitment(std::uint32_t a_vanguardBaseId,
                                              std::uint32_t a_rangedBaseId,
                                              std::uint32_t a_healerBaseId,
                                              std::vector<DMDirective>& a_outDirectives,
                                              std::uint32_t a_scoutBaseId = 0x000813u);

        void SetSlotActorFormId(std::uint8_t a_slotIndex, std::uint32_t a_refFormId) noexcept;
        [[nodiscard]] std::optional<std::uint8_t> FindSlotByActorFormId(
            std::uint32_t a_refFormId) const noexcept;
        [[nodiscard]] bool IsNpcCandidateDead(std::string_view a_name) const noexcept;

        void AddPlayerWorthiness(double a_delta, std::string_view a_reason);
        void MarkWatchtowerBattleWitnessed();
        void RecordFriendlyFireHit(const RuntimeConfig& a_config,
                                   std::vector<DMDirective>& a_outDirectives);

        /// Removes a dead NPC follower, reopening their slot and creating a role call.
        bool HandleCompanionDeath(std::uint8_t a_slotIndex,
                                  std::vector<DMDirective>& a_outDirectives);

        void ResetPlayerMembershipForLineage(std::string_view a_newPlayerName);

        [[nodiscard]] std::uint8_t MaxUnlockedSlots() const noexcept { return _maxUnlockedSlots; }
        [[nodiscard]] std::uint8_t ActiveFollowerCount() const noexcept;
        [[nodiscard]] std::uint8_t OpenSlotCount() const noexcept;
        [[nodiscard]] bool IsPlayerInRoster() const noexcept;
        [[nodiscard]] const std::array<FollowerSlot, 4>& Slots() const noexcept { return _slots; }
        [[nodiscard]] const CombatTelemetry& Telemetry() const noexcept { return _telemetry; }
        [[nodiscard]] double PlayerWorthiness() const noexcept { return _playerWorthinessScore; }
        [[nodiscard]] StandingRank PlayerStanding() const noexcept { return _playerStanding; }
        [[nodiscard]] bool BattleWitnessedWatchtower() const noexcept { return _playerBattleWitnessed; }
        [[nodiscard]] std::uint32_t FriendlyFireStrikes() const noexcept { return _friendlyFireStrikes; }

    private:
        void UpdatePlayerStanding() noexcept;
        [[nodiscard]] double MinimumScoreForSlotCount(std::uint8_t a_slotOrdinal) const noexcept;

        std::uint8_t _maxUnlockedSlots{0};
        std::array<FollowerSlot, 4> _slots{};
        CombatTelemetry _telemetry{};
        double _playerWorthinessScore{0.0};
        StandingRank _playerStanding{StandingRank::Outsider};
        std::uint32_t _friendlyFireStrikes{0};
        bool _playerBattleWitnessed{false};
        FollowerRole _playerPreferredRole{FollowerRole::Vanguard};
        std::string _playerName{"Adventurer"};
        std::vector<std::string> _fallenNpcCandidates{};
        std::array<double, 4> _slotMinimums{35.0, 45.0, 58.0, 70.0};
        double _aerialThreshold{180.0};
        std::uint32_t _flankThreshold{5};
        std::uint32_t _potionsThreshold{4};
        std::uint32_t _ambushThreshold{2};
    };
} // namespace TrueBlood::Core
