#include "Core/DragonbornAgency.hpp"

#include <algorithm>
#include <cctype>

namespace TrueBlood::Core
{
    namespace
    {
        [[nodiscard]] bool ContainsCI(std::string_view a_haystack, std::string_view a_needle) noexcept
        {
            if (a_needle.empty() || a_haystack.size() < a_needle.size())
            {
                return false;
            }
            const auto it = std::search(
                a_haystack.begin(), a_haystack.end(),
                a_needle.begin(), a_needle.end(),
                [](char a, char b) {
                    return std::tolower(static_cast<unsigned char>(a)) ==
                           std::tolower(static_cast<unsigned char>(b));
                });
            return it != a_haystack.end();
        }
    } // namespace

    void DragonbornAgency::Reset()
    {
        _state = DragonbornEconomyState{};
        _life = DragonbornLifeState{};
        _rewards = FollowerRewardState{};
    }

    void DragonbornAgency::ImportFromState(const PersistentState& a_state)
    {
        _state = a_state.economy;
        _life = a_state.life;
        _rewards = a_state.followerRewards;
        if (_state.activeGoalReason.empty())
        {
            _state.activeGoalReason = std::string{ToString(_state.activeGoal)};
        }
    }

    void DragonbornAgency::ExportToState(PersistentState& a_state) const
    {
        a_state.economy = _state;
        a_state.life = _life;
        a_state.followerRewards = _rewards;
    }

    void DragonbornAgency::RecordLoot(std::uint32_t a_gold,
                                      std::uint32_t a_bones,
                                      std::uint32_t a_scales,
                                      bool a_fromChest,
                                      std::string_view a_questItemName)
    {
        _state.goldSeptims += a_gold;
        _state.dragonBonesCollected += a_bones;
        _state.dragonScalesCollected += a_scales;
        if (a_fromChest)
        {
            ++_state.chestsLootedCount;
        }
        if (!a_questItemName.empty())
        {
            const std::string item{a_questItemName};
            if (std::find(_state.questItemsSecured.begin(),
                          _state.questItemsSecured.end(),
                          item) == _state.questItemsSecured.end())
            {
                if (_state.questItemsSecured.size() >= 64u)
                {
                    _state.questItemsSecured.erase(_state.questItemsSecured.begin());
                }
                _state.questItemsSecured.push_back(item);
            }
        }
    }

    void DragonbornAgency::SyncGoldCount(std::uint32_t a_liveGold) noexcept
    {
        _state.goldSeptims = a_liveGold;
    }

