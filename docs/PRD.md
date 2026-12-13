# Product Requirements Document (PRD) — *True Blood Dovahkiin*

**Version:** 1.2.0  
**Author:** Kirk LaSalle & Systems Engineering Team  
**Target Platform:** *The Elder Scrolls V: Skyrim* SE (1.5.97), AE (1.6.x / 1.7.104+), and VR via SKSE + `CommonLibSSE-NG`

---

## 1. Executive Summary & Vision

*True Blood Dovahkiin* transforms *Skyrim* from a chosen-one power fantasy into an emergent, mortal-perspective campaign. An authored Nord warrior is already Skyrim’s Dragonborn. Starting seamlessly out of the vanilla Helgen cart intro (`MQ101`), the player loses Main Quest ownership and Dragonborn powers, becoming one mortal adventurer in a living world where Alduin’s return is handled—or catastrophically delayed—by a roaming hero whose company has a strict **maximum of four follower slots**.

---

## 2. Core Player Experience & Loops

### 2.1 Primary Loop: Track → Prove → Belong → Survive
1. **Escape Helgen (`MQ101`):** Vanilla cart ride, dragon attack, cave exit. At cave exit, the Main Quest journal closes cleanly for the player.
2. **Track Diegetically:** Subscribe to *The Dovahkiin Dispatch* (courier broadsheet), ask tavern keepers for dated rumors, inspect battle aftermath, and review your **Tracker’s Ledger**.
3. **Catch the Watchtower Prospect (Days 2–4):** Race from Riverwood toward Whiterun to witness—and survive alongside the lone Nord during—the Battle of the Western Watchtower. Fighting beside him earns the `BattleWitnessed` merit flag.
4. **Earn a Seat (`0 → 4` Development):** The Dragonborn starts with **0 followers**. Post-Watchtower, combat telemetry drives him to expand from `0 → 2 → 4` slots. Qualify through combat proof, Hold renown, role synergy (Vanguard, Ranged, Healer, Scout), and scouting intel (reporting unclaimed dragon corpses and uncharted Word Walls).
5. **Follow to the End:** March with the company (real-time or camp-to-camp muster transit), obey tactical directives, rise from *Unproven* → *Sworn Shield* → *Lieutenant*, and survive through Skuldafn and Sovngarde.

---

## 3. Functional Requirements

### FR-1: Minimal-Footprint Vanilla Compatibility
* **FR-1.1:** `MQ101` must execute start-to-finish without alternate-start mods or edits to vanilla Helgen records.
* **FR-1.2:** Upon `MQ101` completion, `MQ102`–`MQ306` must not progress as player quests, while Whiterun gate access, random dragon spawns, Greybeard sky-thunder, and Civil War Balgruuf prerequisites remain unblocked.
* **FR-1.3:** The plugin archive shall consist of a single cross-runtime C++ SKSE DLL (`TrueBloodDovahkiin.dll`), configuration files, and an optional thin ESL-flagged `.esp` (`TrueBloodDovahkiin.esl`) containing **zero vanilla record edits**.

### FR-2: Supervisory Dungeon Master (DM) & Dual-Layer Simulation
* **FR-2.1:** The DM must run off Skyrim’s in-game clock (`GameDaysPassed`) rather than frame rate.
* **FR-2.2:** Outside the player’s loaded cell radius (~6000 units), the DM simulates movement, encounters, injuries, and aftermath across the 15-node Campaign Graph (`Macro` tier).
* **FR-2.3:** Inside the loaded cell bubble (~4500 units), the DM freezes macro teleports (never popping in within line of sight) and delegates combat, pathing, and packages to Skyrim’s native AI (`Micro` tier).

### FR-3: Rapid Post-Watchtower Ascent & Asymmetric Scaling
* **FR-3.1:** Pre-Watchtower, the Dragonborn operates around initial Level 11 with 0 followers, preserving the Day 2–4 Watchtower prospect window.
* **FR-3.2:** Post-Watchtower, his Shout unlocks, armor tiers (`IronStudded` → `SteelPlate` → `NordicCarved` → `Dragonbone`), and campaign velocity accelerate via `fPostWatchtowerSpeedMultiplier`.
* **FR-3.3:** Dragonborn combat level scales via **Asymmetric Mythic Scaling**: `clamp(max(ActFloor, PlayerLevel + Offset), ActFloor, ActCeiling)`, ensuring he looks mythic against dragons without one-shotting every dungeon enemy ahead of the squad.

