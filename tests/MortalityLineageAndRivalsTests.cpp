#include "Core/Config.hpp"
#include "Core/CoSaveCodec.hpp"
#include "Core/DungeonMaster.hpp"
#include "TestSupport.hpp"

#include <cstdio>

using namespace TrueBlood::Core;

int main()
{
    RuntimeConfig cfg{};
    cfg.mortalityMode = MortalityMode::Standard;
    cfg.vulnerabilityMode = VulnerabilityMode::HeroicRetreat;
    cfg.playerBleedoutSeconds = 15.0;

    DungeonMaster dm;
    dm.Reset(cfg);
    dm.OnHelgenExited(0.0, "Kirk", 5);

    // 1. Complete Watchtower and drive combat telemetry -> autonomous 0->4 rival recruitment
    dm.TriggerWatchtowerLive();
    dm.OnMirmulnirSlain(true);
    dm.OnCombatTelemetrySample(240.0, 0, 0, 0); // Flags NeedRanged -> Astrid Swift-String prioritized!

    const auto recruitDirs = dm.EvaluateAutonomousRecruitment();
    TBD_ASSERT(!recruitDirs.empty());
    TBD_ASSERT(recruitDirs[0].type == DirectiveType::RecruitFollower);
    TBD_ASSERT(recruitDirs[0].targetId == "Astrid Swift-String");
    TBD_ASSERT(static_cast<std::uint32_t>(recruitDirs[0].scalarValue) == cfg.candidateRangedLocalId);

    // Bind ref FormID and verify FindCompanionSlotByRef + permanent death lock
    dm.BindCompanionSlotRef(0, 0xFF002222u);
    const auto foundSlot = dm.FindCompanionSlotByRef(0xFF002222u);
    TBD_ASSERT(foundSlot.has_value() && *foundSlot == 0);

    const auto deathDirs = dm.OnCompanionDied(0);
    TBD_ASSERT(!deathDirs.empty());
    TBD_ASSERT(dm.Roster().IsNpcCandidateDead("Astrid Swift-String"));

    // Next autonomous recruitment fills with Torbjorn Iron-Shield (Astrid stays permanently dead!)
    const auto nextRecruitDirs = dm.EvaluateAutonomousRecruitment();
    TBD_ASSERT(!nextRecruitDirs.empty());
    TBD_ASSERT(nextRecruitDirs[0].targetId == "Torbjorn Iron-Shield");

    // 2. Bleedout -> Rescue (ApplyPlayerTraumaDebuff) -> Recovery (ClearPlayerTraumaDebuff)
    const auto bleedDirs = dm.OnPlayerLethalHit();
    TBD_ASSERT(!bleedDirs.empty() && bleedDirs[0].type == DirectiveType::EnterPlayerBleedout);

    const auto rescueDirs = dm.OnPlayerRescued();
    TBD_ASSERT(!rescueDirs.empty() && rescueDirs[0].type == DirectiveType::ApplyPlayerTraumaDebuff);
    TBD_ASSERT(dm.Mortality().HealthState() == PlayerHealthState::WoundedRecovery);

    const auto healDirs = dm.Tick(dm.Clock().State().gameDaysPassed + 2.0, 1.0, 6, 50000.0, false);
    bool sawTraumaCleared = false;
    for (const auto& d : healDirs)
    {
        if (d.type == DirectiveType::ClearPlayerTraumaDebuff)
        {
            sawTraumaCleared = true;
        }
    }
    TBD_ASSERT(sawTraumaCleared);
    TBD_ASSERT(dm.Mortality().HealthState() == PlayerHealthState::Healthy);

    // 3. Standard mode bleedout expiry emits ExecutePlayerTrueDeath
    dm.OnPlayerLethalHit();
    const auto stdDeathDirs = dm.Tick(dm.Clock().State().gameDaysPassed, 20.0, 6, 50000.0, false);
    bool sawStdDeath = false;
    for (const auto& d : stdDeathDirs)
    {
        if (d.type == DirectiveType::ExecutePlayerTrueDeath)
        {
            sawStdDeath = true;
        }
    }
    TBD_ASSERT(sawStdDeath);
    TBD_ASSERT(dm.Mortality().HealthState() == PlayerHealthState::Dead);

    // 4. Lineage Mode bleedout expiry emits TriggerLineageReset & preserves dead NPC candidates in Co-Save v4
    cfg.mortalityMode = MortalityMode::Lineage;
    dm.Reset(cfg);
    dm.OnHelgenExited(0.0, "Harald", 7);
    dm.TriggerWatchtowerLive();
    dm.OnMirmulnirSlain(true);
    dm.EvaluateAutonomousRecruitment();
    dm.BindCompanionSlotRef(0, 0xFF003333u);
    dm.OnCompanionDied(0);

    dm.OnPlayerLethalHit();
    const auto linDirs = dm.Tick(dm.Clock().State().gameDaysPassed, 20.0, 7, 50000.0, false);
    bool sawLineage = false;
    for (const auto& d : linDirs)
    {
        if (d.type == DirectiveType::TriggerLineageReset)
        {
            sawLineage = true;
        }
    }
    TBD_ASSERT(sawLineage);
    TBD_ASSERT(dm.Mortality().HallOfTheFallen().size() == 1);

    const auto exported = dm.ExportState();
    const auto rosterBytes = CoSaveCodec::EncodeRoster(exported);
    PersistentState restored{};
    TBD_ASSERT(CoSaveCodec::DecodeRoster(rosterBytes, restored, CoSaveCodec::kSerializationVersion));
    TBD_ASSERT(restored.fallenNpcCandidates.size() == 1);

    // 5. Hardcore Alduin Escalation crisis threshold (>= 80%; +18% per fall with 1 active follower -> 5 falls = 90%)
    cfg.vulnerabilityMode = VulnerabilityMode::HardcoreAlduinEscalation;
    dm.SetConfig(cfg);
    for (int i = 0; i < 5; ++i)
    {
        dm.OnDragonbornFallenInBattle();
    }
    TBD_ASSERT(dm.Campaign().AlduinThreat().worldCrisisActive);
    TBD_ASSERT(dm.Campaign().AlduinThreat().threatPercent >= 80.0);

    std::printf("[PASS] MortalityLineageAndRivalsTests\n");
    return 0;
}
