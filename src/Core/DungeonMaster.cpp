#include "Core/DungeonMaster.hpp"

namespace TrueBlood::Core
{
    void DungeonMaster::Reset(const RuntimeConfig& a_config)
    {
        _config = a_config;
        _clock.Reset(0.0);
        _campaign.Reset(_config);
        _roster.Reset(_config);
        _mortality.Reset();
        _intel.Reset();
        _agency.Reset();
        _playerName = "Adventurer";
        _playerLevel = 1;
        _dragonbornRefFormId = 0;
        _mirmulnirRefFormId = 0;
        _wordsSuppressedCount = 0;
        _soulsRedirectedCount = 0;
        _lastAutoRecruitNodeIndex = 0;
        _watchtowerCompletedDay = 0.0;
        _campFireRefFormId = 0u;
        _campBedrollRefFormId = 0u;
        _milestoneAutosaveMask = 0u;
        _lastKnownSighting = LastKnownSightingState{};
        _adoptionKind = SaveAdoptionKind::FreshNewGame;
        _adoptedMidSave = false;
        _preserveExistingPlayerShouts = false;
        _uninstallPrepared = false;
        _baselineNodeIndex = 0;
        _baselineVanillaQuests.clear();
        _silencedWordWallRefIds.clear();
    }

    std::vector<DMDirective> DungeonMaster::OnHelgenExited(double a_gameDaysPassed,
                                                             std::string_view a_playerName,
                                                             std::uint16_t a_playerLevel)
    {
        _playerName = std::string{a_playerName};
        _roster.SetPlayerName(a_playerName);
        _playerLevel = a_playerLevel;
        _clock.SyncGameDays(a_gameDaysPassed);

        std::vector<DMDirective> directives;
        _campaign.OnHelgenExited(_clock, _config, directives);
        ProcessDirectivePostEffects(directives);
        return directives;
    }