    GoldSpendAction DragonbornAgency::EvaluateStrategy(double a_currentDay,
                                                       const CampaignNode& a_node,
                                                       const DragonbornState& a_dragonborn,
                                                       const CombatTelemetry& a_telemetry,
                                                       const PartyRosterManager& a_roster,
                                                       const AlduinThreatState& a_threat)
    {
        GoldSpendAction spend{};

        if (!_state.activeSidequestTitle.empty() && a_currentDay >= _state.activeSidequestUntilDay)
        {
            _state.activeSidequestTitle.clear();
            _state.activeSidequestUntilDay = 0.0;
        }

        if (!_state.activeSidequestTitle.empty() && !a_threat.worldCrisisActive)
        {
            _state.activeGoal = StrategicGoal::PursueCompanySidequest;
            _state.activeGoalReason = "Company voted detour: " + _state.activeSidequestTitle;
            return spend;
        }

        const bool atHoldStop =
            (a_dragonborn.status == DragonbornStatus::RestingAtHold ||
             a_dragonborn.status == DragonbornStatus::WoundedConvalescing);

        if (a_dragonborn.status == DragonbornStatus::WoundedConvalescing)
        {
            _state.activeGoal = StrategicGoal::RecoverAndResupply;
            _state.activeGoalReason =
                "Healing wounds at " + a_node.hold + " inn and stocking potions";
            if (_state.goldSeptims >= 60u)
            {
                _state.goldSeptims -= 60u;
                ++_state.innStaysPaid;
                _state.potionsPurchased += 2u;
                spend = GoldSpendAction{
                    .executed = true,
                    .goldSpent = 60u,
                    .potionsToAdd = 2u,
                    .purpose = "Inn stay & healing draughts at " + a_node.hold
                };
            }
            return spend;
        }

        if (a_node.id == "HelgenExit" || a_node.id == "Riverwood" ||
            a_node.id == "BleakFallsBarrow" || a_node.id == "WhiterunGate" ||
            a_node.id == "WesternWatchtower")
        {
            _state.activeGoal = StrategicGoal::PrepareForWatchtower;
            _state.activeGoalReason = "Securing Dragonstone & preparing for Western Watchtower";
        }
        else if (a_node.act == CampaignAct::Act3_Climax || a_node.id == "Skuldafn")
        {
            _state.activeGoal = StrategicGoal::AssaultSkuldafn;
            _state.activeGoalReason = "Preparing final strike against Alduin at Skuldafn";
        }
        else if (a_roster.OpenSlotCount() > 0 && a_roster.MaxUnlockedSlots() > 0)
        {
            const auto need = a_roster.DeterminePriorityRoleNeed();
            _state.activeGoal = StrategicGoal::RecruitMissingRole;
            _state.activeGoalReason =
                "Evaluating " + std::string{ToString(need)} + " candidates for open shield slot";
        }
        else if (a_telemetry.NeedsHealer() && _state.goldSeptims >= 75u && atHoldStop)
        {
            _state.activeGoal = StrategicGoal::GatherSuppliesAndPotions;
            _state.activeGoalReason = "Buying healing tonics in " + a_node.hold;
            _state.goldSeptims -= 75u;
            _state.potionsPurchased += 2u;
            spend = GoldSpendAction{
                .executed = true,
                .goldSpent = 75u,
                .potionsToAdd = 2u,
                .purpose = "Purchased healing potions at " + a_node.hold
            };
        }
        else if (a_dragonborn.dragonSoulsStored >= 1u && _state.goldSeptims >= 220u &&
                 _state.gearUpgradesPurchased < 3u && atHoldStop)
        {
            _state.activeGoal = StrategicGoal::ForgeBetterGear;
            _state.activeGoalReason = "Commissioning smithing upgrades in " + a_node.hold;
            _state.goldSeptims -= 220u;
            ++_state.gearUpgradesPurchased;
            spend = GoldSpendAction{
                .executed = true,
                .goldSpent = 220u,
                .potionsToAdd = 0u,
                .purpose = "Paid blacksmith for gear & honing in " + a_node.hold
            };
        }
        else
        {
            _state.activeGoal = StrategicGoal::SecureMainQuestObjective;
            _state.activeGoalReason = "Advancing campaign toward " + a_node.id + " (" + a_node.hold + ")";
        }

        return spend;
    }

    SidequestCategory DragonbornAgency::InferSidequestCategory(std::string_view a_title) noexcept
    {
        if (ContainsCI(a_title, "dragon") || ContainsCI(a_title, "wyrm"))
        {
            return SidequestCategory::DragonHunt;
        }
        if (ContainsCI(a_title, "bandit") || ContainsCI(a_title, "bounty") ||
            ContainsCI(a_title, "forsworn") || ContainsCI(a_title, "giant"))
        {
            return SidequestCategory::BanditBounty;
        }
        if (ContainsCI(a_title, "barrow") || ContainsCI(a_title, "ruin") ||
            ContainsCI(a_title, "dwemer") || ContainsCI(a_title, "treasure") ||
            ContainsCI(a_title, "relic"))
        {
            return SidequestCategory::TreasureDelve;
        }
        if (ContainsCI(a_title, "supply") || ContainsCI(a_title, "potions") ||
            ContainsCI(a_title, "ore") || ContainsCI(a_title, "escort"))
        {
            return SidequestCategory::SupplyRun;
        }
        return SidequestCategory::VillageAid;
    }

