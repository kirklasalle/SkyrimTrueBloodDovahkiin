#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace TrueBlood::Core
{
    enum class PacingMode : std::uint8_t
    {
        Elastic = 0,
        Strict = 1
    };

    enum class MortalityMode : std::uint8_t
    {
        Standard = 0,
        Lineage = 1
    };

    enum class VulnerabilityMode : std::uint8_t
    {
        HeroicRetreat = 0,
        HardcoreAlduinEscalation = 1
    };

    enum class FollowerRole : std::uint8_t
    {
        Unassigned = 0,
        Vanguard = 1,
        Ranged = 2,
        Healer = 3,
        Scout = 4
    };

    enum class StandingRank : std::uint8_t
    {
        Outsider = 0,
        Unproven = 1,
        SwornShield = 2,
        Lieutenant = 3
    };

    enum class CampaignAct : std::uint8_t
    {
        Prologue = 0,
        Act1_Awakening = 1,
        Act2_Ascent = 2,
        Act3_Climax = 3,
        Epilogue_Victory = 4
    };

    enum class SimulationTier : std::uint8_t
    {
        Macro = 0,
        SeamHandoff = 1,
        Micro = 2
    };

    enum class DragonbornStatus : std::uint8_t
    {
        ActiveMarch = 0,
        InCombat = 1,
        RestingAtHold = 2,
        WoundedConvalescing = 3,
        CampaignComplete = 4
    };

    enum class PlayerHealthState : std::uint8_t
    {
        Healthy = 0,
        Bleedout = 1,
        WoundedRecovery = 2,
        Dead = 3
    };

    enum class ClimaxOutcome : std::uint8_t
    {
        Undecided = 0,
        StandaloneVictory = 1,
        EarnedPassage = 2,
        LegendEnding = 3
    };

    enum class SaveAdoptionKind : std::uint8_t
    {
        FreshNewGame = 0,
        PreWatchtowerAdopted = 1,
        MidCampaignAdopted = 2,
        PostAlduinEpilogue = 3
    };

    struct VanillaQuestSnapshot
    {
        std::uint32_t formId{0};
        std::uint16_t stage{0};
        bool wasRunning{false};
        bool wasCompleted{false};
        bool wasEnabled{true};
    };

    enum class ArmorTier : std::uint8_t
    {
        IronAndStudded = 0,
        SteelPlate = 1,
        NordicCarved = 2,
        Dragonbone = 3
    };

    enum class ShoutId : std::uint8_t
    {
        UnrelentingForce = 0,
        WhirlwindSprint = 1,
        FireBreath = 2,
        BecomeEthereal = 3,
        ClearSkies = 4,
        Dragonrend = 5,
        CallDragon = 6
    };

    enum class DirectiveType : std::uint8_t
    {
        None = 0,
        SuppressPlayerMainQuest,
        SyncCampaignNode,
        UnlockDragonbornShout,
        UpgradeDragonbornGear,
        ApplyAsymmetricLevel,
        ApplyNativePackage,
        SpawnOrSyncDragonborn,
        GiveStarterBooks,
        UnlockWhiterunGate,
        EnableWorldDragonsAndCivilWar,
        PlayGreybeardThunder,
        RedirectDragonSoulVfx,
        TriggerWatchtowerEvent,
        EnterPlayerBleedout,
        ApplyPlayerTraumaDebuff,
        ClearPlayerTraumaDebuff,
        ExecutePlayerTrueDeath,
        IssueSquadOrder,
        RecruitFollower,
        DismissFollower,
        DispatchCourierBrief,
        ExecuteHeroicRetreat,
        EscalateAlduinThreat,
        TriggerLineageReset,
        ApplyDungeonAftermath,
        GrantSkuldafnPassage,
        TriggerLegendEnding,
        CompleteCampaignClimax,
        PrepareCleanUninstall,
        PromptPostAlduinEpilogue,
        SpendDragonbornGold,
        NotifyPlayer,
        RequestMilestoneAutosave,
        UpdateLastKnownMapMarker,
        GrantFollowerReward
    };

    enum class StrategicGoal : std::uint8_t
    {
        PrepareForWatchtower = 0,
        GatherSuppliesAndPotions = 1,
        ForgeBetterGear = 2,
        RecruitMissingRole = 3,
        SecureMainQuestObjective = 4,
        RecoverAndResupply = 5,
        PursueCompanySidequest = 6,
        AssaultSkuldafn = 7
    };

    enum class SidequestCategory : std::uint8_t
    {
        DragonHunt = 0,
        BanditBounty = 1,
        TreasureDelve = 2,
        VillageAid = 3,
        SupplyRun = 4
    };

    struct FollowerVote
    {
        std::string voterName;
        FollowerRole role{FollowerRole::Unassigned};
        bool approve{false};
        std::string reason;
    };

    struct SidequestPollResult
    {
        std::string questTitle;
        SidequestCategory category{SidequestCategory::BanditBounty};
        bool approved{false};
        std::uint32_t yesVotes{0};
        std::uint32_t noVotes{0};
        std::vector<FollowerVote> votes;
    };

    struct DragonbornEconomyState
    {
        std::uint32_t goldSeptims{150u};
        std::uint32_t dragonBonesCollected{0u};
        std::uint32_t dragonScalesCollected{0u};
        std::uint32_t chestsLootedCount{0u};
        std::uint32_t potionsPurchased{0u};
        std::uint32_t gearUpgradesPurchased{0u};
        std::uint32_t innStaysPaid{0u};
        StrategicGoal activeGoal{StrategicGoal::PrepareForWatchtower};
        std::string activeGoalReason{"Preparing for the Western Watchtower prospect"};
        std::string activeSidequestTitle;
        double activeSidequestUntilDay{0.0};
        std::vector<std::string> questItemsSecured;
    };

    enum class DailyRoutineActivity : std::uint8_t
    {
        Sleeping = 0,
        CookingAndEating = 1,
        AlchemyBrewing = 2,
        GearMaintenance = 3,
        Fishing = 4,
        Hunting = 5,
        TavernSocializing = 6,
        WarAndCouncilPrep = 7,
        QuestingAndMarch = 8
    };

    enum class GuildAllegiance : std::uint8_t
    {
        Undecided = 0,
        Companions = 1,
        Dawnguard = 2,
        CollegeOfWinterhold = 3,
        VigilantOfStendarr = 4
    };

    enum class CivilWarStance : std::uint8_t
    {
        NeutralMediator = 0,
        ImperialLegion = 1,
        Stormcloaks = 2
    };

    struct PremierSidequest
    {
        std::string id;
        std::string title;
        std::string hold;
        CampaignAct minAct{CampaignAct::Act1_Awakening};
        SidequestCategory category{SidequestCategory::BanditBounty};
        GuildAllegiance requiredGuild{GuildAllegiance::Undecided};
        std::uint32_t goldReward{150u};
        double warReadinessBonus{6.0};
    };

    struct DragonbornLifeState
    {
        DailyRoutineActivity currentActivity{DailyRoutineActivity::QuestingAndMarch};
        double lastGameHour{10.0};
        std::uint32_t mealsCooked{0u};
        std::uint32_t mealsEaten{0u};
        std::uint32_t potionsBrewed{0u};
        std::uint32_t poisonsBrewed{0u};
        std::uint32_t fishCaught{0u};
        std::uint32_t gameHunted{0u};
        GuildAllegiance guildAllegiance{GuildAllegiance::Undecided};
        CivilWarStance civilWarStance{CivilWarStance::NeutralMediator};
        double warReadinessPercent{0.0};
        bool councilPrepComplete{false};
        std::string preferredRoutineOverride;
        std::vector<std::string> completedPremierSidequests;
    };

    struct LastKnownSightingState
    {
        std::string hold{"Whiterun"};
        std::string source{"Unreported"};
        std::string label{"True Dragonborn — Last Sighting"};
        double gameDay{0.0};
        float worldX{0.0f};
        float worldY{0.0f};
        float worldZ{0.0f};
        std::uint32_t markerRefFormId{0u};
        bool known{false};
    };

    struct FollowerRewardState
    {
        double playerServiceDays{0.0};
        double lastServiceAccrualDay{0.0};
        std::uint32_t claimedServiceMask{0u};
        std::uint32_t claimedPlotMask{0u};
        double lastNeedProvisionDay{-10.0};
        std::uint32_t giftsGivenCount{0u};
        std::vector<std::string> grantedRewardTitles;
    };

    struct CampaignNode
    {
        std::string id;
        CampaignAct act{CampaignAct::Prologue};
        std::string hold;
        double travelDays{0.5};
        double restHoldDays{0.0};
        std::uint8_t recommendedParty{0};
        std::string aftermathKey;
        std::uint32_t landmarkMarkerFormId{0};
        float worldX{0.0f};
        float worldY{0.0f};
        float worldZ{0.0f};
        bool visited{false};
        bool cleared{false};
    };

    struct CombatTelemetry
    {
        double aerialDamageTaken{0.0};
        std::uint32_t flankStaggers{0};
        std::uint32_t potionsBurned{0};
        std::uint32_t ambushCount{0};
        std::uint32_t dragonsSlain{0};
        std::uint32_t battlesSurvivedTogether{0};

        [[nodiscard]] bool NeedsRanged(double a_threshold = 180.0) const noexcept
        {
            return aerialDamageTaken >= a_threshold;
        }
        [[nodiscard]] bool NeedsVanguard(std::uint32_t a_threshold = 5) const noexcept
        {
            return flankStaggers >= a_threshold;
        }
        [[nodiscard]] bool NeedsHealer(std::uint32_t a_threshold = 4) const noexcept
        {
            return potionsBurned >= a_threshold;
        }
        [[nodiscard]] bool NeedsScout(std::uint32_t a_threshold = 2) const noexcept
        {
            return ambushCount >= a_threshold;
        }
    };

    struct FollowerSlot
    {
        std::uint8_t slotIndex{0};
        bool unlocked{false};
        bool occupied{false};
        bool isPlayer{false};
        bool alive{true};
        std::uint32_t actorFormId{0};
        std::string name;
        FollowerRole role{FollowerRole::Unassigned};
        double trust{0.0};
        double combatContribution{0.0};
        std::uint32_t injuriesSustained{0};
    };

    struct FollowerCandidate
    {
        std::string name;
        std::uint32_t actorFormId{0};
        FollowerRole preferredRole{FollowerRole::Vanguard};
        double baseCombatSkill{40.0};
        double localRenown{15.0};
        bool isPlayer{false};
        bool battleWitnessedWatchtower{false};
        bool alive{true};
    };

    struct DragonbornState
    {
        std::string name{"Hrolfrik Storm-Blade"};
        std::uint16_t level{11};
        std::uint16_t appliedScaledLevel{11};
        ArmorTier armorTier{ArmorTier::IronAndStudded};
        std::uint32_t unlockedShoutsMask{0};
        std::uint32_t dragonSoulsStored{0};
        double honorScore{65.0};
        double ruthlessnessScore{25.0};
        DragonbornStatus status{DragonbornStatus::ActiveMarch};
        double convalescenceEndDay{0.0};
        std::uint32_t timesFallen{0};

        [[nodiscard]] bool HasShout(ShoutId a_shout) const noexcept
        {
            const auto bit = static_cast<std::uint32_t>(1u) << static_cast<std::uint32_t>(a_shout);
            return (unlockedShoutsMask & bit) != 0u;
        }

        void GrantShout(ShoutId a_shout) noexcept
        {
            const auto bit = static_cast<std::uint32_t>(1u) << static_cast<std::uint32_t>(a_shout);
            unlockedShoutsMask |= bit;
        }
    };

    struct AlduinThreatState
    {
        double threatPercent{0.0};
        std::uint32_t escalationEvents{0};
        bool worldCrisisActive{false};
        double ambushCadenceMultiplier{1.0};
    };

    struct UnclaimedDragonRecord
    {
        std::string locationHold;
        std::string dragonName;
        double slainDay{0.0};
        bool reportedToDragonborn{false};
        bool soulClaimed{false};
    };

    struct WordWallSighting
    {
        std::string locationName;
        std::string hold;
        double discoveredDay{0.0};
        bool reportedToDragonborn{false};
        bool absorbedByDragonborn{false};
    };

    struct FallenCharacterRecord
    {
        std::string characterName;
        std::string deathHold;
        std::string campaignNodeId;
        double diedOnDay{0.0};
        std::uint16_t levelAtDeath{1};
        StandingRank rankAtDeath{StandingRank::Outsider};
    };

    struct LedgerEntry
    {
        double dayStamp{0.0};
        std::string hold;
        std::string source;
        std::string summary;
    };

    struct DMDirective
    {
        DirectiveType type{DirectiveType::None};
        std::string targetId;
        std::string detail;
        std::uint32_t numericValue{0};
        double scalarValue{0.0};
    };

    struct WorldClockState
    {
        double gameDaysPassed{0.0};
        double helgenExitDay{0.0};
        double nodeEnteredDay{0.0};
        double restHoldUntilDay{0.0};
        bool initialized{false};
    };

    struct PersistentState
    {
        WorldClockState clock{};
        bool helgenExited{false};
        bool watchtowerTriggered{false};
        bool watchtowerCompleted{false};
        bool whiterunGateUnlocked{false};
        bool greybeardThunderFired{false};
        bool civilWarGateLifted{false};
        std::uint32_t currentNodeIndex{0};
        SimulationTier simulationTier{SimulationTier::Macro};
        std::uint32_t dragonbornRefFormId{0};
        std::uint32_t mirmulnirRefFormId{0};
        std::uint32_t wordsSuppressedCount{0};
        std::uint32_t soulsRedirectedCount{0};

        DragonbornState dragonborn{};
        AlduinThreatState alduinThreat{};

        std::uint8_t maxUnlockedSlots{0};
        std::array<FollowerSlot, 4> slots{};
        CombatTelemetry telemetry{};
        double playerWorthinessScore{0.0};
        StandingRank playerStanding{StandingRank::Outsider};
        std::uint32_t playerFriendlyFireStrikes{0};
        bool playerBattleWitnessedWatchtower{false};
        FollowerRole playerPreferredRole{FollowerRole::Vanguard};
        std::string playerName{"Adventurer"};
        std::uint16_t playerLevel{1};

        PlayerHealthState playerHealthState{PlayerHealthState::Healthy};
        double playerBleedoutRemainingSec{0.0};
        double playerInjuryEndDay{0.0};
        std::uint32_t playerInjuryStacks{0};

        std::uint32_t broadsheetIssue{0};
        std::string latestBroadsheetText;
        std::vector<std::string> clearedAftermathKeys;
        std::vector<UnclaimedDragonRecord> unclaimedDragons;
        std::vector<WordWallSighting> wordWallSightings;
        std::vector<FallenCharacterRecord> hallOfTheFallen;
        std::vector<LedgerEntry> trackersLedger;
        std::vector<std::string> fallenNpcCandidates;

        ClimaxOutcome climaxOutcome{ClimaxOutcome::Undecided};
        bool earnedSkuldafnPassage{false};
        bool legendEndingTriggered{false};
        double sovngardeVictoryDay{0.0};
        std::vector<std::uint32_t> appliedAftermathCellIds;

        SaveAdoptionKind adoptionKind{SaveAdoptionKind::FreshNewGame};
        bool adoptedMidSave{false};
        bool preserveExistingPlayerShouts{false};
        bool uninstallPrepared{false};
        std::uint32_t baselineNodeIndex{0};
        std::vector<VanillaQuestSnapshot> baselineVanillaQuests;
        std::vector<std::uint32_t> silencedWordWallRefIds;

        double watchtowerCompletedDay{0.0};
        DragonbornEconomyState economy{};
        DragonbornLifeState life{};

        std::uint32_t campFireRefFormId{0u};
        std::uint32_t campBedrollRefFormId{0u};
        std::uint32_t milestoneAutosaveMask{0u};
        LastKnownSightingState lastKnownSighting{};
        FollowerRewardState followerRewards{};
    };

    [[nodiscard]] constexpr std::string_view ToString(PacingMode a_mode) noexcept
    {
        return a_mode == PacingMode::Strict ? "Strict" : "Elastic";
    }

    [[nodiscard]] constexpr std::string_view ToString(MortalityMode a_mode) noexcept
    {
        return a_mode == MortalityMode::Lineage ? "Lineage" : "Standard";
    }

    [[nodiscard]] constexpr std::string_view ToString(VulnerabilityMode a_mode) noexcept
    {
        return a_mode == VulnerabilityMode::HardcoreAlduinEscalation
                   ? "HardcoreAlduinEscalation"
                   : "HeroicRetreat";
    }

    [[nodiscard]] constexpr std::string_view ToString(FollowerRole a_role) noexcept
    {
        switch (a_role)
        {
        case FollowerRole::Vanguard:
            return "Vanguard";
        case FollowerRole::Ranged:
            return "Ranged";
        case FollowerRole::Healer:
            return "Healer";
        case FollowerRole::Scout:
            return "Scout";
        default:
            return "Unassigned";
        }
    }

    [[nodiscard]] constexpr std::string_view ToString(StandingRank a_rank) noexcept
    {
        switch (a_rank)
        {
        case StandingRank::Unproven:
            return "Unproven";
        case StandingRank::SwornShield:
            return "Sworn Shield";
        case StandingRank::Lieutenant:
            return "Lieutenant";
        default:
            return "Outsider";
        }
    }

    [[nodiscard]] constexpr std::string_view ToString(CampaignAct a_act) noexcept
    {
        switch (a_act)
        {
        case CampaignAct::Act1_Awakening:
            return "Act I: Awakening";
        case CampaignAct::Act2_Ascent:
            return "Act II: Ascent";
        case CampaignAct::Act3_Climax:
            return "Act III: Climax";
        case CampaignAct::Epilogue_Victory:
            return "Epilogue: Victory";
        default:
            return "Prologue";
        }
    }

    [[nodiscard]] constexpr std::string_view ToString(DragonbornStatus a_status) noexcept
    {
        switch (a_status)
        {
        case DragonbornStatus::InCombat:
            return "In Combat";
        case DragonbornStatus::RestingAtHold:
            return "Resting at Hold";
        case DragonbornStatus::WoundedConvalescing:
            return "Wounded Convalescing";
        case DragonbornStatus::CampaignComplete:
            return "Campaign Complete";
        default:
            return "Active March";
        }
    }

    [[nodiscard]] constexpr std::string_view ToString(ArmorTier a_tier) noexcept
    {
        switch (a_tier)
        {
        case ArmorTier::SteelPlate:
            return "Steel Plate";
        case ArmorTier::NordicCarved:
            return "Nordic Carved";
        case ArmorTier::Dragonbone:
            return "Dragonbone";
        default:
            return "Iron & Studded Nord";
        }
    }

    [[nodiscard]] constexpr std::string_view ToString(ShoutId a_shout) noexcept
    {
        switch (a_shout)
        {
        case ShoutId::UnrelentingForce:
            return "Unrelenting Force";
        case ShoutId::WhirlwindSprint:
            return "Whirlwind Sprint";
        case ShoutId::FireBreath:
            return "Fire Breath";
        case ShoutId::BecomeEthereal:
            return "Become Ethereal";
        case ShoutId::ClearSkies:
            return "Clear Skies";
        case ShoutId::Dragonrend:
            return "Dragonrend";
        case ShoutId::CallDragon:
            return "Call Dragon";
        default:
            return "Unknown Shout";
        }
    }

    [[nodiscard]] constexpr std::string_view ToString(ClimaxOutcome a_outcome) noexcept
    {
        switch (a_outcome)
        {
        case ClimaxOutcome::StandaloneVictory:
            return "Standalone Victory";
        case ClimaxOutcome::EarnedPassage:
            return "Earned Passage";
        case ClimaxOutcome::LegendEnding:
            return "The Legend Ending";
        default:
            return "Undecided";
        }
    }

    [[nodiscard]] constexpr std::string_view ToString(SaveAdoptionKind a_kind) noexcept
    {
        switch (a_kind)
        {
        case SaveAdoptionKind::PreWatchtowerAdopted:
            return "Pre-Watchtower Mid-Save";
        case SaveAdoptionKind::MidCampaignAdopted:
            return "Mid-Campaign Handoff";
        case SaveAdoptionKind::PostAlduinEpilogue:
            return "Post-Alduin Epilogue";
        default:
            return "Fresh Helgen Start";
        }
    }

    [[nodiscard]] constexpr std::string_view ToString(StrategicGoal a_goal) noexcept
    {
        switch (a_goal)
        {
        case StrategicGoal::GatherSuppliesAndPotions:
            return "Gather Supplies & Potions";
        case StrategicGoal::ForgeBetterGear:
            return "Upgrade Arms & Armor";
        case StrategicGoal::RecruitMissingRole:
            return "Recruit Missing Shield Role";
        case StrategicGoal::SecureMainQuestObjective:
            return "Advance Main Quest";
        case StrategicGoal::RecoverAndResupply:
            return "Convalesce & Resupply";
        case StrategicGoal::PursueCompanySidequest:
            return "Company Sidequest Detour";
        case StrategicGoal::AssaultSkuldafn:
            return "Assault Skuldafn & Alduin";
        default:
            return "Prepare for Western Watchtower";
        }
    }

    [[nodiscard]] constexpr std::string_view ToString(DailyRoutineActivity a_act) noexcept
    {
        switch (a_act)
        {
        case DailyRoutineActivity::Sleeping:
            return "Sleeping / Resting";
        case DailyRoutineActivity::CookingAndEating:
            return "Cooking & Eating";
        case DailyRoutineActivity::AlchemyBrewing:
            return "Brewing Potions & Poisons";
        case DailyRoutineActivity::GearMaintenance:
            return "Honing Steel & Armor";
        case DailyRoutineActivity::Fishing:
            return "Fishing at Riverbank";
        case DailyRoutineActivity::Hunting:
            return "Hunting Wild Game";
        case DailyRoutineActivity::TavernSocializing:
            return "Hearth & Tavern Evening";
        case DailyRoutineActivity::WarAndCouncilPrep:
            return "War & Season Unending Prep";
        default:
            return "Questing & Campaign March";
        }
    }

    [[nodiscard]] constexpr std::string_view ToString(GuildAllegiance a_guild) noexcept
    {
        switch (a_guild)
        {
        case GuildAllegiance::Companions:
            return "The Companions";
        case GuildAllegiance::Dawnguard:
            return "The Dawnguard";
        case GuildAllegiance::CollegeOfWinterhold:
            return "College of Winterhold";
        case GuildAllegiance::VigilantOfStendarr:
            return "Vigilants of Stendarr";
        default:
            return "Independent Nord";
        }
    }

    [[nodiscard]] constexpr std::string_view ToString(CivilWarStance a_stance) noexcept
    {
        switch (a_stance)
        {
        case CivilWarStance::ImperialLegion:
            return "Imperial Legion";
        case CivilWarStance::Stormcloaks:
            return "Stormcloaks";
        default:
            return "Neutral Truce (Season Unending)";
        }
    }
} // namespace TrueBlood::Core
