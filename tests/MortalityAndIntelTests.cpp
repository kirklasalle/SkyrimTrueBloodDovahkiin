#include "Core/CoSaveCodec.hpp"
#include "Core/Config.hpp"
#include "Core/DungeonMaster.hpp"
#include "TestSupport.hpp"

#include <cstdio>

using namespace TrueBlood::Core;

int main()
{
    // 1. Bleedout rescue vs. Lineage Mode death + Hall of the Fallen
    RuntimeConfig cfg{};
    cfg.mortalityMode = MortalityMode::Lineage;
    cfg.playerBleedoutSeconds = 10.0;
    cfg.lineageClockAdvanceDays = 3.5;

    DungeonMaster dm;
    dm.Reset(cfg);
    dm.OnHelgenExited(1.0, "Torvald", 6);

    // Lethal hit -> Bleedout -> Rescued
    dm.OnPlayerLethalHit();
    TBD_ASSERT(dm.Mortality().HealthState() == PlayerHealthState::Bleedout);
    dm.OnPlayerRescued();
    TBD_ASSERT(dm.Mortality().HealthState() == PlayerHealthState::WoundedRecovery);
    TBD_ASSERT(dm.Mortality().InjuryStacks() == 1);

    // Second lethal hit -> Bleedout expires -> Lineage Reset!
    const double dayBeforeDeath = dm.Clock().State().gameDaysPassed;
    dm.OnPlayerLethalHit();
    auto dirs = dm.Tick(dayBeforeDeath, 11.0, 6, 50000.0, false);
    TBD_ASSERT(dm.Mortality().HallOfTheFallen().size() == 1);
    TBD_ASSERT(dm.Mortality().HallOfTheFallen()[0].characterName == "Torvald");
    TBD_ASSERT(dm.Clock().State().gameDaysPassed >= dayBeforeDeath + 3.5);
    TBD_ASSERT(dm.PlayerLevel() == 1);

    // 2. Unclaimed dragon & Word Wall scouting -> report to Dragonborn
    dm.OnDragonSlain(false, "The Reach", "Vuljotnaak");
    dm.OnWordWallDiscovered("Shearpoint", "The Pale");
    TBD_ASSERT(dm.Intel().UnclaimedDragons().size() == 1);
    TBD_ASSERT(dm.Intel().WordWallSightings().size() == 1);

    const auto soulsBefore = dm.Campaign().Dragonborn().dragonSoulsStored;
    dm.ReportFieldIntelToDragonborn();
    TBD_ASSERT(dm.Campaign().Dragonborn().dragonSoulsStored == soulsBefore + 1);
    TBD_ASSERT(dm.Roster().PlayerWorthiness() >= 30.0);

    // 3. Broadsheet, Rumor & Ledger output
    const auto rumor = dm.RequestTavernRumor("Whiterun");
    TBD_ASSERT(rumor.find("Whiterun") != std::string::npos);
    const auto ledger = dm.FormatTrackersLedger();
    TBD_ASSERT(ledger.find("HALL OF THE FALLEN") != std::string::npos);
    TBD_ASSERT(ledger.find("Torvald") != std::string::npos);

    // 4. CoSave roundtrip + corruption guard
    const auto exported = dm.ExportState();
    const auto cBytes = CoSaveCodec::EncodeCampaign(exported);
    const auto rBytes = CoSaveCodec::EncodeRoster(exported);
    const auto mBytes = CoSaveCodec::EncodeMortality(exported);
    const auto iBytes = CoSaveCodec::EncodeIntel(exported);

    PersistentState restored{};
    TBD_ASSERT(CoSaveCodec::DecodeCampaign(cBytes, restored));
    TBD_ASSERT(CoSaveCodec::DecodeRoster(rBytes, restored));
    TBD_ASSERT(CoSaveCodec::DecodeMortality(mBytes, restored));
    TBD_ASSERT(CoSaveCodec::DecodeIntel(iBytes, restored));
    TBD_ASSERT(restored.hallOfTheFallen.size() == 1);
    TBD_ASSERT(restored.unclaimedDragons.size() == 1);
    TBD_ASSERT(restored.wordWallSightings.size() == 1);

    // Truncated buffer must cleanly fail without crashing
    std::vector<std::uint8_t> truncated(cBytes.begin(), cBytes.begin() + 6);
    PersistentState junk{};
    TBD_ASSERT(!CoSaveCodec::DecodeCampaign(truncated, junk));

    std::printf("[PASS] MortalityAndIntelTests\n");
    return 0;
}
