#include "Core/MortalityController.hpp"

#include <algorithm>

namespace TrueBlood::Core
{
    void MortalityController::Reset()
    {
        _healthState = PlayerHealthState::Healthy;
        _bleedoutRemainingSec = 0.0;
        _injuryEndDay = 0.0;
        _injuryStacks = 0;
        _hallOfTheFallen.clear();
    }

    void MortalityController::ImportFromState(const PersistentState& a_state)
    {
        _healthState = a_state.playerHealthState;
        _bleedoutRemainingSec = a_state.playerBleedoutRemainingSec;
        _injuryEndDay = a_state.playerInjuryEndDay;
        _injuryStacks = a_state.playerInjuryStacks;
        _hallOfTheFallen = a_state.hallOfTheFallen;
    }

    void MortalityController::ExportToState(PersistentState& a_state) const
    {
        a_state.playerHealthState = _healthState;
        a_state.playerBleedoutRemainingSec = _bleedoutRemainingSec;
        a_state.playerInjuryEndDay = _injuryEndDay;
        a_state.playerInjuryStacks = _injuryStacks;
        a_state.hallOfTheFallen = _hallOfTheFallen;
    }

    void MortalityController::OnPlayerLethalHit(const RuntimeConfig& a_config,
                                                std::vector<DMDirective>& a_outDirectives)
    {
        if (_healthState == PlayerHealthState::Bleedout || _healthState == PlayerHealthState::Dead)
        {
            return;
        }
        _healthState = PlayerHealthState::Bleedout;
        _bleedoutRemainingSec = std::max(3.0, a_config.playerBleedoutSeconds);

        a_outDirectives.push_back(DMDirective{
            .type = DirectiveType::EnterPlayerBleedout,
            .targetId = "PlayerBleedout",
            .detail = "Downed in combat! Hold on for rescue or perish.",
            .scalarValue = _bleedoutRemainingSec
        });
        a_outDirectives.push_back(DMDirective{
            .type = DirectiveType::NotifyPlayer,
            .targetId = "PlayerBleedout",
            .detail = "Downed in combat! Hold on for rescue or perish.",
            .scalarValue = _bleedoutRemainingSec
        });
    }

    void MortalityController::OnPlayerRescued(double a_currentDay,
                                              std::vector<DMDirective>& a_outDirectives)
    {
        if (_healthState != PlayerHealthState::Bleedout)
        {
            return;
        }
        _healthState = PlayerHealthState::WoundedRecovery;
        _bleedoutRemainingSec = 0.0;
        ++_injuryStacks;
        _injuryEndDay = a_currentDay + 1.5;

        a_outDirectives.push_back(DMDirective{
            .type = DirectiveType::ApplyPlayerTraumaDebuff,
            .targetId = "PlayerTrauma",
            .detail = "Pulled from the brink! Lingering battlefield trauma (-25 HP/Stamina).",
            .numericValue = _injuryStacks
        });
        a_outDirectives.push_back(DMDirective{
            .type = DirectiveType::NotifyPlayer,
            .targetId = "PlayerRescued",
            .detail = "Pulled from the brink! Lingering wound penalty applied.",
            .numericValue = _injuryStacks
        });
    }

    void MortalityController::TickBleedout(double a_elapsedRealSeconds,
                                           WorldClock& a_clock,
                                           const RuntimeConfig& a_config,
                                           std::string_view a_playerName,
                                           std::uint16_t a_playerLevel,
                                           StandingRank a_rank,
                                           std::string_view a_deathHold,
                                           std::string_view a_nodeId,
                                           std::vector<DMDirective>& a_outDirectives,
                                           bool a_allowLegendEnding)
    {
        if (_healthState != PlayerHealthState::Bleedout)
        {
            return;
        }

        _bleedoutRemainingSec -= std::max(0.0, a_elapsedRealSeconds);
        if (_bleedoutRemainingSec > 0.0)
        {
            return;
        }

        _bleedoutRemainingSec = 0.0;

        if (a_allowLegendEnding)
        {
            _hallOfTheFallen.push_back(FallenCharacterRecord{
                .characterName = std::string{a_playerName},
                .deathHold = std::string{a_deathHold},
                .campaignNodeId = std::string{a_nodeId},
                .diedOnDay = a_clock.State().gameDaysPassed,
                .levelAtDeath = a_playerLevel,
                .rankAtDeath = a_rank
            });
            _healthState = PlayerHealthState::Healthy;
            _injuryStacks = 0;
            _injuryEndDay = 0.0;
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::TriggerLegendEnding,
                .targetId = std::string{a_playerName},
                .detail = std::string{a_playerName} +
                          " fell holding the Skuldafn gate -- and awakens in Sovngarde in spirit!"
            });
            return;
        }

        if (a_config.mortalityMode == MortalityMode::Standard)
        {
            _healthState = PlayerHealthState::Dead;
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::ExecutePlayerTrueDeath,
                .targetId = "PlayerTrueDeath",
                .detail = "Bled out. Mortal death triggered (Standard mode)."
            });
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::NotifyPlayer,
                .targetId = "PlayerTrueDeath",
                .detail = "Bled out. Mortal death triggered (Standard mode)."
            });
            return;
        }

        // Lineage Mode: preserve world timeline, record Hall of the Fallen, advance clock, reset player
        _hallOfTheFallen.push_back(FallenCharacterRecord{
            .characterName = std::string{a_playerName},
            .deathHold = std::string{a_deathHold},
            .campaignNodeId = std::string{a_nodeId},
            .diedOnDay = a_clock.State().gameDaysPassed,
            .levelAtDeath = a_playerLevel,
            .rankAtDeath = a_rank
        });

        a_clock.AdvanceByDays(a_config.lineageClockAdvanceDays);
        _healthState = PlayerHealthState::Healthy;
        _injuryStacks = 0;
        _injuryEndDay = 0.0;

        a_outDirectives.push_back(DMDirective{
            .type = DirectiveType::TriggerLineageReset,
            .targetId = std::string{a_playerName},
            .detail = "Lineage Mode: memorial logged; timeline advanced while new recruit enters.",
            .scalarValue = a_config.lineageClockAdvanceDays
        });
    }

    void MortalityController::RefreshInjuryRecovery(double a_currentDay,
                                                    std::vector<DMDirective>& a_outDirectives) noexcept
    {
        if (_healthState == PlayerHealthState::WoundedRecovery && a_currentDay >= _injuryEndDay)
        {
            _healthState = PlayerHealthState::Healthy;
            _injuryStacks = 0;
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::ClearPlayerTraumaDebuff,
                .targetId = "PlayerHealed",
                .detail = "Battlefield trauma has healed."
            });
        }
    }

    void MortalityController::ResetTransientStateForUninstall() noexcept
    {
        _healthState = PlayerHealthState::Healthy;
        _bleedoutRemainingSec = 0.0;
        _injuryEndDay = 0.0;
        _injuryStacks = 0;
    }
} // namespace TrueBlood::Core
