# Skyrim: True Blood Dovahkiin

[![Version](https://img.shields.io/badge/version-1.3.0-b48a3e?style=flat-square)](CHANGELOG.md)
[![Platform](https://img.shields.io/badge/Skyrim-SE%201.5.97%20%7C%20AE%201.6%2F1.7%20%7C%20VR-4b5563?style=flat-square)](#quick-build-install--test)
[![C++23](https://img.shields.io/badge/C%2B%2B-23-00599C?style=flat-square)](#architecture--simulation-seam)
[![SDK](https://img.shields.io/badge/SDK-CommonLibSSE--NG%20v7.5.4-6d5cae?style=flat-square)](#architecture--simulation-seam)
[![Plugin](https://img.shields.io/badge/ESP%2FESL-0x201%20Zero%20Papyrus-2f7a58?style=flat-square)](#thin-esl-data-stub)
[![Tests](https://img.shields.io/badge/CTest-10%2F10%20Passing-2f7a58?style=flat-square)](#quick-build-install--test)
[![TrueGaze](https://img.shields.io/badge/Interop-SkyrimTrueGaze-3b82a6?style=flat-square)](#skyrimtruegaze-cooperation)
[![CI](https://img.shields.io/github/actions/workflow/status/kirklasalle/SkyrimTrueBloodDovahkiin/ci.yml?branch=main&label=CI&style=flat-square)](.github/workflows/ci.yml)
[![License](https://img.shields.io/badge/license-MIT-c59b49?style=flat-square)](LICENSE)

> **Play *The Elder Scrolls V: Skyrim* as a mortal follower—not the Dragonborn.** Experience classic 2011/2013 Skyrim re-engineered for 2026 with native C++23 SKSE64 AI, zero Papyrus, and a living world (`SE 1.5.97`, `AE 1.6.x / 1.7.104+`, and `VR`).
> **Website:** [`skyrimtrueblooddovahkiin.com`](https://skyrimtrueblooddovahkiin.com) · **Author:** Kirk LaSalle

<p align="center">
  <img src="docs/images/trueblood_hero_banner.png" alt="True Blood Dovahkiin — A mortal traveler watches Skyrim's Nord Dragonborn march toward the Western Watchtower" width="100%">
</p>

## The Game — You Are a Mortal Follower

In *True Blood Dovahkiin*, you are **not** the chosen Dragonborn. An autonomous Nord warrior named **Hrolfrik Storm-Blade** is already walking Skyrim as the True Dragonborn—climbing the 15-stop Main Quest calendar whether you help him or stay in Whiterun smithing iron daggers. Start right inside the Helgen prison cart (`MQ101`) or drop cleanly into any existing save: Main Quest ownership, Dragon Souls, and Shouts belong to *him*.

You are a mortal, non-essential adventurer living alongside his legend. Track Hrolfrik across Holds through courier broadsheets and tavern rumors (never omniscient quest arrows), race to fight beside him at the **Western Watchtower** before he climbs High Hrothgar, outplay four competing named rivals (**Torbjorn**, **Astrid**, **Bror**, and **Svenja**) to claim one of **at most four seats** in his Shield-Company (while keeping your own personal vanilla followers!), survive brutal 22-second **Follower Bleedout** or **Lineage succession**, and earn the right to fly with Odahviing all the way to Skuldafn and Sovngarde.

---

## Classic Skyrim, Re-Engineered for 2026 (The Geek Stuff)

Beneath the roleplay is a ground-up **2026 native C++23 engine layer** built onto Skyrim SE/AE/VR:

- **Zero-Papyrus Native C++23 Core (`TrueBloodCore` + `CommonLibSSE-NG v7.5.4`):** A pure, SDK-free C++23 simulation core (`src/Core/`) simulates entire 30-day Skyrim campaigns in `< 1 ms` (`10/10` CTest), paired with a single multi-runtime `TrueBloodDovahkiin.dll` across SE, AE (`1.7.104+`), and VR.
- **Engine-Native AI Mastery & 1500u Hysteresis Seam:** Instead of brittle script puppeteering, C++ conducts Bethesda's native `AIProcess`, `TESPackage`, `LinkedRef`, and `TESCombatStyle` across a `1500`-unit Macro↔Micro deadband, a `0.50s` real-time `PlayerCharacter::Update` (`0x0AD`/`0x0AF`) heartbeat, 3D forward Shout cone-safety checks, and corridor doorway anti-blocking nudges.
- **Lock-Free Combat Atomics & Transactional Co-Save v10 (`'TBDV'`):** Combat telemetry runs lock-free on `HandleHealthDamage` (`0x104`/`0x106`), quick-load tasks cancel deterministically via `_sessionEpoch`, *The Dovahkiin Dispatch* & *Tracker's Ledger* render dynamically via live Scaleform `BookMenu` text injection, and a zero-SkyUI **`Ctrl+F8`** configuration panel (avoiding Community Shaders `F10` / SkyrimCinema `Shift+F10`) + **`G`** tactical squad orders control everything in-game.
- **Clean-Room Python Binary `.esl` Compiler, Dialogue & `.seq`:** Zero Creation Kit and zero vanilla overrides—[`Build-TrueBloodEsl.py`](scripts/Build-TrueBloodEsl.py) compiles a verified `10,766`-byte `FormVer 44` light master (`0x201`, sole master `Skyrim.esm`), `8`-byte `.seq` (`TBD_Rumor` + `TBD_DB`), and `36` zero-FuzRoDoh voice timing `.wav`s validated on every GitHub Actions CI run.
- **Zero-Link `SkyrimTrueGaze` Eye-Contact AI (v1/v2 ABI):** Dynamically pins [`TrueGaze.dll`](https://github.com/kirklasalle/SkyrimTrueGaze) via C ABI v1/v2 so holding sustained mutual eye contact (`>= 2.5s`) with Hrolfrik earns Worthiness and triggers `Spirit`, `Think`, and `Heart` cognitive expressions.
- **Living-World Agency, Survival Mode & Follower Rewards:** Fly-on-the-Wall circadian routines (sleep, cook/eat, alchemy potions & poisons, smithing, fishing, hunting, tavern socializing), outdoor physical Campfire + Bedroll pitching and cold-hold/blizzard Torch & Venison Stew warmth, Lineage Survival needs reset, `10` Premier Sidequests, Guild/Civil War/Council readiness, strategic milestone autosaves (`TrueBlood_<Milestone>`), a diegetic visible-only Last-Known-Sighting map pin (updated strictly via Dispatch, Tavern Rumor, or LoS visual sighting), and follower service/artifact/need rewards (`tbdrewards`).

---

## What's New in `v1.3.0`

- **Bulletproof Watchtower, Soul Redirection & Bleak Falls Suppression:** Suppresses `MS13` (*The Golden Claw*, `0x00039645`) alongside `MQ102`/`MQ103` at Riverwood; guards Watchtower player soul absorption using `MQKillDragonFaction`, `MQNoDragonAbsorb`, `RE::BGSReferenceEffect` soul beam/FXS redirection, frame-delta scheduled corpse looting & `SetCriticalStage 3->4` (zero detached threads), `ScrubPlayerDragonSoulEffects`, and a `0.35d` Watchtower Torbjorn grace window.
- **Hrolfrik Interactive Dialogue & Hardened Appearance Builder:** Adds `TBD_DB` (`0x01000824`) with HELLO + 7 player branches (`24` `.wav` timing files), explicit `MaleBrute` (`0x00013ADA`) `VTCK` voice preservation, mutex-safe `tbdsculpt` / `tbdsaveappearance` / `tbdresetappearance` (`DragonbornAppearance.json`), `std::isfinite` morph guards, player-name restore, and clean-install preset backup.
- **Autonomous Living-World Agency, Survival Mode & Follower Rewards:** Adds dragon/chest/allowlisted-MQ-item looting (protecting sidequest objects & `LocTypePlayerHouse`), Septim spending, 4-follower sidequest voting (`tbdstrategy`/`tbdpoll`), 24h Fly-on-the-Wall daily habits, outdoor Campfire+Bedroll pitching & cold-hold warmth, Lineage Survival Mode reset, `10` Premier Sidequests, Guild/Civil War/Council prep (`tbdwatch`/`tbdfaction`), combat-gated milestone autosaves & Dragonborn-only perimeter notices, cell-aware (`MoveTo`) visible-only Last-Known-Sighting map pin (no fast travel), and follower service/artifact/need rewards (`tbdrewards`), persisted in **Co-Save v10**.
- **Complete `0 → 4` Rival Economy + Astrid/Svenja Distinction & `TrueGaze` v1/v2 ABI:** Restores *Astrid Swift-String* (`TBD_NPC_CandRanged`) to Dark Elf / `Jenassa` alongside Nord *Svenja Trail-Eye* (`Lydia`), *Torbjorn*, and *Bror*, plus `TrueGaze.dll` ABI v1/v2 (`getTelemetrySize() >= 28`) and the **`Ctrl+F8`** Configuration Panel + **`G`** tactical squad orders (`35` `tbd*` commands).

---

## Core Design Pillars

1. **Out-of-the-Box Vanilla Opening (`MQ101`) & Any-Save Adoption:** Works from the Helgen cart with zero alternate-start dependencies, *or* adopts any mid-campaign `.ess` save equitably via `SaveStateReconciler` (with Two-Stage Clean Uninstall fallback).
2. **Living-World Dungeon Master (`TrueBloodDovahkiin.dll`):** Simulates off-screen campaign movement on Skyrim's `GameDaysPassed` calendar (`Macro`) while handing combat, pathing, and packages cleanly to Skyrim's native `AIProcess` inside loaded cells (`Micro`).
3. **Keep the Watchtower Prospect, Then Advance Rapidly:** Hrolfrik remains solo (`0/4`) through Days `2.0–4.0` so you can catch—and fight in—the **Battle of the Western Watchtower**, then accelerates (`1.65x`) through Shouts, armor tiers, and the 15-node Campaign Graph.
4. **No Plot Armor — Mortal Player & Vulnerable Dragonborn:** Two-stage player Follower Bleedout (`Standard` true death vs. `Lineage Mode` successor in the same living timeline), plus `HeroicRetreat` (2–4 days Inn recovery) vs. optional `HardcoreAlduinEscalation`.
5. **Diegetic Tracking (Zero Quest Markers):** Follow Hrolfrik via *The Dovahkiin Dispatch*, Hold tavern rumors, unclaimed dragon corpses, Word Wall scouting reports, and *The Tracker's Ledger*.
6. **Personal Follower Freedom Intact:** Skyrim's vanilla follower system (`CurrentFollowerFaction`) remains 100% yours—your personal follower can even pull you out of Bleedout.

---

## Visual Chronicle (Follower's Perspective)

<p align="center">
  <img src="docs/images/trueblood_watchtower_battle.png" alt="Battle of the Western Watchtower — Mirmulnir engages Hrolfrik Storm-Blade while a mortal follower flanks" width="88%">
  <br>
  <em><b>Western Watchtower Prospect (Days 2–4):</b> Fight beside the lone Nord Dragonborn against Mirmulnir to earn BattleWitnessed merit before his post-Watchtower ascent begins.</em>
</p>

<p align="center">
  <img src="docs/images/trueblood_shield_company.png" alt="Hrolfrik Storm-Blade towering over his 0->4 Shield-Company at camp: Torbjorn, Astrid, Bror, and Svenja" width="88%">
  <br>
  <em><b>The 0 → 4 Shield-Company:</b> Hrolfrik Storm-Blade stands at the helm of his growing warband as Torbjorn Iron-Shield (Vanguard), Astrid Swift-String (Ranged), Bror Dawn-Keeper (Healer), and Svenja Trail-Eye (Scout) vie for seats beside him.</em>
</p>

<p align="center">
  <img src="docs/images/trueblood_dispatch_ledger.png" alt="The Dovahkiin Dispatch and Tracker's Ledger resting on a tavern table with compass and quill" width="88%">
  <br>
  <em><b>Diegetic Intelligence:</b> Track every campaign move through live BookMenu-injected broadsheets, Hold tavern rumors, and The Tracker's Ledger—never omniscient quest arrows.</em>
</p>

<p align="center">
  <img src="docs/images/trueblood_dungeon_aftermath.png" alt="Mortal scout walking through cleared Bleak Falls Barrow past an open claw door and silent Word Wall" width="88%">
  <br>
  <em><b>Persistent Dungeon Aftermath:</b> Enter Bleak Falls Barrow, Ustengrav, or the Ratway Vaults late to find unlocked claw doors, disarmed traps, fallen Draugr, and silenced Word Walls left behind by Hrolfrik's advance.</em>
</p>

<p align="center">
  <img src="docs/images/trueblood_bleedout_rescue.png" alt="Hrolfrik Storm-Blade and Shield-Company defending and healing a wounded mortal traveler in Follower Bleedout" width="88%">
  <br>
  <em><b>Mortal Stakes &amp; Follower Bleedout:</b> Lethal hits clamp you at 1 HP for 22 seconds—survive via Dragonborn, Company, or personal follower rescue under Battlefield Trauma, or trigger Standard Death / Lineage Succession.</em>
</p>

<p align="center">
  <img src="docs/images/trueblood_skuldafn_climax.png" alt="Hrolfrik Storm-Blade and a mortal shield-lieutenant before the Skuldafn portal to Sovngarde beneath Odahviing" width="88%">
  <br>
  <em><b>Act III Dual Climax:</b> Earn Lieutenant standing (`85+` Worthiness) to ride Odahviing into `Skuldafn01` for Earned Passage, or cross into `Sovngarde01` in spirit through the Legend Ending.</em>
</p>

---

## Architecture & Simulation Seam

<p align="center">
  <img src="docs/images/diagram_architecture_seam.svg" alt="True Blood Dovahkiin Three-Layer Architecture and 1500u Hysteresis Seam Diagram" width="100%">
</p>

```mermaid
flowchart LR
  Core["TrueBloodCore (C++23, SDK-Free)<br/>WorldClock · CampaignDirector · Roster<br/>Agency · Mortality · Intel · CoSave v10"]
  Bus["DMDirective[] &amp; SeamDecision Bus"]
  DLL["TrueBloodDovahkiin.dll (CommonLibSSE-NG v7.5.4)<br/>Update 0x0AD Heartbeat · HandleHealthDamage 0x104<br/>SKSE::AddTask Deferral · Scaleform BookMenu &amp; Ctrl+F8 UI"]
  ESL["TrueBloodDovahkiin.esl (0x201, FormVer 44)<br/>Dragonborn + 4 Rivals · TBD_DB Dialogue · Zero Papyrus"]
  TG["SkyrimTrueGaze (Optional TrueGaze.dll)<br/>28B GazeTelemetry &amp; HCEP Mode Overrides"]

  Core <--> Bus <--> DLL
  DLL <--> ESL
  DLL <-. dynamic GetProcAddress .-> TG
```

### 15-Node Living Campaign Graph & `0 → 4` Mortality System

<p align="center">
  <img src="docs/images/diagram_campaign_graph.svg" alt="15-Node Canonical Skyrim Main Quest Campaign Graph" width="100%">
</p>

<p align="center">
  <img src="docs/images/diagram_roster_mortality.svg" alt="0 to 4 Telemetry Follower Economy and Dual Mortality Loop" width="100%">
</p>

---

## `SkyrimTrueGaze` Cooperation

When [`SkyrimTrueGaze`](https://github.com/kirklasalle/SkyrimTrueGaze) (`TrueGaze.dll`) is present in your load order, [TrueGazeBridge](src/Integrations/TrueGazeBridge.cpp) connects automatically at `kDataLoaded` with zero hard dependencies:
- **Story-Beat Cognitive Expressions:** Shifts Hrolfrik into `Spirit` during recruitment/Watchtower victory, `Think` during Heroic Retreat convalescence, and `Heart` when checking on a bleeding-out companion.
- **Sustained Mutual Gaze Worthiness:** Holding steady eye contact with the Dragonborn in `Micro` range (`>= 2.5s`) earns `+5 Worthiness` once per campaign milestone.
- **Both Plugins Chain `PlayerCharacter::Update` (`0x0AD` SE/AE, `0x0AF` VR) Non-Destructively.**

---

## Quick Build, Install & Test

### 1. Standalone C++23 Core & Simulation Tests (No Skyrim or vcpkg Required)
```powershell
cmake --preset standalone
cmake --build --preset standalone
ctest --preset standalone --output-on-failure
```

### 2. Full Multi-Runtime SKSE64 DLL (`TrueBloodDovahkiin.dll`) + ESL Verification
Requires `VCPKG_ROOT` (e.g., `D:\vcpkg`), Visual Studio 2022+ Build Tools (x64), Python 3.10+, and CMake 3.23+ (and for **Skyrim VR**, both *VR Address Library* and *Skyrim VR ESL Support* are required at runtime for `.esl` loading):
```powershell
python scripts/Build-TrueBloodEsl.py --verify-only
cmake --preset windows-release
cmake --build --preset release
ctest --preset release --output-on-failure
```
Or run the managed helper & FOMOD release packager:
```powershell
.\scripts\Build-Project.ps1 -Preset release
.\scripts\Package-Release.ps1 -Version 1.3.0
```

### 3. One-Click Clean Install, Mid-Save Adoption & Safe Uninstall
- Launch [TrueBloodManager.bat](TrueBloodManager.bat) for interactive preflight diagnostics, automatic `Saves/` + `plugins.txt` backups, SHA-256 Clean Install, Clean Uninstall, trace log inspection, and `skse64_loader.exe` launch.
- Press **`Ctrl+F8`** in-game (or type `tbdmenu`) to open the native zero-SkyUI Configuration Panel.
- Press **`G`** in-game (or type `tbdorder <follow|hold|flank|rally>`) to issue tactical squad orders.
- Removing mid-run? Choose **`Ctrl+F8 → Prepare Clean Uninstall`** (or `tbduninstall`), save, exit, and run Clean Uninstall in [TrueBloodManager.bat](TrueBloodManager.bat).

---

## In-Game Console Commands (`35` Commands)

| Command | Action | Command | Action |
| :--- | :--- | :--- | :--- |
| `tbdhelp` | List all 35 diagnostic & DM commands | `tbdrecruit` | Evaluate autonomous `0→4` NPC hiring |
| `tbdstatus` | DM clock, node, Dragonborn, TrueGaze status | `tbdorder <mode>` | Tactical order (`follow`/`hold`/`flank`/`rally`) |
| `tbdai` | Live `AIProcess`, Package, LinkedRef, Seam | `tbdbleedout` | Test Stage 1 mortal Follower Bleedout |
| `tbdroster` | Roster slots, Trust, Worthiness, telemetry | `tbdrescue` | Test Bleedout rescue + Trauma debuff |
| `tbddispatch` | Print latest *Dovahkiin Dispatch* broadsheet | `tbdlineage` | Test Lineage memorial chest + Survival reset |
| `tbdledger` | Print *Tracker's Ledger* & *Hall of the Fallen* | `tbdmenu` | Open native `Ctrl+F8` Configuration Panel |
| `tbdadvance [hrs]` | Advance DM clock for pacing/Watchtower QA | `tbdaftermath` | Inspect cleared aftermath keys & cells |
| `tbdfallback` | Trigger Dragonborn Retreat / Alduin Escalation | `tbdskuldafn` | Board Odahviing for Skuldafn if earned |
| `tbdspawn` | Place/locate Hrolfrik at current node | `tbdclimax [node]` | Jump to Climax nodes `12`/`13`/`14` |
| `tbdgoto` | Teleport player beside the Dragonborn | `tbdadopt` | Preview/reconcile mid-save adoption |
| `tbdgivebooks` | Grant *Dispatch* & *Tracker's Ledger* books | `tbdsculpt` / `tbdsaveappearance` / `tbdresetappearance` | Open builder & save/clear Hrolfrik's look |
| `tbdwatchtower` | Trigger live Watchtower Mirmulnir battle | `tbdstrategy` / `tbdpoll` / `tbdwatch` / `tbdfaction` | Strategy, sidequest vote, habits, guild/war |
| `tbdwordwall` / `tbdreport` / `tbdrumors` | Test Word Walls, field intel, & Hold rumors | `tbdrewards` / `tbduninstall` | Follower rewards/sighting pin / clean uninstall |

---

## Documentation Index

| Document | Purpose |
| :--- | :--- |
| **[Complete Player Guide](docs/PLAYER_GUIDE.md)** | Illustrated end-to-end player handbook: Watchtower, Diegetic Intel, `0 → 4` Rivals, Agency, Survival Camping, Rewards, `Ctrl+F8` UI & `35` Commands. |
| **[Comprehensive Developer Guide](docs/DEVELOPER_GUIDE.md)** | Exhaustive C++23 & SKSE engineering reference: concurrency, VTable hooks, Co-Save v10 binary spec, ESL compiler & `TrueGaze` v1/v2 ABI. |
| **[Master Verification & Playtest Checklist](docs/TEST_CHECKLIST.md)** | Automated CI gates, SSEEdit binary validation, installer security checks & live in-game QA suite. |
| [GitHub Wiki (Online)](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/wiki) | Full 11-page player & developer guide ([local Markdown source](docs/wiki/Home.md)). |
| [Product Requirements Document (PRD)](docs/PRD.md) | Functional & non-functional requirements (`FR-1`–`FR-10`), gameplay loops, and config contracts. |
| [Software Architecture](docs/ARCHITECTURE.md) | Architecture design, `DMDirective` bus, deferred task execution, hysteresis seam, and Co-Save v10 format. |
| [Skyrim AI Mastery Guide](docs/SKYRIM_AI_MASTERY.md) | Commanding `TESPackage`, `AIProcess`, `TESCombatStyle`, cone-safety, doorway anti-blocking, & TrueGaze. |
| [World & Campaign Spec](docs/WORLD_AND_CAMPAIGN_SPEC.md) | 15-node graph, Watchtower Days 2–4 prospect, asymmetric scaling, mortality modes, & Skuldafn climax. |
| [R&D Innovation Program](docs/RD_INNOVATION_PROGRAM.md) | Technical register (`NOV-01`–`NOV-07`), clean-room ESL binary compiler, & field verification gates. |
| [Beginner's Walkthrough](docs/WALKTHROUGH_BEGINNERS_GUIDE.md) | Step-by-step setup from standalone tests and DLL compilation to in-game testing & customization. |
| [Development Roadmap](ROADMAP.md) | Milestone history from Phase 0 through Phase 8 (`v1.2.0`). |
| [Changelog](CHANGELOG.md) | Detailed release history and verification metrics. |
| [Contributing](CONTRIBUTING.md) · [Security](SECURITY.md) · [Code of Conduct](CODE_OF_CONDUCT.md) | Contribution rules, private vulnerability reporting, and community standards. |

---

## GitHub Tags & Topics

`skyrim` · `skyrim-se` · `skyrim-ae` · `skyrim-vr` · `skse` · `skse64` · `commonlibsse-ng` · `cpp23` · `game-mod` · `dungeon-master` · `living-world` · `follower-mod` · `zero-papyrus` · `truegaze`
