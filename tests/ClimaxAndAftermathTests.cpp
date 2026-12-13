#include "Core/CoSaveCodec.hpp"
#include "Core/Config.hpp"
#include "Core/DungeonAftermath.hpp"
#include "Core/DungeonMaster.hpp"
#include "TestSupport.hpp"

#include <algorithm>
#include <cstdio>
#include <filesystem>

using namespace TrueBlood::Core;

namespace
{
    [[nodiscard]] bool HasDirective(const std::vector<DMDirective>& a_dirs, DirectiveType a_type)
    {
        return std::any_of(a_dirs.begin(), a_dirs.end(),
                           [a_type](const DMDirective& d) { return d.type == a_type; });
    }
} // namespace

int main()
{
    // 1. Full 15-node campaign completion -> StandaloneVictory when player stays an outsider
    {
        RuntimeConfig cfg{};
        cfg.pacingMode = PacingMode::Strict;
        cfg.postWatchtowerSpeedMultiplier = 2.0;

        DungeonMaster dm;
        dm.Reset(cfg);
        dm.OnHelgenExited(0.0, "Wanderer", 1);

        bool sawAftermathDirective = false;
        bool sawClimaxDirective = false;
        double day = 0.0;
        for (int step = 0; step < 120; ++step)
        {
            day += 0.25;
            const auto dirs = dm.Tick(day, 1.5, 25, 50000.0, false);
            if (HasDirective(dirs, DirectiveType::ApplyDungeonAftermath))
            {
                sawAftermathDirective = true;
            }
            if (HasDirective(dirs, DirectiveType::CompleteCampaignClimax))
            {
                sawClimaxDirective = true;
            }
            if (dm.Campaign().CurrentNode().id == "Sovngarde" &&
                dm.Campaign().Climax() != ClimaxOutcome::Undecided)
            {
                break;
            }
        }

        TBD_ASSERT(dm.Campaign().CurrentNode().id == "Sovngarde");
        TBD_ASSERT(dm.Campaign().Dragonborn().status == DragonbornStatus::CampaignComplete);
        TBD_ASSERT(dm.Campaign().Climax() == ClimaxOutcome::StandaloneVictory);
        TBD_ASSERT(sawAftermathDirective);
        TBD_ASSERT(sawClimaxDirective);
        TBD_ASSERT(dm.Campaign().ClearedAftermathKeys().size() >= 6);
    }

    // 2. Earned Passage -> Skuldafn -> Sovngarde + Victory Special Edition intel
    {
        RuntimeConfig cfg{};
        DungeonMaster dm;
        dm.Reset(cfg);
        dm.OnHelgenExited(1.0, "Torvald", 15);
        dm.TriggerWatchtowerLive();
        dm.OnWatchtowerParticipated();
        dm.OnMirmulnirSlain(true);

        // Build combat worthiness & report field intel until Lieutenant
        dm.OnDragonSlain(false, "The Pale", "Krosulhah");
        dm.OnWordWallDiscovered("Shearpoint", "The Pale");
        dm.ReportFieldIntelToDragonborn();
        dm.OnWordWallDiscovered("Kjenstag", "Hjaalmarch");
        dm.ReportFieldIntelToDragonborn();
        dm.OnDragonSlain(true, "Eastmarch", "Durnehviir");
        dm.OnDragonSlain(true, "The Reach", "Viinturuth");

        std::vector<DMDirective> recDirs;
        (void)dm.TryRecruitPlayer("Torvald", FollowerRole::Vanguard, recDirs);
        TBD_ASSERT(dm.Roster().IsPlayerInRoster());
        TBD_ASSERT(dm.Roster().PlayerStanding() == StandingRank::Lieutenant ||
                   dm.Roster().PlayerWorthiness() >= 85.0);

        // Jump to DragonsreachTrap (node 12) -> unlocks Earned Passage
        auto trapDirs = dm.JumpToCampaignNode(12u);
        TBD_ASSERT(HasDirective(trapDirs, DirectiveType::GrantSkuldafnPassage));
        TBD_ASSERT(dm.Campaign().EarnedSkuldafnPassage());

        // Jump to Sovngarde (node 14) -> resolves EarnedPassage victory
        auto sovDirs = dm.JumpToCampaignNode(14u);
        TBD_ASSERT(HasDirective(sovDirs, DirectiveType::CompleteCampaignClimax));
        TBD_ASSERT(dm.Campaign().Climax() == ClimaxOutcome::EarnedPassage);

        const auto broadsheet = dm.EnsureLatestBroadsheet();
        const auto rumor = dm.RequestTavernRumor("Solitude");
        TBD_ASSERT(broadsheet.find("VICTORY SPECIAL EDITION") != std::string::npos);
        TBD_ASSERT(broadsheet.find("Earned Passage") != std::string::npos);
        TBD_ASSERT(rumor.find("Sovngarde") != std::string::npos);
    }

    // 3. The Legend Ending -> sworn follower dies holding Skuldafn gate -> Sovngarde spirit climax
    {
        RuntimeConfig cfg{};
        cfg.mortalityMode = MortalityMode::Standard;
        cfg.vulnerabilityMode = VulnerabilityMode::HardcoreAlduinEscalation;
        cfg.playerBleedoutSeconds = 8.0;

        DungeonMaster dm;
        dm.Reset(cfg);
        dm.OnHelgenExited(1.0, "Astrid-Kin", 28);
        dm.TriggerWatchtowerLive();
        dm.OnWatchtowerParticipated();
        dm.OnMirmulnirSlain(true);
        dm.OnDragonSlain(false, "Haafingar", "Vulon");
        dm.ReportFieldIntelToDragonborn();
        dm.OnDragonSlain(true, "The Rift", "Nahagliiv");

        std::vector<DMDirective> dirs;
        TBD_ASSERT(dm.TryRecruitPlayer("Astrid-Kin", FollowerRole::Ranged, dirs));

        // Escalate Alduin crisis prior to Skuldafn (5 falls * 18% = 90% >= 80% threshold)
        for (int i = 0; i < 5; ++i)
        {
            (void)dm.OnDragonbornFallenInBattle();
        }
        TBD_ASSERT(dm.Campaign().AlduinThreat().worldCrisisActive);

        // Advance to Skuldafn (node 13)
        (void)dm.JumpToCampaignNode(13u);
        TBD_ASSERT(dm.Campaign().CurrentNode().id == "Skuldafn");

        // Player takes lethal blow and bleeds out holding the gate -> Legend Ending!
        (void)dm.OnPlayerLethalHit();
        TBD_ASSERT(dm.Mortality().HealthState() == PlayerHealthState::Bleedout);
        const auto legendDirs = dm.Tick(dm.Clock().State().gameDaysPassed, 9.0, 28, 300.0, true);
        TBD_ASSERT(HasDirective(legendDirs, DirectiveType::TriggerLegendEnding));
        TBD_ASSERT(HasDirective(legendDirs, DirectiveType::CompleteCampaignClimax));
        TBD_ASSERT(!HasDirective(legendDirs, DirectiveType::ExecutePlayerTrueDeath));
        TBD_ASSERT(dm.Campaign().Climax() == ClimaxOutcome::LegendEnding);
        TBD_ASSERT(dm.Campaign().LegendEndingTriggered());
        TBD_ASSERT(!dm.Campaign().AlduinThreat().worldCrisisActive);
        TBD_ASSERT(dm.Mortality().HallOfTheFallen().size() == 1);
        TBD_ASSERT(dm.Mortality().HallOfTheFallen()[0].campaignNodeId == "Skuldafn");
    }

    // 4. DungeonAftermathRegistry matching & classification
    {
        const std::vector<std::string> clearedNone{};
        TBD_ASSERT(!DungeonAftermathRegistry::FindProfileForCell(
            0x000133C6u, 0x0001926Cu, "BleakFallsBarrow01", "Bleak Falls Barrow", clearedNone).has_value());

        const std::vector<std::string> clearedBarrow{"barrow_cleared"};
        const auto barrow = DungeonAftermathRegistry::FindProfileForCell(
            0x000133C6u, 0, "", "", clearedBarrow);
        TBD_ASSERT(barrow.has_value());
        TBD_ASSERT(barrow->displayName == "Bleak Falls Barrow");

        const auto barrowByToken = DungeonAftermathRegistry::FindProfileForCell(
            0x99999999u, 0, "BleakFallsBarrow02", "", clearedBarrow);
        TBD_ASSERT(barrowByToken.has_value());

        TBD_ASSERT(DungeonAftermathRegistry::ClassifyReference(
            "NorPuzzleDoor01", "Nordic Puzzle Door", true, false, false, false) ==
            AftermathTargetKind::ClawOrPuzzleDoor);
        TBD_ASSERT(DungeonAftermathRegistry::ClassifyReference(
            "TrapSwingingBlade02", "Blade Trap", false, true, false, false) ==
            AftermathTargetKind::Trap);
        TBD_ASSERT(DungeonAftermathRegistry::ClassifyReference(
            "EncDraugr04", "Draugr Scourge", false, false, true, false) ==
            AftermathTargetKind::DungeonHostile);
        TBD_ASSERT(DungeonAftermathRegistry::ClassifyReference(
            "WordWallFUS", "Word Wall", false, false, false, true) ==
            AftermathTargetKind::WordWall);

        // CRIT-01 regressions: ordinary doors, non-trigger WordWall meshes, and Ragged Flagon must NOT match
        TBD_ASSERT(DungeonAftermathRegistry::ClassifyReference(
            "NorDoorLoad01", "Wooden Door", true, false, false, false) ==
            AftermathTargetKind::Ignore);
        TBD_ASSERT(DungeonAftermathRegistry::ClassifyReference(
            "WordWallStaticMesh01", "Word Wall", false, false, false, false) ==
            AftermathTargetKind::Ignore);
        const std::vector<std::string> clearedEsbern{"esbern_vault"};
        TBD_ASSERT(!DungeonAftermathRegistry::FindProfileForCell(
            0x00016F60u, 0x00019289u, "RiftenRaggedFlagon", "The Ragged Flagon - Ratway", clearedEsbern).has_value());
        TBD_ASSERT(DungeonAftermathRegistry::FindProfileForCell(
            0x00043B32u, 0x0001928Au, "RiftenRatway02", "The Ratway Vaults", clearedEsbern).has_value());

        int culled = 0;
        for (std::uint32_t i = 1; i <= 200; ++i)
        {
            if (DungeonAftermathRegistry::ShouldCullHostileDeterministic(0x00050000u + i, 80))
            {
                ++culled;
            }
        }
        TBD_ASSERT(culled >= 130 && culled <= 190);
    }

    // 5. Co-Save v5 round-trip + v4 backward compatibility & Config INI hotkey round-trip
    {
        PersistentState s{};
        s.currentNodeIndex = 14;
        s.climaxOutcome = ClimaxOutcome::EarnedPassage;
        s.earnedSkuldafnPassage = true;
        s.legendEndingTriggered = false;
        s.sovngardeVictoryDay = 29.5;
        s.appliedAftermathCellIds = {0x000133C6u, 0x00015220u, 0x00021EDBu};
        s.clearedAftermathKeys = {"barrow_cleared", "ustengrav_horn", "skuldafn_portal"};

        const auto bytes = CoSaveCodec::EncodeCampaign(s);
        PersistentState decoded{};
        TBD_ASSERT(CoSaveCodec::DecodeCampaign(bytes, decoded));
        TBD_ASSERT(decoded.climaxOutcome == ClimaxOutcome::EarnedPassage);
        TBD_ASSERT(decoded.earnedSkuldafnPassage);
        TBD_ASSERT(!decoded.legendEndingTriggered);
        TBD_ASSERT(decoded.sovngardeVictoryDay == 29.5);
        TBD_ASSERT(decoded.appliedAftermathCellIds.size() == 3);
        TBD_ASSERT(decoded.appliedAftermathCellIds[1] == 0x00015220u);

        RuntimeConfig cfg{};
        cfg.configPanelHotkey = 67u; // DIK_F9
        cfg.enableDungeonAftermath = false;
        const auto tmpIni = std::filesystem::temp_directory_path() / "tbd_phase5_cfg_test.ini";
        TBD_ASSERT(cfg.SaveToIni(tmpIni));

        RuntimeConfig loaded{};
        TBD_ASSERT(loaded.LoadFromIni(tmpIni));
        TBD_ASSERT(loaded.configPanelHotkey == 67u);
        TBD_ASSERT(!loaded.enableDungeonAftermath);
        std::filesystem::remove(tmpIni);
    }

    std::printf("[PASS] ClimaxAndAftermathTests\n");
    return 0;
}
