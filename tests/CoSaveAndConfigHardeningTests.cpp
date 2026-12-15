#include "Core/Config.hpp"
#include "Core/CoSaveCodec.hpp"
#include "Core/DragonbornAgency.hpp"
#include "Core/DungeonMaster.hpp"
#include "Core/JsonLite.hpp"
#include "Core/SaveStateReconciler.hpp"
#include "Core/WorldClock.hpp"
#include "TestSupport.hpp"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <vector>

using namespace TrueBlood::Core;

namespace
{
    [[nodiscard]] std::filesystem::path FindConfigPath(std::string_view a_filename)
    {
        std::filesystem::path cur = std::filesystem::current_path();
        for (int depth = 0; depth < 6; ++depth)
        {
            const auto cand = cur / "config" / a_filename;
            if (std::filesystem::exists(cand))
            {
                return cand;
            }
            if (!cur.has_parent_path())
            {
                break;
            }
            cur = cur.parent_path();
        }
        return std::filesystem::path{"config"} / a_filename;
    }
} // namespace

int main()
{
    // 1. CoSaveCodec rejects truncated payloads & out-of-range enum discriminants safely
    {
        RuntimeConfig cfg{};
        DungeonMaster dm;
        dm.Reset(cfg);
        dm.OnHelgenExited(1.0, "Kirk", 4);
        const auto valid = dm.ExportState();

        auto campaignBytes = CoSaveCodec::EncodeCampaign(valid);
        TBD_ASSERT(campaignBytes.size() > 60u);

        // Truncated payload must fail cleanly
        auto truncated = campaignBytes;
        truncated.resize(16u);
        PersistentState out{};
        TBD_ASSERT(!CoSaveCodec::DecodeCampaign(truncated, out, CoSaveCodec::kSerializationVersion));

        // Poison WorldClock gameDaysPassed with quiet_NaN -> DecodeCampaign must reject!
        auto nanPayload = campaignBytes;
        const double qnan = std::numeric_limits<double>::quiet_NaN();
        std::memcpy(nanPayload.data(), &qnan, sizeof(double));
        TBD_ASSERT(!CoSaveCodec::DecodeCampaign(nanPayload, out, CoSaveCodec::kSerializationVersion));

        // Poison Mortality healthState enum byte with 0xFE -> DecodeMortality must reject cleanly without clobbering `out`!
        const auto savedPlayerName = out.playerName;
        auto mortBytes = CoSaveCodec::EncodeMortality(valid);
        mortBytes[0] = 0xFEu;
        TBD_ASSERT(!CoSaveCodec::DecodeMortality(mortBytes, out));

        // SEC-02: Transactional decode & out-of-range roster bounds check
        PersistentState sentinel{};
        sentinel.playerName = "SentinelHero";
        sentinel.currentNodeIndex = 7u;
        TBD_ASSERT(!CoSaveCodec::DecodeCampaign(nanPayload, sentinel, CoSaveCodec::kSerializationVersion));
        TBD_ASSERT(sentinel.playerName == "SentinelHero");
        TBD_ASSERT(sentinel.currentNodeIndex == 7u);

        auto badRoster = CoSaveCodec::EncodeRoster(valid);
        badRoster[0] = 9u; // maxUnlockedSlots > 4
        TBD_ASSERT(!CoSaveCodec::DecodeRoster(badRoster, sentinel, CoSaveCodec::kSerializationVersion));
        TBD_ASSERT(sentinel.playerName == "SentinelHero");

        // CRIT-04: Co-Save v7 round-trip of appliedScaledLevel
        PersistentState v7State = valid;
        v7State.dragonborn.appliedScaledLevel = 34u;
        const auto v7Bytes = CoSaveCodec::EncodeCampaign(v7State);
        PersistentState v7Decoded{};
        TBD_ASSERT(CoSaveCodec::DecodeCampaign(v7Bytes, v7Decoded, CoSaveCodec::kSerializationVersion));
        TBD_ASSERT(v7Decoded.dragonborn.appliedScaledLevel == 34u);
        (void)savedPlayerName;
    }

    // 2. WorldClock::ImportState sanitizes NaN/Inf/negative days
    {
        WorldClock clk;
        WorldClockState poisoned{
            .gameDaysPassed = std::numeric_limits<double>::quiet_NaN(),
            .helgenExitDay = -5.0,
            .nodeEnteredDay = std::numeric_limits<double>::infinity(),
            .restHoldUntilDay = 3.0,
            .initialized = true
        };
        clk.ImportState(poisoned);
        TBD_ASSERT(std::isfinite(clk.State().gameDaysPassed) && clk.State().gameDaysPassed == 0.0);
        TBD_ASSERT(clk.State().helgenExitDay == 0.0);
        TBD_ASSERT(clk.State().nodeEnteredDay == 0.0);
        TBD_ASSERT(clk.State().restHoldUntilDay == 3.0);
    }

    // 3. JsonLite parses ALL config/DragonbornProfile.json & config/CampaignGraph.json fields
    {
        RuntimeConfig cfg{};
        const auto profilePath = FindConfigPath("DragonbornProfile.json");
        TBD_ASSERT(cfg.LoadProfileJson(profilePath));
        TBD_ASSERT(cfg.dragonbornName == "Hrolfrik Storm-Blade");
        TBD_ASSERT(cfg.actLevelFloors[0] == 11 && cfg.actLevelFloors[1] == 20 && cfg.actLevelFloors[2] == 32);
        TBD_ASSERT(cfg.actLevelCeilings[0] == 24 && cfg.actLevelCeilings[1] == 42 && cfg.actLevelCeilings[2] == 60);
        TBD_ASSERT(cfg.temperamentPragmatism > 0.7);
        TBD_ASSERT(cfg.slotWorthinessMinimums[0] == 35.0 && cfg.slotWorthinessMinimums[3] == 70.0);

        CampaignDirector cd;
        const auto graphPath = FindConfigPath("CampaignGraph.json");
        TBD_ASSERT(cd.LoadGraphOverridesFromJson(graphPath));
        TBD_ASSERT(cd.Nodes()[4].id == "WesternWatchtower");
        TBD_ASSERT(cd.Nodes()[4].landmarkMarkerFormId == 0x000DB889u);
        TBD_ASSERT(cd.Nodes()[14].id == "Sovngarde");

        // Oversized/malformed JSON rejects cleanly & SEC-03 AsInt range check avoids UB
        JsonValue badVal;
        TBD_ASSERT(!ParseJsonString("{\"a\":", badVal));
        JsonValue hugeNum{1e30};
        TBD_ASSERT(hugeNum.AsInt(42) == 42);

        // SEC-03 & CRIT-10: INI NaN rejection, End>=Start normalization, and JSON->INI override order
        const auto poisonIni = std::filesystem::temp_directory_path() / "tbd_sec03_poison.ini";
        {
            std::ofstream f(poisonIni);
            f << "[General]\n"
              << "fTickIntervalSeconds=nan\n"
              << "[Progression]\n"
              << "fWatchtowerWindowStartDays=5.0\n"
              << "fWatchtowerWindowEndDays=2.0\n"
              << "iAsymmetricLevelOffset=12\n"
              << "[Roster]\n"
              << "iMaxFollowers=2\n";
        }
        RuntimeConfig layeredCfg{};
        TBD_ASSERT(layeredCfg.LoadProfileJson(profilePath));
        TBD_ASSERT(layeredCfg.LoadFromIni(poisonIni));
        TBD_ASSERT(std::isfinite(layeredCfg.tickIntervalSeconds));
        TBD_ASSERT(layeredCfg.watchtowerWindowEndDays >= layeredCfg.watchtowerWindowStartDays + 0.5);
        TBD_ASSERT(layeredCfg.asymmetricLevelOffset == 12);
        TBD_ASSERT(layeredCfg.maxFollowers == 2);
        std::filesystem::remove(poisonIni);
    }

    // 4. 4th Scout rival (Svenja Trail-Eye) + Full-Roster Slot-Challenge replacement
    {
        RuntimeConfig cfg{};
        DungeonMaster dm;
        dm.Reset(cfg);
        dm.OnHelgenExited(0.0, "Challenger", 12);
        dm.TriggerWatchtowerLive();
        dm.OnMirmulnirSlain(true);
        (void)dm.JumpToCampaignNode(9u); // Unlocks all 4/4 slots

        // Fill all 4 slots with NPCs (Torbjorn, Astrid, Bror, Svenja)
        for (int i = 0; i < 4; ++i)
        {
            const auto d = dm.EvaluateAutonomousRecruitment();
            TBD_ASSERT(!d.empty());
        }
        TBD_ASSERT(dm.Roster().ActiveFollowerCount() == 4);
        TBD_ASSERT(dm.Roster().OpenSlotCount() == 0);
        bool sawSvenja = false;
        for (const auto& s : dm.Roster().Slots())
        {
            if (s.occupied && s.name == "Svenja Trail-Eye" && s.role == FollowerRole::Scout)
            {
                sawSvenja = true;
            }
        }
        TBD_ASSERT(sawSvenja);

        // Give player overwhelming Worthiness (+95) so Slot-Challenge succeeds on full 4/4 roster
        dm.AwardPlayerWorthiness(105.0, "Slew three dragons and charted every northern hold");
        std::vector<DMDirective> challengeDirs;
        TBD_ASSERT(dm.TryRecruitPlayer("Challenger", FollowerRole::Vanguard, challengeDirs));
        TBD_ASSERT(dm.Roster().IsPlayerInRoster());
        TBD_ASSERT(dm.Roster().ActiveFollowerCount() == 4);

        bool sawDismiss = false;
        bool sawRecruit = false;
        for (const auto& d : challengeDirs)
        {
            if (d.type == DirectiveType::DismissFollower)
            {
                sawDismiss = true;
            }
            if (d.type == DirectiveType::RecruitFollower)
            {
                sawRecruit = true;
            }
        }
        TBD_ASSERT(sawDismiss && sawRecruit);
    }

    // 5. Readable 2-line rumor HUD output + automatic Tracker's Ledger archival
    {
        RuntimeConfig cfg{};
        DungeonMaster dm;
        dm.Reset(cfg);
        dm.OnHelgenExited(1.0, "Kirk", 5);
        const auto rumor = dm.RequestTavernRumor("Whiterun");
        TBD_ASSERT(!rumor.empty());
        const auto [line1, line2] = dm.FormatRumorHudLines();
        TBD_ASSERT(!line1.empty() && line1.size() <= 88u);
        TBD_ASSERT(!line2.empty() && line2.size() <= 88u);
        TBD_ASSERT(!dm.Intel().Ledger().empty());
    }

    // 6. CRIT-05, ARCH-01 & ARCH-05: FF counter reset, playerName persistence, Strict multi-node skip, NaN seam, & UTF-8 markup
    {
        RuntimeConfig cfg{};
        cfg.pacingMode = PacingMode::Strict;
        cfg.friendlyFireGraceHits = 2;
        DungeonMaster dm;
        dm.Reset(cfg);
        dm.OnHelgenExited(0.0, "Bjorn-Test", 5);
        const auto expBeforeRecruit = dm.ExportState();
        TBD_ASSERT(expBeforeRecruit.playerName == "Bjorn-Test");

        dm.TriggerWatchtowerLive();
        dm.OnMirmulnirSlain(true);
        dm.AwardPlayerWorthiness(60.0, "Proven");
        std::vector<DMDirective> recDirs;
        TBD_ASSERT(dm.TryRecruitPlayer("Bjorn-Test", FollowerRole::Healer, recDirs));

        // Exceed friendly fire grace (2 -> expelled on 3rd), then verify strike counter reset
        for (int i = 0; i < 3; ++i)
        {
            (void)dm.OnPlayerFriendlyFireHit();
        }
        TBD_ASSERT(!dm.Roster().IsPlayerInRoster());
        TBD_ASSERT(dm.Roster().FriendlyFireStrikes() == 0);

        // Strict mode multi-day sleep advances proportionally across multiple nodes
        const auto nodeBeforeSleep = dm.Campaign().CurrentNodeIndex();
        (void)dm.Tick(20.0, 1.5, 10, 50000.0, false);
        TBD_ASSERT(dm.Campaign().CurrentNodeIndex() > nodeBeforeSleep + 1u);

        // NaN distance must not freeze SimulationSeam in SeamHandoff
        SimulationSeamController seam;
        seam.Reset(SimulationTier::Macro);
        const auto nanDec = seam.Evaluate(
            std::numeric_limits<double>::quiet_NaN(),
            false, DragonbornStatus::ActiveMarch, 1, 2, 0x162A4u, 0x16232u);
        TBD_ASSERT(nanDec.tier == SimulationTier::Macro);

        // UTF-8 2-byte glyph ("Å") maps to single '-' in pure-ASCII BookMenu markup
        RuntimeConfig utfCfg = cfg;
        utfCfg.dragonbornName = "\xC3\x85ke"; // "Åke" -> "-ke"
        DungeonMaster dmUtf8;
        dmUtf8.Reset(utfCfg);
        dmUtf8.OnHelgenExited(1.0, "Kirk", 1);
        (void)dmUtf8.TriggerWatchtowerLive();
        const auto utfMarkup = dmUtf8.FormatBroadsheetBookMarkup();
        TBD_ASSERT(utfMarkup.find("-ke") != std::string::npos);
        TBD_ASSERT(utfMarkup.find("--ke") == std::string::npos);
    }

    // 7. Agency, Sidequest Polls, Co-Save v8, Modifier INI Clamp, Broadsheet Punctuation & Watchtower Grace
    {
        // 7a. UI modifier INI clamp (0..3) and TBD_DB dialogue form ID parsing
        const auto modIni = std::filesystem::temp_directory_path() / "tbd_ui_mod_clamp.ini";
        {
            std::ofstream f(modIni);
            f << "[UI]\n"
              << "iConfigPanelHotkey=66\n"
              << "iConfigPanelModifier=99\n"
              << "iSquadOrderHotkey=34\n"
              << "iSquadOrderModifier=1\n"
              << "[Forms]\n"
              << "uDbDialogQuestLocalId=0x000824\n"
              << "uDbOrderInfoLocalId=0x000835\n";
        }
        RuntimeConfig modCfg{};
        TBD_ASSERT(modCfg.LoadFromIni(modIni));
        TBD_ASSERT(modCfg.configPanelHotkey == 66u);
        TBD_ASSERT(modCfg.configPanelModifier == 3u);
        TBD_ASSERT(modCfg.squadOrderHotkey == 34u);
        TBD_ASSERT(modCfg.squadOrderModifier == 1u);
        TBD_ASSERT(modCfg.dbDialogQuestLocalId == 0x000824u);
        TBD_ASSERT(modCfg.dbOrderInfoLocalId == 0x000835u);
        std::filesystem::remove(modIni);

        // 7b. Post-Watchtower 0.35d grace window before Torbjorn auto-recruits + Broadsheet punctuation
        RuntimeConfig graceCfg{};
        DungeonMaster dmGrace;
        dmGrace.Reset(graceCfg);
        dmGrace.OnHelgenExited(0.0, "Watcher", 6);
        (void)dmGrace.TriggerWatchtowerLive();
        (void)dmGrace.OnMirmulnirSlain(true);
        TBD_ASSERT(dmGrace.Roster().ActiveFollowerCount() == 0);

        // Advance +0.10d (< 0.35d grace): still no auto-recruit
        (void)dmGrace.Tick(0.10, 0.25, 6, 300.0, false);
        TBD_ASSERT(dmGrace.Roster().ActiveFollowerCount() == 0);

        // Advance +0.40d (> 0.35d grace): Torbjorn auto-recruits into Slot 0
        (void)dmGrace.Tick(0.50, 0.25, 6, 300.0, false);
        TBD_ASSERT(dmGrace.Roster().ActiveFollowerCount() >= 1);

        const auto broadsheet = dmGrace.FormatBroadsheetBookMarkup();
        TBD_ASSERT(broadsheet.find("->") == std::string::npos);
        TBD_ASSERT(broadsheet.find("Strategic Goal:") != std::string::npos);

        // 7c. Autonomous loot tracking, gold spend, and follower sidequest polls
        dmGrace.RecordDragonbornLoot(300u, 3u, 2u, true, "Dragonstone");
        TBD_ASSERT(dmGrace.Agency().State().goldSeptims >= 450u);
        TBD_ASSERT(dmGrace.Agency().State().dragonBonesCollected == 3u);
        TBD_ASSERT(dmGrace.Agency().State().dragonScalesCollected == 2u);
        TBD_ASSERT(dmGrace.Agency().State().chestsLootedCount == 1u);
        TBD_ASSERT(!dmGrace.Agency().State().questItemsSecured.empty());

        // Trigger Dragonborn fall -> WoundedConvalescing -> next Tick emits SpendDragonbornGold directive
        (void)dmGrace.OnDragonbornFallenInBattle();
        const auto postFallDirs = dmGrace.Tick(0.55, 0.25, 6, 300.0, false);
        bool sawGoldSpend = false;
        for (const auto& d : postFallDirs)
        {
            if (d.type == DirectiveType::SpendDragonbornGold)
            {
                sawGoldSpend = true;
            }
        }
        TBD_ASSERT(sawGoldSpend);
        TBD_ASSERT(dmGrace.Agency().State().innStaysPaid >= 1u);

        // Poll followers on a DragonHunt sidequest
        const auto pollHunt = dmGrace.PollCompanySidequest("Bounty: Dragon Hunting in Whiterun", true);
        TBD_ASSERT(pollHunt.category == SidequestCategory::DragonHunt);
        TBD_ASSERT(pollHunt.approved);

        // High Alduin threat triggers crisis veto on VillageAid across 4-follower company
        DungeonMaster dmPoll;
        dmPoll.Reset(graceCfg);
        dmPoll.OnHelgenExited(0.0, "CouncilTester", 15);
        (void)dmPoll.TriggerWatchtowerLive();
        (void)dmPoll.OnMirmulnirSlain(true);
        (void)dmPoll.JumpToCampaignNode(9u);
        for (int i = 0; i < 4; ++i)
        {
            (void)dmPoll.EvaluateAutonomousRecruitment();
        }
        TBD_ASSERT(dmPoll.Roster().ActiveFollowerCount() == 4);
        DragonbornAgency agencyTest;
        agencyTest.Reset();
        AlduinThreatState highThreat{.threatPercent = 75.0, .escalationEvents = 3, .worldCrisisActive = true};
        const auto vetoed = agencyTest.PollFollowersOnSidequest(
            "Aid Riverwood Farmers", SidequestCategory::VillageAid, dmPoll.Roster(), highThreat, true, 5.0);
        TBD_ASSERT(!vetoed.approved);
        TBD_ASSERT(vetoed.noVotes >= vetoed.yesVotes);

        // Lieutenant Standing tie-breaker approves TreasureDelve when peaceful
        dmPoll.AwardPlayerWorthiness(105.0, "Lieutenant Hero");
        std::vector<DMDirective> ltDirs;
        TBD_ASSERT(dmPoll.TryRecruitPlayer("CouncilTester", FollowerRole::Healer, ltDirs));
        AlduinThreatState calmThreat{.threatPercent = 10.0, .escalationEvents = 0, .worldCrisisActive = false};
        const auto ltApproved = agencyTest.PollFollowersOnSidequest(
            "Delve Ancient Nordic Barrow", SidequestCategory::TreasureDelve, dmPoll.Roster(), calmThreat, true, 6.0);
        TBD_ASSERT(ltApproved.approved);

        // 7d. Co-Save v8 round-trip & v7->v8 backward compatibility
        PersistentState v8State = dmGrace.ExportState();
        v8State.watchtowerCompletedDay = 2.25;
        const auto v8Bytes = CoSaveCodec::EncodeCampaign(v8State);
        PersistentState v8Decoded{};
        TBD_ASSERT(CoSaveCodec::DecodeCampaign(v8Bytes, v8Decoded, CoSaveCodec::kSerializationVersion));
        TBD_ASSERT(std::abs(v8Decoded.watchtowerCompletedDay - 2.25) < 1e-6);
        TBD_ASSERT(v8Decoded.economy.dragonBonesCollected == 3u);
        TBD_ASSERT(v8Decoded.economy.dragonScalesCollected == 2u);
        TBD_ASSERT(v8Decoded.economy.chestsLootedCount == 1u);
        TBD_ASSERT(v8Decoded.economy.questItemsSecured.size() == 1u);

        const auto v7CompatBytes = CoSaveCodec::EncodeCampaign(v8State, 7u);
        PersistentState v7Compat{};
        TBD_ASSERT(CoSaveCodec::DecodeCampaign(v7CompatBytes, v7Compat, 7u));
        TBD_ASSERT(v7Compat.watchtowerCompletedDay == 0.0);
        TBD_ASSERT(v7Compat.economy.goldSeptims == 150u);
    }

    // 8. Bleak Falls (MS13) Suppression, Daily Habits/Routines, Premier Sidequests, Guild/War & Co-Save v9
    {
        // 8a. Suppressed editor IDs include MS13 ("The Golden Claw"), MQ102, MQ103
        bool sawMS13 = false;
        bool sawMQ103 = false;
        for (const char* edid : SaveStateReconciler::SuppressedQuestEditorIds())
        {
            if (std::string_view{edid} == "MS13")
            {
                sawMS13 = true;
            }
            if (std::string_view{edid} == "MQ103")
            {
                sawMQ103 = true;
            }
        }
        TBD_ASSERT(sawMS13 && sawMQ103);

        // 8b. [Agency] & [Forms] INI round-trip
        RuntimeConfig agencyIni{};
        agencyIni.enableDailyRoutines = false;
        agencyIni.enablePremierSidequests = false;
        agencyIni.flyOnTheWallNarration = false;
        agencyIni.dragonbornGuildPreference = "Dawnguard";
        agencyIni.dragonbornWarStance = "Imperial";
        const auto tmpAgencyIni = std::filesystem::temp_directory_path() / "tbd_agency_cfg.ini";
        TBD_ASSERT(agencyIni.SaveToIni(tmpAgencyIni));
        RuntimeConfig loadedAgency{};
        TBD_ASSERT(loadedAgency.LoadFromIni(tmpAgencyIni));
        TBD_ASSERT(!loadedAgency.enableDailyRoutines);
        TBD_ASSERT(!loadedAgency.enablePremierSidequests);
        TBD_ASSERT(!loadedAgency.flyOnTheWallNarration);
        TBD_ASSERT(loadedAgency.dragonbornGuildPreference == "Dawnguard");
        TBD_ASSERT(loadedAgency.dragonbornWarStance == "Imperial");
        TBD_ASSERT(loadedAgency.dbRoutineInfoLocalId == 0x00083Cu);
        TBD_ASSERT(loadedAgency.dbFactionInfoLocalId == 0x00083Fu);
        std::filesystem::remove(tmpAgencyIni);

        // 8c. Circadian routine schedule across 24 hours at Riverwood
        RuntimeConfig cfg{};
        DungeonMaster dmLife;
        dmLife.Reset(cfg);
        dmLife.OnHelgenExited(0.0, "Observer", 6);
        (void)dmLife.Tick(0.10, 0.2, 6, 400.0, true, 23.0);
        TBD_ASSERT(dmLife.Agency().Life().currentActivity == DailyRoutineActivity::Sleeping);
        (void)dmLife.Tick(0.20, 0.2, 6, 400.0, true, 7.0);
        TBD_ASSERT(dmLife.Agency().Life().currentActivity == DailyRoutineActivity::CookingAndEating);
        (void)dmLife.Tick(0.25, 0.2, 6, 400.0, true, 8.5);
        TBD_ASSERT(dmLife.Agency().Life().currentActivity == DailyRoutineActivity::AlchemyBrewing);
        (void)dmLife.Tick(0.30, 0.2, 6, 400.0, true, 10.0);
        TBD_ASSERT(dmLife.Agency().Life().currentActivity == DailyRoutineActivity::GearMaintenance);
        (void)dmLife.Tick(0.35, 0.2, 6, 400.0, true, 12.0);
        TBD_ASSERT(dmLife.Agency().Life().currentActivity == DailyRoutineActivity::Fishing);
        (void)dmLife.Tick(0.40, 0.2, 6, 400.0, true, 14.0);
        TBD_ASSERT(dmLife.Agency().Life().currentActivity == DailyRoutineActivity::Hunting);
        (void)dmLife.Tick(0.45, 0.2, 6, 400.0, true, 20.5);
        TBD_ASSERT(dmLife.Agency().Life().currentActivity == DailyRoutineActivity::TavernSocializing);

        // Routine override + habit telemetry
        dmLife.SetDragonbornRoutineOverride("alchemy");
        (void)dmLife.Tick(0.50, 0.2, 6, 400.0, true, 14.0);
        TBD_ASSERT(dmLife.Agency().Life().currentActivity == DailyRoutineActivity::AlchemyBrewing);
        dmLife.RecordHabitActivity(DailyRoutineActivity::AlchemyBrewing, 2u, 1u, 1u, 3u, 2u);
        TBD_ASSERT(dmLife.Agency().Life().potionsBrewed == 2u);
        TBD_ASSERT(dmLife.Agency().Life().poisonsBrewed == 1u);
        TBD_ASSERT(dmLife.Agency().Life().fishCaught == 3u);
        TBD_ASSERT(dmLife.Agency().Life().gameHunted == 2u);

        // Guild, War Stance & Premier Sidequests progression
        (void)dmLife.TriggerWatchtowerLive();
        (void)dmLife.OnMirmulnirSlain(true);
        (void)dmLife.JumpToCampaignNode(9u);
        (void)dmLife.Tick(3.0, 0.2, 18, 400.0, true, 11.0);
        TBD_ASSERT(dmLife.Agency().Life().guildAllegiance != GuildAllegiance::Undecided);
        const auto nextPq = dmLife.SuggestNextPremierSidequest();
        TBD_ASSERT(!nextPq.empty());

        const auto broadsheetLife = dmLife.FormatBroadsheetBookMarkup();
        TBD_ASSERT(broadsheetLife.find("Daily Focus:") != std::string::npos);

        // Co-Save v9 round-trip & v8->v9 backward compatibility
        dmLife.SetDragonbornGuild(GuildAllegiance::CollegeOfWinterhold);
        dmLife.SetDragonbornWarStance(CivilWarStance::Stormcloaks);
        PersistentState v9State = dmLife.ExportState();
        const auto v9Bytes = CoSaveCodec::EncodeCampaign(v9State);
        PersistentState v9Decoded{};
        TBD_ASSERT(CoSaveCodec::DecodeCampaign(v9Bytes, v9Decoded, CoSaveCodec::kSerializationVersion));
        TBD_ASSERT(v9Decoded.life.potionsBrewed == 2u);
        TBD_ASSERT(v9Decoded.life.poisonsBrewed == 1u);
        TBD_ASSERT(v9Decoded.life.fishCaught == 3u);
        TBD_ASSERT(v9Decoded.life.guildAllegiance == GuildAllegiance::CollegeOfWinterhold);
        TBD_ASSERT(v9Decoded.life.civilWarStance == CivilWarStance::Stormcloaks);

        const auto v8CompatBytes = CoSaveCodec::EncodeCampaign(v9State, 8u);
        PersistentState v8Compat{};
        TBD_ASSERT(CoSaveCodec::DecodeCampaign(v8CompatBytes, v8Compat, 8u));
        TBD_ASSERT(v8Compat.life.potionsBrewed == 0u);
        TBD_ASSERT(v8Compat.life.guildAllegiance == GuildAllegiance::Undecided);
    }

    // 9. Survival Camping, Milestone Autosaves, Diegetic Map Pin, Follower Rewards & Co-Save v10
    {
        // 9a. Wave B INI keys round-trip
        RuntimeConfig bCfg{};
        bCfg.enableWildernessCamping = false;
        bCfg.enableMilestoneAutosaves = false;
        bCfg.enableLastKnownMapMarker = false;
        bCfg.enableFollowerRewards = false;
        const auto tmpBIni = std::filesystem::temp_directory_path() / "tbd_waveb_cfg.ini";
        TBD_ASSERT(bCfg.SaveToIni(tmpBIni));
        RuntimeConfig loadedB{};
        TBD_ASSERT(loadedB.LoadFromIni(tmpBIni));
        TBD_ASSERT(!loadedB.enableWildernessCamping);
        TBD_ASSERT(!loadedB.enableMilestoneAutosaves);
        TBD_ASSERT(!loadedB.enableLastKnownMapMarker);
        TBD_ASSERT(!loadedB.enableFollowerRewards);
        std::filesystem::remove(tmpBIni);

        // 9b. Diegetic map marker gating (only Dispatch, Tavern Rumor, or LoS visual sighting)
        RuntimeConfig cfg{};
        DungeonMaster dmB;
        dmB.Reset(cfg);
        (void)dmB.OnHelgenExited(0.0, "CompanionOne", 10);
        // Dispatch at Helgen updates sighting
        TBD_ASSERT(dmB.LastKnownSighting().known);
        TBD_ASSERT(dmB.LastKnownSighting().source == "Dispatch");

        // Tavern rumor updates source cleanly
        (void)dmB.RequestTavernRumor("Whiterun");
        TBD_ASSERT(dmB.LastKnownSighting().source == "Tavern Rumor");

        // Line-of-sight proximity updates to Direct Sighting
        const auto losDirs = dmB.Tick(0.20, 0.2, 10, 600.0, true, 12.0);
        TBD_ASSERT(dmB.LastKnownSighting().source == "Direct Sighting");
        bool sawMapDir = false;
        for (const auto& d : losDirs)
        {
            if (d.type == DirectiveType::UpdateLastKnownMapMarker)
            {
                sawMapDir = true;
            }
        }
        TBD_ASSERT(sawMapDir);

        // 9c. Milestone autosaves & perimeter notice + Follower service & plot artifact rewards
        (void)dmB.TriggerWatchtowerLive();
        (void)dmB.OnWatchtowerParticipated();
        const auto wtDirs = dmB.OnMirmulnirSlain(true);
        (void)wtDirs;
        dmB.AwardPlayerWorthiness(50.0, "Trusted at Watchtower");
        std::vector<DMDirective> joinDirs;
        TBD_ASSERT(dmB.TryRecruitPlayer("CompanionOne", FollowerRole::Vanguard, joinDirs));

        // First tick in Watchtower triggers Watchtower autosave + Watchtower Amulet plot reward
        const auto t1 = dmB.Tick(1.0, 0.2, 12, 500.0, true, 12.0);
        bool sawAutosaveWt = false;
        bool sawWtAmulet = false;
        for (const auto& d : t1)
        {
            if (d.type == DirectiveType::RequestMilestoneAutosave && d.targetId == "Watchtower")
            {
                sawAutosaveWt = true;
            }
            if (d.type == DirectiveType::GrantFollowerReward && d.targetId == "plot_watchtower")
            {
                sawWtAmulet = true;
            }
        }
        TBD_ASSERT(sawAutosaveWt);
        TBD_ASSERT(sawWtAmulet);

        // Repeating tick without changing milestone does NOT duplicate Watchtower autosave
        const auto tDup = dmB.Tick(1.5, 0.2, 12, 500.0, true, 13.0);
        for (const auto& d : tDup)
        {
            if (d.type == DirectiveType::RequestMilestoneAutosave)
            {
                TBD_ASSERT(d.targetId != "Watchtower");
            }
        }

        // Accrue 3d, 7d, 14d service days in bounded steps (capturing any Ustengrav transition along the way)
        bool saw3d = false;
        bool saw7d = false;
        bool saw14d = false;
        bool sawPerimeter = false;
        bool sawUstAutosave = false;
        for (double day = 3.0; day <= 17.5; day += 2.0)
        {
            const auto sDirs = dmB.Tick(day, 0.2, 15, 500.0, true, 12.0);
            for (const auto& d : sDirs)
            {
                if (d.type == DirectiveType::GrantFollowerReward)
                {
                    if (d.targetId == "service_3d") saw3d = true;
                    if (d.targetId == "service_7d") saw7d = true;
                    if (d.targetId == "service_14d") saw14d = true;
                }
                if (d.type == DirectiveType::NotifyPlayer && d.targetId == "UstengravPerimeter")
                {
                    sawPerimeter = true;
                }
                if (d.type == DirectiveType::RequestMilestoneAutosave && d.targetId == "Ustengrav")
                {
                    sawUstAutosave = true;
                }
            }
        }
        TBD_ASSERT(saw3d && saw7d && saw14d);

        // If the 14-day clock loop hasn't yet reached Ustengrav, jump to node 6 and tick to trigger it
        if (!sawPerimeter || !sawUstAutosave)
        {
            (void)dmB.JumpToCampaignNode(6u);
            const auto ustDirs = dmB.Tick(18.0, 0.2, 20, 500.0, true, 12.0);
            for (const auto& d : ustDirs)
            {
                if (d.type == DirectiveType::NotifyPlayer && d.targetId == "UstengravPerimeter")
                {
                    sawPerimeter = true;
                }
                if (d.type == DirectiveType::RequestMilestoneAutosave && d.targetId == "Ustengrav")
                {
                    sawUstAutosave = true;
                }
            }
        }
        TBD_ASSERT(sawPerimeter && sawUstAutosave);

        // Need-provision cooldown
        TBD_ASSERT(dmB.CanOfferNeedProvision());
        dmB.RecordNeedProvisionGiven("Vigorous Healing Potions");
        TBD_ASSERT(!dmB.CanOfferNeedProvision());
        (void)dmB.Tick(19.0, 0.2, 20, 500.0, true, 12.0);
        TBD_ASSERT(dmB.CanOfferNeedProvision());

        // 9d. Co-Save v10 round-trip & v9->v10 backward compatibility
        dmB.SetCampingRefs(0xAA000101u, 0xAA000102u);
        dmB.SetLastKnownMapMarkerRef(0xAA000201u);
        const PersistentState v10State = dmB.ExportState();
        const auto v10Bytes = CoSaveCodec::EncodeCampaign(v10State);
        PersistentState v10Decoded{};
        TBD_ASSERT(CoSaveCodec::DecodeCampaign(v10Bytes, v10Decoded, CoSaveCodec::kSerializationVersion));
        TBD_ASSERT(v10Decoded.campFireRefFormId == 0xAA000101u);
        TBD_ASSERT(v10Decoded.campBedrollRefFormId == 0xAA000102u);
        TBD_ASSERT(v10Decoded.lastKnownSighting.markerRefFormId == 0xAA000201u);
        TBD_ASSERT((v10Decoded.followerRewards.claimedServiceMask & 0x07u) == 0x07u);
        TBD_ASSERT((v10Decoded.followerRewards.claimedPlotMask & 0x01u) != 0u);
        TBD_ASSERT(v10Decoded.followerRewards.giftsGivenCount >= 4u);

        const auto v9CompatBytes = CoSaveCodec::EncodeCampaign(v10State, 9u);
        PersistentState v9Compat{};
        TBD_ASSERT(CoSaveCodec::DecodeCampaign(v9CompatBytes, v9Compat, 9u));
        TBD_ASSERT(v9Compat.campFireRefFormId == 0u);
        TBD_ASSERT(v9Compat.followerRewards.giftsGivenCount == 0u);
    }

    std::printf("[PASS] CoSaveAndConfigHardeningTests\n");
    return 0;
}
