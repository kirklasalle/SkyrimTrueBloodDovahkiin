#include "Core/CampaignDirector.hpp"
#include "Core/Config.hpp"
#include "Core/CoSaveCodec.hpp"
#include "Core/DungeonMaster.hpp"
#include "Core/SimulationSeam.hpp"
#include "TestSupport.hpp"

#include <cmath>
#include <cstdio>

using namespace TrueBlood::Core;

int main()
{
    // 1. 10,000-frame boundary-jitter soak across 4400..6100 units
    SimulationSeamController seam;
    seam.Reset(SimulationTier::Macro);

    for (int i = 0; i < 10000; ++i)
    {
        // Oscillate tightly around the 4500/6000 seam and vary LOS
        const double dist = 5250.0 + 850.0 * std::sin(static_cast<double>(i) * 0.37);
        const bool los = (i % 7 == 0);
        const auto prev = seam.CurrentTier();
        const auto dec = seam.Evaluate(dist, los, DragonbornStatus::ActiveMarch, 1, 2, 0x162A4u, 0x16232u);

        // Must never leap directly between Macro and Micro without visiting SeamHandoff
        TBD_ASSERT(!(prev == SimulationTier::Macro && dec.tier == SimulationTier::Micro));
        TBD_ASSERT(!(prev == SimulationTier::Micro && dec.tier == SimulationTier::Macro));

        // Macro teleport strictly forbidden when distance < 6000 or LOS is true
        if (dist < 6000.0 || los)
        {
            TBD_ASSERT(!dec.allowMacroTeleport);
        }
        else if (dec.tier == SimulationTier::Macro)
        {
            TBD_ASSERT(dec.allowMacroTeleport);
        }
    }
    TBD_ASSERT(seam.Telemetry().macroToSeamCount > 0);
    TBD_ASSERT(seam.Telemetry().seamToMicroCount > 0);
    TBD_ASSERT(seam.Telemetry().microToSeamCount > 0);
    TBD_ASSERT(seam.Telemetry().seamToMacroCount > 0);

    // 2. Campaign Graph verified landmarks & Helgen -> Riverwood -> Watchtower package intents
    RuntimeConfig cfg{};
    DungeonMaster dm;
    dm.Reset(cfg);

    for (const auto& node : dm.Campaign().Nodes())
    {
        TBD_ASSERT(node.landmarkMarkerFormId != 0u);
    }

    const auto helgenDirs = dm.OnHelgenExited(0.0, "Kirk", 1);
    bool sawSpawn = false;
    bool sawBooks = false;
    for (const auto& d : helgenDirs)
    {
        if (d.type == DirectiveType::SpawnOrSyncDragonborn)
        {
            sawSpawn = true;
        }
        if (d.type == DirectiveType::GiveStarterBooks)
        {
            sawBooks = true;
        }
    }
    TBD_ASSERT(sawSpawn);
    TBD_ASSERT(sawBooks);

    // Tick far away during Riverwood rest -> HoldPosition, then march -> TravelToNode
    const auto d1 = dm.Tick(0.1, 1.5, 2, 25000.0, false);
    bool sawHoldOrTravel = false;
    for (const auto& d : d1)
    {
        if (d.type == DirectiveType::ApplyNativePackage)
        {
            sawHoldOrTravel = true;
        }
    }
    TBD_ASSERT(sawHoldOrTravel);

    // 3. Pure-ASCII BookMenu markup checks
    const auto dispatchMarkup = dm.FormatBroadsheetBookMarkup();
    const auto ledgerMarkup = dm.FormatLedgerBookMarkup();
    TBD_ASSERT(dispatchMarkup.find("<p align=\"left\">") != std::string::npos);
    TBD_ASSERT(ledgerMarkup.find("<p align=\"left\">") != std::string::npos);
    for (const unsigned char ch : dispatchMarkup)
    {
        TBD_ASSERT(ch < 128u);
    }
    for (const unsigned char ch : ledgerMarkup)
    {
        TBD_ASSERT(ch < 128u);
    }

    // 4. Co-Save v2 round-trip of dragonbornRefFormId
    dm.SetDragonbornRefFormId(0xFE000800u);
    const auto exported = dm.ExportState();
    TBD_ASSERT(exported.dragonbornRefFormId == 0xFE000800u);
    const auto cBytes = CoSaveCodec::EncodeCampaign(exported);
    PersistentState restored{};
    TBD_ASSERT(CoSaveCodec::DecodeCampaign(cBytes, restored, CoSaveCodec::kSerializationVersion));
    TBD_ASSERT(restored.dragonbornRefFormId == 0xFE000800u);

    std::printf("[PASS] SeamHysteresisSoakTests\n");
    return 0;
}
