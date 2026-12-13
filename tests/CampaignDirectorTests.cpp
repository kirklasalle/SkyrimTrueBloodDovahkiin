#include "Core/CampaignDirector.hpp"
#include "Core/Config.hpp"
#include "Core/WorldClock.hpp"
#include "TestSupport.hpp"

#include <cstdio>

using namespace TrueBlood::Core;

int main()
{
    RuntimeConfig cfg{};
    cfg.pacingMode = PacingMode::Elastic;
    cfg.vulnerabilityMode = VulnerabilityMode::HeroicRetreat;

    WorldClock clock;
    CampaignDirector director;
    director.Reset(cfg);

    // 1. Starts at HelgenExit with Level 11, Iron&Studded, 0 shouts
    TBD_ASSERT(director.CurrentNode().id == "HelgenExit");
    TBD_ASSERT(director.Dragonborn().level == 11);
    TBD_ASSERT(director.Dragonborn().armorTier == ArmorTier::IronAndStudded);
    TBD_ASSERT(!director.Dragonborn().HasShout(ShoutId::UnrelentingForce));

    // 2. Exit Helgen -> moves toward Riverwood cleanly
    std::vector<DMDirective> dirs;
    clock.Reset(0.0);
    director.OnHelgenExited(clock, cfg, dirs);
    TBD_ASSERT(director.HelgenExited());
    TBD_ASSERT(director.CurrentNode().id == "Riverwood");

    // 3. Advance through BleakFallsBarrow -> WhiterunGate -> WesternWatchtower inside Day 2..4
    for (int i = 0; i < 60; ++i)
    {
        clock.SyncGameDays(i * 0.1);
        director.EvaluateStep(clock, cfg, 5, 0, 50000.0, false, dirs);
        if (director.WatchtowerTriggered())
        {
            break;
        }
    }
    TBD_ASSERT(director.WatchtowerTriggered());
    TBD_ASSERT(director.CurrentNode().id == "WesternWatchtower");
    TBD_ASSERT(clock.DaysSinceHelgen() >= cfg.watchtowerWindowStartDays);

    // 4. Advance post-Watchtower -> rapid Shout & Armor progression
    for (int i = 60; i < 400; ++i)
    {
        clock.SyncGameDays(i * 0.1);
        director.EvaluateStep(clock, cfg, 15, 4, 50000.0, false, dirs);
    }
    TBD_ASSERT(director.WatchtowerCompleted());
    TBD_ASSERT(director.WhiterunGateUnlocked());
    TBD_ASSERT(director.GreybeardThunderFired());
    TBD_ASSERT(director.CivilWarGateLifted());
    TBD_ASSERT(director.Dragonborn().HasShout(ShoutId::UnrelentingForce));
    TBD_ASSERT(director.Dragonborn().HasShout(ShoutId::Dragonrend));
    TBD_ASSERT(director.Dragonborn().armorTier == ArmorTier::Dragonbone);
    TBD_ASSERT(director.CurrentNode().id == "Sovngarde");

    // 5. Asymmetric scaling stays bounded cleanly above player
    director.Reset(cfg);
    clock.Reset(0.0);
    director.OnHelgenExited(clock, cfg, dirs);
    const auto lvlAtPlayer1 = director.ComputeAsymmetricDragonbornLevel(1, cfg);
    const auto lvlAtPlayer10 = director.ComputeAsymmetricDragonbornLevel(10, cfg);
    TBD_ASSERT(lvlAtPlayer1 == 11);
    TBD_ASSERT(lvlAtPlayer10 == 18);

    // 6. Heroic Retreat (Default) vs Hardcore Alduin Escalation
    director.HandleDragonbornFall(clock, cfg, 0, dirs);
    TBD_ASSERT(director.Dragonborn().status == DragonbornStatus::WoundedConvalescing);
    TBD_ASSERT(director.AlduinThreat().threatPercent == 0.0);

    RuntimeConfig hcCfg = cfg;
    hcCfg.vulnerabilityMode = VulnerabilityMode::HardcoreAlduinEscalation;
    director.HandleDragonbornFall(clock, hcCfg, 0, dirs);
    TBD_ASSERT(director.AlduinThreat().threatPercent >= 25.0);
    TBD_ASSERT(director.AlduinThreat().escalationEvents == 1);

    // 7. Seam Hysteresis: Macro -> SeamHandoff -> Micro (<4500) freezes Macro advances
    director.Reset(cfg);
    clock.Reset(0.0);
    director.OnHelgenExited(clock, cfg, dirs);
    const auto nodeBefore = director.CurrentNodeIndex();
    clock.SyncGameDays(10.0);
    director.EvaluateStep(clock, cfg, 10, 0, 1200.0, true, dirs);
    TBD_ASSERT(director.CurrentTier() == SimulationTier::SeamHandoff);
    TBD_ASSERT(director.CurrentNodeIndex() == nodeBefore);
    director.EvaluateStep(clock, cfg, 10, 0, 1200.0, true, dirs);
    TBD_ASSERT(director.CurrentTier() == SimulationTier::Micro);
    TBD_ASSERT(director.CurrentNodeIndex() == nodeBefore);

    std::printf("[PASS] CampaignDirectorTests\n");
    return 0;
}
