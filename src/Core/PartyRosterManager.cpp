#include "Core/PartyRosterManager.hpp"

#include <algorithm>

namespace TrueBlood::Core
{
    void PartyRosterManager::Reset(const RuntimeConfig& a_config)
    {
        // Always start at 0 unlocked slots: Dragonborn begins solo and develops 0 -> 4.
        _maxUnlockedSlots = 0;
        for (std::uint8_t i = 0; i < 4; ++i)
        {
            _slots[i] = FollowerSlot{.slotIndex = i, .unlocked = false, .occupied = false};
        }
        _telemetry = CombatTelemetry{};
        _playerWorthinessScore = 0.0;
        _playerStanding = StandingRank::Outsider;
        _friendlyFireStrikes = 0;
        _playerBattleWitnessed = false;
        _playerPreferredRole = FollowerRole::Vanguard;
        _playerName = "Adventurer";
        _fallenNpcCandidates.clear();
        ApplyConfig(a_config);
    }

    void PartyRosterManager::ApplyConfig(const RuntimeConfig& a_config) noexcept
    {
        _slotMinimums = a_config.slotWorthinessMinimums;
        _aerialThreshold = a_config.aerialDamageThreshold;
        _flankThreshold = a_config.flankStaggerThreshold;
        _potionsThreshold = a_config.potionsBurnedThreshold;
        _ambushThreshold = a_config.ambushThreshold;
    }

    void PartyRosterManager::SetPlayerName(std::string_view a_playerName)
    {
        if (!a_playerName.empty())
        {
            _playerName = std::string{a_playerName};
        }
    }

    void PartyRosterManager::ImportFromState(const PersistentState& a_state)
    {
        _maxUnlockedSlots = std::min<std::uint8_t>(a_state.maxUnlockedSlots, 4);
        _slots = a_state.slots;
        for (std::uint8_t i = 0; i < 4; ++i)
        {
            _slots[i].slotIndex = i;
            _slots[i].unlocked = (i < _maxUnlockedSlots);
        }
        _telemetry = a_state.telemetry;
        _playerWorthinessScore = a_state.playerWorthinessScore;
        _playerStanding = a_state.playerStanding;
        _friendlyFireStrikes = a_state.playerFriendlyFireStrikes;
        _playerBattleWitnessed = a_state.playerBattleWitnessedWatchtower;
        _playerPreferredRole = a_state.playerPreferredRole;
        _playerName = a_state.playerName;
        _fallenNpcCandidates = a_state.fallenNpcCandidates;
    }

    void PartyRosterManager::ExportToState(PersistentState& a_state) const
    {
        a_state.maxUnlockedSlots = _maxUnlockedSlots;
        a_state.slots = _slots;
        a_state.telemetry = _telemetry;
        a_state.playerWorthinessScore = _playerWorthinessScore;
        a_state.playerStanding = _playerStanding;
        a_state.playerFriendlyFireStrikes = _friendlyFireStrikes;
        a_state.playerBattleWitnessedWatchtower = _playerBattleWitnessed;
        a_state.playerPreferredRole = _playerPreferredRole;
        a_state.playerName = _playerName;
        a_state.fallenNpcCandidates = _fallenNpcCandidates;
    }

