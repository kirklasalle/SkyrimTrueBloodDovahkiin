#include "Core/Config.hpp"
#include "Core/CoSaveCodec.hpp"
#include "Core/DungeonMaster.hpp"
#include "Core/JsonLite.hpp"
#include "Core/WorldClock.hpp"
#include "TestSupport.hpp"

#include <cmath>
#include <cstdio>
#include <filesystem>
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

        // Poison Mortality healthState enum byte with 0xFE -> DecodeMortality must reject!
        auto mortBytes = CoSaveCodec::EncodeMortality(valid);
        mortBytes[0] = 0xFEu;
        TBD_ASSERT(!CoSaveCodec::DecodeMortality(mortBytes, out));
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

        // Oversized/malformed JSON rejects cleanly
        JsonValue badVal;
        TBD_ASSERT(!ParseJsonString("{\"a\":", badVal));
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

    std::printf("[PASS] CoSaveAndConfigHardeningTests\n");
    return 0;
}
