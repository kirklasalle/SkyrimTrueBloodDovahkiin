# Mastering Skyrim’s Native AI — Engineering Reference

> **Core Principle:** Never fight the Creation Engine by puppeteering actors frame-by-frame. Make the C++ Dungeon Master act as a **Conductor** commanding the five native AI subsystems Bethesda built into Skyrim.

---

## 1. The Five Native Creation Engine AI Subsystems

### 1.1 `TESPackage` & `BGSProcedureTree` (Native Behavior Trees)
Skyrim packages are full hierarchical behavior trees (`Sequence`, `Simultaneous`, `Stacked`, `Random`) with built-in interruption, eating/sleeping schedules, and path resumption.
* **Our Strategy:**
  - Define clean, reusable package templates in `TrueBloodDovahkiin.esl` (`Travel`, `Follow`, `Guard`, `Sandbox`, `ConvalesceAtInn`).
  - Layer priority via Quest `ReferenceAlias` stacks or `AIProcess::SetRunOncePackage(...)` + `actor->EvaluatePackage()` rather than running continuous `PathTo` overrides.
  - Let Skyrim’s native `Sandbox` handle tavern rest stops, blacksmith visits, and camp behavior automatically.

### 1.2 `AIProcess` Levels (`kHigh`, `kMiddleHigh`, `kMiddleLow`, `kLow`)
Every actor in Skyrim runs at one of four AI fidelity tiers:
* **`kHigh`:** Full 3D Havok physics, navmesh pathing, combat controller, and animations (inside loaded cells).
* **`kMiddleHigh` / `kMiddleLow`:** Simplified updates near the loaded boundary.
* **`kLow`:** Persistent actors outside loaded cells interpolate travel across worldspace road graphs at near-zero CPU cost.
* **Our Strategy:**
  - Inspect `actor->GetActorRuntimeData().currentProcess->processLevel` directly via `AiMasteryBridge::InspectActorAI()`.
  - Never rely on `kLow` for complex interior dungeon puzzles (Bleak Falls Barrow, Ustengrav, Skuldafn). Let the C++ DM resolve interior dungeon arcs in Macro mode, and hand full control to `kHigh` whenever the player is inside the loaded grid.

### 1.3 `TESCombatStyle` & `CombatController`
Skyrim’s native C++ `CombatController` handles flanking, spacing, blocking, shield bashing, melee-to-bow switching, cover selection, and threat evaluation.
* **Implemented Baseline:**
  - `TrueBloodDovahkiin.esl` assigns dedicated `TESCombatStyle` profiles per role: *Boss 2H Vanguard* (Dragonborn), *Melee Vanguard* (Torbjorn), *Missile Ranger* (Astrid & Svenja Scout), and *Magic Support* (Bror), inspected live by `AiMasteryBridge::InspectActorAI()`.
  - *Future Enhancement:* Dynamic mid-combat combat-style hot-swapping between open-field dragon encounters and tight barrow corridors.

### 1.4 `StoryManager` & Diegetic Courier Flow
* **Implemented Baseline:**
  - `TESTopicInfoEvent` (`kTopicEnd`) hooks native Hold innkeeper rumors (`TBD_AskDB` on `JobInnkeeperFaction`), logs them into *The Tracker's Ledger*, and emits staggered two-beat HUD notifications (or optional accessibility modal).
  - *The Dovahkiin Dispatch* triggers clean audio (`ITMNoteUpSD`), HUD delivery updates, and live Scaleform `BookMenu` text injection.
  - *Future Enhancement:* Physical traveling Nord courier actor rendezvous and multi-NPC camp `BGSScene` auditions.

### 1.5 `AIDATA` & TrueGaze Cooperation
* **Implemented Baseline:**
  - `AiMasteryBridge::InspectActorAI()` reads live `Aggression`, `Confidence`, and `Assistance` from the Dragonborn and company.
  - Optional `TrueGazeBridge` cooperation dynamically drives `TrueGaze_OverrideActorMode` (`Spirit`/`Think`/`Heart`) and reads mutual eye-contact telemetry when `SkyrimTrueGaze` (`TrueGaze.dll`) is installed.

---

## 2. Three Essential C++ Augmentations Over Native AI

Where vanilla Skyrim AI genuinely falls short, `AiMasteryBridge` supplies surgical C++ overrides:

