# Beginner’s Walkthrough — From Zero to Running *True Blood Dovahkiin* (`v1.3.0`)

Welcome! This walkthrough takes you step by step from the very beginning of this repository to compiling, testing, inspecting the C++ code, staging the plugin, and running diagnostics inside Skyrim. For the full handbooks, see the [Complete Player Guide](PLAYER_GUIDE.md), [Comprehensive Developer Guide](DEVELOPER_GUIDE.md), or visit [**skyrimtrueblooddovahkiin.com**](https://skyrimtrueblooddovahkiin.com).

---

## Step 1: Understand the Layout of Your Project

Think of the project in **four clean folders**:

1. **`config/` — Knobs & Data (Edit Without Recompiling!)**
   - [TrueBloodDovahkiin.ini](../config/TrueBloodDovahkiin.ini): Switch between `Elastic` vs. `Strict` pacing, `Standard` vs. `Lineage` mortality, and `HeroicRetreat` vs. `HardcoreAlduinEscalation`.
   - [DragonbornProfile.json](../config/DragonbornProfile.json): Customize your Nord Dragonborn’s name, starting level, armor ladder, Shout order, and `0 → 4` recruitment thresholds.
   - [CampaignGraph.json](../config/CampaignGraph.json): The 15-stop Main Quest journey across Skyrim.

2. **`src/Core/` — The Pure C++ "Dungeon Master" Brain**
   - Zero Skyrim engine dependencies! Every rule of the world lives here: clock, campaign progression, `0 → 4` roster selection, bleedout/Lineage, broadsheet text, and binary Co-Save encoding.
   - Because it has zero Skyrim dependencies, we can simulate **entire 30-day Skyrim campaigns in under 1 millisecond** inside automated tests!

3. **`src/Engine/` & `src/Integrations/` — The Skyrim SKSE Bridge**
   - Connects `TrueBloodCore` to live `SkyrimSE.exe` via `CommonLibSSE-NG`: reads `AIProcess`, inspects `TESPackage` / `TESCombatStyle` / `AIDATA`, enforces 3D Shout cone-safety, runs the `StuckWatchdog`, hooks SKSE Co-Saves, and installs the `tbd*` console commands.

4. **`tests/` — Proof That Everything Works**
   - Ten automated test suites (`CampaignDirectorTests`, `PartyRosterTests`, `MortalityAndIntelTests`, `DungeonMasterSimTests`, `SeamHysteresisSoakTests`, `WatchtowerAndHooksTests`, `MortalityLineageAndRivalsTests`, `ClimaxAndAftermathTests`, `SaveAdoptionAndUninstallTests`, `CoSaveAndConfigHardeningTests`) proving Watchtower timing, `0 → 4` telemetry recruitment, Bleedout/Lineage, Heroic Retreat, Hardcore Alduin Escalation, Co-Save bounds/NaN safety, mid-save adoption, and multi-day full-campaign runs.

---

## Step 2: Build & Run the Standalone Tests First (Fastest Feedback Loop)

Whenever you tweak game math, pacing, or roster rules in `src/Core/`, you don’t even need to launch Skyrim to verify them. Open PowerShell in `<repo-root>` and run:

```powershell
cmake --preset standalone
cmake --build --preset standalone
ctest --preset standalone --output-on-failure
```

This builds `TrueBloodCore.lib` and all ten test binaries into `bin/` and runs them immediately.

---

## Step 3: Build the Real Skyrim SKSE DLL (`TrueBloodDovahkiin.dll`)

Make sure `VCPKG_ROOT` points to `D:\vcpkg` (already set on your machine). Then run:

```powershell
cmake --preset windows-release
cmake --build --preset release
ctest --preset release --output-on-failure
```

Or simply run the convenience script:
```powershell
.\scripts\Build-Project.ps1 -Preset release
```

When the build finishes, look inside `skyrim/Data/SKSE/Plugins/`:
- `TrueBloodDovahkiin.dll` (works on SE 1.5.97, AE 1.6.x / 1.7.104+, and VR via Address Library!)
- `TrueBloodDovahkiin.ini`
- `TrueBloodDovahkiin/DragonbornProfile.json`
- `TrueBloodDovahkiin/CampaignGraph.json`

Notice that **zero files inside your Steam Skyrim folder** are touched during compilation—everything stages safely in `skyrim/Data/`.

---

## Step 4: Install, Launch, and Test Inside Skyrim

You have **two ways** to install & play:
- **Option A — One-Click Managed Menu (Recommended for Direct Steam Install):** Double-click [TrueBloodManager.bat](../TrueBloodManager.bat) and pick `[2] Clean Install` (runs full preflight checks, backs up `Saves/` + `plugins.txt`, verifies SHA-256 hashes, and enables `*TrueBloodDovahkiin.esl`), then hit `[1] Play Skyrim`! When you ever want to remove it cleanly mid-run, use `Ctrl+F8 -> Prepare Clean Uninstall` (or `tbduninstall`), save, exit, and pick `[3] Clean Uninstall` in [TrueBloodManager.bat](../TrueBloodManager.bat).
- **Option B — Mod Organizer 2:** Point Mod Organizer 2 to `<repo-root>\skyrim\Data` as a mod folder (which already contains **both** `TrueBloodDovahkiin.esl` and `SKSE/Plugins/TrueBloodDovahkiin.dll`).

2. Ensure **SKSE64**, **Address Library for SKSE Plugins** (`versionlib-1-7-104-0.bin` — already present in your install!), and `TrueBloodDovahkiin.esl` are enabled in your load order.
3. Launch Skyrim via `skse64_loader.exe` (works on **both** a Fresh New Game and **any existing save** via automatic Mid-Save Adoption!), open the console (`~`), and run:
    - Press **`Ctrl+F8`** in-game (or run `tbdmenu` in the console) to open the native zero-Papyrus/zero-SkyUI Configuration Panel and toggle Pacing, Mortality, Vulnerability, Dungeon Aftermath, Survival Camping, Milestone Autosaves, Last-Known Map Pin, Follower Rewards, `TrueGaze` cooperation, or save directly to INI!
   - Press **`G`** in-game (or run `tbdorder <follow|hold|flank|rally>`) to issue tactical squad orders to active company companions.
   - `tbdadopt` — inspect/trigger mid-save adoption on an existing Skyrim save.
   - `tbduninstall` — prepare a clean save and restore vanilla Main Quest state before uninstalling.
   - `tbdhelp` — confirm the plugin loaded cleanly.
   - `tbdspawn` — place/locate the physical Nord Dragonborn (`Hrolfrik Storm-Blade`) at his current Campaign Node.
   - `tbdgoto` — teleport near him to observe his live native `TravelToLinkedRef` / `HoldPosition` / `Sandbox` AI behavior.
   - `tbdgivebooks` — add *The Dovahkiin Dispatch* and *The Tracker's Ledger* to your inventory and open them to see live Scaleform text injection.
   - `tbdwatchtower` — trigger the live Western Watchtower Mirmulnir battle event and unlock Whiterun's gate cleanly.
   - `tbdwordwall` — test mortal Word Wall suppression and Tracker's Ledger scouting entry.
   - `tbdreport` — report charted Word Walls & unclaimed dragon corpses to the Dragonborn (awards Worthiness & redirects claimed souls).
   - `tbdrumors [hold]` — query a Hold-aware Tavern Rumor (also triggered automatically in-game by asking any innkeeper *"Any word on the Nord Dragonborn?"*).
   - `tbdapply [vanguard|ranged|healer|scout]` — apply for an open Dragonborn company follower slot.
   - `tbdrecruit` — trigger autonomous `0 → 4` NPC rival recruitment (`Torbjorn`, `Astrid`, `Bror`, `Svenja`).
   - `tbdbleedout` / `tbdrescue` / `tbdlineage` — test Stage 1 Follower Bleedout, Battlefield Trauma rescue, and Lineage Mode Fallen Memorial reset.
   - *(Note: Skyrim's vanilla follower system — Lydia, Faendal, hirelings, and follower mods — remains 100% intact for you personally, and your personal follower can even pull you out of Bleedout!)*
   - `tbdstatus` — inspect the Dungeon Master clock, current node, Dragonborn state, souls redirected, and Word Walls suppressed.
   - `tbdai` — view live `AIProcess` level, `TESPackage`, `LinkedRef`, `SimulationTier`, seam transition counters, `CombatStyle`, and `AIDATA`.
   - `tbdroster` — watch the `0 → 4` roster and telemetry deficits.
   - `tbddispatch` — print the latest generated *Dovahkiin Dispatch* text to the console.
   - `tbdadvance 24` — advance the DM clock by 24 hours in-session to watch Watchtower and campaign progression react live!
   - `tbdmenu` / `tbdaftermath` / `tbdskuldafn` / `tbdclimax [node]` — open the **`Ctrl+F8`** Config Panel, inspect cleared dungeon aftermath cells, board Odahviing for Skuldafn, or test `EarnedPassage` / `LegendEnding` / `Sovngarde` climax!
   - `tbdsculpt` / `tbdsaveappearance` / `tbdstrategy` / `tbdpoll` / `tbdwatch` / `tbdfaction` / `tbdrewards` — sculpt Hrolfrik permanently, inspect his loot/strategy, vote on sidequests, toggle Fly-on-the-Wall routines & camping, set Guild/War stances, and view earned service/artifact rewards!
4. Check `Documents\My Games\Skyrim Special Edition\SKSE\TrueBloodDovahkiin.log` after exiting—every session automatically logs a full status summary at start and save/exit.

---

## Step 5: Customizing `TrueBloodDovahkiin.esl` (Optional)

The thin ESL stub (`skyrim/Data/TrueBloodDovahkiin.esl`) is now built and verified automatically by [Build-TrueBloodEsl.py](../scripts/Build-TrueBloodEsl.py) with zero vanilla record edits and zero Papyrus scripts. If you customize your Nord Dragonborn's appearance, voice, or companion candidates in Creation Kit / SSEEdit later, keep their local hex FormIDs aligned with `[Forms]` inside `TrueBloodDovahkiin.ini`—the DLL resolves them automatically across ESL `FE` slots at `kDataLoaded`.
