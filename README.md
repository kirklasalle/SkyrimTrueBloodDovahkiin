# Skyrim: True Blood Dovahkiin

> **A follower-perspective, DLL-first SKSE engine mod for *The Elder Scrolls V: Skyrim Special / Anniversary Edition* (SE 1.5.97, AE 1.6.x / 1.7.x, and VR).**

In *True Blood Dovahkiin*, you are **not** the Dragonborn. An authored, persistent Nord warrior is already walking Skyrim as the True Dragonborn. You begin in the vanilla Helgen cart (`MQ101`) like everyone else—and the moment you step out of the cave into Falkreath’s pines, your Main Quest ends. You are a mortal, non-essential adventurer trying to track down the Dragonborn through courier broadsheets and tavern rumors, earn one of **at most four follower slots**, survive beside three competing NPC companions, and march with the Dovahkiin to the end of the Main Quest.

---

## Core Design Pillars

1. **Out-of-the-Box Vanilla Opening (`MQ101`)**: Zero alternate-start dependencies. Helgen runs cleanly, then `VanillaWorldBridge` decouples Main Quest ownership upon cave exit while keeping Hold progression, Dragon Spawns, and Civil War prerequisites healthy.
2. **Dungeon Master (DM) Controlling Parent (`TrueBloodDovahkiin.dll`)**: A native C++23 SKSE plugin (`CommonLibSSE-NG`) running a **Dual-Layer Macro/Micro Architecture**—simulating off-screen world progress on Skyrim’s in-game clock while handing live combat, navmesh, packages, and scenes to Skyrim’s native AI inside the loaded cell grid.
3. **Keep the Watchtower Prospect, Then Advance Rapidly**: Early rumors point toward Riverwood and Whiterun around Days 2–4 so an attentive mortal player can witness—and fight in—the Battle of the Western Watchtower. Once Mirmulnir falls and his soul enters the Nord Dragonborn, his Shout arsenal, armor tier, and tactical momentum accelerate sharply.
4. **Organic `0 → 4` Follower Development**: The Dragonborn begins **alone (0/4)**, learns through Watchtower fire that one blade isn’t enough against dragons, and expands his company (`0 → 2 → 4`) driven by real combat telemetry (*need ranged support, need vanguard, need healer, need scout*).
5. **No Plot Armor — Mortal Player & Vulnerable Dragonborn**:
   - **Player Two-Stage Mortality:** Lethal hits drop you into follower bleedout (`Standard` reload on death, or `Lineage Mode` rolling a Level 1 successor into the **same living timeline** with a Hall of the Fallen memorial).
   - **Dragonborn Vulnerability:** Default **Heroic Retreat / Wounded Recovery** (2–4 days convalescing at the nearest Hold inn, costing momentum) plus an optional **Hardcore Alduin Escalation** mode where falling in battle raises Alduin’s world threat.
6. **Diegetic Tracking (Zero Omniscient Quest Arrows)**: Find the Dragonborn via *The Dovahkiin Dispatch* (a dynamically generated Courier News Brief), Hold-scoped tavern rumors, unclaimed dragon corpses, Word Wall scouting reports, and your **Tracker’s Ledger**.

---

## Architecture at a Glance

```
┌───────────────────────────────────────────────────────────────────────────┐
│                 TrueBloodDovahkiin.dll (C++23 / CommonLibSSE-NG)          │
├─────────────────────────────────────┬─────────────────────────────────────┤
│  TrueBloodCore (SDK-Free Pure C++)  │  Engine & Skyrim AI Mastery Layer   │
│  • WorldClock (GameDaysPassed)      │  • AiMasteryBridge (Packages,       │
│  • CampaignDirector (15-node graph) │    AIProcess, CombatStyle, Cones,   │
│  • PartyRosterManager (0→4 slots)   │    StuckWatchdog, Anti-Blocking)    │
│  • MortalityController (Bleedout/   │  • VanillaWorldBridge (Event Sinks) │
│    Lineage & Dragonborn Retreat)    │  • SkseCoSave ('TBDV' Binary Hooks) │
│  • DiegeticIntel (Broadsheet/Rumors)│  • RuntimeDriver (Throttled Tick)   │
│  • CoSaveCodec & Config             │  • ConsoleCommands (tbd* diagnostics)│
└─────────────────────────────────────┴─────────────────────────────────────┘
                                      ▲
                                      │ Runtime FormID Resolution (Zero Vanilla Edits)
                                      ▼
┌───────────────────────────────────────────────────────────────────────────┐
│               TrueBloodDovahkiin.esl (Thin Static Data Stub)            │
│  • Flagship Nord Dragonborn TESNPC + FaceGen                              │
│  • Reusable AI Package Templates & TBD_CompanyFaction                     │
│  • Broadsheet & Tracker's Ledger Base BOOK Forms                          │
└───────────────────────────────────────────────────────────────────────────┘
```