    void PartyRosterManager::SyncUnlockedSlotCapacity(const CampaignNode& a_node,
                                                      bool a_watchtowerCompleted,
                                                      const RuntimeConfig& a_config,
                                                      std::vector<DMDirective>& a_outDirectives)
    {
        const std::uint8_t hardCap = std::clamp<std::uint8_t>(a_config.maxFollowers, 1, 4);
        std::uint8_t targetUnlocked = 0;

        if (!a_watchtowerCompleted)
        {
            // Phase 0: Lone Nord pre-Watchtower -> 0 followers
            targetUnlocked = 0;
        }
        else if (a_node.act == CampaignAct::Act1_Awakening || a_node.id == "HighHrothgar" ||
                 a_node.id == "Ustengrav")
        {
            // Phase 1: Post-Watchtower realization -> opens slots 1 & 2
            targetUnlocked = std::min<std::uint8_t>(2, hardCap);
        }
        else
        {
            // Phase 2+: Rapid warband expansion up to hard cap 4
            std::uint8_t telemetryDriven = 2;
            if (_telemetry.NeedsRanged(_aerialThreshold) || _telemetry.NeedsVanguard(_flankThreshold) ||
                _telemetry.NeedsHealer(_potionsThreshold) || _telemetry.NeedsScout(_ambushThreshold) ||
                a_node.recommendedParty >= 3)
            {
                telemetryDriven = std::max<std::uint8_t>(telemetryDriven, a_node.recommendedParty);
            }
            if (a_node.act == CampaignAct::Act3_Climax || a_node.id == "RiftenRatway")
            {
                telemetryDriven = hardCap;
            }
            targetUnlocked = std::min<std::uint8_t>(telemetryDriven, hardCap);
        }

        if (targetUnlocked > _maxUnlockedSlots)
        {
            _maxUnlockedSlots = targetUnlocked;
            for (std::uint8_t i = 0; i < _maxUnlockedSlots; ++i)
            {
                _slots[i].unlocked = true;
            }
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::DispatchCourierBrief,
                .targetId = a_node.hold,
                .detail = "Company capacity expanded to " + std::to_string(_maxUnlockedSlots) +
                          "/4. Priority need: " + std::string{ToString(DeterminePriorityRoleNeed())},
                .numericValue = _maxUnlockedSlots
            });
        }
    }

    void PartyRosterManager::RecordCombatTelemetry(double a_aerialDamage,
                                                   std::uint32_t a_flankStaggers,
                                                   std::uint32_t a_potionsBurned,
                                                   std::uint32_t a_ambushes,
                                                   std::vector<DMDirective>& a_outDirectives)
    {
        _telemetry.aerialDamageTaken += std::max(0.0, a_aerialDamage);
        _telemetry.flankStaggers += a_flankStaggers;
        _telemetry.potionsBurned += a_potionsBurned;
        _telemetry.ambushCount += a_ambushes;
        ++_telemetry.battlesSurvivedTogether;

        const auto need = DeterminePriorityRoleNeed();
        if (need != FollowerRole::Unassigned)
        {
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::IssueSquadOrder,
                .targetId = std::string{ToString(need)},
                .detail = "Combat telemetry flagged tactical priority: " + std::string{ToString(need)}
            });
        }
    }

    FollowerRole PartyRosterManager::DeterminePriorityRoleNeed() const noexcept
    {
        auto hasRole = [this](FollowerRole r) noexcept
        {
            for (const auto& s : _slots)
            {
                if (s.unlocked && s.occupied && s.alive && s.role == r)
                {
                    return true;
                }
            }
            return false;
        };

        if (_telemetry.NeedsRanged(_aerialThreshold) && !hasRole(FollowerRole::Ranged))
        {
            return FollowerRole::Ranged;
        }
        if (_telemetry.NeedsHealer(_potionsThreshold) && !hasRole(FollowerRole::Healer))
        {
            return FollowerRole::Healer;
        }
        if (_telemetry.NeedsVanguard(_flankThreshold) && !hasRole(FollowerRole::Vanguard))
        {
            return FollowerRole::Vanguard;
        }
        if (_telemetry.NeedsScout(_ambushThreshold) && !hasRole(FollowerRole::Scout))
        {
            return FollowerRole::Scout;
        }

        // Default balanced fill order
        constexpr std::array<FollowerRole, 4> kBalancedOrder{
            FollowerRole::Vanguard, FollowerRole::Ranged, FollowerRole::Healer, FollowerRole::Scout};
        for (const auto role : kBalancedOrder)
        {
            if (!hasRole(role))
            {
                return role;
            }
        }
        return FollowerRole::Vanguard;
    }

    double PartyRosterManager::ComputeCandidateWorthiness(const FollowerCandidate& a_candidate,
                                                            FollowerRole a_priorityNeed) const noexcept
    {
        double score = (a_candidate.baseCombatSkill * 0.60) + (a_candidate.localRenown * 0.40);
        if (a_candidate.preferredRole == a_priorityNeed)
        {
            score += 18.0;
        }
        if (a_candidate.battleWitnessedWatchtower)
        {
            score += 22.0;
        }
        return score;
    }

    double PartyRosterManager::MinimumScoreForSlotCount(std::uint8_t a_slotOrdinal) const noexcept
    {
        const auto idx = std::min<std::size_t>(a_slotOrdinal, 3u);
        return _slotMinimums[idx];
    }

    bool PartyRosterManager::TryRecruitCandidate(const FollowerCandidate& a_candidate,
                                                 std::vector<DMDirective>& a_outDirectives)
    {
        if (!a_candidate.alive || _maxUnlockedSlots == 0)
        {
            return false;
        }

        const auto need = DeterminePriorityRoleNeed();
        const double score = ComputeCandidateWorthiness(a_candidate, need);

        for (std::uint8_t i = 0; i < _maxUnlockedSlots; ++i)
        {
            if (!_slots[i].occupied)
            {
                if (score < MinimumScoreForSlotCount(i))
                {
                    return false;
                }
                _slots[i].occupied = true;
                _slots[i].isPlayer = a_candidate.isPlayer;
                _slots[i].alive = true;
                _slots[i].actorFormId = a_candidate.actorFormId;
                _slots[i].name = a_candidate.name;
                _slots[i].role = a_candidate.preferredRole;
                _slots[i].trust = score;
                _slots[i].combatContribution = 0.0;

                if (a_candidate.isPlayer)
                {
                    _playerStanding = StandingRank::Unproven;
                    UpdatePlayerStanding();
                }

                a_outDirectives.push_back(DMDirective{
                    .type = DirectiveType::RecruitFollower,
                    .targetId = a_candidate.name,
                    .detail = a_candidate.name + " claimed Slot #" + std::to_string(i + 1) +
                              " (" + std::string{ToString(a_candidate.preferredRole)} + ")",
                    .numericValue = static_cast<std::uint32_t>(i + 1),
                    .scalarValue = static_cast<double>(a_candidate.actorFormId)
                });
                return true;
            }
        }
        return false;
    }

    bool PartyRosterManager::TryRecruitPlayer(std::string_view a_playerName,
                                              FollowerRole a_role,
                                              std::vector<DMDirective>& a_outDirectives)
    {
        _playerName = std::string{a_playerName};
        _playerPreferredRole = a_role;

        if (IsPlayerInRoster() || _maxUnlockedSlots == 0)
        {
            return false;
        }

        const auto need = DeterminePriorityRoleNeed();
        double effectiveWorthiness = _playerWorthinessScore;
        if (a_role == need)
        {
            effectiveWorthiness += 18.0;
        }
        if (_playerBattleWitnessed)
        {
            effectiveWorthiness += 22.0;
        }

        for (std::uint8_t i = 0; i < _maxUnlockedSlots; ++i)
        {
            if (!_slots[i].occupied)
            {
                if (effectiveWorthiness < MinimumScoreForSlotCount(i))
                {
                    return false;
                }
                _slots[i].occupied = true;
                _slots[i].isPlayer = true;
                _slots[i].alive = true;
                _slots[i].actorFormId = 0x14u;
                _slots[i].name = _playerName;
                _slots[i].role = a_role;
                _slots[i].trust = effectiveWorthiness;
                UpdatePlayerStanding();

                a_outDirectives.push_back(DMDirective{
                    .type = DirectiveType::RecruitFollower,
                    .targetId = _playerName,
                    .detail = "Player earned Slot #" + std::to_string(i + 1) +
                              " as " + std::string{ToString(a_role)},
                    .numericValue = static_cast<std::uint32_t>(i + 1)
                });
                return true;
            }
        }

        // All unlocked slots are full: challenge weakest NPC slot if clearly proven superior (+25 margin)
        std::int8_t weakestIdx = -1;
        double weakestTrust = 1e9;
        for (std::uint8_t i = 0; i < _maxUnlockedSlots && i < 4; ++i)
        {
            if (_slots[i].occupied && !_slots[i].isPlayer && _slots[i].trust < weakestTrust)
            {
                weakestTrust = _slots[i].trust;
                weakestIdx = static_cast<std::int8_t>(i);
            }
        }
        if (weakestIdx >= 0 && effectiveWorthiness >= weakestTrust + 25.0)
        {
            auto& slot = _slots[static_cast<std::size_t>(weakestIdx)];
            const std::string displacedName = slot.name;
            const std::uint32_t displacedFormId = slot.actorFormId;
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::DismissFollower,
                .targetId = displacedName,
                .detail = displacedName + " stepped aside from Slot #" +
                          std::to_string(weakestIdx + 1) + " in favor of " + _playerName + ".",
                .numericValue = static_cast<std::uint32_t>(weakestIdx + 1),
                .scalarValue = static_cast<double>(displacedFormId)
            });

            slot.occupied = true;
            slot.isPlayer = true;
            slot.alive = true;
            slot.actorFormId = 0x14u;
            slot.name = _playerName;
            slot.role = a_role;
            slot.trust = effectiveWorthiness;
            UpdatePlayerStanding();

            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::RecruitFollower,
                .targetId = _playerName,
                .detail = "Player won Slot #" + std::to_string(weakestIdx + 1) +
                          " (" + std::string{ToString(a_role)} + ") via Worthiness Challenge!",
                .numericValue = static_cast<std::uint32_t>(weakestIdx + 1)
            });
            return true;
        }
        return false;
    }

    void PartyRosterManager::AddPlayerWorthiness(double a_delta, std::string_view a_reason)
    {
        (void)a_reason;
        _playerWorthinessScore = std::clamp(_playerWorthinessScore + a_delta, 0.0, 200.0);
        for (auto& s : _slots)
        {
            if (s.occupied && s.isPlayer)
            {
                s.trust = std::clamp(s.trust + a_delta, 0.0, 200.0);
            }
        }
        UpdatePlayerStanding();
    }

    void PartyRosterManager::MarkWatchtowerBattleWitnessed()
    {
        if (!_playerBattleWitnessed)
        {
            _playerBattleWitnessed = true;
            AddPlayerWorthiness(25.0, "Fought alongside Dragonborn at Western Watchtower");
        }
    }

    void PartyRosterManager::RecordFriendlyFireHit(const RuntimeConfig& a_config,
                                                   std::vector<DMDirective>& a_outDirectives)
    {
        ++_friendlyFireStrikes;
        AddPlayerWorthiness(-6.0, "Friendly fire");

        if (_friendlyFireStrikes <= a_config.friendlyFireGraceHits)
        {
            a_outDirectives.push_back(DMDirective{
                .type = DirectiveType::NotifyPlayer,
                .targetId = "FriendlyFireWarning",
                .detail = "Watch your aim! Strike " + std::to_string(_friendlyFireStrikes) + "/" +
                          std::to_string(a_config.friendlyFireGraceHits)
            });
            return;
        }

        // Exceeded grace -> expel player from slot!
        _friendlyFireStrikes = 0;
        for (auto& s : _slots)
        {
            if (s.occupied && s.isPlayer)
            {
                const std::uint32_t playerFormId = s.actorFormId ? s.actorFormId : 0x14u;
                s.occupied = false;
                s.isPlayer = false;
                s.actorFormId = 0;
                s.name.clear();
                s.role = FollowerRole::Unassigned;
                s.trust = 0.0;
                _playerStanding = StandingRank::Outsider;
                a_outDirectives.push_back(DMDirective{
                    .type = DirectiveType::DismissFollower,
                    .targetId = _playerName,
                    .detail = "Dismissed from the company for repeated friendly fire.",
                    .numericValue = static_cast<std::uint32_t>(s.slotIndex + 1),
                    .scalarValue = static_cast<double>(playerFormId)
                });
                break;
            }
        }
    }

    bool PartyRosterManager::HandleCompanionDeath(std::uint8_t a_slotIndex,
                                                  std::vector<DMDirective>& a_outDirectives)
    {
        if (a_slotIndex >= 4 || !_slots[a_slotIndex].occupied || _slots[a_slotIndex].isPlayer)
        {
            return false;
        }
        const std::string fallenName = _slots[a_slotIndex].name;
        const FollowerRole lostRole = _slots[a_slotIndex].role;
        const std::uint32_t fallenFormId = _slots[a_slotIndex].actorFormId;
        if (!fallenName.empty() && !IsNpcCandidateDead(fallenName))
        {
            _fallenNpcCandidates.push_back(fallenName);
        }
        _slots[a_slotIndex].occupied = false;
        _slots[a_slotIndex].alive = true;
        _slots[a_slotIndex].actorFormId = 0;
        _slots[a_slotIndex].name.clear();
        _slots[a_slotIndex].role = FollowerRole::Unassigned;
        _slots[a_slotIndex].trust = 0.0;

        a_outDirectives.push_back(DMDirective{
            .type = DirectiveType::DismissFollower,
            .targetId = fallenName,
            .detail = fallenName + " (" + std::string{ToString(lostRole)} +
                      ") fell in battle! Slot #" + std::to_string(a_slotIndex + 1) + " is now open.",
            .numericValue = static_cast<std::uint32_t>(a_slotIndex + 1),
            .scalarValue = static_cast<double>(fallenFormId)
        });
        return true;
    }

    void PartyRosterManager::ResetPlayerMembershipForLineage(std::string_view a_newPlayerName)
    {
        for (auto& s : _slots)
        {
            if (s.occupied && s.isPlayer)
            {
                s.occupied = false;
                s.isPlayer = false;
                s.actorFormId = 0;
                s.name.clear();
                s.role = FollowerRole::Unassigned;
                s.trust = 0.0;
            }
        }
        _playerName = std::string{a_newPlayerName};
        _playerWorthinessScore = 0.0;
        _playerStanding = StandingRank::Outsider;
        _friendlyFireStrikes = 0;
        _playerBattleWitnessed = false;
    }

    std::uint8_t PartyRosterManager::ActiveFollowerCount() const noexcept
    {
        std::uint8_t count = 0;
        for (const auto& s : _slots)
        {
            if (s.unlocked && s.occupied && s.alive)
            {
                ++count;
            }
        }
        return count;
    }

    std::uint8_t PartyRosterManager::OpenSlotCount() const noexcept
    {
        std::uint8_t open = 0;
        for (std::uint8_t i = 0; i < _maxUnlockedSlots && i < 4; ++i)
        {
            if (_slots[i].unlocked && !_slots[i].occupied)
            {
                ++open;
            }
        }
        return open;
    }

    bool PartyRosterManager::IsPlayerInRoster() const noexcept
    {
        for (const auto& s : _slots)
        {
            if (s.occupied && s.isPlayer && s.alive)
            {
                return true;
            }
        }
        return false;
    }

    bool PartyRosterManager::EvaluateAutonomousNpcRecruitment(std::uint32_t a_vanguardBaseId,
                                                              std::uint32_t a_rangedBaseId,
                                                              std::uint32_t a_healerBaseId,
                                                              std::vector<DMDirective>& a_outDirectives,
                                                              std::uint32_t a_scoutBaseId)
    {
        if (OpenSlotCount() == 0)
        {
            return false;
        }

        const std::array<FollowerCandidate, 4> pool = {{
            {"Torbjorn Iron-Shield", a_vanguardBaseId, FollowerRole::Vanguard, 65.0, 45.0, false, false, true},
            {"Astrid Swift-String", a_rangedBaseId, FollowerRole::Ranged, 68.0, 42.0, false, false, true},
            {"Bror Dawn-Keeper", a_healerBaseId, FollowerRole::Healer, 64.0, 40.0, false, false, true},
            {"Svenja Trail-Eye", a_scoutBaseId, FollowerRole::Scout, 62.0, 38.0, false, false, true},
        }};

        auto isAlreadyInRoster = [this](std::string_view a_name) noexcept
        {
            for (const auto& s : _slots)
            {
                if (s.occupied && s.name == a_name)
                {
                    return true;
                }
            }
            return false;
        };

        const auto need = DeterminePriorityRoleNeed();
        const FollowerCandidate* best = nullptr;
        double bestScore = -1.0;

        for (const auto& cand : pool)
        {
            if (isAlreadyInRoster(cand.name) || IsNpcCandidateDead(cand.name))
            {
                continue;
            }
            const double score = ComputeCandidateWorthiness(cand, need);
            if (score > bestScore)
            {
                bestScore = score;
                best = &cand;
            }
        }

        if (!best)
        {
            return false;
        }
        return TryRecruitCandidate(*best, a_outDirectives);
    }

    void PartyRosterManager::SetSlotActorFormId(std::uint8_t a_slotIndex,
                                                  std::uint32_t a_refFormId) noexcept
    {
        if (a_slotIndex < 4)
        {
            _slots[a_slotIndex].actorFormId = a_refFormId;
        }
    }

    std::optional<std::uint8_t> PartyRosterManager::FindSlotByActorFormId(
        std::uint32_t a_refFormId) const noexcept
    {
        if (a_refFormId == 0u)
        {
            return std::nullopt;
        }
        for (std::uint8_t i = 0; i < 4; ++i)
        {
            if (_slots[i].occupied && !_slots[i].isPlayer && _slots[i].actorFormId == a_refFormId)
            {
                return i;
            }
        }
        return std::nullopt;
    }

    bool PartyRosterManager::IsNpcCandidateDead(std::string_view a_name) const noexcept
    {
        for (const auto& deadName : _fallenNpcCandidates)
        {
            if (deadName == a_name)
            {
                return true;
            }
        }
        return false;
    }

    void PartyRosterManager::UpdatePlayerStanding() noexcept
    {
        if (!IsPlayerInRoster())
        {
            _playerStanding = StandingRank::Outsider;
            return;
        }
        if (_playerWorthinessScore >= 110.0)
        {
            _playerStanding = StandingRank::Lieutenant;
        }
        else if (_playerWorthinessScore >= 65.0)
        {
            _playerStanding = StandingRank::SwornShield;
        }
        else
        {
            _playerStanding = StandingRank::Unproven;
        }
    }
} // namespace TrueBlood::Core
