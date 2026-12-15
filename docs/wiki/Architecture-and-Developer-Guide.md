# Architecture & Developer Guide

**True Blood Dovahkiin** (`v1.3.0`) is engineered as a **pure C++23 SKSE64 native plugin** paired with a **clean-room Python binary ESL compiler**. There are **zero `.psc` / `.pex` Papyrus scripts** in the mod.

---

## High-Level Module Seam & Runtime Pipeline Diagrams

<p align="center">
  <img src="https://raw.githubusercontent.com/kirklasalle/SkyrimTrueBloodDovahkiin/main/docs/images/diagram_architecture_seam.svg" alt="C++23 DM Core to CommonLibSSE-NG Seam Architecture" width="920" />
</p>

<p align="center">
  <img src="https://raw.githubusercontent.com/kirklasalle/SkyrimTrueBloodDovahkiin/main/docs/images/diagram_runtime_frame_pipeline.svg" alt="SKSE Runtime Lifecycle, VTable Hooks and Deferred Task Pipeline" width="920" />
</p>

<p align="center">
  <img src="https://raw.githubusercontent.com/kirklasalle/SkyrimTrueBloodDovahkiin/main/docs/images/diagram_cosave_binary_layout.svg" alt="SKSE Co-Save v7 Binary Chunk Layout and SaveStateReconciler Map" width="920" />
</p>

<p align="center">
  <img src="https://raw.githubusercontent.com/kirklasalle/SkyrimTrueBloodDovahkiin/main/docs/images/diagram_truegaze_and_esl_pipeline.svg" alt="Clean-Room ESL Compiler and SkyrimTrueGaze Zero-Link C ABI v1" width="920" />
</p>

The codebase cleanly separates deterministic **domain state** (standalone C++23 testable without Skyrim) from the **CommonLibSSE-NG runtime bridge** (active only when built against CommonLibSSE-NG / Address Library inside SkyrimSE/AE/VR):

| Layer | Responsibility |
| :--- | :--- |
| **`src/Core/` (`TrueBloodCore`)** | SDK-free C++23 domain brain: `WorldClock`, `CampaignDirector`, `PartyRosterManager` (`0 → 2 → 4`), `DragonbornAgency` (loot/economy, sidequest voting, circadian routines, `10` premier quests, Guild/War prep, follower rewards), `MortalityController`, `SimulationSeam`, `DiegeticIntel`, `SaveStateReconciler` (`MS13` + MQ), `DungeonAftermath`, and `CoSaveCodec` (**v10**). |
| **`src/Engine/`** | CommonLibSSE-NG v7.5.4 bridge: `RuntimeDriver` (`0x0AD`/`0x0AF` & `_sessionEpoch`), `CombatMortalityHook`, `HudAndWordWallHook`, `AiMasteryBridge` (packages, looting, wilderness Campfire+Bedroll camping, Torch/stew warmth, milestone autosaves, `MapMarker` updates, Lineage Survival reset, `CenterOnCell`), `AppearanceManager`, `VanillaWorldBridge` (`SetCriticalStage 3->4` + `MQKillDragonFaction`/`MQNoDragonAbsorb`), `DungeonAftermathApplier`, and `SkseCoSave` (`'TBDV'`). |
| **`src/Integrations/`** | `TrueGazeBridge` (`TrueGaze.dll` ABI **v1/v2**), `ConfigPanel` (`Ctrl+F8` panel & `G` orders), and `ConsoleCommands` (**`35`** `tbd*` commands). |
| **`scripts/`** | [`scripts/Build-TrueBloodEsl.py`](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/blob/main/scripts/Build-TrueBloodEsl.py) clean-room deterministic ESL compiler + [`scripts/Manage-TrueBlood.ps1`](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/blob/main/scripts/Manage-TrueBlood.ps1) allowlist-hardened, SHA-256 verified installer/uninstaller. |

---

## Core Engineering Patterns

1. **Deferred Task Execution (`DMDirective` Bus & `_sessionEpoch`):**
   Simulation ticks hold `RuntimeDriver::_mutex` briefly to emit value-typed `DMDirective[]` commands and never touch `RE::Actor` / `RE::TESQuest` pointers off the main frame. Every queued `SKSE::TaskInterface::AddTask` validates `_sessionEpoch` so quick-loads cleanly cancel stale tasks.
2. **Hysteresis Seam (`SimulationSeam`):**
   Follow/camp/engage/retreat transitions apply a `1500`-unit hysteresis deadband (`< 4500u` `Micro`, `4500u–6000u` `SeamHandoff`, `>= 6000u & !LoS` `Macro`) plus `AreActorsInSameSpace` cell isolation so actors never thrash across load doors or unrelated interiors.
3. **Clean-Room Binary ESL Compiler (`Build-TrueBloodEsl.py`):**
   Generates `TrueBloodDovahkiin.esl` (`0x201` ESL flag, Form Version `44`, `Skyrim.esm` sole master) directly in Python with deterministic FormIDs (`0x000800` for Hrolfrik w/ explicit `MaleBrute` `VTCK`, `0x000810`–`0x000813` for rivals, `TBD_DB` `0x000824` + 7 player dialogue branches `0x000826`–`0x000840`), `8`-byte `.seq`, and `36` silent voice timing `.wav`s—verified on CI via `--verify-only`.
4. **Transactional Co-Save v10 (`'TBDV'`) & `tbduninstall` Safety:**
   Writes four chunks (`'TBDM'`, `'TBDR'`, `'TBDO'`, `'TBDI'`) via staging commit validation (size/enum/`NaN` bounds + backward-compatible v1–v10 decoding, including Survival camp/sighting refs and follower reward masks). Saving after `tbduninstall` restores vanilla quests and deletes spawned camps/markers cleanly.

---

## Building & Testing from Source

```powershell
# Standalone C++23 Core & Simulation CTest suite (runs with zero Skyrim/vcpkg dependencies)
cmake --preset standalone
cmake --build --preset standalone --config Release
ctest --preset standalone --output-on-failure

# Full Multi-Runtime SKSE64 DLL (requires VCPKG_ROOT) + ESL verifier
python scripts/Build-TrueBloodEsl.py --verify-only
cmake --preset windows-release
cmake --build --preset release --config Release
ctest --preset release --output-on-failure
```

See also:
- [Comprehensive Developer Guide (`docs/DEVELOPER_GUIDE.md`)](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/blob/main/docs/DEVELOPER_GUIDE.md)
- [Software Architecture (`docs/ARCHITECTURE.md`)](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/blob/main/docs/ARCHITECTURE.md)
- [Skyrim AI Mastery Guide (`docs/SKYRIM_AI_MASTERY.md`)](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/blob/main/docs/SKYRIM_AI_MASTERY.md)
- [R&D Innovation Program (`docs/RD_INNOVATION_PROGRAM.md`)](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/blob/main/docs/RD_INNOVATION_PROGRAM.md)