    std::vector<DMDirective> DungeonMaster::Tick(double a_gameDaysPassed,
                                                   double a_elapsedRealSeconds,
                                                   std::uint16_t a_playerLevel,
                                                   double a_playerDistanceToDragonborn,
                                                   bool a_playerHasLineOfSight,
                                                   double a_gameHour)
    {
        _playerLevel = a_playerLevel;
        if (!_config.enabled || _uninstallPrepared)
        {
            return {};
        }

        _clock.SyncGameDays(a_gameDaysPassed);

        std::vector<DMDirective> directives;
        _mortality.RefreshInjuryRecovery(_clock.State().gameDaysPassed, directives);

        if (_mortality.HealthState() == PlayerHealthState::Bleedout)
        {
            const bool allowLegendEnding =
                (_campaign.CurrentNode().id == "Skuldafn") && _roster.IsPlayerInRoster();
            _mortality.TickBleedout(a_elapsedRealSeconds,
                                    _clock,
                                    _config,
                                    _playerName,
                                    _playerLevel,
                                    _roster.PlayerStanding(),
                                    _campaign.CurrentNode().hold,
                                    _campaign.CurrentNode().id,
                                    directives,
                                    allowLegendEnding);
        }

        _campaign.EvaluateStep(_clock,
                               _config,
                               _playerLevel,
                               _roster.ActiveFollowerCount(),
                               a_playerDistanceToDragonborn,
                               a_playerHasLineOfSight,
                               directives);

        _roster.SyncUnlockedSlotCapacity(_campaign.CurrentNode(),
                                         _campaign.WatchtowerCompleted(),
                                         _config,
                                         directives);

        if (_campaign.CurrentNodeIndex() >= 12 &&
            !_campaign.EarnedSkuldafnPassage() &&
            _roster.IsPlayerInRoster() &&
            (_roster.PlayerStanding() == StandingRank::Lieutenant ||
             _roster.PlayerWorthiness() >= 85.0))
        {
            _campaign.GrantEarnedSkuldafnPassage(directives);
            _intel.AppendLedgerEntry(_clock.State().gameDaysPassed,
                                     _campaign.CurrentNode().hold,
                                     "Earned Passage",
                                     "Authorized to ride Odahviing into Skuldafn beside " +
                                         _campaign.Dragonborn().name + ".");
        }

        std::string completedQuest;
        std::uint32_t completedRewardGold = 0u;
        if (_agency.CompleteFinishedSidequestIfDue(
                _clock.State().gameDaysPassed, completedQuest, completedRewardGold))
        {
            _intel.AppendLedgerEntry(
                _clock.State().gameDaysPassed,
                _campaign.CurrentNode().hold,
                "Sidequest Complete",
                _campaign.Dragonborn().name + " finished '" + completedQuest + "' (+" +
                    std::to_string(completedRewardGold) + " Septims).");
        }

        _agency.UpdateFactionAndWarPrep(
            _campaign.CurrentNode(),
            _campaign.Dragonborn(),
            _campaign.AlduinThreat(),
            _config,
            _roster.ActiveFollowerCount());

        (void)_agency.EvaluateDailyRoutine(
            a_gameHour,
            _clock.State().gameDaysPassed,
            _campaign.CurrentNode(),
            _campaign.Dragonborn(),
            _campaign.AlduinThreat(),
            _config);

        const auto goldSpend = _agency.EvaluateStrategy(_clock.State().gameDaysPassed,
                                                        _campaign.CurrentNode(),
                                                        _campaign.Dragonborn(),
                                                        _roster.Telemetry(),
                                                        _roster,
                                                        _campaign.AlduinThreat());
        if (goldSpend.executed)
        {
            directives.push_back(DMDirective{
                .type = DirectiveType::SpendDragonbornGold,
                .targetId = _campaign.CurrentNode().hold,
                .detail = goldSpend.purpose,
                .numericValue = goldSpend.goldSpent,
                .scalarValue = static_cast<double>(goldSpend.potionsToAdd)
            });
            _intel.AppendLedgerEntry(_clock.State().gameDaysPassed,
                                     _campaign.CurrentNode().hold,
                                     "Dragonborn Provisions",
                                     goldSpend.purpose + " (" + std::to_string(goldSpend.goldSpent) + " Septims)");
        }

        const bool postWatchtowerGraceElapsed =
            !_campaign.WatchtowerCompleted() ||
            (_clock.State().gameDaysPassed - _watchtowerCompletedDay) >= 0.35;

        if (_campaign.WatchtowerCompleted() &&
            postWatchtowerGraceElapsed &&
            _campaign.CurrentNodeIndex() > _lastAutoRecruitNodeIndex)
        {
            const bool reserveWatchtowerSeat =
                _roster.BattleWitnessedWatchtower() &&
                !_roster.IsPlayerInRoster() &&
                _campaign.CurrentNodeIndex() <= 8;
            const std::uint8_t minOpenFloor = reserveWatchtowerSeat ? 1 : 0;
            if (_roster.OpenSlotCount() > minOpenFloor)
            {
                if (_roster.EvaluateAutonomousNpcRecruitment(
                        _config.candidateVanguardLocalId,
                        _config.candidateRangedLocalId,
                        _config.candidateHealerLocalId,
                        directives,
                        _config.candidateScoutLocalId))
                {
                    _lastAutoRecruitNodeIndex = _campaign.CurrentNodeIndex();
                }
            }
        }

        // Follower service-duration & main-plot artifact rewards
        const auto rewardGrants = _agency.EvaluateFollowerRewards(
            _clock.State().gameDaysPassed,
            _campaign.CurrentNodeIndex(),
            _campaign.CurrentNode(),
            _campaign.WatchtowerCompleted(),
            _campaign.Climax() != ClimaxOutcome::Undecided,
            _roster,
            _config);
        for (const auto& grant : rewardGrants)
        {
            directives.push_back(DMDirective{
                .type = DirectiveType::GrantFollowerReward,
                .targetId = grant.rewardId,
                .detail = grant.hudMessage,
                .numericValue = grant.itemFormId,
                .scalarValue = static_cast<double>(grant.quantity)});
            _intel.AppendLedgerEntry(_clock.State().gameDaysPassed,
                                     _campaign.CurrentNode().hold,
                                     "Companion Reward",
                                     grant.title);
        }

        // Dragonborn-only perimeter notices
        const auto& activeNode = _campaign.CurrentNode();
        if (activeNode.id == "Ustengrav" && (_milestoneAutosaveMask & 0x100u) == 0u)
        {
            _milestoneAutosaveMask |= 0x100u;
            directives.push_back(DMDirective{
                .type = DirectiveType::NotifyPlayer,
                .targetId = "UstengravPerimeter",
                .detail = "Ustengrav inner sanctum is Dragonborn-only; followers hold the perimeter."});
        }
        else if (activeNode.id == "ThalmorEmbassy" && (_milestoneAutosaveMask & 0x200u) == 0u)
        {
            _milestoneAutosaveMask |= 0x200u;
            directives.push_back(DMDirective{
                .type = DirectiveType::NotifyPlayer,
                .targetId = "EmbassyPerimeter",
                .detail = "Hrolfrik infiltrates the Thalmor Embassy alone; the company holds outside."});
        }
        else if (activeNode.id == "Skuldafn" &&
                 !_campaign.EarnedSkuldafnPassage() &&
                 (_milestoneAutosaveMask & 0x400u) == 0u)
        {
            _milestoneAutosaveMask |= 0x400u;
            directives.push_back(DMDirective{
                .type = DirectiveType::NotifyPlayer,
                .targetId = "SkuldafnLocked",
                .detail = "Skuldafn passage requires Lieutenant standing (85+ worthiness) in the shield-company."});
        }

        // Strategic milestone autosaves (at most one per tick)
        if (_config.enableMilestoneAutosaves)
        {
            auto tryAutosave = [&](std::uint32_t a_bit, std::string_view a_key) -> bool {
                if ((_milestoneAutosaveMask & a_bit) != 0u)
                {
                    return false;
                }
                _milestoneAutosaveMask |= a_bit;
                directives.push_back(DMDirective{
                    .type = DirectiveType::RequestMilestoneAutosave,
                    .targetId = std::string{a_key},
                    .detail = "Strategic autosave: TrueBlood_" + std::string{a_key}});
                return true;
            };

            if (_campaign.WatchtowerCompleted() && tryAutosave(0x01u, "Watchtower")) {}
            else if (activeNode.id == "HighHrothgar" && tryAutosave(0x02u, "HighHrothgar")) {}
            else if (activeNode.id == "Ustengrav" && tryAutosave(0x04u, "Ustengrav")) {}
            else if (activeNode.id == "Kynesgrove" && tryAutosave(0x08u, "Kynesgrove")) {}
            else if (activeNode.id == "ThalmorEmbassy" && tryAutosave(0x10u, "ThalmorEmbassy")) {}
            else if (activeNode.id == "ThroatOfTheWorld" && tryAutosave(0x20u, "ThroatOfTheWorld")) {}
            else if (activeNode.id == "Skuldafn" && tryAutosave(0x40u, "Skuldafn")) {}
            else if (_campaign.Climax() != ClimaxOutcome::Undecided && tryAutosave(0x80u, "Sovngarde")) {}
        }

        // Diegetic Last-Known-Sighting Map Marker (direct visual sighting)
        if (_config.enableLastKnownMapMarker &&
            a_playerHasLineOfSight &&
            a_playerDistanceToDragonborn <= 2600.0)
        {
            const bool needVisualPin =
                !_lastKnownSighting.known ||
                _lastKnownSighting.source != "Direct Sighting" ||
                (_clock.State().gameDaysPassed - _lastKnownSighting.gameDay) >= 0.04;
            if (needVisualPin)
            {
                RecordDiegeticSighting("Direct Sighting", &directives);
            }
        }

        ProcessDirectivePostEffects(directives);
        return directives;
    }