    SidequestPollResult DragonbornAgency::PollFollowersOnSidequest(std::string_view a_questTitle,
                                                                   SidequestCategory a_category,
                                                                   const PartyRosterManager& a_roster,
                                                                   const AlduinThreatState& a_threat,
                                                                   std::optional<bool> a_playerVote,
                                                                   double a_currentDay)
    {
        SidequestPollResult res{};
        res.questTitle = a_questTitle.empty() ? "Whiterun Hold Bounty" : std::string{a_questTitle};
        res.category = a_category;

        const bool crisis = a_threat.worldCrisisActive || a_threat.threatPercent >= 50.0;
        const auto& slots = a_roster.Slots();

        for (const auto& slot : slots)
        {
            if (!slot.unlocked || !slot.occupied || !slot.alive)
            {
                continue;
            }
            if (slot.isPlayer)
            {
                if (a_playerVote.has_value())
                {
                    const bool yes = *a_playerVote;
                    res.votes.push_back(FollowerVote{
                        .voterName = slot.name,
                        .role = slot.role,
                        .approve = yes,
                        .reason = yes ? "Recommended pursuing this lead"
                                      : "Urged staying on the Dragonborn's main trail"
                    });
                    if (yes)
                    {
                        ++res.yesVotes;
                    }
                    else
                    {
                        ++res.noVotes;
                    }
                }
                continue;
            }

            bool yes = false;
            std::string reason;
            switch (slot.role)
            {
            case FollowerRole::Vanguard:
                yes = (!crisis && (a_category == SidequestCategory::DragonHunt ||
                                   a_category == SidequestCategory::BanditBounty));
                reason = yes ? "Good fight to sharpen the shield-wall."
                             : (crisis ? "Alduin's threat is too high to stray."
                                       : "Prefers clear martial bounties over errands.");
                break;
            case FollowerRole::Ranged:
                yes = (!a_threat.worldCrisisActive &&
                       (a_category == SidequestCategory::DragonHunt ||
                        a_category == SidequestCategory::TreasureDelve ||
                        a_category == SidequestCategory::BanditBounty));
                reason = yes ? "Chance for high-value loot and clear targets."
                             : "Too risky while Alduin crisis rages.";
                break;
            case FollowerRole::Healer:
                yes = (!crisis && (a_category == SidequestCategory::VillageAid ||
                                   a_category == SidequestCategory::SupplyRun));
                reason = yes ? "Protects the holds and stocks our medical supplies."
                             : (crisis ? "Cannot delay the Dragonborn's quest at high threat."
                                       : "Wants us to conserve strength for the Main Quest.");
                break;
            case FollowerRole::Scout:
                yes = (!a_threat.worldCrisisActive &&
                       (a_category == SidequestCategory::TreasureDelve ||
                        a_category == SidequestCategory::DragonHunt ||
                        a_category == SidequestCategory::SupplyRun));
                reason = yes ? "Worth scouting ruins and hidden caches."
                             : "Trail ahead needs all eyes on Alduin.";
                break;
            default:
                yes = !crisis;
                reason = yes ? "Ready for a brief detour." : "Stay on mission.";
                break;
            }

            res.votes.push_back(FollowerVote{
                .voterName = slot.name,
                .role = slot.role,
                .approve = yes,
                .reason = std::move(reason)
            });
            if (yes)
            {
                ++res.yesVotes;
            }
            else
            {
                ++res.noVotes;
            }
        }

        if (res.votes.empty())
        {
            const bool soloOk = !a_threat.worldCrisisActive &&
                                (!a_playerVote.has_value() || *a_playerVote);
            res.approved = soloOk;
            if (soloOk)
            {
                res.yesVotes = 1u;
            }
        }
        else if (res.yesVotes > res.noVotes)
        {
            res.approved = true;
        }
        else if (res.yesVotes == res.noVotes)
        {
            // Lieutenant standing (or Hrolfrik's pragmatism on Hunts/Delves when player votes yes) breaks ties
            const bool playerYes = a_playerVote.value_or(false);
            res.approved = !a_threat.worldCrisisActive &&
                           (a_roster.PlayerStanding() == StandingRank::Lieutenant ||
                            (playerYes && (a_category == SidequestCategory::DragonHunt ||
                                           a_category == SidequestCategory::TreasureDelve)));
        }

        if (res.approved)
        {
            _state.activeSidequestTitle = res.questTitle;
            _state.activeSidequestUntilDay = a_currentDay + 0.75;
            _state.activeGoal = StrategicGoal::PursueCompanySidequest;
            _state.activeGoalReason = "Company voted yes: " + res.questTitle;
        }
        return res;
    }

