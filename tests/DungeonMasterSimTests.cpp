#include "Core/Config.hpp"
#include "Core/DungeonMaster.hpp"
#include "TestSupport.hpp"

#include <cstdio>

using namespace TrueBlood::Core;

int main()
{
    RuntimeConfig cfg{};
    cfg.pacingMode = PacingMode::Elastic;
    cfg.mortalityMode = MortalityMode::Lineage;
    cfg.vulnerabilityMode = VulnerabilityMode::HardcoreAlduinEscalation;

    DungeonMaster dm;
    dm.Reset(cfg);
    dm.OnHelgenExited(0.0, "Kirk-First", 1);

    // Step 1: Reach Watchtower around Day 2.5 and participate!
    for (int step = 1; step <= 35; ++step)
    {
        const double day = step * 0.1;
        dm.Tick(day, 1.5, 4, 50000.0, false);
        if (dm.Campaign().WatchtowerTriggered())
        {
            // Player arrives inside Micro bubble at Watchtower!
            dm.Tick(day + 0.05, 1.5, 5, 1000.0, true);
            dm.OnWatchtowerParticipated();
            break;
        }
    }
    TBD_ASSERT(dm.Campaign().WatchtowerTriggered());
    TBD_ASSERT(dm.Roster().BattleWitnessedWatchtower());

    // Step 2: Advance beyond Watchtower and claim Slot #1
    for (int step = 36; step <= 70; ++step)
    {
        dm.Tick(step * 0.1, 1.5, 8, 50000.0, false);
    }
    TBD_ASSERT(dm.Campaign().WatchtowerCompleted());
    TBD_ASSERT(dm.Roster().MaxUnlockedSlots() >= 2);

    std::vector<DMDirective> dirs;
    dm.OnDragonSlain(true, "Whiterun", "Mirmulnir-Kin");
    TBD_ASSERT(dm.TryRecruitPlayer("Kirk-First", FollowerRole::Vanguard, dirs));
    TBD_ASSERT(dm.Roster().IsPlayerInRoster());

    // Step 3: Combat telemetry drives organic expansion + Dragonborn fall escalates Alduin
    dm.OnCombatTelemetrySample(240.0, 6, 5, 3);
    dm.OnDragonbornFallenInBattle();
    TBD_ASSERT(dm.Campaign().AlduinThreat().threatPercent > 0.0);
    TBD_ASSERT(!dm.Intel().LatestBroadsheetText().empty());

    // Step 4: Player dies in Lineage Mode -> successor rolls in same living timeline
    const auto oldNode = dm.Campaign().CurrentNodeIndex();
    dm.OnPlayerLethalHit();
    dm.Tick(dm.Clock().State().gameDaysPassed, 30.0, 8, 50000.0, false);
    TBD_ASSERT(dm.Mortality().HallOfTheFallen().size() == 1);
    TBD_ASSERT(!dm.Roster().IsPlayerInRoster());
    TBD_ASSERT(dm.Campaign().CurrentNodeIndex() >= oldNode);

    // Step 5: Advance timeline to Sovngarde victory
    for (int day = 10; day <= 40; ++day)
    {
        dm.Tick(static_cast<double>(day), 1.5, 25, 50000.0, false);
    }
    TBD_ASSERT(dm.Campaign().CurrentNode().id == "Sovngarde");
    TBD_ASSERT(dm.Campaign().Dragonborn().status == DragonbornStatus::CampaignComplete);

    std::printf("[PASS] DungeonMasterSimTests\n");
    return 0;
}
