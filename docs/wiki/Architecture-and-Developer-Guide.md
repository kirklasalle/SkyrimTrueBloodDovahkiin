# Architecture & Developer Guide

**True Blood Dovahkiin** (`v1.2.0`) is engineered as a **pure C++23 SKSE64 native plugin** paired with a **clean-room Python binary ESL compiler**. There are **zero `.psc` / `.pex` Papyrus scripts** in the mod.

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
| **`src/Core/` (`TrueBloodCore`)** | SDK-free C++23 domain brain: `WorldClock`, `CampaignDirector` (15-node graph & scaling), `PartyRosterManager` (`0 → 2 → 4` & `+25.0` challenge), `MortalityController` (`Standard` vs `Lineage` soft-reset), `SimulationSeam`, `DiegeticIntel`, `SaveStateReconciler`, `DungeonAftermath`, and `CoSaveCodec` (v7). |
| **`src/Engine/`** | CommonLibSSE-NG v7.5.4 bridge: `RuntimeDriver` (`0x0AD`/`0x0AF` heartbeat & `_sessionEpoch`), `CombatMortalityHook` (`0x104`/`0x106` lock-free path), `HudAndWordWallHook` (`skyrim_cast<RE::HUDData*>` & Scaleform `BookMenu`), `AiMasteryBridge` (`SetRunOncePackage`, cone-safety, doorway anti-blocking, `CenterOnCell` Skuldafn/Sovngarde), `VanillaWorldBridge`, `DungeonAftermathApplier`, and `SkseCoSave` (`'TBDV'`). |
| **`src/Integrations/`** | `TrueGazeBridge` (pinned `TrueGaze.dll` ABI v1 cooperation), `ConfigPanel` (`F10` panel & `G` tactical squad orders), and `ConsoleCommands` (`27` `tbd*` commands). |
| **`scripts/`** | [`scripts/Build-TrueBloodEsl.py`](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/blob/main/scripts/Build-TrueBloodEsl.py) clean-room deterministic ESL compiler + [`scripts/Manage-TrueBlood.ps1`](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/blob/main/scripts/Manage-TrueBlood.ps1) allowlist-hardened, SHA-256 verified installer/uninstaller. |

---

## Core Engineering Patterns

1. **Deferred Task Execution (`DMDirective` Bus & `_sessionEpoch`):**
   Simulation ticks hold `RuntimeDriver::_mutex` briefly to emit value-typed `DMDirective[]` commands and never touch `RE::Actor` / `RE::TESQuest` pointers off the main frame. Every queued `SKSE::TaskInterface::AddTask` validates `_sessionEpoch` so quick-loads cleanly cancel stale tasks.
2. **Hysteresis Seam (`SimulationSeam`):**
   Follow/camp/engage/retreat transitions apply a `1500`-unit hysteresis deadband (`< 4500u` `Micro`, `4500u–6000u` `SeamHandoff`, `>= 6000u & !LoS` `Macro`) plus `AreActorsInSameSpace` cell isolation so actors never thrash across load doors or unrelated interiors.
3. **Clean-Room Binary ESL Compiler (`Build-TrueBloodEsl.py`):**
   Generates `TrueBloodDovahkiin.esl` (`0x201` ESL flag, Form Version `44`, `Skyrim.esm` sole master) directly in Python with deterministic FormIDs (`0x000800` for Hrolfrik Storm-Blade, `0x000810`–`0x000813` for rivals), `MGEF` `0x04000A06` (`kPainless`), `PACK` (`0x00`/`0x01` Bool `CNAM`), `QUST`, `DIAL`/`INFO` (`bUseModalRumorDialog` HUD vs modal toggle), `BOOK`, `FACT`, and `12` silent voice timing WAVs—verified on CI via `--verify-only`.
4. **Transactional Co-Save v7 (`'TBDV'`) & `tbduninstall` Safety:**
   Writes four chunks (`'TBDM'`, `'TBDR'`, `'TBDO'`, `'TBDI'`) via staging commit validation (size/enum/`NaN` bounds + backward-compatible v1–v7 decoding). Saving after `tbduninstall` restores vanilla quests cleanly with zero Papyrus VM baggage.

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