    const std::vector<PremierSidequest>& DragonbornAgency::CanonicalPremierSidequests()
    {
        static const std::vector<PremierSidequest> kQuests = {
            {"MS13", "The Golden Claw (Bleak Falls Relic)", "Whiterun", CampaignAct::Act1_Awakening,
             SidequestCategory::TreasureDelve, GuildAllegiance::Undecided, 400u, 5.0},
            {"T03", "The Blessings of Nature (Eldergleam)", "Eastmarch", CampaignAct::Act1_Awakening,
             SidequestCategory::VillageAid, GuildAllegiance::Undecided, 350u, 5.0},
            {"DA05", "Ill Met by Moonlight (Falkreath Hunt)", "Falkreath", CampaignAct::Act2_Ascent,
             SidequestCategory::DragonHunt, GuildAllegiance::Undecided, 500u, 8.0},
            {"C01", "Companions: Proving Honor (Dustman's Cairn)", "Whiterun", CampaignAct::Act2_Ascent,
             SidequestCategory::TreasureDelve, GuildAllegiance::Companions, 600u, 12.0},
            {"DA09", "The Break of Dawn (Mount Kilkreath)", "Haafingar", CampaignAct::Act2_Ascent,
             SidequestCategory::TreasureDelve, GuildAllegiance::Undecided, 750u, 12.0},
            {"dunGauldur", "Forbidden Legend (Gauldur Amulet)", "Winterhold", CampaignAct::Act2_Ascent,
             SidequestCategory::TreasureDelve, GuildAllegiance::Undecided, 650u, 10.0},
            {"MS06", "The Wolf Queen Awakened (Potema)", "Haafingar", CampaignAct::Act2_Ascent,
             SidequestCategory::BanditBounty, GuildAllegiance::Undecided, 800u, 14.0},
            {"DLC1VQ01", "Dawnguard: Awakening (Dimhollow)", "The Rift", CampaignAct::Act2_Ascent,
             SidequestCategory::TreasureDelve, GuildAllegiance::Dawnguard, 700u, 12.0},
            {"DLC1LD", "Lost to the Ages (Aetherium Forge)", "The Reach", CampaignAct::Act3_Climax,
             SidequestCategory::TreasureDelve, GuildAllegiance::Undecided, 1200u, 15.0},
            {"DragonPriests", "Hunt the Dragon Priest Masks", "Skyrim", CampaignAct::Act3_Climax,
             SidequestCategory::DragonHunt, GuildAllegiance::Undecided, 1500u, 18.0}
        };
        return kQuests;
    }

