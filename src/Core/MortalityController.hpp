#pragma once

#include "Core/Config.hpp"
#include "Core/Types.hpp"
#include "Core/WorldClock.hpp"

#include <string>
#include <vector>

namespace TrueBlood::Core
{
    class MortalityController
    {
    public:
        void Reset();
        void ImportFromState(const PersistentState& a_state);
        void ExportToState(PersistentState& a_state) const;

        /// Stage 1: Lethal hit interception drops player into Follower Bleedout.
        void OnPlayerLethalHit(const RuntimeConfig& a_config,
                               std::vector<DMDirective>& a_outDirectives);

        /// Stabilized by Dragonborn or squadmate before timer expires; applies trauma penalty.
        void OnPlayerRescued(double a_currentDay, std::vector<DMDirective>& a_outDirectives);

        /// Advances bleedout timer (in seconds); resolves Stage 2 (Standard vs. Lineage vs. Legend Ending) on expiry.
        void TickBleedout(double a_elapsedRealSeconds,
                          WorldClock& a_clock,
                          const RuntimeConfig& a_config,
                          std::string_view a_playerName,
                          std::uint16_t a_playerLevel,
                          StandingRank a_rank,
                          std::string_view a_deathHold,
                          std::string_view a_nodeId,
                          std::vector<DMDirective>& a_outDirectives,
                          bool a_allowLegendEnding = false);

        void RefreshInjuryRecovery(double a_currentDay,
                                   std::vector<DMDirective>& a_outDirectives) noexcept;
        void ResetTransientStateForUninstall() noexcept;

        [[nodiscard]] PlayerHealthState HealthState() const noexcept { return _healthState; }
        [[nodiscard]] double BleedoutRemainingSeconds() const noexcept { return _bleedoutRemainingSec; }
        [[nodiscard]] std::uint32_t InjuryStacks() const noexcept { return _injuryStacks; }
        [[nodiscard]] const std::vector<FallenCharacterRecord>& HallOfTheFallen() const noexcept
        {
            return _hallOfTheFallen;
        }

    private:
        PlayerHealthState _healthState{PlayerHealthState::Healthy};
        double _bleedoutRemainingSec{0.0};
        double _injuryEndDay{0.0};
        std::uint32_t _injuryStacks{0};
        std::vector<FallenCharacterRecord> _hallOfTheFallen;
    };
} // namespace TrueBlood::Core
