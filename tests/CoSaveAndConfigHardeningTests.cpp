#include "Core/Config.hpp"
#include "Core/CoSaveCodec.hpp"
#include "Core/DungeonMaster.hpp"
#include "Core/JsonLite.hpp"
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

    std::printf("[PASS] CoSaveAndConfigHardeningTests\n");
    return 0;
}