    DailyRoutineActivity DragonbornAgency::EvaluateDailyRoutine(
        double a_gameHour,
        double a_currentDay,
        const CampaignNode& a_node,
        const DragonbornState& a_dragonborn,
        const AlduinThreatState& a_threat,
        const RuntimeConfig& a_config)
    {
        (void)a_currentDay;
        if (!std::isfinite(a_gameHour) || a_gameHour < 0.0 || a_gameHour > 24.0)
        {
            a_gameHour = 10.0;
        }
        _life.lastGameHour = a_gameHour;

        if (!a_config.enableDailyRoutines)
        {
            _life.currentActivity = DailyRoutineActivity::QuestingAndMarch;
            return _life.currentActivity;
        }

        if (a_dragonborn.status == DragonbornStatus::WoundedConvalescing)
        {
            _life.currentActivity = DailyRoutineActivity::Sleeping;
            return _life.currentActivity;
        }

        if (a_threat.worldCrisisActive || a_node.act == CampaignAct::Act3_Climax)
        {
            if (!_life.preferredRoutineOverride.empty())
            {
                _life.preferredRoutineOverride.clear();
            }
        }
        else if (!_life.preferredRoutineOverride.empty())
        {
            const std::string_view ov = _life.preferredRoutineOverride;
            if (ContainsCI(ov, "fish"))
            {
                _life.currentActivity = DailyRoutineActivity::Fishing;
                return _life.currentActivity;
            }
            if (ContainsCI(ov, "hunt"))
            {
                _life.currentActivity = DailyRoutineActivity::Hunting;
                return _life.currentActivity;
            }
            if (ContainsCI(ov, "alchemy") || ContainsCI(ov, "brew"))
            {
                _life.currentActivity = DailyRoutineActivity::AlchemyBrewing;
                return _life.currentActivity;
            }
            if (ContainsCI(ov, "cook") || ContainsCI(ov, "eat"))
            {
                _life.currentActivity = DailyRoutineActivity::CookingAndEating;
                return _life.currentActivity;
            }
            if (ContainsCI(ov, "sleep"))
            {
                _life.currentActivity = DailyRoutineActivity::Sleeping;
                return _life.currentActivity;
            }
            if (ContainsCI(ov, "gear") || ContainsCI(ov, "forge"))
            {
                _life.currentActivity = DailyRoutineActivity::GearMaintenance;
                return _life.currentActivity;
            }
            if (ContainsCI(ov, "war") || ContainsCI(ov, "council"))
            {
                _life.currentActivity = DailyRoutineActivity::WarAndCouncilPrep;
                return _life.currentActivity;
            }
            if (ContainsCI(ov, "quest"))
            {
                _life.currentActivity = DailyRoutineActivity::QuestingAndMarch;
                return _life.currentActivity;
            }
        }

        const bool atHoldStop = (a_dragonborn.status == DragonbornStatus::RestingAtHold) ||
                                (a_node.id == "Riverwood") || (a_node.id == "WhiterunGate");

        if (a_gameHour >= 22.0 || a_gameHour < 6.0)
        {
            _life.currentActivity = DailyRoutineActivity::Sleeping;
        }
        else if ((a_gameHour >= 6.0 && a_gameHour < 8.0) ||
                 (a_gameHour >= 18.0 && a_gameHour < 19.5))
        {
            _life.currentActivity = DailyRoutineActivity::CookingAndEating;
        }
        else if (a_gameHour >= 8.0 && a_gameHour < 9.5)
        {
            _life.currentActivity = DailyRoutineActivity::AlchemyBrewing;
        }
        else if (a_gameHour >= 9.5 && a_gameHour < 10.5)
        {
            _life.currentActivity = DailyRoutineActivity::GearMaintenance;
        }
        else if (a_gameHour >= 19.5 && a_gameHour < 22.0)
        {
            _life.currentActivity = DailyRoutineActivity::TavernSocializing;
        }
        else if ((a_node.act == CampaignAct::Act2_Ascent || a_node.id == "SeasonUnending") &&
                 !_life.councilPrepComplete && _life.warReadinessPercent < 80.0 && atHoldStop)
        {
            _life.currentActivity = DailyRoutineActivity::WarAndCouncilPrep;
        }
        else if (atHoldStop && a_gameHour >= 11.0 && a_gameHour < 13.0)
        {
            _life.currentActivity = DailyRoutineActivity::Fishing;
        }
        else if (atHoldStop && a_gameHour >= 13.0 && a_gameHour < 15.5)
        {
            _life.currentActivity = DailyRoutineActivity::Hunting;
        }
        else
        {
            _life.currentActivity = DailyRoutineActivity::QuestingAndMarch;
        }
        return _life.currentActivity;
    }

    void DragonbornAgency::RecordHabitOutcome(DailyRoutineActivity a_activity,
                                              std::uint32_t a_potionsBrewed,
                                              std::uint32_t a_poisonsBrewed,
                                              std::uint32_t a_meals,
                                              std::uint32_t a_fish,
                                              std::uint32_t a_gameHunted)
    {
        _life.potionsBrewed += a_potionsBrewed;
        _life.poisonsBrewed += a_poisonsBrewed;
        if (a_activity == DailyRoutineActivity::CookingAndEating || a_meals > 0u)
        {
            _life.mealsCooked += a_meals;
            _life.mealsEaten += a_meals;
        }
        _life.fishCaught += a_fish;
        _life.gameHunted += a_gameHunted;
        if (a_potionsBrewed > 0u || a_poisonsBrewed > 0u ||
            a_activity == DailyRoutineActivity::GearMaintenance ||
            a_activity == DailyRoutineActivity::WarAndCouncilPrep)
        {
            _life.warReadinessPercent = std::min(100.0, _life.warReadinessPercent + 2.5);
        }
    }