    std::vector<DMDirective> DungeonMaster::TriggerWatchtowerLive()
    {
        std::vector<DMDirective> directives;
        _campaign.TriggerLiveWatchtowerNow(_clock, _config, directives);
        ProcessDirectivePostEffects(directives);
        return directives;
    }

    std::vector<DMDirective> DungeonMaster::OnWatchtowerParticipated()
    {
        _roster.MarkWatchtowerBattleWitnessed();
        std::vector<DMDirective> directives;
        directives.push_back(DMDirective{
            .type = DirectiveType::NotifyPlayer,
            .targetId = "WatchtowerWitnessed",
            .detail = _campaign.Dragonborn().name + " witnessed you standing firm against Mirmulnir!"
        });
        return directives;
    }

    std::vector<DMDirective> DungeonMaster::OnMirmulnirSlain(bool a_dragonbornPresent)
    {
        std::vector<DMDirective> directives;
        if (a_dragonbornPresent)
        {
            ++_soulsRedirectedCount;
            _roster.AddPlayerWorthiness(18.0, "Stood at the fall of Mirmulnir");
            directives.push_back(DMDirective{
                .type = DirectiveType::RedirectDragonSoulVfx,
                .targetId = "Mirmulnir",
                .detail = _campaign.Dragonborn().name + " absorbed Mirmulnir's soul at the Western Watchtower!"
            });
        }
        _campaign.CompleteLiveWatchtower(_clock, _config, directives);
        _watchtowerCompletedDay = _clock.State().gameDaysPassed;
        _roster.SyncUnlockedSlotCapacity(_campaign.CurrentNode(),
                                         _campaign.WatchtowerCompleted(),
                                         _config,
                                         directives);
        ProcessDirectivePostEffects(directives);
        return directives;
    }

    std::vector<DMDirective> DungeonMaster::OnDragonSlain(bool a_dragonbornPresent,
                                                            std::string_view a_hold,
                                                            std::string_view a_dragonName)
    {
        std::vector<DMDirective> directives;
        if (a_dragonbornPresent)
        {
            ++_soulsRedirectedCount;
            _campaign.GrantDragonSoul(directives);
            _roster.AddPlayerWorthiness(12.0, "Fought dragon alongside Dragonborn");
            directives.push_back(DMDirective{
                .type = DirectiveType::RedirectDragonSoulVfx,
                .targetId = std::string{a_dragonName},
                .detail = _campaign.Dragonborn().name + " claimed the fallen dragon's soul."
            });
        }
        else
        {
            _intel.RecordUnclaimedDragon(a_hold, a_dragonName, _clock.State().gameDaysPassed);
            directives.push_back(DMDirective{
                .type = DirectiveType::NotifyPlayer,
                .targetId = std::string{a_dragonName},
                .detail = "Dragon corpse remains intact; report its location to the Dragonborn."
            });
        }
        return directives;
    }

    std::vector<DMDirective> DungeonMaster::OnWordWallSuppressed(std::string_view a_wordName,
                                                                   std::string_view a_location,
                                                                   std::string_view a_hold)
    {
        ++_wordsSuppressedCount;
        const std::string locLabel = a_location.empty() ? "Ancient Word Wall" : std::string{a_location};
        _intel.RecordWordWallSighting(locLabel, a_hold, _clock.State().gameDaysPassed);
        std::string msg = "Ancient runes ('";
        msg += a_wordName.empty() ? "Unknown Word" : std::string{a_wordName};
        msg += "') stir silently -- you are mortal, not Dovahkiin. Charted in Tracker's Ledger.";
        return {DMDirective{
            .type = DirectiveType::NotifyPlayer,
            .targetId = locLabel,
            .detail = std::move(msg)
        }};
    }

