#include "Core/CampaignDirector.hpp"
#include "Core/DungeonAftermath.hpp"
#include "Core/JsonLite.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace TrueBlood::Core
{
    namespace
    {
        [[nodiscard]] std::uint16_t ActLevelFloor(CampaignAct a_act,
                                                  const RuntimeConfig& a_config) noexcept
        {
            switch (a_act)
            {
            case CampaignAct::Act2_Ascent:
                return a_config.actLevelFloors[1];
            case CampaignAct::Act3_Climax:
            case CampaignAct::Epilogue_Victory:
                return a_config.actLevelFloors[2];
            default:
                return a_config.actLevelFloors[0];
            }
        }

        [[nodiscard]] std::uint16_t ActLevelCeiling(CampaignAct a_act,
                                                    const RuntimeConfig& a_config) noexcept
        {
            switch (a_act)
            {
            case CampaignAct::Act2_Ascent:
                return a_config.actLevelCeilings[1];
            case CampaignAct::Act3_Climax:
            case CampaignAct::Epilogue_Victory:
                return a_config.actLevelCeilings[2];
            default:
                return a_config.actLevelCeilings[0];
            }
        }

        [[nodiscard]] CampaignAct ParseCampaignAct(std::string_view a_act,
                                                   CampaignAct a_fallback) noexcept
        {
            if (a_act == "Prologue")
            {
                return CampaignAct::Prologue;
            }
            if (a_act == "Act1_Awakening")
            {
                return CampaignAct::Act1_Awakening;
            }
            if (a_act == "Act2_Ascent")
            {
                return CampaignAct::Act2_Ascent;
            }
            if (a_act == "Act3_Climax")
            {
                return CampaignAct::Act3_Climax;
            }
            if (a_act == "Epilogue_Victory")
            {
                return CampaignAct::Epilogue_Victory;
            }
            return a_fallback;
        }
    } // namespace

    CampaignDirector::CampaignDirector()
    {
        BuildDefaultGraph();
    }

    void CampaignDirector::BuildDefaultGraph()
    {
        _nodes = {
            {"HelgenExit", CampaignAct::Prologue, "Falkreath", 0.0, 0.0, 0, "helgen_tracks", 0x00017780u, 18350.4f, -79481.0f, 9204.4f, true, true},
            {"Riverwood", CampaignAct::Act1_Awakening, "Whiterun", 0.45, 0.25, 0, "riverwood_rumor", 0x000162A4u, 21941.0f, -44792.4f, -140.0f, false, false},
            {"BleakFallsBarrow", CampaignAct::Act1_Awakening, "Whiterun", 0.70, 0.0, 0, "barrow_cleared", 0x00016232u, 1482.5f, -41162.3f, 5726.5f, false, false},
            {"WhiterunGate", CampaignAct::Act1_Awakening, "Whiterun", 0.55, 0.35, 0, "dragonsreach_briefing", 0x00072879u, 18312.8f, -10665.5f, -4590.2f, false, false},
            {"WesternWatchtower", CampaignAct::Act1_Awakening, "Whiterun", 0.40, 1.0, 0, "mirmulnir_bones", 0x000DB889u, 1659.8f, -14699.4f, -4832.1f, false, false},
            {"HighHrothgar", CampaignAct::Act2_Ascent, "Whiterun", 1.20, 1.50, 2, "greybeard_thunder", 0x00016352u, 52070.8f, -36267.1f, 22569.3f, false, false},
            {"Ustengrav", CampaignAct::Act2_Ascent, "Hjaalmarch", 1.30, 0.50, 2, "ustengrav_horn", 0x0001621Fu, -23079.8f, 88176.7f, -13778.2f, false, false},
            {"Kynesgrove", CampaignAct::Act2_Ascent, "Eastmarch", 1.10, 1.00, 3, "sahloknir_mound", 0x000177A1u, 134946.9f, 11395.2f, -12199.9f, false, false},
            {"ThalmorEmbassy", CampaignAct::Act2_Ascent, "Haafingar", 1.40, 1.00, 3, "embassy_alert", 0x0001635Eu, -74344.2f, 96470.0f, -11512.0f, false, false},
            {"RiftenRatway", CampaignAct::Act2_Ascent, "The Rift", 1.50, 0.75, 4, "esbern_vault", 0x00096A46u, 173136.9f, -90911.7f, 11102.4f, false, false},
            {"SkyHavenTemple", CampaignAct::Act3_Climax, "The Reach", 1.60, 2.00, 4, "alduins_wall", 0x0001626Cu, -132336.8f, 6655.9f, -7162.8f, false, false},
            {"ThroatOfTheWorld", CampaignAct::Act3_Climax, "Whiterun", 1.10, 1.25, 4, "dragonrend_duel", 0x000162C4u, 56368.2f, -48511.4f, 36378.6f, false, false},
            {"DragonsreachTrap", CampaignAct::Act3_Climax, "Whiterun", 1.00, 1.00, 4, "odahviing_bound", 0x00072879u, 18312.8f, -10665.5f, -4590.2f, false, false},
            {"Skuldafn", CampaignAct::Act3_Climax, "Eastmarch", 0.65, 0.0, 4, "skuldafn_portal", 0x000177A1u, 134946.9f, 11395.2f, -12199.9f, false, false},
            {"Sovngarde", CampaignAct::Epilogue_Victory, "Sovngarde", 0.45, 0.0, 4, "alduin_vanquished", 0x000162C4u, 56368.2f, -48511.4f, 36378.6f, false, false}
        };
    }

    void CampaignDirector::Reset(const RuntimeConfig& a_config)
    {
        BuildDefaultGraph();
        _currentNodeIndex = 0;
        _seam.Reset(SimulationTier::Macro);
        _lastAppliedPackage = PackageIntent::None;
        _lastAppliedLandmark = 0;
        _helgenExited = false;
        _watchtowerTriggered = false;
        _watchtowerCompleted = false;
        _whiterunGateUnlocked = false;
        _greybeardThunderFired = false;
        _civilWarGateLifted = false;

        _dragonborn = DragonbornState{};
        _dragonborn.name = a_config.dragonbornName;
        _dragonborn.level = a_config.dragonbornInitialLevel;
        _dragonborn.appliedScaledLevel = a_config.dragonbornInitialLevel;
        _dragonborn.honorScore = a_config.temperamentHonor * 100.0;
        _dragonborn.ruthlessnessScore = a_config.temperamentRuthlessness * 100.0;
        _dragonborn.status = DragonbornStatus::ActiveMarch;

        _alduinThreat = AlduinThreatState{};
        _clearedAftermathKeys.clear();
        _climaxOutcome = ClimaxOutcome::Undecided;
        _earnedSkuldafnPassage = false;
        _legendEndingTriggered = false;
        _climaxEmitted = false;
        _kynesgroveSoulGranted = false;
        _sovngardeVictoryDay = 0.0;
        _appliedAftermathCellIds.clear();
    }

    void CampaignDirector::ImportFromState(const PersistentState& a_state)
    {
        if (_nodes.size() != 15u)
        {
            BuildDefaultGraph();
        }
        else
        {
            for (auto& node : _nodes)
            {
                node.visited = false;
                node.cleared = false;
            }
        }
        _currentNodeIndex =
            std::min<std::uint32_t>(a_state.currentNodeIndex, static_cast<std::uint32_t>(_nodes.size() - 1));
        for (std::uint32_t i = 0; i <= _currentNodeIndex && i < _nodes.size(); ++i)
        {
            _nodes[i].visited = true;
            if (i < _currentNodeIndex)
            {
                _nodes[i].cleared = true;
            }
        }
        _seam.Reset(a_state.simulationTier);
        _lastAppliedPackage = PackageIntent::None;
        _lastAppliedLandmark = 0;
        _helgenExited = a_state.helgenExited;
        _watchtowerTriggered = a_state.watchtowerTriggered;
        _watchtowerCompleted = a_state.watchtowerCompleted;
        _whiterunGateUnlocked = a_state.whiterunGateUnlocked;
        _greybeardThunderFired = a_state.greybeardThunderFired;
        _civilWarGateLifted = a_state.civilWarGateLifted;
        _dragonborn = a_state.dragonborn;
        _alduinThreat = a_state.alduinThreat;
        _clearedAftermathKeys = a_state.clearedAftermathKeys;
        _climaxOutcome = a_state.climaxOutcome;
        _earnedSkuldafnPassage = a_state.earnedSkuldafnPassage;
        _legendEndingTriggered = a_state.legendEndingTriggered;
        _climaxEmitted = (_climaxOutcome != ClimaxOutcome::Undecided);
        _kynesgroveSoulGranted = (_currentNodeIndex >= 7);
        _sovngardeVictoryDay = a_state.sovngardeVictoryDay;
        _appliedAftermathCellIds = a_state.appliedAftermathCellIds;
    }

    void CampaignDirector::ExportToState(PersistentState& a_state) const
    {
        a_state.currentNodeIndex = _currentNodeIndex;
        a_state.simulationTier = _seam.CurrentTier();
        a_state.helgenExited = _helgenExited;
        a_state.watchtowerTriggered = _watchtowerTriggered;
        a_state.watchtowerCompleted = _watchtowerCompleted;
        a_state.whiterunGateUnlocked = _whiterunGateUnlocked;
        a_state.greybeardThunderFired = _greybeardThunderFired;
        a_state.civilWarGateLifted = _civilWarGateLifted;
        a_state.dragonborn = _dragonborn;
        a_state.alduinThreat = _alduinThreat;
        a_state.clearedAftermathKeys = _clearedAftermathKeys;
        a_state.climaxOutcome = _climaxOutcome;
        a_state.earnedSkuldafnPassage = _earnedSkuldafnPassage;
        a_state.legendEndingTriggered = _legendEndingTriggered;
        a_state.sovngardeVictoryDay = _sovngardeVictoryDay;
        a_state.appliedAftermathCellIds = _appliedAftermathCellIds;
    }

    const CampaignNode& CampaignDirector::CurrentNode() const noexcept
    {
        return _nodes[_currentNodeIndex];
    }

    bool CampaignDirector::IsInWatchtowerProspectWindow(const WorldClock& a_clock,
                                                        const RuntimeConfig& a_config) const noexcept
    {
        if (!_helgenExited || _watchtowerCompleted)
        {
            return false;
        }
        const double days = a_clock.DaysSinceHelgen();
        return days >= a_config.watchtowerWindowStartDays && days <= a_config.watchtowerWindowEndDays;
    }

    SimulationTier CampaignDirector::EvaluateSimulationTier(double a_playerDistanceToDragonborn,
                                                            bool a_playerHasLineOfSight) noexcept
    {
        const auto nextIdx = (_currentNodeIndex + 1 < _nodes.size()) ? (_currentNodeIndex + 1)
                                                                     : _currentNodeIndex;
        const auto decision = _seam.Evaluate(a_playerDistanceToDragonborn,
                                             a_playerHasLineOfSight,
                                             _dragonborn.status,
                                             _currentNodeIndex,
                                             nextIdx,
                                             _nodes[_currentNodeIndex].landmarkMarkerFormId,
                                             _nodes[nextIdx].landmarkMarkerFormId);
        return decision.tier;
    }

    void CampaignDirector::OnHelgenExited(WorldClock& a_clock,
                                          const RuntimeConfig& a_config,
                                          std::vector<DMDirective>& a_outDirectives)
    {
        if (_helgenExited)
        {
            return;
        }
        _helgenExited = true;
        a_clock.MarkHelgenExited(a_clock.State().gameDaysPassed);
        RecordAftermathKey("helgen_tracks");

        a_outDirectives.push_back(DMDirective{
            .type = DirectiveType::SuppressPlayerMainQuest,
            .targetId = "MQ102",
            .detail = "Helgen exited: player Main Quest decoupled; Dragonborn rumor trail active."
        });

        a_outDirectives.push_back(DMDirective{
            .type = DirectiveType::GiveStarterBooks,
            .targetId = "Player",
            .detail = "Delivered The Dovahkiin Dispatch & The Tracker's Ledger."
        });

        // Advance Dragonborn immediately toward Riverwood on Day 0 so the rumor trail is live.
        if (_currentNodeIndex == 0 && _nodes.size() > 1)
        {
            AdvanceToNextNode(a_clock, a_config, a_outDirectives);
        }

        a_outDirectives.push_back(DMDirective{
            .type = DirectiveType::SpawnOrSyncDragonborn,
            .targetId = CurrentNode().id,
            .detail = "Ensure physical Nord Dragonborn placed at " + CurrentNode().id,
            .numericValue = CurrentNode().landmarkMarkerFormId
        });
    }

    void CampaignDirector::EvaluateStep(WorldClock& a_clock,
                                        const RuntimeConfig& a_config,
                                        std::uint16_t a_playerLevel,
                                        std::uint8_t a_activeFollowers,
                                        double a_playerDistanceToDragonborn,
                                        bool a_playerHasLineOfSight,
                                        std::vector<DMDirective>& a_outDirectives)
    {
        if (!_helgenExited)
        {
            return;
        }

        const auto nextIdx = (_currentNodeIndex + 1 < _nodes.size()) ? (_currentNodeIndex + 1)
                                                                     : _currentNodeIndex;
        const auto decision = _seam.Evaluate(a_playerDistanceToDragonborn,
                                             a_playerHasLineOfSight,
                                             _dragonborn.status,
                                             _currentNodeIndex,
                                             nextIdx,
                                             _nodes[_currentNodeIndex].landmarkMarkerFormId,
                                             _nodes[nextIdx].landmarkMarkerFormId);

        auto emitPackageIfChanged = [&](const SeamDecision& a_dec)
        {
            if (a_dec.desiredPackage != PackageIntent::None &&
                (a_dec.desiredPackage != _lastAppliedPackage ||
                 a_dec.targetLandmarkFormId != _lastAppliedLandmark))
            {
                _lastAppliedPackage = a_dec.desiredPackage;
                _lastAppliedLandmark = a_dec.targetLandmarkFormId;
                a_outDirectives.push_back(DMDirective{
                    .type = DirectiveType::ApplyNativePackage,
                    .targetId = _nodes[a_dec.targetNodeIndex].id,
                    .detail = "Native AI package -> " + std::string{ToString(a_dec.desiredPackage)} +
                              " (" + _nodes[a_dec.targetNodeIndex].id + ")",
                    .numericValue = a_dec.targetLandmarkFormId,
                    .scalarValue = static_cast<double>(a_dec.desiredPackage)
                });
            }
        };

        // Convalescence recovery completion
        if (_dragonborn.status == DragonbornStatus::WoundedConvalescing)
        {
            if (a_clock.State().gameDaysPassed >= _dragonborn.convalescenceEndDay)
            {
                _dragonborn.status = DragonbornStatus::ActiveMarch;
                a_outDirectives.push_back(DMDirective{
                    .type = DirectiveType::NotifyPlayer,
                    .targetId = _dragonborn.name,
                    .detail = _dragonborn.name + " has recovered from battle wounds and resumed the march."
                });
            }
            else
            {
                emitPackageIfChanged(decision);
                return;
            }
        }

        // Asymmetric hero power scaling (always kept fresh)
        const auto targetLevel = ComputeAsymmetricDragonbornLevel(a_playerLevel, a_config);
        if (targetLevel != _dragonborn.level)
        {
            _dragonborn.level = targetLevel;
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::ApplyAsymmetricLevel,
                .targetId = _dragonborn.name,
                .detail = "Asymmetric Hero Scaling updated",
                .numericValue = targetLevel
            });
        }

        if (_currentNodeIndex + 1 >= _nodes.size())
        {
            _nodes[_currentNodeIndex].cleared = true;
            _dragonborn.status = DragonbornStatus::CampaignComplete;
            SyncProgressionMilestones(a_clock.State().gameDaysPassed, a_outDirectives);
            emitPackageIfChanged(decision);
            return;
        }

        // Never teleport/advance Macro nodes while the player is inside Micro or SeamHandoff bubbles
        if (decision.tier != SimulationTier::Macro)
        {
            emitPackageIfChanged(decision);
            return;
        }

        // Respect Elastic Act-gate rest holds
        if (a_clock.IsHoldingAtActGate(a_config.pacingMode))
        {
            _dragonborn.status = DragonbornStatus::RestingAtHold;
            const auto holdDec = _seam.RefreshPackageIntent(
                _dragonborn.status,
                _currentNodeIndex,
                nextIdx,
                _nodes[_currentNodeIndex].landmarkMarkerFormId,
                _nodes[nextIdx].landmarkMarkerFormId);
            emitPackageIfChanged(holdDec);
            return;
        }

        _dragonborn.status = DragonbornStatus::ActiveMarch;

        auto computeRequiredTravelDays = [&](std::uint32_t a_nextIdx) noexcept -> double {
            const auto& nextNode = _nodes[a_nextIdx];
            if (!_watchtowerCompleted && nextNode.id == "WesternWatchtower")
            {
                return nextNode.travelDays;
            }
            if (_watchtowerCompleted)
            {
                const double mult = std::max(0.5, a_config.postWatchtowerSpeedMultiplier);
                const double partyPenalty =
                    (a_activeFollowers < nextNode.recommendedParty) ? 1.25 : 1.0;
                return (nextNode.travelDays * partyPenalty) / mult;
            }
            return nextNode.travelDays;
        };

        if (a_config.pacingMode == PacingMode::Strict)
        {
            // Strict mode advances proportionally across multiple nodes on multi-day waits
            while (_currentNodeIndex + 1 < _nodes.size())
            {
                const double reqDays = computeRequiredTravelDays(_currentNodeIndex + 1);
                if (a_clock.DaysAtCurrentNode() < reqDays)
                {
                    break;
                }
                const double stepDay = a_clock.State().nodeEnteredDay + reqDays;
                AdvanceToNextNode(a_clock, a_config, a_outDirectives, stepDay);
            }
        }
        else
        {
            const auto& nextNode = _nodes[_currentNodeIndex + 1];
            const double requiredTravelDays = computeRequiredTravelDays(_currentNodeIndex + 1);

            // Keep Watchtower prospect accessible inside the Day 2..4 window in Elastic mode
            if (!_watchtowerCompleted && nextNode.id == "WesternWatchtower" &&
                a_clock.DaysSinceHelgen() < a_config.watchtowerWindowStartDays)
            {
                emitPackageIfChanged(decision);
                return;
            }

            if (a_clock.DaysAtCurrentNode() >= requiredTravelDays)
            {
                AdvanceToNextNode(a_clock, a_config, a_outDirectives);
            }
        }

        const auto finalNext = (_currentNodeIndex + 1 < _nodes.size()) ? (_currentNodeIndex + 1)
                                                                       : _currentNodeIndex;
        const auto finalDec = _seam.RefreshPackageIntent(
            _dragonborn.status,
            _currentNodeIndex,
            finalNext,
            _nodes[_currentNodeIndex].landmarkMarkerFormId,
            _nodes[finalNext].landmarkMarkerFormId);
        emitPackageIfChanged(finalDec);
    }

    void CampaignDirector::AdvanceToNextNode(WorldClock& a_clock,
                                             const RuntimeConfig& a_config,
                                             std::vector<DMDirective>& a_outDirectives,
                                             double a_enteredDayOverride)
    {
        if (_currentNodeIndex + 1 >= _nodes.size())
        {
            return;
        }

        auto& leaving = _nodes[_currentNodeIndex];
        leaving.cleared = true;
        RecordAftermathKey(leaving.aftermathKey, &a_outDirectives);

        ++_currentNodeIndex;
        auto& arriving = _nodes[_currentNodeIndex];
        arriving.visited = true;
        if (a_enteredDayOverride >= 0.0)
        {
            a_clock.MarkNodeEnteredAt(a_enteredDayOverride);
        }
        else
        {
            a_clock.MarkNodeEntered(a_clock.State().gameDaysPassed);
        }

        // Apply Elastic Act-gate rest hold if configured on the node
        if (arriving.restHoldDays > 0.0)
        {
            a_clock.ApplyRestHold(arriving.restHoldDays, a_config.pacingMode);
        }

        SyncProgressionMilestones(a_clock.State().gameDaysPassed, a_outDirectives);

        a_outDirectives.push_back(DMDirective{
            .type = DirectiveType::SyncCampaignNode,
            .targetId = arriving.id,
            .detail = "Dragonborn arrived at " + arriving.id + " (" + arriving.hold + ")",
            .numericValue = arriving.landmarkMarkerFormId,
            .scalarValue = static_cast<double>(_currentNodeIndex)
        });

        a_outDirectives.push_back(DMDirective{
            .type = DirectiveType::DispatchCourierBrief,
            .targetId = arriving.hold,
            .detail = "Movement dispatch: " + arriving.id
        });
    }

    void CampaignDirector::SyncProgressionMilestones(double a_currentDay,
                                                     std::vector<DMDirective>& a_outDirectives)
    {
        const auto& node = CurrentNode();

        if (node.id == "WhiterunGate" && !_whiterunGateUnlocked)
        {
            _whiterunGateUnlocked = true;
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::UnlockWhiterunGate,
                .targetId = "DialogueWhiterunGuardGateStop",
                .detail = "Whiterun gates opened as Dragonborn enters Dragonsreach."
            });
        }

        if (node.id == "WesternWatchtower" && !_watchtowerTriggered)
        {
            _watchtowerTriggered = true;
            if (!_whiterunGateUnlocked)
            {
                _whiterunGateUnlocked = true;
                a_outDirectives.push_back(DMDirective{
                    .type = DirectiveType::UnlockWhiterunGate,
                    .targetId = "DialogueWhiterunGuardGateStop",
                    .detail = "Whiterun gates unlocked for Western Watchtower muster."
                });
            }
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::TriggerWatchtowerEvent,
                .targetId = "WesternWatchtower",
                .detail = "Battle of the Western Watchtower live: Mirmulnir engages!",
                .numericValue = 0x000DB889u
            });
        }

        if (_currentNodeIndex >= 5 && !_watchtowerCompleted)
        {
            // Watchtower resolved -> awaken Dragonborn and unlock rapid post-Watchtower ascent
            _watchtowerCompleted = true;
            _civilWarGateLifted = true;
            _greybeardThunderFired = true;
            GrantDragonSoul(a_outDirectives);
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::EnableWorldDragonsAndCivilWar,
                .targetId = "CW03",
                .detail = "Mirmulnir slain: Skyrim dragon spawns enabled & Balgruuf CW gate lifted."
            });
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::PlayGreybeardThunder,
                .targetId = "HighHrothgar",
                .detail = "The Greybeards summon the Dovahkiin from High Hrothgar!"
            });
        }

        // Rapid post-Watchtower Shout & Armor Tier progression
        if (_currentNodeIndex >= 5 && _dragonborn.armorTier < ArmorTier::SteelPlate)
        {
            _dragonborn.armorTier = ArmorTier::SteelPlate;
            _dragonborn.GrantShout(ShoutId::WhirlwindSprint);
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::UpgradeDragonbornGear,
                .targetId = std::string{ToString(_dragonborn.armorTier)},
                .detail = "Upgraded to Steel Plate Vanguard kit"
            });
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::UnlockDragonbornShout,
                .targetId = std::string{ToString(ShoutId::WhirlwindSprint)},
                .detail = "Learned Whirlwind Sprint"
            });
        }
        if (_currentNodeIndex >= 7 && !_kynesgroveSoulGranted)
        {
            _kynesgroveSoulGranted = true;
            GrantDragonSoul(a_outDirectives);
        }
        if (_currentNodeIndex >= 7 && !_dragonborn.HasShout(ShoutId::FireBreath))
        {
            _dragonborn.GrantShout(ShoutId::FireBreath);
            _dragonborn.GrantShout(ShoutId::BecomeEthereal);
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::UnlockDragonbornShout,
                .targetId = std::string{ToString(ShoutId::FireBreath)},
                .detail = "Unlocked Fire Breath & Become Ethereal"
            });
        }
        if (_currentNodeIndex >= 10 && _dragonborn.armorTier < ArmorTier::NordicCarved)
        {
            _dragonborn.armorTier = ArmorTier::NordicCarved;
            _dragonborn.GrantShout(ShoutId::ClearSkies);
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::UpgradeDragonbornGear,
                .targetId = std::string{ToString(_dragonborn.armorTier)},
                .detail = "Upgraded to Nordic Carved Warlord armor"
            });
        }
        if (_currentNodeIndex >= 11 && !_dragonborn.HasShout(ShoutId::Dragonrend))
        {
            _dragonborn.GrantShout(ShoutId::Dragonrend);
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::UnlockDragonbornShout,
                .targetId = std::string{ToString(ShoutId::Dragonrend)},
                .detail = "Mastered Dragonrend at the Throat of the World"
            });
        }
        if (_currentNodeIndex >= 12 && _dragonborn.armorTier < ArmorTier::Dragonbone)
        {
            _dragonborn.armorTier = ArmorTier::Dragonbone;
            _dragonborn.GrantShout(ShoutId::CallDragon);
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::UpgradeDragonbornGear,
                .targetId = std::string{ToString(_dragonborn.armorTier)},
                .detail = "Forged Dragonbone Dovahkiin Armor & learned Call Dragon"
            });
        }
        if (node.id == "Sovngarde")
        {
            _nodes[_currentNodeIndex].cleared = true;
            RecordAftermathKey(node.aftermathKey, &a_outDirectives);
            _dragonborn.status = DragonbornStatus::CampaignComplete;
            _alduinThreat.worldCrisisActive = false;
            _alduinThreat.threatPercent = 0.0;
            if (_sovngardeVictoryDay <= 0.0)
            {
                _sovngardeVictoryDay = a_currentDay;
            }
            if (_legendEndingTriggered)
            {
                _climaxOutcome = ClimaxOutcome::LegendEnding;
            }
            else if (_earnedSkuldafnPassage)
            {
                _climaxOutcome = ClimaxOutcome::EarnedPassage;
            }
            else
            {
                _climaxOutcome = ClimaxOutcome::StandaloneVictory;
            }
            if (!_climaxEmitted)
            {
                _climaxEmitted = true;
                a_outDirectives.push_back(DMDirective{
                    .type = DirectiveType::CompleteCampaignClimax,
                    .targetId = std::string{ToString(_climaxOutcome)},
                    .detail = "Alduin the World-Eater vanquished in Sovngarde (" +
                              std::string{ToString(_climaxOutcome)} + ")!",
                    .numericValue = static_cast<std::uint32_t>(_climaxOutcome),
                    .scalarValue = _sovngardeVictoryDay
                });
            }
        }
    }

    void CampaignDirector::GrantDragonSoul(std::vector<DMDirective>& a_outDirectives)
    {
        ++_dragonborn.dragonSoulsStored;
        if (!_dragonborn.HasShout(ShoutId::UnrelentingForce))
        {
            _dragonborn.GrantShout(ShoutId::UnrelentingForce);
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::UnlockDragonbornShout,
                .targetId = std::string{ToString(ShoutId::UnrelentingForce)},
                .detail = _dragonborn.name + " absorbed a dragon soul and unlocked Unrelenting Force!"
            });
            return;
        }
        if (!_dragonborn.HasShout(ShoutId::FireBreath))
        {
            _dragonborn.GrantShout(ShoutId::FireBreath);
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::UnlockDragonbornShout,
                .targetId = std::string{ToString(ShoutId::FireBreath)},
                .detail = _dragonborn.name + " absorbed a dragon soul and unlocked Fire Breath!"
            });
            return;
        }
        if (!_dragonborn.HasShout(ShoutId::BecomeEthereal))
        {
            _dragonborn.GrantShout(ShoutId::BecomeEthereal);
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::UnlockDragonbornShout,
                .targetId = std::string{ToString(ShoutId::BecomeEthereal)},
                .detail = _dragonborn.name + " absorbed a dragon soul and unlocked Become Ethereal!"
            });
        }
    }

    void CampaignDirector::TriggerLiveWatchtowerNow(WorldClock& a_clock,
                                                    const RuntimeConfig& a_config,
                                                    std::vector<DMDirective>& a_outDirectives)
    {
        if (!_helgenExited)
        {
            OnHelgenExited(a_clock, a_config, a_outDirectives);
        }
        if (_watchtowerCompleted)
        {
            return;
        }
        while (_currentNodeIndex < 4 && _currentNodeIndex + 1 < _nodes.size())
        {
            _nodes[_currentNodeIndex].cleared = true;
            RecordAftermathKey(_nodes[_currentNodeIndex].aftermathKey);
            ++_currentNodeIndex;
            _nodes[_currentNodeIndex].visited = true;
        }
        a_clock.MarkNodeEntered(a_clock.State().gameDaysPassed);
        _dragonborn.status = DragonbornStatus::InCombat;

        SyncProgressionMilestones(a_clock.State().gameDaysPassed, a_outDirectives);

        a_outDirectives.push_back(DMDirective{
            .type = DirectiveType::SpawnOrSyncDragonborn,
            .targetId = CurrentNode().id,
            .detail = "Ensure Nord Dragonborn positioned at Western Watchtower",
            .numericValue = CurrentNode().landmarkMarkerFormId
        });
        a_outDirectives.push_back(DMDirective{
            .type = DirectiveType::DispatchCourierBrief,
            .targetId = CurrentNode().hold,
            .detail = "Urgent Watchtower dragon sighting!"
        });
    }

    void CampaignDirector::CompleteLiveWatchtower(WorldClock& a_clock,
                                                  const RuntimeConfig& a_config,
                                                  std::vector<DMDirective>& a_outDirectives)
    {
        if (_watchtowerCompleted)
        {
            return;
        }
        _watchtowerTriggered = true;
        _whiterunGateUnlocked = true;
        if (_currentNodeIndex < 5 && _nodes.size() > 5)
        {
            for (std::uint32_t i = _currentNodeIndex; i < 5; ++i)
            {
                _nodes[i].cleared = true;
                RecordAftermathKey(_nodes[i].aftermathKey);
            }
            _currentNodeIndex = 5;
            _nodes[5].visited = true;
            a_clock.MarkNodeEntered(a_clock.State().gameDaysPassed);
            if (_nodes[5].restHoldDays > 0.0)
            {
                a_clock.ApplyRestHold(_nodes[5].restHoldDays, a_config.pacingMode);
            }
        }
        _dragonborn.status = DragonbornStatus::ActiveMarch;
        SyncProgressionMilestones(a_clock.State().gameDaysPassed, a_outDirectives);
        a_outDirectives.push_back(DMDirective{
            .type = DirectiveType::SyncCampaignNode,
            .targetId = CurrentNode().id,
            .detail = "Watchtower resolved; ascending toward High Hrothgar",
            .numericValue = CurrentNode().landmarkMarkerFormId,
            .scalarValue = static_cast<double>(_currentNodeIndex)
        });
        a_outDirectives.push_back(DMDirective{
            .type = DirectiveType::DispatchCourierBrief,
            .targetId = CurrentNode().hold,
            .detail = "Mirmulnir slain at Western Watchtower!"
        });
    }

    void CampaignDirector::HandleDragonbornFall(const WorldClock& a_clock,
                                                const RuntimeConfig& a_config,
                                                std::uint8_t a_activeFollowers,
                                                std::vector<DMDirective>& a_outDirectives)
    {
        ++_dragonborn.timesFallen;

        if (a_config.vulnerabilityMode == VulnerabilityMode::HeroicRetreat)
        {
            // Default: Heroic Retreat / Wounded Recovery (2-4 days at nearest Hold inn)
            const double extraPenalty = (a_activeFollowers == 0) ? 1.0 : 0.0;
            const double recoveryDays = std::clamp(a_config.dragonbornRecoveryDays + extraPenalty, 2.0, 4.0);
            _dragonborn.status = DragonbornStatus::WoundedConvalescing;
            _dragonborn.convalescenceEndDay = a_clock.State().gameDaysPassed + recoveryDays;

            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::ExecuteHeroicRetreat,
                .targetId = CurrentNode().hold,
                .detail = _dragonborn.name + " overwhelmed in battle; executing Heroic Retreat to " +
                          CurrentNode().hold + " for wounded convalescence.",
                .numericValue = CurrentNode().landmarkMarkerFormId,
                .scalarValue = recoveryDays
            });
        }
        else
        {
            // Optional Hardcore Twist: Alduin's threat escalates drastically!
            ++_alduinThreat.escalationEvents;
            const double spike = (a_activeFollowers == 0) ? 25.0 : 18.0;
            _alduinThreat.threatPercent = std::min(100.0, _alduinThreat.threatPercent + spike);
            _alduinThreat.ambushCadenceMultiplier = 1.0 + (_alduinThreat.threatPercent / 50.0);
            if (_alduinThreat.threatPercent >= 80.0)
            {
                _alduinThreat.worldCrisisActive = true;
            }

            // Still retreats briefly so Skyrim never soft-locks, but shorter and deadlier
            _dragonborn.status = DragonbornStatus::WoundedConvalescing;
            _dragonborn.convalescenceEndDay = a_clock.State().gameDaysPassed + 2.0;

            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::EscalateAlduinThreat,
                .targetId = CurrentNode().hold,
                .detail = "HARDCORE ESCALATION: " + _dragonborn.name +
                          " fell without sufficient shield-support! Alduin's threat surged.",
                .scalarValue = _alduinThreat.threatPercent
            });
        }

        a_outDirectives.push_back(DMDirective{
            .type = DirectiveType::DispatchCourierBrief,
            .targetId = CurrentNode().hold,
            .detail = "Urgent casualty/retreat dispatch"
        });
    }

    std::uint16_t CampaignDirector::ComputeAsymmetricDragonbornLevel(
        std::uint16_t a_playerLevel,
        const RuntimeConfig& a_config) const noexcept
    {
        const auto act = CurrentNode().act;
        const auto floorLvl = std::max<std::uint16_t>(a_config.dragonbornInitialLevel, ActLevelFloor(act, a_config));
        const auto ceilLvl = std::max<std::uint16_t>(floorLvl, ActLevelCeiling(act, a_config));
        const auto scaled = static_cast<std::uint16_t>(
            std::max<std::int32_t>(floorLvl, static_cast<std::int32_t>(a_playerLevel) + a_config.asymmetricLevelOffset));
        return std::clamp(scaled, floorLvl, ceilLvl);
    }

    void CampaignDirector::RecordAftermathKey(const std::string& a_key,
                                              std::vector<DMDirective>* a_outDirectives)
    {
        if (a_key.empty())
        {
            return;
        }
        if (std::find(_clearedAftermathKeys.begin(), _clearedAftermathKeys.end(), a_key) ==
            _clearedAftermathKeys.end())
        {
            _clearedAftermathKeys.push_back(a_key);
            if (a_outDirectives && DungeonAftermathRegistry::IsAftermathKeyDungeon(a_key))
            {
                a_outDirectives->push_back(DMDirective{
                    .type = DirectiveType::ApplyDungeonAftermath,
                    .targetId = a_key,
                    .detail = "Dungeon cleared by Dragonborn company: " + a_key
                });
            }
        }
    }

    bool CampaignDirector::LoadGraphOverridesFromJson(const std::filesystem::path& a_path) noexcept
    {
        try
        {
            JsonValue root;
            if (!LoadJsonFile(a_path, root) || !root.IsObject())
            {
                return false;
            }
            const auto* nodesArr = root.Find("nodes");
            if (!nodesArr || !nodesArr->AsArray())
            {
                return false;
            }

            bool updatedAny = false;
            for (const auto& entry : *nodesArr->AsArray())
            {
                if (!entry.IsObject())
                {
                    continue;
                }
                const auto* idVal = entry.Find("id");
                if (!idVal || !idVal->IsString())
                {
                    continue;
                }
                const auto nodeId = idVal->AsString();
                for (auto& node : _nodes)
                {
                    if (node.id != nodeId)
                    {
                        continue;
                    }
                    if (const auto* actVal = entry.Find("act"); actVal && actVal->IsString())
                    {
                        node.act = ParseCampaignAct(actVal->AsString(), node.act);
                    }
                    if (const auto* holdVal = entry.Find("hold"); holdVal && holdVal->IsString())
                    {
                        const auto h = holdVal->AsString();
                        if (!h.empty())
                        {
                            node.hold = h;
                        }
                    }
                    if (const auto* td = entry.Find("travelDays"); td && td->IsNumber() && std::isfinite(td->AsDouble()))
                    {
                        node.travelDays = std::max(0.0, td->AsDouble());
                    }
                    if (const auto* rhd = entry.Find("restHoldDays"); rhd && rhd->IsNumber() && std::isfinite(rhd->AsDouble()))
                    {
                        node.restHoldDays = std::max(0.0, rhd->AsDouble());
                    }
                    if (const auto* rp = entry.Find("recommendedParty"); rp && rp->IsNumber())
                    {
                        node.recommendedParty =
                            static_cast<std::uint8_t>(std::clamp<std::int64_t>(rp->AsInt(node.recommendedParty), 0, 4));
                    }
                    if (const auto* ak = entry.Find("aftermathKey"); ak && ak->IsString())
                    {
                        node.aftermathKey = ak->AsString();
                    }
                    if (const auto* lm = entry.Find("landmarkMarkerFormId"); lm && lm->IsString())
                    {
                        const auto hex = lm->AsString();
                        if (!hex.empty())
                        {
                            char* endPtr = nullptr;
                            const unsigned long parsedId = std::strtoul(hex.c_str(), &endPtr, 0);
                            if (endPtr != hex.c_str() && parsedId != 0ul)
                            {
                                node.landmarkMarkerFormId = static_cast<std::uint32_t>(parsedId);
                            }
                        }
                    }
                    if (const auto* pos = entry.Find("worldPos"); pos && pos->AsArray() && pos->AsArray()->size() == 3u)
                    {
                        const auto& arr = *pos->AsArray();
                        if (arr[0].IsNumber() && arr[1].IsNumber() && arr[2].IsNumber() &&
                            std::isfinite(arr[0].AsDouble()) &&
                            std::isfinite(arr[1].AsDouble()) &&
                            std::isfinite(arr[2].AsDouble()))
                        {
                            node.worldX = static_cast<float>(arr[0].AsDouble());
                            node.worldY = static_cast<float>(arr[1].AsDouble());
                            node.worldZ = static_cast<float>(arr[2].AsDouble());
                        }
                    }
                    updatedAny = true;
                    break;
                }
            }
            return updatedAny;
        }
        catch (...)
        {
            return false;
        }
    }

    void CampaignDirector::GrantEarnedSkuldafnPassage(std::vector<DMDirective>& a_outDirectives)
    {
        if (_earnedSkuldafnPassage)
        {
            return;
        }
        _earnedSkuldafnPassage = true;
        a_outDirectives.push_back(DMDirective{
            .type = DirectiveType::GrantSkuldafnPassage,
            .targetId = "Skuldafn",
            .detail = "Earned Passage: " + _dragonborn.name +
                      " beckons you to ride Odahviing into Skuldafn together!"
        });
    }

    void CampaignDirector::TriggerLegendEndingClimax(WorldClock& a_clock,
                                                     const RuntimeConfig& a_config,
                                                     std::vector<DMDirective>& a_outDirectives)
    {
        _legendEndingTriggered = true;
        _earnedSkuldafnPassage = true;
        _climaxOutcome = ClimaxOutcome::LegendEnding;
        const auto sovIdx = static_cast<std::uint32_t>(_nodes.size() - 1);
        while (_currentNodeIndex < sovIdx)
        {
            AdvanceToNextNode(a_clock, a_config, a_outDirectives);
        }
        SyncProgressionMilestones(a_clock.State().gameDaysPassed, a_outDirectives);
    }

    void CampaignDirector::JumpToNodeForTest(std::uint32_t a_targetNodeIndex,
                                             WorldClock& a_clock,
                                             const RuntimeConfig& a_config,
                                             std::vector<DMDirective>& a_outDirectives)
    {
        if (!_helgenExited)
        {
            OnHelgenExited(a_clock, a_config, a_outDirectives);
        }
        const auto bounded = std::min<std::uint32_t>(
            a_targetNodeIndex, static_cast<std::uint32_t>(_nodes.size() - 1));
        while (_currentNodeIndex < bounded)
        {
            AdvanceToNextNode(a_clock, a_config, a_outDirectives);
        }
        SyncProgressionMilestones(a_clock.State().gameDaysPassed, a_outDirectives);
    }

    bool CampaignDirector::IsAftermathCellApplied(std::uint32_t a_cellId) const noexcept
    {
        return a_cellId != 0u &&
               std::find(_appliedAftermathCellIds.begin(), _appliedAftermathCellIds.end(), a_cellId) !=
                   _appliedAftermathCellIds.end();
    }

    void CampaignDirector::MarkAftermathCellApplied(std::uint32_t a_cellId)
    {
        if (a_cellId != 0u && !IsAftermathCellApplied(a_cellId))
        {
            _appliedAftermathCellIds.push_back(a_cellId);
        }
    }

    void CampaignDirector::AdoptMidSaveAtNode(std::uint32_t a_targetNodeIndex,
                                              bool a_watchtowerDone,
                                              bool a_whiterunGateOpen,
                                              bool a_alduinDefeated,
                                              WorldClock& a_clock,
                                              const RuntimeConfig& a_config,
                                              std::vector<DMDirective>& a_outDirectives)
    {
        const double nowDay = a_clock.State().gameDaysPassed;
        _helgenExited = true;
        // Anchor Watchtower window to nowDay on Pre-Watchtower adoption so older saves
        // still get the full Day +2..+4 Western Watchtower prospect window.
        a_clock.MarkHelgenExited(a_watchtowerDone ? std::max(0.0, nowDay - 1.0) : nowDay);
        a_clock.MarkNodeEntered(nowDay);

        const auto bounded = std::min<std::uint32_t>(
            a_targetNodeIndex, static_cast<std::uint32_t>(_nodes.size() - 1));

        for (std::uint32_t i = 0; i <= bounded; ++i)
        {
            _nodes[i].visited = true;
            if (i < bounded)
            {
                _nodes[i].cleared = true;
                // Intentionally do NOT add pre-mod cleared aftermath keys here so
                // dungeons the player already cleared in vanilla stay as they left them.
            }
        }
        _currentNodeIndex = bounded;

        _whiterunGateUnlocked = a_whiterunGateOpen || bounded >= 3u;
        _watchtowerTriggered = a_watchtowerDone || bounded >= 4u;
        _watchtowerCompleted = a_watchtowerDone || bounded >= 5u;
        _greybeardThunderFired = _watchtowerCompleted;
        _civilWarGateLifted = _watchtowerCompleted;

        // Silently match Dragonborn gear & Shouts to the adopted milestone
        _dragonborn.level = ComputeAsymmetricDragonbornLevel(
            static_cast<std::uint16_t>(std::max(1, static_cast<int>(bounded) * 3)),
            a_config);
        _dragonborn.appliedScaledLevel = _dragonborn.level;
        if (bounded >= 5u)
        {
            _dragonborn.armorTier = ArmorTier::SteelPlate;
            _dragonborn.GrantShout(ShoutId::UnrelentingForce);
            _dragonborn.GrantShout(ShoutId::WhirlwindSprint);
            _dragonborn.dragonSoulsStored = std::max<std::uint32_t>(_dragonborn.dragonSoulsStored, 1u);
        }
        if (bounded >= 7u)
        {
            _dragonborn.GrantShout(ShoutId::FireBreath);
            _dragonborn.GrantShout(ShoutId::BecomeEthereal);
            _dragonborn.dragonSoulsStored = std::max<std::uint32_t>(_dragonborn.dragonSoulsStored, 2u);
        }
        if (bounded >= 10u)
        {
            _dragonborn.armorTier = ArmorTier::NordicCarved;
            _dragonborn.GrantShout(ShoutId::ClearSkies);
        }
        if (bounded >= 11u)
        {
            _dragonborn.GrantShout(ShoutId::Dragonrend);
        }
        if (bounded >= 12u)
        {
            _dragonborn.armorTier = ArmorTier::Dragonbone;
            _dragonborn.GrantShout(ShoutId::CallDragon);
        }

        if (a_alduinDefeated)
        {
            _nodes[bounded].cleared = true;
            _dragonborn.status = DragonbornStatus::CampaignComplete;
            _climaxOutcome = ClimaxOutcome::StandaloneVictory;
            _climaxEmitted = true;
            _sovngardeVictoryDay = nowDay;
        }
        else
        {
            _dragonborn.status = DragonbornStatus::ActiveMarch;
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::GiveStarterBooks,
                .targetId = "Player",
                .detail = "Delivered The Dovahkiin Dispatch & The Tracker's Ledger."
            });
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::SpawnOrSyncDragonborn,
                .targetId = CurrentNode().id,
                .detail = "Adopt mid-save: place Nord Dragonborn at " + CurrentNode().id,
                .numericValue = CurrentNode().landmarkMarkerFormId
            });
        }
    }
} // namespace TrueBlood::Core