    bool DragonbornAgency::CompleteFinishedSidequestIfDue(double a_currentDay,
                                                          std::string& a_outTitle,
                                                          std::uint32_t& a_outRewardGold)
    {
        if (_state.activeSidequestTitle.empty() || a_currentDay < _state.activeSidequestUntilDay)
        {
            return false;
        }
        a_outTitle = _state.activeSidequestTitle;
        a_outRewardGold = 150u;
        for (const auto& pq : CanonicalPremierSidequests())
        {
            if (ContainsCI(a_outTitle, pq.title) || ContainsCI(pq.title, a_outTitle))
            {
                a_outRewardGold = pq.goldReward;
                _life.warReadinessPercent =
                    std::min(100.0, _life.warReadinessPercent + pq.warReadinessBonus);
                if (_life.completedPremierSidequests.size() < 32u &&
                    std::find(_life.completedPremierSidequests.begin(),
                              _life.completedPremierSidequests.end(),
                              pq.id) == _life.completedPremierSidequests.end())
                {
                    _life.completedPremierSidequests.push_back(pq.id);
                }
                break;
            }
        }
        _state.goldSeptims += a_outRewardGold;
        _state.activeSidequestTitle.clear();
        _state.activeSidequestUntilDay = 0.0;
        return true;
    }

    std::string DragonbornAgency::SuggestNextPremierSidequest(const CampaignNode& a_node) const
    {
        for (const auto& pq : CanonicalPremierSidequests())
        {
            if (static_cast<std::uint8_t>(a_node.act) < static_cast<std::uint8_t>(pq.minAct))
            {
                continue;
            }
            if (pq.requiredGuild != GuildAllegiance::Undecided &&
                _life.guildAllegiance != GuildAllegiance::Undecided &&
                pq.requiredGuild != _life.guildAllegiance)
            {
                continue;
            }
            if (std::find(_life.completedPremierSidequests.begin(),
                          _life.completedPremierSidequests.end(),
                          pq.id) == _life.completedPremierSidequests.end())
            {
                return pq.title;
            }
        }
        return "Bounty: Dragon Hunting in " + a_node.hold;
    }

    void DragonbornAgency::UpdateFactionAndWarPrep(const CampaignNode& a_node,
                                                   const DragonbornState& a_dragonborn,
                                                   const AlduinThreatState& a_threat,
                                                   const RuntimeConfig& a_config,
                                                   std::uint8_t a_activeFollowers)
    {
        if (ContainsCI(a_config.dragonbornGuildPreference, "companions"))
        {
            _life.guildAllegiance = GuildAllegiance::Companions;
        }
        else if (ContainsCI(a_config.dragonbornGuildPreference, "dawnguard"))
        {
            _life.guildAllegiance = GuildAllegiance::Dawnguard;
        }
        else if (ContainsCI(a_config.dragonbornGuildPreference, "college"))
        {
            _life.guildAllegiance = GuildAllegiance::CollegeOfWinterhold;
        }
        else if (ContainsCI(a_config.dragonbornGuildPreference, "vigilant"))
        {
            _life.guildAllegiance = GuildAllegiance::VigilantOfStendarr;
        }
        else if (_life.guildAllegiance == GuildAllegiance::Undecided &&
                 static_cast<std::uint8_t>(a_node.act) >= static_cast<std::uint8_t>(CampaignAct::Act1_Awakening) &&
                 a_node.id != "Riverwood")
        {
            if (a_threat.worldCrisisActive || a_dragonborn.timesFallen >= 2u)
            {
                _life.guildAllegiance = GuildAllegiance::Dawnguard;
            }
            else
            {
                _life.guildAllegiance = GuildAllegiance::Companions;
            }
        }

        if (ContainsCI(a_config.dragonbornWarStance, "imperial"))
        {
            _life.civilWarStance = CivilWarStance::ImperialLegion;
        }
        else if (ContainsCI(a_config.dragonbornWarStance, "stormcloak"))
        {
            _life.civilWarStance = CivilWarStance::Stormcloaks;
        }
        else if (ContainsCI(a_config.dragonbornWarStance, "neutral"))
        {
            _life.civilWarStance = CivilWarStance::NeutralMediator;
        }
        else if (static_cast<std::uint8_t>(a_node.act) >= static_cast<std::uint8_t>(CampaignAct::Act2_Ascent))
        {
            _life.civilWarStance = CivilWarStance::NeutralMediator;
        }

        double computed =
            static_cast<double>(a_dragonborn.armorTier) * 15.0 +
            static_cast<double>(a_activeFollowers) * 6.0 +
            static_cast<double>(_life.potionsBrewed + _life.poisonsBrewed) * 2.0 +
            static_cast<double>(_life.completedPremierSidequests.size()) * 8.0 +
            (a_dragonborn.HasShout(ShoutId::Dragonrend) ? 15.0 : 0.0);
        _life.warReadinessPercent = std::clamp(std::max(_life.warReadinessPercent, computed), 0.0, 100.0);

        if (a_node.id == "DragonsreachTrap" || a_node.id == "ThroatOfTheWorld" ||
            a_node.act == CampaignAct::Act3_Climax ||
            (static_cast<std::uint8_t>(a_node.act) >= static_cast<std::uint8_t>(CampaignAct::Act2_Ascent) &&
             _life.warReadinessPercent >= 60.0))
        {
            _life.councilPrepComplete = true;
        }
    }