    std::vector<DMDirective> DungeonMaster::OnWordWallDiscovered(std::string_view a_location,
                                                                   std::string_view a_hold)
    {
        _intel.RecordWordWallSighting(a_location, a_hold, _clock.State().gameDaysPassed);
        return {DMDirective{
            .type = DirectiveType::NotifyPlayer,
            .targetId = std::string{a_location},
            .detail = "Ancient Word Wall runes charted in your Tracker's Ledger."
        }};
    }

    std::vector<DMDirective> DungeonMaster::ReportFieldIntelToDragonborn()
    {
        std::vector<DMDirective> directives;
        const double day = _clock.State().gameDaysPassed;

        if (_intel.ReportNextUnclaimedDragonToDragonborn(day))
        {
            ++_soulsRedirectedCount;
            _campaign.GrantDragonSoul(directives);
            _roster.AddPlayerWorthiness(18.0, "Reported unclaimed dragon corpse");
        }
        if (_intel.ReportNextWordWallToDragonborn(day))
        {
            _roster.AddPlayerWorthiness(15.0, "Guided Dragonborn to Word Wall");
        }
        return directives;
    }

    std::vector<DMDirective> DungeonMaster::OnCombatTelemetrySample(double a_aerialDamage,
                                                                      std::uint32_t a_flankStaggers,
                                                                      std::uint32_t a_potionsBurned,
                                                                      std::uint32_t a_ambushes)
    {
        std::vector<DMDirective> directives;
        _roster.RecordCombatTelemetry(a_aerialDamage, a_flankStaggers, a_potionsBurned, a_ambushes, directives);
        _roster.SyncUnlockedSlotCapacity(_campaign.CurrentNode(),
                                         _campaign.WatchtowerCompleted(),
                                         _config,
                                         directives);
        ProcessDirectivePostEffects(directives);
        return directives;
    }

    bool DungeonMaster::TryRecruitNpcCandidate(const FollowerCandidate& a_candidate,
                                               std::vector<DMDirective>& a_outDirectives)
    {
        return _roster.TryRecruitCandidate(a_candidate, a_outDirectives);
    }

    bool DungeonMaster::TryRecruitPlayer(std::string_view a_playerName,
                                         FollowerRole a_role,
                                         std::vector<DMDirective>& a_outDirectives)
    {
        _playerName = std::string{a_playerName};
        return _roster.TryRecruitPlayer(a_playerName, a_role, a_outDirectives);
    }

    std::vector<DMDirective> DungeonMaster::EvaluateAutonomousRecruitment()
    {
        std::vector<DMDirective> directives;
        (void)_roster.EvaluateAutonomousNpcRecruitment(_config.candidateVanguardLocalId,
                                                         _config.candidateRangedLocalId,
                                                         _config.candidateHealerLocalId,
                                                         directives,
                                                         _config.candidateScoutLocalId);
        return directives;
    }

    void DungeonMaster::BindCompanionSlotRef(std::uint8_t a_slotIndex,
                                             std::uint32_t a_refFormId) noexcept
    {
        _roster.SetSlotActorFormId(a_slotIndex, a_refFormId);
    }

    void DungeonMaster::AwardPlayerWorthiness(double a_delta, std::string_view a_reason)
    {
        _roster.AddPlayerWorthiness(a_delta, a_reason);
    }

    std::optional<std::uint8_t> DungeonMaster::FindCompanionSlotByRef(
        std::uint32_t a_refFormId) const noexcept
    {
        return _roster.FindSlotByActorFormId(a_refFormId);
    }

    std::vector<DMDirective> DungeonMaster::OnPlayerFriendlyFireHit()
    {
        std::vector<DMDirective> directives;
        _roster.RecordFriendlyFireHit(_config, directives);
        return directives;
    }

    std::vector<DMDirective> DungeonMaster::OnCompanionDied(std::uint8_t a_slotIndex)
    {
        std::vector<DMDirective> directives;
        if (_roster.HandleCompanionDeath(a_slotIndex, directives))
        {
            directives.push_back(DMDirective{
                .type = DirectiveType::DispatchCourierBrief,
                .targetId = _campaign.CurrentNode().hold,
                .detail = "Casualty notice & open slot"
            });
            ProcessDirectivePostEffects(directives);
        }
        return directives;
    }

    std::vector<DMDirective> DungeonMaster::OnPlayerLethalHit()
    {
        std::vector<DMDirective> directives;
        _mortality.OnPlayerLethalHit(_config, directives);
        return directives;
    }

    std::vector<DMDirective> DungeonMaster::OnPlayerRescued()
    {
        std::vector<DMDirective> directives;
        _mortality.OnPlayerRescued(_clock.State().gameDaysPassed, directives);
        return directives;
    }

    std::vector<DMDirective> DungeonMaster::OnDragonbornFallenInBattle()
    {
        std::vector<DMDirective> directives;
        _campaign.HandleDragonbornFall(_clock, _config, _roster.ActiveFollowerCount(), directives);
        ProcessDirectivePostEffects(directives);
        return directives;
    }