---

## Quick Build & Test

### 1. Standalone C++ Core & Simulation Tests (No Skyrim / vcpkg Required)
```powershell
cmake --preset standalone
cmake --build --preset standalone
ctest --preset standalone --output-on-failure
```

### 2. Full SKSE DLL Build (`TrueBloodDovahkiin.dll`)
Requires `VCPKG_ROOT` (e.g. `D:\vcpkg`), Visual Studio 2022 Build Tools (x64), and CMake 3.23+:
```powershell
cmake --preset windows-release
cmake --build --preset release
ctest --preset release --output-on-failure
```
Or run the helper script:
```powershell
.\scripts\Build-Project.ps1 -Preset release
```
To create the FOMOD-ready release zip and SHA-256 checksums (`dist/TrueBloodDovahkiin-v1.2.0-SE-AE-VR.zip`):
```powershell
.\scripts\Package-Release.ps1 -Version 1.2.0
```
To run preflight diagnostics, clean-install into Skyrim, cleanly uninstall, or launch `skse64_loader.exe`, double-click [TrueBloodManager.bat](file:///d:/Projects/GameDevelopment/SkyrimTrueBloodDovahkiin/TrueBloodManager.bat). Press `F10` in-game (or run `tbdmenu`) to open the native zero-Papyrus DM Configuration Panel, press `G` (or run `tbdorder`) for tactical squad orders, or drop straight into any existing save (`SaveStateReconciler` adopts mid-campaign saves automatically). When [SkyrimTrueGaze](https://github.com/kirklasalle/SkyrimTrueGaze) (`TrueGaze.dll`) is installed, True Blood automatically cooperates with it for HCEP gaze telemetry and Dragonborn cognitive expressions.

---

## Documentation Index

| Document | Purpose |
| :--- | :--- |
| [Product Requirements Document (PRD)](file:///d:/Projects/GameDevelopment/SkyrimTrueBloodDovahkiin/docs/PRD.md) | Complete functional & non-functional requirements, gameplay loops, and configuration spec. |
| [Software Architecture](file:///d:/Projects/GameDevelopment/SkyrimTrueBloodDovahkiin/docs/ARCHITECTURE.md) | 7-module C++ design, Dual-Layer DM state machine, `DMDirective` bus, and Co-Save binary schema. |
| [Skyrim AI Mastery Guide](file:///d:/Projects/GameDevelopment/SkyrimTrueBloodDovahkiin/docs/SKYRIM_AI_MASTERY.md) | Deep dive into commanding Skyrim’s native `TESPackage`, `AIProcess`, `CombatStyle`, `StoryManager`, and `AIDATA`. |
| [World & Campaign Spec](file:///d:/Projects/GameDevelopment/SkyrimTrueBloodDovahkiin/docs/WORLD_AND_CAMPAIGN_SPEC.md) | 15-node Campaign Graph, Watchtower window, rapid post-Watchtower ascent, MQ bridge, and dual mortality rules. |
| [Beginner’s Walkthrough](file:///d:/Projects/GameDevelopment/SkyrimTrueBloodDovahkiin/docs/WALKTHROUGH_BEGINNERS_GUIDE.md) | Step-by-step guide from zero to compiling, testing, staging, running `tbd*` console diagnostics, and authoring the `.esl`. |
| [Development Roadmap](file:///d:/Projects/GameDevelopment/SkyrimTrueBloodDovahkiin/ROADMAP.md) | Vertical-slice milestones from Phase 0 through Phase 8. |
| [R&D Innovation Program](file:///d:/Projects/GameDevelopment/SkyrimTrueBloodDovahkiin/docs/RD_INNOVATION_PROGRAM.md) | Novelty register (`NOV-01`–`NOV-07`), TrueGaze interop ABI, and open verification gates. |
| [Changelog](file:///d:/Projects/GameDevelopment/SkyrimTrueBloodDovahkiin/CHANGELOG.md) | Release history and engineering milestones. |