    void DragonbornAgency::SetRoutineOverride(std::string_view a_override)
    {
        if (a_override.empty() || ContainsCI(a_override, "auto"))
        {
            _life.preferredRoutineOverride.clear();
        }
        else
        {
            _life.preferredRoutineOverride = std::string{a_override};
        }
    }

    std::vector<FollowerRewardGrant> DragonbornAgency::EvaluateFollowerRewards(
        double a_currentDay,
        std::size_t a_nodeIndex,
        const CampaignNode& a_node,
        bool a_watchtowerCompleted,
        bool a_climaxComplete,
        const PartyRosterManager& a_roster,
        const RuntimeConfig& a_config)
    {
        std::vector<FollowerRewardGrant> grants;
        if (!a_config.enableFollowerRewards)
        {
            return grants;
        }

        const bool inRoster = a_roster.IsPlayerInRoster();
        if (inRoster)
        {
            if (_rewards.lastServiceAccrualDay <= 0.0 || a_currentDay < _rewards.lastServiceAccrualDay)
            {
                _rewards.lastServiceAccrualDay = a_currentDay;
            }
            else
            {
                const double delta = std::clamp(a_currentDay - _rewards.lastServiceAccrualDay, 0.0, 4.0);
                _rewards.playerServiceDays += delta;
                _rewards.lastServiceAccrualDay = a_currentDay;
            }
        }
        else
        {
            _rewards.lastServiceAccrualDay = a_currentDay;
        }

        auto pushGrant = [&](std::string_view a_id,
                             std::string_view a_title,
                             std::string_view a_hud,
                             std::uint32_t a_formId,
                             std::uint32_t a_qty) {
            grants.push_back(FollowerRewardGrant{
                std::string{a_id},
                std::string{a_title},
                std::string{a_hud},
                a_formId,
                a_qty});
            ++_rewards.giftsGivenCount;
            if (_rewards.grantedRewardTitles.size() >= 32u)
            {
                _rewards.grantedRewardTitles.erase(_rewards.grantedRewardTitles.begin());
            }
            _rewards.grantedRewardTitles.push_back(std::string{a_title});
        };

        // 1. Service-duration milestone rewards for surviving in any of the 4 follower slots
        if (inRoster)
        {
            if ((_rewards.claimedServiceMask & 0x01u) == 0u && _rewards.playerServiceDays >= 3.0)
            {
                _rewards.claimedServiceMask |= 0x01u;
                pushGrant("service_3d",
                          "3-Day Shield Service: Vigorous Healing Potions",
                          "Hrolfrik gifts you 2 Vigorous Healing Potions for surviving 3 days in the shield-company!",
                          0x0003EAE3u,
                          2u);
            }
            if ((_rewards.claimedServiceMask & 0x02u) == 0u && _rewards.playerServiceDays >= 7.0)
            {
                _rewards.claimedServiceMask |= 0x02u;
                pushGrant("service_7d",
                          "7-Day Shield Service: Skyforge Steel Sword",
                          "Hrolfrik honors 7 days beside him with a Skyforge Steel Sword!",
                          0x0009F25Cu,
                          1u);
            }
            if ((_rewards.claimedServiceMask & 0x04u) == 0u && _rewards.playerServiceDays >= 14.0)
            {
                _rewards.claimedServiceMask |= 0x04u;
                pushGrant("service_14d",
                          "14-Day Veteran Oath: Elven Sword",
                          "14 days unbroken! Hrolfrik bestows an Elven Sword from his campaign spoils!",
                          0x000139A1u,
                          1u);
            }
        }

        // 2. Major main-plot artifact rewards for earned participation
        if ((_rewards.claimedPlotMask & 0x01u) == 0u &&
            a_watchtowerCompleted &&
            (inRoster || a_roster.BattleWitnessedWatchtower()))
        {
            _rewards.claimedPlotMask |= 0x01u;
            pushGrant("plot_watchtower",
                      "Watchtower Spoils: Amulet of Talos",
                      "For standing firm at Western Watchtower, Hrolfrik gifts you an Amulet of Talos!",
                      0x000CC846u,
                      1u);
        }
        if ((_rewards.claimedPlotMask & 0x02u) == 0u &&
            inRoster &&
            (a_nodeIndex >= 7u || (a_nodeIndex == 6u && a_node.cleared)))
        {
            _rewards.claimedPlotMask |= 0x02u;
            pushGrant("plot_ustengrav",
                      "Ustengrav Bounty: Elixirs of Resist Fire",
                      "For guarding Ustengrav's outer perimeter, Hrolfrik shares Elixirs of Resist Fire!",
                      0x0003EAEFu,
                      2u);
        }
        if ((_rewards.claimedPlotMask & 0x04u) == 0u &&
            inRoster &&
            (a_nodeIndex >= 8u || (a_nodeIndex == 7u && a_node.cleared)))
        {
            _rewards.claimedPlotMask |= 0x04u;
            pushGrant("plot_kynesgrove",
                      "Sahloknir Bounty: Glass Sword",
                      "For helping slay Sahloknir at Kynesgrove, Hrolfrik awards you a Glass Sword!",
                      0x000139A9u,
                      1u);
        }
        if ((_rewards.claimedPlotMask & 0x08u) == 0u &&
            inRoster &&
            (a_nodeIndex >= 12u || (a_nodeIndex == 11u && a_node.cleared)))
        {
            _rewards.claimedPlotMask |= 0x08u;
            pushGrant("plot_throat",
                      "Throat of the World: Ebony Sword",
                      "For enduring the duel atop the Throat of the World, Hrolfrik awards you an Ebony Sword!",
                      0x000139B1u,
                      1u);
        }
        if ((_rewards.claimedPlotMask & 0x10u) == 0u &&
            inRoster &&
            a_climaxComplete)
        {
            _rewards.claimedPlotMask |= 0x10u;
            pushGrant("plot_sovngarde",
                      "Sovngarde Victor Relic: Daedric Sword",
                      "Hero of Sovngarde! Hrolfrik awards you a Daedric Sword from the World-Eater's fall!",
                      0x000139B9u,
                      1u);
        }

        return grants;
    }

    bool DragonbornAgency::CanOfferNeedProvision(double a_currentDay) const noexcept
    {
        return (a_currentDay - _rewards.lastNeedProvisionDay) >= 0.75;
    }

    void DragonbornAgency::RecordNeedProvision(double a_currentDay, std::string_view a_itemTitle)
    {
        _rewards.lastNeedProvisionDay = a_currentDay;
        ++_rewards.giftsGivenCount;
        if (!a_itemTitle.empty())
        {
            if (_rewards.grantedRewardTitles.size() >= 32u)
            {
                _rewards.grantedRewardTitles.erase(_rewards.grantedRewardTitles.begin());
            }
            _rewards.grantedRewardTitles.push_back(std::string{a_itemTitle});
        }
    }
} // namespace TrueBlood::Core