    std::vector<DMDirective> DungeonMaster::JumpToCampaignNode(std::uint32_t a_nodeIndex)
    {
        std::vector<DMDirective> directives;
        if (a_nodeIndex >= 12u &&
            !_campaign.EarnedSkuldafnPassage() &&
            _roster.IsPlayerInRoster() &&
            (_roster.PlayerStanding() == StandingRank::Lieutenant ||
             _roster.PlayerWorthiness() >= 85.0))
        {
            _campaign.GrantEarnedSkuldafnPassage(directives);
        }
        _campaign.JumpToNodeForTest(a_nodeIndex, _clock, _config, directives);
        _roster.SyncUnlockedSlotCapacity(_campaign.CurrentNode(),
                                         _campaign.WatchtowerCompleted(),
                                         _config,
                                         directives);
        ProcessDirectivePostEffects(directives);
        return directives;
    }

    bool DungeonMaster::ApplyGraphOverrides(const std::filesystem::path& a_path) noexcept
    {
        return _campaign.LoadGraphOverridesFromJson(a_path);
    }

    ReconciliationPlan DungeonMaster::PreviewExistingSaveAdoption(
        const std::vector<VanillaQuestSnapshot>& a_snapshots) const
    {
        return SaveStateReconciler::Analyze(a_snapshots);
    }

    std::vector<DMDirective> DungeonMaster::AdoptExistingSave(
        double a_gameDaysPassed,
        std::string_view a_playerName,
        std::uint16_t a_playerLevel,
        const std::vector<VanillaQuestSnapshot>& a_snapshots,
        bool a_acceptPostAlduinEpilogue)
    {
        std::vector<DMDirective> directives;
        if (!_config.enabled || !_config.enableMidSaveAdoption || _campaign.HelgenExited())
        {
            return directives;
        }

        const auto plan = SaveStateReconciler::Analyze(a_snapshots);
        if (plan.kind == SaveAdoptionKind::FreshNewGame)
        {
            return directives;
        }

        if (plan.kind == SaveAdoptionKind::PostAlduinEpilogue && !a_acceptPostAlduinEpilogue)
        {
            directives.push_back(DMDirective{
                .type = DirectiveType::PromptPostAlduinEpilogue,
                .targetId = "PostAlduinEpilogue",
                .detail = "Alduin has already fallen in this save. Choose Epilogue Companion Mode or leave inactive."
            });
            return directives;
        }

        _playerName = std::string{a_playerName};
        _roster.SetPlayerName(a_playerName);
        _playerLevel = a_playerLevel;
        _clock.SyncGameDays(a_gameDaysPassed);

        _baselineVanillaQuests = a_snapshots;
        _adoptionKind = plan.kind;
        _adoptedMidSave = true;
        _baselineNodeIndex = plan.targetNodeIndex;
        _preserveExistingPlayerShouts =
            (plan.kind == SaveAdoptionKind::MidCampaignAdopted &&
             _config.preserveExistingPlayerShoutsOnMidSave);
        _uninstallPrepared = false;

        _campaign.AdoptMidSaveAtNode(plan.targetNodeIndex,
                                     plan.watchtowerAlreadyDone,
                                     plan.whiterunGateAlreadyOpen,
                                     plan.alduinAlreadyDefeated,
                                     _clock,
                                     _config,
                                     directives);

        if (plan.watchtowerAlreadyDone)
        {
            _roster.MarkWatchtowerBattleWitnessed();
        }
        if (plan.veteranWorthinessGrant > 0.0)
        {
            _roster.AddPlayerWorthiness(plan.veteranWorthinessGrant,
                                        "Mid-save veteran renown honored by the Dovahkiin");
        }
        _roster.SyncUnlockedSlotCapacity(_campaign.CurrentNode(),
                                         _campaign.WatchtowerCompleted(),
                                         _config,
                                         directives);
        _lastAutoRecruitNodeIndex = _campaign.CurrentNodeIndex();

        if (!plan.questsToSuppress.empty())
        {
            directives.push_back(DMDirective{
                .type = DirectiveType::SuppressPlayerMainQuest,
                .targetId = _campaign.CurrentNode().id,
                .detail = "Mid-save adoption: remaining Main Quest steps handed over to the Nord Dragonborn.",
                .numericValue = _preserveExistingPlayerShouts ? 1u : 0u
            });
        }

        _intel.AppendLedgerEntry(
            a_gameDaysPassed,
            _campaign.CurrentNode().hold,
            "Mid-Save Adoption",
            "World timeline reconciled (" + std::string{ToString(plan.kind)} +
                ") at node '" + _campaign.CurrentNode().id + "'.");

        directives.push_back(DMDirective{
            .type = DirectiveType::DispatchCourierBrief,
            .targetId = _campaign.CurrentNode().hold,
            .detail = "World synchronized to " + _campaign.CurrentNode().id
        });
        directives.push_back(DMDirective{
            .type = DirectiveType::NotifyPlayer,
            .targetId = _campaign.CurrentNode().id,
            .detail = "True Blood Dovahkiin adopted this save at " + _campaign.CurrentNode().id +
                      " (" + std::string{ToString(plan.kind)} + ")."
        });

        ProcessDirectivePostEffects(directives);
        return directives;
    }

