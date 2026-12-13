# Architecture & Developer Guide

**True Blood Dovahkiin** (`v1.2.0`) is engineered as a **pure C++23 SKSE64 native plugin** paired with a **clean-room Python binary ESL compiler**. There are **zero `.psc` / `.pex` Papyrus scripts** in the mod.

---

## High-Level Module Seam Architecture

<p align="center">
  <img src="https://raw.githubusercontent.com/kirklasalle/SkyrimTrueBloodDovahkiin/main/docs/images/diagram_architecture_seam.svg" alt="C++23 DM Core to CommonLibSSE-NG Seam Architecture" width="920" />
</p>

The codebase cleanly separates deterministic **domain state** (standalone C++23 testable without Skyrim) from the **CommonLibSSE-NG runtime bridge** (active only when built against CommonLibSSE-NG / Address Library inside SkyrimSE/AE/VR):

| Layer | Responsibility |
| :--- | :--- |
| **`Campaign/`** | 15-node living-world graph, Western Watchtower Days 2–4 prospect anchor, asymmetric scaling, mid-save vanilla progress adoption, Heroic Retreat, and Skuldafn climax state. |
| **`Follower/`** | `0 → 2 → 4` slot economy, 4 named rivals (`Torbjorn`, `Astrid`, `Bror`, `Svenja`), Worthiness `+25.0` trust challenge, bleedout/rescue trauma, True Death, and Lineage succession. |
| **`AI/`** | Native Skyrim `TESPackage` / `AIProcess` / `TESCombatStyle` coordination, combat cone-safety, doorway anti-blocking hysteresis, and Dragonborn soul/Word-Wall redirection. |
| **`Herald/`** | Paged 2-line HUD rumor dispatch (`bRumorUsePopupBox` optional modal), *Northern Chronicle* courier broadsheets, Hall of the Fallen memorial, and Skuldafn aftermath updates. |
| **`Integrations/`** | `SkyrimTrueGaze` soft-detection & focus telemetry cooperation, `F10` Configuration Menu, `G` Squad Orders HUD, and all 27 `tbd*` console commands. |
| **`Serialization/`** | SKSE co-save `TBDH` chunk read/write with backward-compatible versioning and clean `tbduninstall` reset. |
| **`Scripts/`** | [`scripts/Build-TrueBloodEsl.py`](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/blob/main/scripts/Build-TrueBloodEsl.py) clean-room deterministic ESL generator + [`scripts/Deploy-TrueBlood.ps1`](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/blob/main/scripts/Deploy-TrueBlood.ps1) SHA-256 verified installer. |

---

## Core Engineering Patterns

1. **Deferred Task Execution (`DMDirective` Bus):**
   Background simulation ticks emit value-typed `DMDirective` commands instead of touching live `RE::Actor` / `RE::TESQuest` pointers directly from non-main contexts. The SKSE `TaskInterface` flushes directives safely on Skyrim's main frame boundary.
2. **Hysteresis Seam (`AI/` & Package Transitions):**
   Follow/camp/engage/retreat transitions apply hysteresis thresholds so Hrolfrik and his company never thrash packages across load doors, stairs, or fast-travel boundaries.
3. **Clean-Room Binary ESL Compiler (`Build-TrueBloodEsl.py`):**
   Generates `TrueBloodDovahkiin.esl` (`0x201` ESL flag, Form Version `44`, `Skyrim.esm` sole master) directly in Python with deterministic FormIDs (`0x000800` for Hrolfrik Storm-Blade, `0x000810`–`0x000813` for rivals), `PACK`, `QUST`, `DIAL`/`INFO`, `BOOK`, and `GLOB` records—verified on CI via `--verify-only`.
4. **Reversible Co-Save & `tbduninstall` Safety:**
   Because nothing bakes Papyrus VM instances into your `.ess` save, saving after `tbduninstall` (or uninstalling via `TrueBloodManager.bat`) leaves vanilla quests clean.

---

## Building & Testing from Source

```powershell
# Standalone CMake + CTest suite (runs everywhere on Windows MSVC C++23, even without Skyrim installed)
cmake --preset release
cmake --build --preset release
ctest --preset release --output-on-failure

# Verify deterministic ESL binary compiler
python scripts/Build-TrueBloodEsl.py --verify-only
```

See also:
- [Software Architecture (`docs/ARCHITECTURE.md`)](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/blob/main/docs/ARCHITECTURE.md)
- [Skyrim AI Mastery Guide (`docs/SKYRIM_AI_MASTERY.md`)](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/blob/main/docs/SKYRIM_AI_MASTERY.md)
- [R&D Innovation Program (`docs/RD_INNOVATION_PROGRAM.md`)](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/blob/main/docs/RD_INNOVATION_PROGRAM.md)
