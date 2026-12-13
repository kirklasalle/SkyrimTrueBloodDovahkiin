#include "Core/CoSaveCodec.hpp"
#include "Core/Config.hpp"
#include "Core/DungeonMaster.hpp"
#include "Core/SaveStateReconciler.hpp"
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

    [[nodiscard]] std::vector<VanillaQuestSnapshot> MakeBaselineSnapshots()
    {
        std::vector<VanillaQuestSnapshot> snaps;
        for (const auto qid : SaveStateReconciler::CanonicalMainQuestIds())
        {
            snaps.push_back(VanillaQuestSnapshot{
                .formId = qid,
                .stage = 0,
                .wasRunning = false,
                .wasCompleted = false,
                .wasEnabled = true
            });
        }
        return snaps;
    }

    void MarkQuest(std::vector<VanillaQuestSnapshot>& a_snaps,
                   std::uint32_t a_formId,
                   std::uint16_t a_stage,
                   bool a_running,
                   bool a_completed)
    {
        for (auto& s : a_snaps)
        {
            if (s.formId == a_formId)
            {
                s.stage = a_stage;
                s.wasRunning = a_running;
                s.wasCompleted = a_completed;
                break;
            }
        }
    }
} // namespace

int main()
{
    // 1. Case A: Fresh New Game (MQ101 still incomplete) does not force mid-save adoption
    {
        RuntimeConfig cfg{};
        DungeonMaster dm;
        dm.Reset(cfg);

        auto snaps = MakeBaselineSnapshots();
        MarkQuest(snaps, VanillaMQ::kMQ101, 100, true, false);
        const auto dirs = dm.AdoptExistingSave(0.0, "Prisoner", 1, snaps);
        TBD_ASSERT(dirs.empty());
        TBD_ASSERT(!dm.Campaign().HelgenExited());
        TBD_ASSERT(dm.AdoptionKind() == SaveAdoptionKind::FreshNewGame);
    }

    // 2. Case B: Post-Helgen / Pre-Watchtower (MQ101 + MQ102 complete)
    {
        RuntimeConfig cfg{};
        DungeonMaster dm;
        dm.Reset(cfg);

        auto snaps = MakeBaselineSnapshots();
        MarkQuest(snaps, VanillaMQ::kMQ101, 900, false, true);
        MarkQuest(snaps, VanillaMQ::kMQ102, 200, false, true);
        MarkQuest(snaps, VanillaMQ::kMQ103, 10, true, false);

        const auto dirs = dm.AdoptExistingSave(4.0, "Erik", 7, snaps);
        TBD_ASSERT(HasDirective(dirs, DirectiveType::GiveStarterBooks));
        TBD_ASSERT(HasDirective(dirs, DirectiveType::SpawnOrSyncDragonborn));
        TBD_ASSERT(HasDirective(dirs, DirectiveType::SuppressPlayerMainQuest));
        TBD_ASSERT(dm.AdoptionKind() == SaveAdoptionKind::PreWatchtowerAdopted);
        TBD_ASSERT(dm.Campaign().HelgenExited());
        TBD_ASSERT(!dm.Campaign().WatchtowerCompleted());
        TBD_ASSERT(dm.Campaign().CurrentNode().id == "BleakFallsBarrow");
        TBD_ASSERT(dm.Roster().PlayerWorthiness() >= 15.0);
        // Must NOT retroactively claim dungeon aftermath for pre-mod cleared barrow
        TBD_ASSERT(!HasDirective(dirs, DirectiveType::ApplyDungeonAftermath));
        TBD_ASSERT(dm.Campaign().ClearedAftermathKeys().empty());
    }

    // 3. Case C: Mid-Campaign Handoff (post-Watchtower + Thalmor Embassy completed)
    {
        RuntimeConfig cfg{};
        DungeonMaster dm;
        dm.Reset(cfg);

        auto snaps = MakeBaselineSnapshots();
        MarkQuest(snaps, VanillaMQ::kMQ101, 1000, false, true);
        MarkQuest(snaps, VanillaMQ::kMQ104, 160, false, true);
        MarkQuest(snaps, VanillaMQ::kMQ105, 200, false, true);
        MarkQuest(snaps, VanillaMQ::kMQ105Ustengrav, 200, false, true);
        MarkQuest(snaps, VanillaMQ::kMQ106, 200, false, true);
        MarkQuest(snaps, VanillaMQ::kMQ201, 250, false, true);
        MarkQuest(snaps, VanillaMQ::kMQ202, 10, true, false);

        const auto dirs = dm.AdoptExistingSave(21.5, "Valdr", 24, snaps);
        TBD_ASSERT(dm.AdoptionKind() == SaveAdoptionKind::MidCampaignAdopted);
        TBD_ASSERT(dm.PreserveExistingPlayerShouts());
        TBD_ASSERT(dm.Campaign().WatchtowerCompleted());
        TBD_ASSERT(dm.Campaign().WhiterunGateUnlocked());
        TBD_ASSERT(dm.Campaign().CurrentNode().id == "RiftenRatway");
        TBD_ASSERT(dm.Campaign().CurrentNodeIndex() == 9u);
        TBD_ASSERT(dm.Roster().BattleWitnessedWatchtower());
        TBD_ASSERT(dm.Roster().MaxUnlockedSlots() == 4u);
        TBD_ASSERT(dm.Roster().PlayerWorthiness() >= 65.0);
        TBD_ASSERT(HasDirective(dirs, DirectiveType::SuppressPlayerMainQuest));
    }

    // 4. Case D: Post-Alduin Epilogue prompt & acceptance
    {
        RuntimeConfig cfg{};
        DungeonMaster dm;
        dm.Reset(cfg);

        auto snaps = MakeBaselineSnapshots();
        MarkQuest(snaps, VanillaMQ::kMQ101, 1000, false, true);
        MarkQuest(snaps, VanillaMQ::kMQ104, 160, false, true);
        MarkQuest(snaps, VanillaMQ::kMQ305, 200, false, true);
        MarkQuest(snaps, VanillaMQ::kMQ306, 200, false, true);

        const auto promptDirs = dm.AdoptExistingSave(60.0, "Archmage", 52, snaps, false);
        TBD_ASSERT(HasDirective(promptDirs, DirectiveType::PromptPostAlduinEpilogue));
        TBD_ASSERT(!dm.Campaign().HelgenExited());

        const auto epilogueDirs = dm.AdoptExistingSave(60.0, "Archmage", 52, snaps, true);
        TBD_ASSERT(dm.AdoptionKind() == SaveAdoptionKind::PostAlduinEpilogue);
        TBD_ASSERT(dm.Campaign().CurrentNode().id == "Sovngarde");
        TBD_ASSERT(dm.Campaign().Dragonborn().status == DragonbornStatus::CampaignComplete);
        TBD_ASSERT(!HasDirective(epilogueDirs, DirectiveType::SuppressPlayerMainQuest));
    }

    // 5. PrepareCleanUninstall + Uninstall restore quest resolution + silenced Word Walls
    {
        RuntimeConfig cfg{};
        DungeonMaster dm;
        dm.Reset(cfg);

        auto snaps = MakeBaselineSnapshots();
        MarkQuest(snaps, VanillaMQ::kMQ101, 1000, false, true);
        MarkQuest(snaps, VanillaMQ::kMQ104, 160, false, true);
        MarkQuest(snaps, VanillaMQ::kMQ105, 10, true, false);
        (void)dm.AdoptExistingSave(10.0, "Hilde", 14, snaps);

        dm.RecordSilencedWordWallRef(0x000371FEu);
        dm.RecordSilencedWordWallRef(0x000371FEu); // deduplicated
        dm.RecordSilencedWordWallRef(0x0005D693u);

        const auto uninstDirs = dm.PrepareCleanUninstall();
        TBD_ASSERT(dm.IsUninstallPrepared());
        TBD_ASSERT(HasDirective(uninstDirs, DirectiveType::ClearPlayerTraumaDebuff));
        TBD_ASSERT(HasDirective(uninstDirs, DirectiveType::PrepareCleanUninstall));

        std::uint32_t resumeId = 0u;
        for (const auto& d : uninstDirs)
        {
            if (d.type == DirectiveType::PrepareCleanUninstall)
            {
                resumeId = d.numericValue;
            }
        }
        TBD_ASSERT(resumeId == VanillaMQ::kMQ105);
        // Once uninstall is prepared, Tick becomes a silent no-op
        TBD_ASSERT(dm.Tick(11.0, 2.0, 14, 5000.0, true).empty());

        // 6. Co-Save v6 round-trip & v5 backward compatibility + Config INI persistence
        const auto state = dm.ExportState();
        TBD_ASSERT(state.adoptedMidSave);
        TBD_ASSERT(state.uninstallPrepared);
        TBD_ASSERT(state.silencedWordWallRefIds.size() == 2);
        TBD_ASSERT(!state.baselineVanillaQuests.empty());

        const auto v7Bytes = CoSaveCodec::EncodeCampaign(state);
        PersistentState decodedV7{};
        TBD_ASSERT(CoSaveCodec::DecodeCampaign(v7Bytes, decodedV7, CoSaveCodec::kSerializationVersion));
        TBD_ASSERT(decodedV7.adoptionKind == SaveAdoptionKind::MidCampaignAdopted);
        TBD_ASSERT(decodedV7.adoptedMidSave);
        TBD_ASSERT(decodedV7.preserveExistingPlayerShouts);
        TBD_ASSERT(decodedV7.uninstallPrepared);
        TBD_ASSERT(decodedV7.baselineNodeIndex == 5u);
        TBD_ASSERT(decodedV7.baselineVanillaQuests.size() == state.baselineVanillaQuests.size());
        TBD_ASSERT(decodedV7.silencedWordWallRefIds.size() == 2);

        // Explicit v6 backward-compatibility decode (strip trailing 2-byte appliedScaledLevel)
        std::vector<std::uint8_t> v6Bytes(v7Bytes.begin(), v7Bytes.end() - sizeof(std::uint16_t));
        PersistentState decodedV6{};
        TBD_ASSERT(CoSaveCodec::DecodeCampaign(v6Bytes, decodedV6, 6u));
        TBD_ASSERT(decodedV6.dragonborn.appliedScaledLevel == decodedV6.dragonborn.level);

        cfg.enableMidSaveAdoption = false;
        cfg.preserveExistingPlayerShoutsOnMidSave = false;
        cfg.useModalRumorDialog = true;
        const auto tmpIni = std::filesystem::temp_directory_path() / "tbd_phase6_cfg_test.ini";
        TBD_ASSERT(cfg.SaveToIni(tmpIni));
        RuntimeConfig loadedCfg{};
        TBD_ASSERT(!loadedCfg.useModalRumorDialog);
        TBD_ASSERT(loadedCfg.LoadFromIni(tmpIni));
        TBD_ASSERT(!loadedCfg.enableMidSaveAdoption);
        TBD_ASSERT(!loadedCfg.preserveExistingPlayerShoutsOnMidSave);
        TBD_ASSERT(loadedCfg.useModalRumorDialog);
        std::filesystem::remove(tmpIni);
    }

    // 7. v1.1.1 Regression: 2-town exploration save with buggy wasRunning=true on unstarted MQ306
    // must NOT misclassify Alduin as defeated; must place Hrolfrik at Riverwood with 14 quests remaining.
    {
        RuntimeConfig cfg{};
        DungeonMaster dm;
        dm.Reset(cfg);

        auto snaps = MakeBaselineSnapshots();
        MarkQuest(snaps, VanillaMQ::kMQ101, 900, false, true);
        // Simulate CommonLibSSE-NG's TESQuest::IsRunning() returning true on unstarted disabled quests!
        for (auto& s : snaps)
        {
            if (s.formId != VanillaMQ::kMQ101)
            {
                s.wasEnabled = false;
                s.wasRunning = true;
                s.stage = 0;
                s.wasCompleted = false;
            }
        }

        const auto preview = dm.PreviewExistingSaveAdoption(snaps);
        TBD_ASSERT(preview.kind == SaveAdoptionKind::PreWatchtowerAdopted);
        TBD_ASSERT(!preview.alduinAlreadyDefeated);
        TBD_ASSERT(preview.targetNodeIndex == 1u); // Riverwood!
        TBD_ASSERT(preview.completedMilestonesCount == 0u);
        TBD_ASSERT(preview.remainingQuestsCount == 14u);

        (void)dm.AdoptExistingSave(15.0, "Adventurer", 8, snaps);
        TBD_ASSERT(dm.Campaign().CurrentNode().id == "Riverwood");
        TBD_ASSERT(dm.Campaign().Dragonborn().status != DragonbornStatus::CampaignComplete);
        // Anchored to currentDay=15.0 so Watchtower window is Day 17..19!
        TBD_ASSERT(dm.Clock().State().helgenExitDay == 15.0);

        const auto rumor = dm.RequestTavernRumor("Sleeping Giant Inn");
        TBD_ASSERT(rumor.find("Whiterun Hold near Riverwood") != std::string::npos);

        const auto [hud1, hud2] = dm.FormatRumorHudLines();
        TBD_ASSERT(!hud1.empty() && !hud2.empty());
        TBD_ASSERT(hud1.size() <= 88u && hud2.size() <= 88u);
        TBD_ASSERT(hud1.find("Riverwood") != std::string::npos);
    }

    // 8. ARCH-05: MQ304 completed without MQ305 must keep adopted campaign at Skuldafn (13), not instant Sovngarde victory
    {
        RuntimeConfig cfg{};
        DungeonMaster dm;
        dm.Reset(cfg);

        auto snaps = MakeBaselineSnapshots();
        MarkQuest(snaps, VanillaMQ::kMQ101, 1000, false, true);
        MarkQuest(snaps, VanillaMQ::kMQ104, 160, false, true);
        MarkQuest(snaps, VanillaMQ::kMQ304, 200, false, true);

        const auto preview = dm.PreviewExistingSaveAdoption(snaps);
        TBD_ASSERT(preview.kind == SaveAdoptionKind::MidCampaignAdopted);
        TBD_ASSERT(!preview.alduinAlreadyDefeated);
        TBD_ASSERT(preview.targetNodeIndex == 13u);
    }

    std::printf("[PASS] SaveAdoptionAndUninstallTests\n");
    return 0;
}