    std::vector<DMDirective> DungeonMaster::PrepareCleanUninstall()
    {
        std::vector<DMDirective> directives;
        _uninstallPrepared = true;
        _mortality.ResetTransientStateForUninstall();

        const auto resumeQuestId = SaveStateReconciler::ComputeUninstallRestoreQuestId(
            _campaign.CurrentNodeIndex(), _baselineVanillaQuests);

        _intel.AppendLedgerEntry(
            _clock.State().gameDaysPassed,
            _campaign.CurrentNode().hold,
            "Safe Uninstall",
            "Clean uninstall prepared: vanilla Main Quest ownership restored.");

        directives.push_back(DMDirective{
            .type = DirectiveType::ClearPlayerTraumaDebuff,
            .targetId = "UninstallCleanup",
            .detail = "Cleared active trauma/bleedout prior to uninstall."
        });
        directives.push_back(DMDirective{
            .type = DirectiveType::PrepareCleanUninstall,
            .targetId = "CleanUninstall",
            .detail = "Vanilla Main Quest and world state restored for safe removal.",
            .numericValue = resumeQuestId
        });
        return directives;
    }

    void DungeonMaster::RecordSilencedWordWallRef(std::uint32_t a_refFormId)
    {
        if (a_refFormId != 0u &&
            std::find(_silencedWordWallRefIds.begin(), _silencedWordWallRefIds.end(), a_refFormId) ==
                _silencedWordWallRefIds.end())
        {
            _silencedWordWallRefIds.push_back(a_refFormId);
        }
    }

    void DungeonMaster::MarkAftermathCellApplied(std::uint32_t a_cellFormId,
                                                 std::string_view a_dungeonName)
    {
        if (!_campaign.IsAftermathCellApplied(a_cellFormId))
        {
            _campaign.MarkAftermathCellApplied(a_cellFormId);
            _intel.AppendLedgerEntry(_clock.State().gameDaysPassed,
                                     _campaign.CurrentNode().hold,
                                     "Aftermath Survey",
                                     "Witnessed " + std::string{a_dungeonName} +
                                         " cleared in the Dragonborn's wake.");
        }
    }

    std::string DungeonMaster::RequestTavernRumor(std::string_view a_tavernHold)
    {
        const auto rumor = _intel.GenerateTavernRumor(a_tavernHold,
                                                      _clock.State().gameDaysPassed,
                                                      _campaign.CurrentNode(),
                                                      _campaign.Dragonborn(),
                                                      _roster.ActiveFollowerCount(),
                                                      _roster.MaxUnlockedSlots(),
                                                      _roster.DeterminePriorityRoleNeed(),
                                                      _campaign.Climax());
        _intel.AppendLedgerEntry(_clock.State().gameDaysPassed, a_tavernHold, "Tavern Rumor", rumor);
        if (_config.enableLastKnownMapMarker)
        {
            RecordDiegeticSighting("Tavern Rumor", nullptr);
        }
        return rumor;
    }

    std::pair<std::string, std::string> DungeonMaster::FormatRumorHudLines() const
    {
        return _intel.FormatConciseRumorHudLines(_campaign.CurrentNode(),
                                                 _campaign.Dragonborn(),
                                                 _roster.ActiveFollowerCount(),
                                                 _roster.MaxUnlockedSlots(),
                                                 _roster.DeterminePriorityRoleNeed(),
                                                 _campaign.Climax());
    }

    std::string DungeonMaster::FormatTrackersLedger() const
    {
        return _intel.FormatTrackersLedger(_mortality.HallOfTheFallen());
    }

    std::string DungeonMaster::EnsureLatestBroadsheet()
    {
        if (!_intel.LatestBroadsheetText().empty())
        {
            return _intel.LatestBroadsheetText();
        }
        return _intel.GenerateBroadsheet(
            _clock.State().gameDaysPassed,
            _campaign.CurrentNode(),
            _campaign.Dragonborn(),
            _campaign.AlduinThreat(),
            _roster.ActiveFollowerCount(),
            _roster.MaxUnlockedSlots(),
            _roster.DeterminePriorityRoleNeed(),
            _campaign.WatchtowerTriggered() && !_campaign.WatchtowerCompleted(),
            _campaign.Climax(),
            _agency.State().activeGoalReason,
            FormatLifeSummary());
    }

    std::string DungeonMaster::FormatBroadsheetBookMarkup()
    {
        (void)EnsureLatestBroadsheet();
        return _intel.FormatBroadsheetForBookMenu();
    }

    std::string DungeonMaster::FormatLedgerBookMarkup() const
    {
        return _intel.FormatLedgerForBookMenu(_mortality.HallOfTheFallen());
    }

    PersistentState DungeonMaster::ExportState() const
    {
        PersistentState state{};
        state.clock = _clock.State();
        state.playerName = _playerName;
        state.playerLevel = _playerLevel;
        state.dragonbornRefFormId = _dragonbornRefFormId;
        state.mirmulnirRefFormId = _mirmulnirRefFormId;
        state.wordsSuppressedCount = _wordsSuppressedCount;
        state.soulsRedirectedCount = _soulsRedirectedCount;
        state.adoptionKind = _adoptionKind;
        state.adoptedMidSave = _adoptedMidSave;
        state.preserveExistingPlayerShouts = _preserveExistingPlayerShouts;
        state.uninstallPrepared = _uninstallPrepared;
        state.baselineNodeIndex = _baselineNodeIndex;
        state.baselineVanillaQuests = _baselineVanillaQuests;
        state.silencedWordWallRefIds = _silencedWordWallRefIds;
        state.watchtowerCompletedDay = _watchtowerCompletedDay;
        state.campFireRefFormId = _campFireRefFormId;
        state.campBedrollRefFormId = _campBedrollRefFormId;
        state.milestoneAutosaveMask = _milestoneAutosaveMask;
        state.lastKnownSighting = _lastKnownSighting;
        _campaign.ExportToState(state);
        _roster.ExportToState(state);
        _mortality.ExportToState(state);
        _intel.ExportToState(state);
        _agency.ExportToState(state);
        return state;
    }

