#include "Core/Config.hpp"
#include "Core/PartyRosterManager.hpp"
#include "TestSupport.hpp"

#include <cstdio>

using namespace TrueBlood::Core;

int main()
{
    RuntimeConfig cfg{};
    PartyRosterManager roster;
    roster.Reset(cfg);

    // 1. Starts with 0 unlocked follower slots (0 -> 4 development)
    TBD_ASSERT(roster.MaxUnlockedSlots() == 0);
    TBD_ASSERT(roster.ActiveFollowerCount() == 0);

    std::vector<DMDirective> dirs;
    CampaignNode watchtowerNode{"WesternWatchtower", CampaignAct::Act1_Awakening, "Whiterun", 0.4, 1.0, 0, "mirmulnir", true, false};
    roster.SyncUnlockedSlotCapacity(watchtowerNode, false, cfg, dirs);
    TBD_ASSERT(roster.MaxUnlockedSlots() == 0);

    // Cannot recruit pre-Watchtower
    FollowerCandidate rival{"Uthgerd", 0x1001, FollowerRole::Vanguard, 60.0, 40.0, false, false, true};
    TBD_ASSERT(!roster.TryRecruitCandidate(rival, dirs));

    // 2. Post-Watchtower opens Phase 1 (2 slots)
    CampaignNode hrothgarNode{"HighHrothgar", CampaignAct::Act2_Ascent, "Whiterun", 1.2, 1.5, 2, "greybeards", true, false};
    roster.SyncUnlockedSlotCapacity(hrothgarNode, true, cfg, dirs);
    TBD_ASSERT(roster.MaxUnlockedSlots() == 2);

    // Player witnessed Watchtower -> earns Slot #1!
    roster.MarkWatchtowerBattleWitnessed();
    roster.AddPlayerWorthiness(20.0, "Slain bandits");
    TBD_ASSERT(roster.BattleWitnessedWatchtower());
    TBD_ASSERT(roster.TryRecruitPlayer("Kirk", FollowerRole::Vanguard, dirs));
    TBD_ASSERT(roster.IsPlayerInRoster());
    TBD_ASSERT(roster.ActiveFollowerCount() == 1);

    // 3. Telemetry drives priority role need (aerial damage -> Ranged)
    roster.RecordCombatTelemetry(250.0, 0, 0, 0, dirs);
    TBD_ASSERT(roster.DeterminePriorityRoleNeed() == FollowerRole::Ranged);

    // Recruit Ranged companion into Slot #2
    FollowerCandidate archer{"Aela-Scout", 0x2002, FollowerRole::Ranged, 70.0, 50.0, false, false, true};
    TBD_ASSERT(roster.TryRecruitCandidate(archer, dirs));
    TBD_ASSERT(roster.ActiveFollowerCount() == 2);

    // 4. Phase 2 expands to full 4/4 cap
    CampaignNode riftenNode{"RiftenRatway", CampaignAct::Act2_Ascent, "The Rift", 1.5, 0.75, 4, "esbern", true, false};
    roster.SyncUnlockedSlotCapacity(riftenNode, true, cfg, dirs);
    TBD_ASSERT(roster.MaxUnlockedSlots() == 4);

    FollowerCandidate healer{"Erandur", 0x2003, FollowerRole::Healer, 75.0, 60.0, false, false, true};
    FollowerCandidate scout{"Jenassa", 0x2004, FollowerRole::Scout, 80.0, 65.0, false, false, true};
    TBD_ASSERT(roster.TryRecruitCandidate(healer, dirs));
    TBD_ASSERT(roster.TryRecruitCandidate(scout, dirs));
    TBD_ASSERT(roster.ActiveFollowerCount() == 4);
    TBD_ASSERT(roster.OpenSlotCount() == 0);

    // 5. Companion death reopens a slot
    TBD_ASSERT(roster.HandleCompanionDeath(1, dirs));
    TBD_ASSERT(roster.ActiveFollowerCount() == 3);
    TBD_ASSERT(roster.OpenSlotCount() == 1);

    // 6. Friendly-fire grace -> expulsion on strike 4 (grace = 3)
    for (std::uint32_t i = 0; i < cfg.friendlyFireGraceHits; ++i)
    {
        roster.RecordFriendlyFireHit(cfg, dirs);
        TBD_ASSERT(roster.IsPlayerInRoster());
    }
    roster.RecordFriendlyFireHit(cfg, dirs);
    TBD_ASSERT(!roster.IsPlayerInRoster());

    std::printf("[PASS] PartyRosterTests\n");
    return 0;
}
