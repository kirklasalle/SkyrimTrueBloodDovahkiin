#include "Core/Config.hpp"
#include "Core/CoSaveCodec.hpp"
#include "Core/DungeonMaster.hpp"
#include "TestSupport.hpp"

#include <cstdio>

using namespace TrueBlood::Core;

int main()
{
    RuntimeConfig cfg{};
    DungeonMaster dm;
    dm.Reset(cfg);

    // 1. TriggerWatchtowerLive emits UnlockWhiterunGate, TriggerWatchtowerEvent, SpawnOrSyncDragonborn
    const auto wtDirs = dm.TriggerWatchtowerLive();
    bool sawGateUnlock = false;
    bool sawWatchtowerEvt = false;
    bool sawSpawn = false;
    for (const auto& d : wtDirs)
    {
        if (d.type == DirectiveType::UnlockWhiterunGate)
        {
            sawGateUnlock = true;
        }
        if (d.type == DirectiveType::TriggerWatchtowerEvent && d.numericValue == 0x000DB889u)
        {
            sawWatchtowerEvt = true;
        }
        if (d.type == DirectiveType::SpawnOrSyncDragonborn)
        {
            sawSpawn = true;
        }
    }
    TBD_ASSERT(sawGateUnlock);
    TBD_ASSERT(sawWatchtowerEvt);
    TBD_ASSERT(sawSpawn);
    TBD_ASSERT(dm.Campaign().WhiterunGateUnlocked());
    TBD_ASSERT(dm.Campaign().WatchtowerTriggered());

    // 2. Player engages Mirmulnir -> WatchtowerParticipated + OnMirmulnirSlain(true)
    dm.OnWatchtowerParticipated();
    TBD_ASSERT(dm.Roster().BattleWitnessedWatchtower());

    const auto slainDirs = dm.OnMirmulnirSlain(true);
    bool sawSoulVfx = false;
    bool sawWorldDragonsCW = false;
    bool sawGreybeardThunder = false;
    for (const auto& d : slainDirs)
    {
        if (d.type == DirectiveType::RedirectDragonSoulVfx)
        {
            sawSoulVfx = true;
        }
        if (d.type == DirectiveType::EnableWorldDragonsAndCivilWar)
        {
            sawWorldDragonsCW = true;
        }
        if (d.type == DirectiveType::PlayGreybeardThunder)
        {
            sawGreybeardThunder = true;
        }
    }
    TBD_ASSERT(sawSoulVfx);
    TBD_ASSERT(sawWorldDragonsCW);
    TBD_ASSERT(sawGreybeardThunder);
    TBD_ASSERT(dm.Campaign().WatchtowerCompleted());
    TBD_ASSERT(dm.Campaign().CivilWarGateLifted());
    TBD_ASSERT(dm.Campaign().GreybeardThunderFired());
    TBD_ASSERT(dm.Campaign().Dragonborn().HasShout(ShoutId::UnrelentingForce));
    TBD_ASSERT(dm.SoulsRedirectedCount() == 1);

    // 3. Dragonborn-absent dragon kill -> Unclaimed Dragon Corpse, then Report -> Dragonborn claims soul
    const auto soulsBeforeAbsent = dm.SoulsRedirectedCount();
    const auto absentDirs = dm.OnDragonSlain(false, "The Reach", "Vuljotnaak");
    TBD_ASSERT(!absentDirs.empty());
    TBD_ASSERT(dm.SoulsRedirectedCount() == soulsBeforeAbsent);
    TBD_ASSERT(dm.Intel().UnclaimedDragons().size() == 1);

    // 4. Word Wall suppression -> increments counter & logs scouting entry
    const auto worthBefore = dm.Roster().PlayerWorthiness();
    const auto wwDirs = dm.OnWordWallSuppressed("FUS (Force)", "Bleak Falls Barrow", "Whiterun");
    TBD_ASSERT(!wwDirs.empty());
    TBD_ASSERT(dm.WordsSuppressedCount() == 1);
    TBD_ASSERT(dm.Intel().WordWallSightings().size() == 1);

    // Report both unclaimed dragon & word wall to Dragonborn
    dm.ReportFieldIntelToDragonborn();
    TBD_ASSERT(dm.SoulsRedirectedCount() == soulsBeforeAbsent + 1);
    TBD_ASSERT(dm.Roster().PlayerWorthiness() >= worthBefore + 30.0);

    // 5. Co-Save v3 round-trip of mirmulnirRefFormId, wordsSuppressedCount, soulsRedirectedCount
    dm.SetMirmulnirRefFormId(0xFF001234u);
    const auto exported = dm.ExportState();
    const auto bytes = CoSaveCodec::EncodeCampaign(exported);
    PersistentState restored{};
    TBD_ASSERT(CoSaveCodec::DecodeCampaign(bytes, restored, CoSaveCodec::kSerializationVersion));
    TBD_ASSERT(restored.mirmulnirRefFormId == 0xFF001234u);
    TBD_ASSERT(restored.wordsSuppressedCount == 1);
    TBD_ASSERT(restored.soulsRedirectedCount == 2);

    std::printf("[PASS] WatchtowerAndHooksTests\n");
    return 0;
}