    void DungeonMaster::ImportState(const PersistentState& a_state)
    {
        _clock.ImportState(a_state.clock);
        _playerName = a_state.playerName;
        _playerLevel = a_state.playerLevel;
        _dragonbornRefFormId = a_state.dragonbornRefFormId;
        _mirmulnirRefFormId = a_state.mirmulnirRefFormId;
        _wordsSuppressedCount = a_state.wordsSuppressedCount;
        _soulsRedirectedCount = a_state.soulsRedirectedCount;
        _adoptionKind = a_state.adoptionKind;
        _adoptedMidSave = a_state.adoptedMidSave;
        _preserveExistingPlayerShouts = a_state.preserveExistingPlayerShouts;
        _uninstallPrepared = a_state.uninstallPrepared;
        _baselineNodeIndex = a_state.baselineNodeIndex;
        _baselineVanillaQuests = a_state.baselineVanillaQuests;
        _silencedWordWallRefIds = a_state.silencedWordWallRefIds;
        _watchtowerCompletedDay = a_state.watchtowerCompletedDay;
        _campFireRefFormId = a_state.campFireRefFormId;
        _campBedrollRefFormId = a_state.campBedrollRefFormId;
        _milestoneAutosaveMask = a_state.milestoneAutosaveMask;
        _lastKnownSighting = a_state.lastKnownSighting;
        _campaign.ImportFromState(a_state);
        _roster.ImportFromState(a_state);
        _roster.ApplyConfig(_config);
        _mortality.ImportFromState(a_state);
        _intel.ImportFromState(a_state);
        _agency.ImportFromState(a_state);
        _lastAutoRecruitNodeIndex = _campaign.CurrentNodeIndex();
    }

    void DungeonMaster::RecordDragonbornLoot(std::uint32_t a_gold,
                                             std::uint32_t a_bones,
                                             std::uint32_t a_scales,
                                             bool a_fromChest,
                                             std::string_view a_questItemName)
    {
        _agency.RecordLoot(a_gold, a_bones, a_scales, a_fromChest, a_questItemName);
        if (a_bones > 0u || a_scales > 0u || !a_questItemName.empty() || a_gold >= 25u)
        {
            std::string msg = _campaign.Dragonborn().name + " looted";
            if (!a_questItemName.empty())
            {
                msg += " [" + std::string{a_questItemName} + "]";
            }
            else if (a_bones > 0u || a_scales > 0u)
            {
                msg += " " + std::to_string(a_bones) + " Dragon Bones, " +
                       std::to_string(a_scales) + " Scales, " + std::to_string(a_gold) + " Septims";
            }
            else
            {
                msg += " " + std::to_string(a_gold) + " Septims from cache";
            }
            msg += ".";
            _intel.AppendLedgerEntry(_clock.State().gameDaysPassed,
                                     _campaign.CurrentNode().hold,
                                     a_fromChest ? "Chest Loot" : "Spoils of Battle",
                                     msg);
        }
    }

    SidequestPollResult DungeonMaster::PollCompanySidequest(std::string_view a_questTitle,
                                                            std::optional<bool> a_playerVote)
    {
        const auto cat = DragonbornAgency::InferSidequestCategory(a_questTitle);
        const auto res = _agency.PollFollowersOnSidequest(a_questTitle,
                                                          cat,
                                                          _roster,
                                                          _campaign.AlduinThreat(),
                                                          a_playerVote,
                                                          _clock.State().gameDaysPassed);
        _intel.AppendLedgerEntry(_clock.State().gameDaysPassed,
                                 _campaign.CurrentNode().hold,
                                 "Company Council Vote",
                                 "Sidequest '" + res.questTitle + "' -> " +
                                     std::string{res.approved ? "APPROVED" : "DECLINED"} + " (" +
                                     std::to_string(res.yesVotes) + " Yes / " +
                                     std::to_string(res.noVotes) + " No).");
        return res;
    }

    void DungeonMaster::RecordHabitActivity(DailyRoutineActivity a_activity,
                                            std::uint32_t a_potionsBrewed,
                                            std::uint32_t a_poisonsBrewed,
                                            std::uint32_t a_meals,
                                            std::uint32_t a_fish,
                                            std::uint32_t a_gameHunted)
    {
        _agency.RecordHabitOutcome(
            a_activity, a_potionsBrewed, a_poisonsBrewed, a_meals, a_fish, a_gameHunted);
        if (a_potionsBrewed > 0u || a_poisonsBrewed > 0u)
        {
            _intel.AppendLedgerEntry(
                _clock.State().gameDaysPassed,
                _campaign.CurrentNode().hold,
                "Field Alchemy",
                _campaign.Dragonborn().name + " brewed +" + std::to_string(a_potionsBrewed) +
                    " potions, +" + std::to_string(a_poisonsBrewed) + " poisons.");
        }
        else if (a_fish > 0u)
        {
            _intel.AppendLedgerEntry(
                _clock.State().gameDaysPassed,
                _campaign.CurrentNode().hold,
                "Camp Provisions",
                _campaign.Dragonborn().name + " landed " + std::to_string(a_fish) + " fresh fish.");
        }
        else if (a_gameHunted > 0u)
        {
            _intel.AppendLedgerEntry(
                _clock.State().gameDaysPassed,
                _campaign.CurrentNode().hold,
                "Wild Hunt",
                _campaign.Dragonborn().name + " hunted game and packed venison rations.");
        }
    }