### 2.1 Tactical Shout Cone-Safety (`IsForwardConeClearOfAllies`)
Vanilla NPCs fire `Unrelenting Force` straight through allies, ragdolling followers off cliffs or triggering friendly-fire brawls.
* **Implementation:** During active combat in `Micro` simulation (`EvaluateShoutSafetyInCombat`), `AiMasteryBridge::IsForwardConeClearOfAllies(...)` projects every `TBD_CompanyFaction` member’s 3D position onto the Dragonborn’s facing vector (`dot(forward, normalize(delta)) > cos(halfAngle)` within `1200` units), nudging package evaluation/spacing whenever allies crowd his firing cone.

### 2.2 Interior Doorway Anti-Blocking & `StuckWatchdog`
With `1 Dragonborn + 4 Followers`, narrow interiors cause doorway deadlocks.
* **Implementation:**
  1. **Interior Proximity Nudge (`bEnableCompanyAntiBlocking=true`):** When in an interior cell within `85` units of an active company actor out of combat, `ApplyCompanyAntiBlockingNudge` rate-limits (`2.0s` cooldown) a clean `MoveToNearestNavmesh(110.0f)` + `EvaluatePackage` step-aside so doorways clear automatically.
  2. **`StuckWatchdog`:** Tracks each company actor’s 3D displacement across consecutive ticks while in `Travel` or `Combat` movement. If displacement `< 12.0` units over `> 4.5s` despite an active movement target, flags a stuck recovery (re-evaluating package cleanly).

### 2.3 Telemetry-Driven `0 → 4` Organic Recruitment
Instead of hiring followers from static script timers, `PartyRosterManager` converts real `TESHitEvent` / `TESCombatEvent` telemetry into tactical needs:
* High aerial/dragon damage taken while grounded → `NeedRanged`
* Repeated stagger/flank hits on the Dragonborn → `NeedVanguard`
* Heavy health loss / potion consumption without healing magic → `NeedHealer`
* Surprise ambushes / unspotted ranged threats → `NeedScout`

These telemetry counters directly determine **which follower role** the Dragonborn seeks next—and what *The Dovahkiin Dispatch* tells the player he is recruiting!

---

## 3. Live Skyrim AI Console Diagnostic Harness (`tbd*`)

Phase 1 embeds a non-destructive Scaleform console hook (`Console::Accept`) so we can inspect Skyrim’s live AI state at any moment in-game:

| Command | Output / Action |
| :--- | :--- |
| `tbdhelp` | Lists all 35 `TrueBloodDovahkiin` diagnostic commands. |
| `tbdstatus` | Prints current DM clock, Campaign Node, Act, Pacing/Mortality/Vulnerability modes, Dragonborn status, Alduin Threat %, and `TrueGaze` cooperation status. |
| `tbdai` | Inspects the currently targeted console ref (or Player/Dragonborn): `AIProcess` level (`kHigh`..`kLow`), active `TESPackage`, `CombatStyle`, `AIDATA`, combat state, and `StuckWatchdog` telemetry. |
| `tbdroster` | Prints the `N/4` roster slots, roles (`Torbjorn`/`Astrid`/`Bror`/`Svenja`), Trust/Worthiness scores, player StandingRank, and active telemetry deficits. |
| `tbddispatch` | Prints the live generated text of the current *Dovahkiin Dispatch* broadsheet. |
| `tbdledger` | Prints the player’s Tracker’s Ledger, Word Wall sightings, unclaimed dragons, and Hall of the Fallen. |
| `tbdadvance [hours]` | Advances DM simulation inspection clock (for QA/testing pacing & Watchtower windows). |
| `tbdfallback` | Simulates/tests Dragonborn Heroic Retreat or Hardcore Alduin Escalation from the console. |
| `tbdorder <mode>` | Issues live tactical squad orders (`follow`, `hold`, `flank`, `rally`) across active company companions (also bound to `G`). |
| `tbdspawn` / `tbdgoto` | Places or locates the Nord Dragonborn and optionally moves the player nearby. |
| `tbdwatchtower` / `tbdwordwall` / `tbdreport` / `tbdrumors` | Tests Watchtower battle, Word Wall suppression, field intel reporting, and Hold rumors. |
| `tbdapply` / `tbdrecruit` / `tbdbleedout` / `tbdrescue` / `tbdlineage` | Tests slot recruitment, Bleedout trauma rescue, and Lineage replacement. |
| `tbdmenu` / `tbdadopt` / `tbduninstall` | Opens the `Ctrl+F8` native UI, previews mid-save adoption, or prepares clean save-safe uninstall. |
| `tbdsculpt` / `tbdwatch` / `tbdrewards` | Sculpts Hrolfrik permanently, steers daily habits/camping, or views service/artifact rewards & sighting pin. |

![0 to 4 Roster and Mortality Loop](images/diagram_roster_mortality.svg)