### FR-4: Strict 4-Follower Cap & Organic `0 → 4` Growth
* **FR-4.1:** Hard roster ceiling of `4` active followers (`1 Dragonborn + 4 Followers = 5 max`).
* **FR-4.2:** Starts at `0/4` at Helgen exit; expands `0 → 2` after Watchtower and `2 → 4` during Act 2–3 based on real combat telemetry deficits (`NeedRanged`, `NeedVanguard`, `NeedHealer`, `NeedScout`).
* **FR-4.3:** Player competes with named NPC candidates for slots; dismissals, friendly-fire expulsion, or NPC deaths immediately reopen specific role vacancies.

### FR-5: Dual Pacing Modes
* **FR-5.1 (`Elastic`, Default):** Early beats (like Western Watchtower) remain genuinely missable; major Act gates enforce realistic multi-day rest/re-supply holds so the player can keep pace.
* **FR-5.2 (`Strict`):** Pure calendar simulation with zero Act-gate rubber-banding; neglecting the campaign allows the Dragonborn to finish—or falter—without the player.

### FR-6: Mortal Player, Two-Stage Bleedout & Lineage Mode
* **FR-6.1:** Player has zero essential protection, cannot absorb Dragon Souls, and cannot learn Words of Power from Word Walls.
* **FR-6.2:** Lethal hits intercept at `1 HP` into **Follower Bleedout** (`fPlayerBleedoutSeconds`). Rescue by allies applies a temporary trauma/injury debuff; expiry triggers true death.
* **FR-6.3 (`Standard` vs. `Lineage`):** In `Lineage` mode, bleedout expiry logs the fallen character into the **Hall of the Fallen**, spawns a persistent memorial marker at death coordinates, advances the world clock (`fLineageClockAdvanceDays`), resets `PlayerRef` cleanly to Level 1, and lets a new mortal recruit pursue the **same ongoing Dragonborn timeline**.

### FR-7: Dragonborn Combat Vulnerability
* **FR-7.1 (`HeroicRetreat`, Default):** Dropping the Dragonborn to 0 HP triggers prolonged bleedout / emergency withdrawal to the nearest Hold inn for `fDragonbornRecoveryDays` (2–4 days) convalescence, costing campaign momentum and risking companion attrition without soft-locking Skyrim.
* **FR-7.2 (`HardcoreAlduinEscalation`, Optional):** Each Dragonborn fall permanently raises `AlduinThreatState` (0–100%), accelerating dragon ambush frequency, intensifying macro encounter lethality, and risking world-catastrophe thresholds if unchecked.

### FR-8: Diegetic Information & Scouting Economy
* **FR-8.1:** Dynamic Courier Broadsheet (*The Dovahkiin Dispatch*) generated directly from DM state (dates, last Hold, `N/4` roster, role vacancies, casualties, Alduin threat).
* **FR-8.2:** Hold-filtered Tavern Rumors and auto-updated **Tracker’s Ledger**.
* **FR-8.3:** Unclaimed Dragon Corpses (slain away from the Dragonborn) and Word Wall discoveries can be reported to the Dragonborn for Standing/Trust and direct Dragonborn progression.

---

## 4. Non-Functional Requirements

| Category | Target |
| :--- | :--- |
| **Performance** | DM main-thread tick < 0.1 ms average (throttled to ~1.5s intervals); zero per-frame Papyrus polling loops. |
| **Runtime Compatibility** | Single DLL targeting SE 1.5.97, AE 1.6.x / 1.7.104+, and VR via `CommonLibSSE-NG` + Address Library. |
| **Save Safety** | Zero baked runtime state in vanilla `.esp`/`.ess` quests; 100% DM state persisted in versioned SKSE Co-Save (`'TBDV'`). |
| **Testability** | Pure C++23 `TrueBloodCore` compiles and passes automated unit + full-campaign simulation tests without Skyrim installed (`TRUEBLOOD_STANDALONE=ON`). |
| **Diagnostics** | Non-destructive `tbd*` console commands + automatic session-start/end telemetry written to `TrueBloodDovahkiin.log`. |