    std::string DungeonMaster::SuggestNextPremierSidequest() const
    {
        if (!_config.enablePremierSidequests)
        {
            return "Bounty: Dragon Hunting in " + _campaign.CurrentNode().hold;
        }
        return _agency.SuggestNextPremierSidequest(_campaign.CurrentNode());
    }

    std::string DungeonMaster::FormatLifeSummary() const
    {
        const auto& l = _agency.Life();
        return std::string{ToString(l.currentActivity)} + " | Guild: " +
               std::string{ToString(l.guildAllegiance)} + " | War: " +
               std::string{ToString(l.civilWarStance)} + " (" +
               std::to_string(static_cast<int>(l.warReadinessPercent)) + "% ready)";
    }

    void DungeonMaster::RecordDiegeticSighting(std::string_view a_source,
                                               std::vector<DMDirective>* a_outDirectives)
    {
        const auto& node = _campaign.CurrentNode();
        _lastKnownSighting.hold = node.hold;
        _lastKnownSighting.source = std::string{a_source};
        _lastKnownSighting.label =
            _campaign.Dragonborn().name + " - " + std::string{a_source} + " (" + node.hold + ")";
        _lastKnownSighting.gameDay = _clock.State().gameDaysPassed;
        _lastKnownSighting.worldX = node.worldX;
        _lastKnownSighting.worldY = node.worldY;
        _lastKnownSighting.worldZ = node.worldZ;
        _lastKnownSighting.known = true;

        if (a_outDirectives)
        {
            a_outDirectives->push_back(DMDirective{
                .type = DirectiveType::UpdateLastKnownMapMarker,
                .targetId = std::string{a_source},
                .detail = _lastKnownSighting.label,
                .numericValue = _lastKnownSighting.markerRefFormId,
                .scalarValue = _lastKnownSighting.gameDay});
        }
    }

    void DungeonMaster::ProcessDirectivePostEffects(std::vector<DMDirective>& a_directives)
    {
        bool generatedDispatch = false;
        bool triggerLegend = false;
        bool completedClimax = false;
        std::string legendDetail;
        std::string climaxDetail;

        for (const auto& d : a_directives)
        {
            if (d.type == DirectiveType::TriggerLineageReset)
            {
                _playerLevel = 1;
                _playerName = "New Recruit";
                _roster.ResetPlayerMembershipForLineage(_playerName);
            }
            else if (d.type == DirectiveType::TriggerLegendEnding)
            {
                triggerLegend = true;
                legendDetail = d.detail;
            }
            else if (d.type == DirectiveType::CompleteCampaignClimax)
            {
                completedClimax = true;
                climaxDetail = d.detail;
            }
            if (d.type == DirectiveType::DispatchCourierBrief && !generatedDispatch)
            {
                generatedDispatch = true;
                (void)_intel.GenerateBroadsheet(_clock.State().gameDaysPassed,
                                                _campaign.CurrentNode(),
                                                _campaign.Dragonborn(),
                                                _campaign.AlduinThreat(),
                                                _roster.ActiveFollowerCount(),
                                                _roster.MaxUnlockedSlots(),
                                                _roster.DeterminePriorityRoleNeed(),
                                                _campaign.WatchtowerTriggered() &&
                                                    !_campaign.WatchtowerCompleted(),
                                                _campaign.Climax(),
                                                _agency.State().activeGoalReason,
                                                FormatLifeSummary());
                if (_config.enableLastKnownMapMarker)
                {
                    RecordDiegeticSighting("Dispatch", &a_directives);
                }
            }
        }

        if (triggerLegend)
        {
            _campaign.TriggerLegendEndingClimax(_clock, _config, a_directives);
            _intel.AppendLedgerEntry(_clock.State().gameDaysPassed,
                                     "Sovngarde",
                                     "Legend Ending",
                                     legendDetail);
            completedClimax = true;
            climaxDetail = "Alduin the World-Eater vanquished alongside the fallen spirit of " +
                           _playerName + "!";
        }
        if (completedClimax)
        {
            _intel.AppendLedgerEntry(_clock.State().gameDaysPassed,
                                     "Sovngarde",
                                     "Campaign Climax",
                                     climaxDetail);
            (void)_intel.GenerateBroadsheet(_clock.State().gameDaysPassed,
                                            _campaign.CurrentNode(),
                                            _campaign.Dragonborn(),
                                            _campaign.AlduinThreat(),
                                            _roster.ActiveFollowerCount(),
                                            _roster.MaxUnlockedSlots(),
                                            _roster.DeterminePriorityRoleNeed(),
                                            false,
                                            _campaign.Climax(),
                                            _agency.State().activeGoalReason,
                                            FormatLifeSummary());
        }
    }
} // namespace TrueBlood::Core
