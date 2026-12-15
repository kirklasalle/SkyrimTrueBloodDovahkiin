# *Skyrim: True Blood Dovahkiin* — Complete Player Guide (`v1.3.0`)

> **You are not the Dragonborn.** You are a mortal adventurer sharing Skyrim with **Hrolfrik Storm-Blade**—a persistent, living-world Nord warrior walking the Main Quest from Helgen to Sovngarde in real time. Track his trail through news broadsheets and tavern rumors, earn one of **at most four seats** in his shield-company, keep your personal vanilla followers by your side, and live with mortal stakes all the way to Skuldafn.

<p align="center">
  <img src="images/trueblood_hero_banner.png" alt="A mortal adventurer watches Skyrim's Nord Dragonborn march toward Whiterun" width="92%">
</p>

---

## Table of Contents

1. [Core Philosophy & How the Game Changes](#1-core-philosophy--how-the-game-changes)
2. [Requirements, Presets & Clean Installation](#2-requirements-presets--clean-installation)
3. [Starting Your Journey: Fresh Helgen vs. Mid-Save Adoption](#3-starting-your-journey-fresh-helgen-vs-mid-save-adoption)
4. [End-to-End Gameplay & Decision Flowchart](#4-end-to-end-gameplay--decision-flowchart)
5. [Diegetic Tracking (No Quest Markers!)](#5-diegetic-tracking-no-quest-markers)
6. [The 15-Node Living Campaign & Western Watchtower Prospect](#6-the-15-node-living-campaign--western-watchtower-prospect)
7. [Persistent Dungeon Aftermath](#7-persistent-dungeon-aftermath)
8. [The `0 → 4` Shield-Company Economy, Rivals & Tactical Orders](#8-the-0--4-shield-company-economy-rivals--tactical-orders)
9. [Mortality, Bleedout, Lineage Mode & Dragonborn Retreat](#9-mortality-bleedout-lineage-mode--dragonborn-retreat)
10. [Act III Climax: Earned Passage, Legend Ending & Standalone Epilogue](#10-act-iii-climax-earned-passage-legend-ending--standalone-epilogue)
11. [Optional `SkyrimTrueGaze` Cooperation](#11-optional-skyrimtruegaze-cooperation)
12. [In-Game Configuration Panel (`Ctrl+F8`), INI Precedence & `35` Console Commands](#12-in-game-configuration-panel-ctrlf8-ini-precedence--35-console-commands)
13. [Safe Mid-Run Uninstallation & Troubleshooting FAQ](#13-safe-mid-run-uninstallation--troubleshooting-faq)

---

## 1. Core Philosophy & How the Game Changes

*True Blood Dovahkiin* (`v1.3.0`) is built in **pure C++23 via SKSE64 / CommonLibSSE-NG** paired with a zero-Papyrus, light-flagged plugin ([TrueBloodDovahkiin.esl](../skyrim/Data/TrueBloodDovahkiin.esl)). There are **no `.psc`/`.pex` scripts** running in your savegame VM, no SkyUI/MCM dependency, and **zero vanilla quest edits** baked into the `.esl`.

### What Changes for You
- **Main Quest & Riverwood `MS13` Suppression:** Once you exit Helgen (`MQ101`) or adopt an existing save, vanilla Main Quest progression (`MQ102`–`MQ306`) and Riverwood's *The Golden Claw* (`MS13` `0x00039645`) are suppressed on the player so you never receive "Dragonborn of Legend" quest arrows. Hrolfrik climbs the 15-stop Main Quest ladder on Skyrim's `GameDaysPassed` calendar.
- **No Player Dragon Soul Absorption or Word Wall Learning:** When a dragon dies—even right in front of you—`MQKillDragonFaction` / `MQNoDragonAbsorb` guards plus native soul beam/shader redirection route the soul cleanly into **Hrolfrik Storm-Blade** if he is nearby in the same space, or wait as an **Unclaimed Dragon Corpse**. Word Walls whisper silently and log into *The Tracker's Ledger*. *(Note: On Mid-Save Adoption, Shouts and banked souls you already earned stay intact when `bPreserveExistingPlayerShoutsOnMidSave=true`.)*
- **Living-World Agency, Dialogue & Survival Mode Compatibility:** Hrolfrik loots fallen dragons and treasure chests, spends Septims, polls his 4 companions on sidequests (`tbdpoll`), lives out Fly-on-the-Wall daily circadian routines (sleep, cook/eat, alchemy potions & poisons, smithing, fishing, hunting, tavern socializing), pitches physical Campfires + Bedrolls outdoors in Survival Mode, carries a Torch & hot Venison Stew in snowy holds, pursues `10` iconic Premier Sidequests, chooses a Guild & Civil War/Council stance, and rewards loyal followers for surviving service days (`3d`/`7d`/`14d`), major plot quests, and urgent needs (`tbdrewards`).
- **True `0 → 2 → 4` Shield-Company + `TBD_DB` Conversation:** Talk directly to Hrolfrik across **7 branching dialogue topics** (`TBD_DB` `0x01000824`), or sculpt & save his look permanently (`tbdsculpt` / `tbdsaveappearance`). Hrolfrik starts **solo** (`0/4`) so you can experience the **Battle of the Western Watchtower**, then expands dynamically up to `4` followers while reserving a `0.35d` Watchtower grace window for you.
- **No Plot Armor:** Mortal adventurers enter **22-second Follower Bleedout** on lethal hits instead of instant death (Standard) or carry on in the same living timeline as a successor (Lineage Mode). Meanwhile, Hrolfrik himself can fall in battle (`HeroicRetreat` or `HardcoreAlduinEscalation`).

### What Stays 100% Yours
- **Personal Vanilla Followers (`CurrentFollowerFaction`) Are Untouched:** Lydia, Faendal, Serana, hirelings, and third-party follower mods remain completely under your command—and an out-of-combat personal follower within `600` units can even revive you out of Bleedout!
- **All Guilds, Daedric Quests, Civil War & Side Content:** Companions, Thieves Guild, College of Winterhold, Dark Brotherhood, DLCs (*Dawnguard*, *Dragonborn*), and town quests work normally. In fact, Hrolfrik clearing the **Western Watchtower** (`MQ104`) cleanly lifts the Whiterun guard gate stop and Civil War progression gate even though you aren't the Dragonborn.

---

## 2. Requirements, Presets & Clean Installation

### System & Mod Requirements

| Platform | Required Dependencies |
| :--- | :--- |
| **Skyrim Special Edition (`1.5.97`)** | **SKSE64** + **Address Library for SKSE Plugins** (All-in-one SE) |
| **Skyrim Anniversary Edition (`1.6.x` / `1.7.104+`)** | **SKSE64** + **Address Library for SKSE Plugins** (All-in-one AE — `versionlib-1-7-104-0.bin` supported) |
| **Skyrim VR (`1.4.15`)** | **SKSEVR** + **VR Address Library** + **Skyrim VR ESL Support** *(required so Skyrim VR loads `.esl` plugins cleanly)* |
| **Optional Companion Mod** | [`SkyrimTrueGaze`](https://github.com/kirklasalle/SkyrimTrueGaze) (`TrueGaze.dll` v1.x / v2.x) — automatic zero-link cooperation |

> [!TIP]
> You do **not** need SkyUI, MCM Helper, or Fuz Ro D-oh! *True Blood Dovahkiin* provides a native Scaleform/MessageBox **Configuration Panel (`Ctrl+F8`)** (avoiding Community Shaders `F10` / SkyrimCinema `Shift+F10`) and ships `36` clean-room silent timing `.wav` files across 12 innkeeper rumor & 24 Hrolfrik dialogue voice types so rumors and `TBD_DB` conversations hold cleanly on screen.

### Option A: One-Click Managed Installer (`TrueBloodManager.bat`, Direct Steam)
1. Double-click [TrueBloodManager.bat](../TrueBloodManager.bat) from the mod root folder (wraps [Manage-TrueBlood.ps1](../scripts/Manage-TrueBlood.ps1)).
2. Choose **`[4] Run Preflight Checks`** to verify your Skyrim directory, SKSE64 loader, Address Library, `Saves/` folder, and SHA-256 staging hashes.
3. Choose **`[2] Clean Install`** (defaulting to or letting you apply a FOMOD preset INI). The installer:
   - Creates timestamped backups of your `plugins.txt` and `Saves/` directory under `backups\`.
   - Deploys `TrueBloodDovahkiin.esl`, `SEQ\TrueBloodDovahkiin.seq`, `SKSE\Plugins\TrueBloodDovahkiin.dll`, `.ini`/`.json` configs, and voice timing `.wav`s with SHA-256 verification.
   - Enables `*TrueBloodDovahkiin.esl` in `plugins.txt` and records an ownership manifest (`install_manifest.json`).
4. Launch via **`[1] Play Skyrim`** (or `skse64_loader.exe`).

### Option B: Mod Organizer 2 / Vortex (FOMOD Presets)
Install the release archive (`TrueBloodDovahkiin-v1.3.0-SE-AE-VR.zip`) or point MO2 at `skyrim/Data/`. During FOMOD setup ([ModuleConfig.xml](../fomod/ModuleConfig.xml)), select one of three gameplay presets (or tweak every knob live in-game via `Ctrl+F8`):

| Preset | Pacing Mode | Player Mortality | Dragonborn Vulnerability | Key Tunables |
| :--- | :--- | :--- | :--- | :--- |
| **Classic Heroic *(Recommended)*** | `Elastic` | `Standard` (`22s` bleedout -> death on expiry) | `HeroicRetreat` (`3.0d` Inn rest) | `1.65x` post-Watchtower speed, `+8` level offset, `3` friendly-fire grace hits |
| **Lineage Saga** | `Elastic` | `Lineage` (`22s` bleedout -> soft-reset successor + `+3.5d`) | `HeroicRetreat` (`3.0d` Inn rest) | Preserves living timeline, Fallen Remains chest, Hall of the Fallen |
| **Hardcore Alduin Crisis** | `Strict` *(pure calendar)* | `Lineage` (`18s` bleedout -> soft-reset successor + `+4.0d`) | `HardcoreAlduinEscalation` | `1.80x` speed, `+10` offset, `2` friendly-fire hits, `2.5d` recovery, World Crisis escalation |

---

## 3. Starting Your Journey: Fresh Helgen vs. Mid-Save Adoption

### Path A: Fresh New Game (`MQ101`)
Start Skyrim normally—no alternate start mod required. Ride the prison cart into Helgen, survive Alduin's attack, and fight your way through the Helgen Keep cave exit (`MQ101` stage `>= 900`). The moment you step out into Skyrim:
- Vanilla `MQ102` (*Before the Storm*) is suppressed so *your* quest log stays clean.
- **Hrolfrik Storm-Blade** initializes at `Riverwood` (Node `1`) at Level `11` (`0/4` followers, Iron & Studded armor).
- *The Dovahkiin Dispatch* (`0x01000801`) and *The Tracker's Ledger* (`0x01000802`) are placed into your inventory.

### Path B: Mid-Save Adoption (`SaveStateReconciler`)
Drop *True Blood Dovahkiin* directly into any existing `.ess` save with `bEnableMidSaveAdoption=true` (default). On first load, if no `'TBDV'` co-save chunk exists yet, `SaveStateReconciler` inspects vanilla quest flags (`MQ101`–`MQ306`) and prompts you cleanly:

| Existing Save State | Assigned `SaveAdoptionKind` | Placed Node | Companion Fast-Track Worthiness | Notes |
| :--- | :--- | :--- | :--- | :--- |
| Fresh / still in Helgen (`!helgenDone`, `!MQ104`) | `FreshNewGame` | `0` (`HelgenExit`) | `0.0` | Waits for cave exit. |
| Helgen exited, Watchtower not done (`!MQ104`) | `PreWatchtowerAdopted` | `1`..`3` (`Riverwood`..`WhiterunGate`) | `0.0` (or `+25` if you witness Watchtower) | Watchtower Prospect window starts `0.5d` from adoption day. |
| Past Watchtower (`MQ104` stage `>= 160` through `MQ304`) | `MidCampaignAdopted` | `5`..`13` (`HighHrothgar`..`Skuldafn`) | `45.0`–`90.0` (`+25` if `WatchtowerWitnessed` -> `70`–`115` total!) | Intentional veteran trust fast-track so seasoned characters immediately qualify for `SwornShield` / `Lieutenant` roles! `MQ301`/`MQ303`/`MQ304` (without `MQ305`) map to **Node 13 (`Skuldafn`)**. |
| Alduin already slain (`MQ305` stage `>= 200` / `MQ306`) | `PostAlduinEpilogue` | `14` (`Sovngarde`) | `90.0` (`Post-Alduin Epilogue`) | Prompts confirmation before finalizing Victory Epilogue state. |

> [!NOTE]
> With `bPreserveExistingPlayerShoutsOnMidSave=true` (default), Dragonborn Shouts and banked Dragon Souls you **already unlocked** prior to adopting the mod stay intact. From adoption onward, **newly slain dragons** route their souls to Hrolfrik (or log as unclaimed corpses) while pre-existing banked souls are protected.

---

## 4. End-to-End Gameplay & Decision Flowchart

<p align="center">
  <img src="images/diagram_player_gameplay_loop.svg" alt="True Blood Dovahkiin End-to-End Player Gameplay and Decision Flowchart" width="100%">
</p>

```mermaid
flowchart TD
  Start["Helgen Exit (MQ101 >= 900) OR Mid-Save Adoption"] --> Intel["Diegetic Tracking<br/>Dispatch · Ledger · Innkeeper 2-Beat Rumors"]
  Intel --> Scout["Chart Word Walls & Unclaimed Dragons -> tbdreport (+Worthiness)"]
  Intel --> Prospect{"Catch Western Watchtower?<br/>(Days 2.0 - 4.0)"}
  Prospect -- "Fight Mirmulnir beside Hrolfrik" --> Witness["BattleWitnessed (+22 Worthiness)<br/>Whiterun Gate Open · Dragons Wake"]
  Prospect -- "Missed window" --> PostWatch["Hrolfrik solos Mirmulnir<br/>1.65x Ascent Begins"]
  Witness --> PostWatch
  PostWatch --> Expand["Slots Expand 0 -> 2 -> 4<br/>Apply via tbdapply / Beat Weakest +25.0"]
  Expand --> Orders["Shield-Company Combat & G Squad Orders<br/>(Personal Vanilla Followers Intact)"]
  Orders --> Bleed{"Player Lethal Hit<br/>(22s Bleedout Timer)"}
  Bleed -- "Ally rescues <600u" --> Trauma["Battlefield Trauma (-25 HP/Stam 1.5d)"]
  Bleed -- "Expires: Standard" --> TrueDeath["True Death (Reload Save)"]
  Bleed -- "Expires: Lineage" --> SoftReset["Remains Chest · Hall of Fallen · +3.5d<br/>Keeps Dispatch/Ledger & Perks -> Riverwood + RaceMenu"]
  Trauma --> Climax
  PostWatch --> Climax{"Act III Climax<br/>Node 12-14"}
  Climax -- "Lt. / 85+ Worthiness at Node 12" --> Earned["Earned Passage: Odahviing -> Skuldafn01"]
  Earned -- "Sworn + Fall at Skuldafn (Node 13)" --> Legend["Legend Ending: Spectral Transit -> Sovngarde01"]
  Climax -- "Not in Company" --> Epilogue["Standalone Victory Special Edition"]
```

---

## 5. Diegetic Tracking (No Quest Markers!)

Because Skyrim disables omniscient Main Quest arrows on you, **intelligence gathering is gameplay**. Whenever Hrolfrik enters a new Hold or finishes a milestone, four organic sources update live:

<p align="center">
  <img src="images/trueblood_dispatch_ledger.png" alt="The Dovahkiin Dispatch and Tracker's Ledger resting on a tavern table" width="88%">
</p>

1. ***The Dovahkiin Dispatch* (`0x01000801`):** Open it directly from your Books inventory at any time! Thanks to live `BookMenu` Scaleform injection, the page rewrites dynamically with the *Northern Chronicle* edition:
   - Hrolfrik's current Hold, Status (`ActiveMarch`, `InCombat`, `RestingAtHold`, `WoundedConvalescing`, `CampaignComplete`), and Shouts/Armor tier.
   - Current Shield-Company capacity (`N/4`), active companions, and **priority tactical role need** (`Vanguard`, `Ranged`, `Healer`, or `Scout`).
   - Urgent alerts during **Alduin Crisis State** (`>= 80%` threat) or **Victory Special Edition**.
2. ***The Tracker's Ledger* (`0x01000802`):** Your personal field book recording:
   - Hold tavern rumor chronology (stamped with in-game day).
   - **Charted Word Walls** you encountered (silenced to you) and whether you reported them yet.
   - **Unclaimed Dragon Corpses** slain far from Hrolfrik (`> 4096u` or another cell/worldspace) waiting to be reported.
   - **Hall of the Fallen** memorial log (every fallen Lineage protagonist or slain companion with level, Hold, day, and rank).
3. **Hold Innkeeper Rumors (`TBD_AskDB`):** Speak to any innkeeper (`JobInnkeeperFaction`, e.g., Hulda at The Bannered Mare or Orgnar at Sleeping Giant Inn) and select **`"Any word on the Nord Dragonborn?"`**.
   - Subtitles hold cleanly (`~5.5s` via included silent timing `.wav`s).
   - **2-Beat Staggered HUD Delivery (Default):** Prints two crisp, readable HUD notifications spaced `2.4s` apart without interrupting combat or exploration, and appends the full rumor to *The Tracker's Ledger*.
   - **Optional Accessibility Popup (`bUseModalRumorDialog=true`):** Toggle in `Ctrl+F8` if you prefer a pausing `MessageBox` popup.
4. **Word Wall Scouting, Unclaimed Dragon Reports & Last-Known Sighting Map Pin (`tbdreport`):** Approaching a Word Wall alerts `"Word Wall charted in Tracker's Ledger"`. Slaying a dragon while Hrolfrik is elsewhere banks its corpse in your ledger. Meanwhile, reading *The Dovahkiin Dispatch*, asking for a Tavern Rumor, or spotting Hrolfrik within line-of-sight updates a **visible-only Last-Known-Sighting pin** on Skyrim's world map (no fast travel allowed).
5. **Strategic Milestone Autosaves & Dragonborn-Only Perimeters:** Creates clean `TrueBlood_<Milestone>` autosaves at key campaign nodes and notifies you when holding the outer perimeter at Dragonborn-only sanctums (`Ustengrav`, `ThalmorEmbassy`, locked `Skuldafn`).

---

## 6. The 15-Node Living Campaign & Western Watchtower Prospect

<p align="center">
  <img src="images/diagram_campaign_graph.svg" alt="15-Node Canonical Skyrim Main Quest Campaign Graph" width="94%">
</p>

### The Western Watchtower Prospect (Days `2.0` – `4.0`)

<p align="center">
  <img src="images/trueblood_watchtower_battle.png" alt="Battle of the Western Watchtower against Mirmulnir" width="88%">
</p>

The **Western Watchtower** (`Node 4`) is your defining early-game crossroads:
- For the first `2`–`4` in-game days after Helgen exit, Hrolfrik marches solo (`0/4`) through Riverwood, Bleak Falls Barrow, and Whiterun's gate.
- In **`Elastic` pacing (Default)**, **Act-gate rest holds** keep him from blowing past Watchtower before you can realistically hike from Riverwood to Whiterun. You can also trigger or witness the Watchtower assault naturally (or test with `tbdwatchtower`).
- Fighting **Mirmulnir** alongside Hrolfrik awards **`BattleWitnessed` (`+22.0` Worthiness)**—an enormous head start toward claiming a seat in his company.
- Even if you miss Watchtower completely, Skyrim keeps moving: Hrolfrik slays Mirmulnir himself, Whiterun's guard gate unlocks, wild dragons awaken across Skyrim, and his **post-Watchtower `1.65x` velocity multiplier** engages.

### `Elastic` vs. `Strict` Pacing & Multi-Day Sleep/Wait Behavior
- **`Elastic` Pacing (Default):** Inserts hold-points at key campaign gates (Watchtower prospect, High Hrothgar, Climax preparation) and caps catch-up advancement at **at most 1 node per evaluation tick**—preventing you from accidentally skipping the entire Main Quest if you sleep/wait for 14 days while crafting or doing guild quests.
- **`Strict` Pacing:** Disables Act-gate holding and advances **proportionally across multiple nodes** if you sleep, wait, or fast-travel for days on end—true "time waits for no one" simulation.

### Complete 15-Node Reference Table

| # | Node ID | Act | Hold | Base Travel / Hold (Days) | Rec. Party | Aftermath Key | Milestone Unlock / World Effect |
| :-: | :--- | :--- | :--- | :---: | :---: | :--- | :--- |
| **0** | `HelgenExit` | Prologue | Falkreath | `0.00` / `0.00` | `0` | `helgen_tracks` | `MQ102` suppressed; *Dispatch* & *Ledger* granted |
| **1** | `Riverwood` | Act I | Whiterun | `0.45` / `0.25` | `0` | `riverwood_rumor` | Tavern rumor network opens (`TBD_AskDB`) |
| **2** | `BleakFallsBarrow` | Act I | Whiterun | `0.70` / `0.00` | `0` | `barrow_cleared` | Dragonstone recovered; Barrow aftermath marks cell |
| **3** | `WhiterunGate` | Act I | Whiterun | `0.55` / `0.35` | `0` | `dragonsreach_briefing` | `DialogueWhiterunGuardGateStop` cleanly unlocked |
| **4** | `WesternWatchtower` | Act I | Whiterun | `0.40` / `1.00` | `0` | `mirmulnir_bones` | **Mirmulnir slain**; **`Unrelenting Force`**; Civil War ready; `1.65x` ascent begins |
| **5** | `HighHrothgar` | Act II | Whiterun | `1.20` / `1.50` | `2` | `greybeard_thunder` | Greybeard sky-thunder FX; **Steel Plate**; **`Whirlwind Sprint`**; **Slots `0 -> 2`** |
| **6** | `Ustengrav` | Act II | Hjaalmarch | `1.30` / `0.50` | `2` | `ustengrav_horn` | Horn of Jurgen Windcaller tomb cleared (`ustengrav_horn` aftermath) |
| **7** | `Kynesgrove` | Act II | Eastmarch | `1.10` / `1.00` | `3` | `sahloknir_mound` | Sahloknir slain (`+Soul`); **`Fire Breath`** & **`Become Ethereal`** |
| **8** | `ThalmorEmbassy` | Act II | Haafingar | `1.40` / `1.00` | `3` | `embassy_alert` | Thalmor infiltration intelligence gathered |
| **9** | `RiftenRatway` | Act II | The Rift | `1.50` / `0.75` | `4` | `esbern_vault` | Esbern extracted; Ratway Vaults aftermath; **Roster opens full `4/4`** |
| **10** | `SkyHavenTemple` | Act III | The Reach | `1.60` / `2.00` | `4` | `alduins_wall` | Alduin's Wall; **Nordic Carved**; **`Clear Skies`** |
| **11** | `ThroatOfTheWorld` | Act III | Whiterun | `1.10` / `1.25` | `4` | `dragonrend_duel` | Elder Scroll mountain duel; **`Dragonrend`** |
| **12** | `DragonsreachTrap` | Act III | Whiterun | `1.00` / `1.00` | `4` | `odahviing_bound` | **Dragonbone**; **`Call Dragon`**; **Odahviing Earned Passage window opens** |
| **13** | `Skuldafn` | Act III | Eastmarch | `0.65` / `0.00` | `4` | `skuldafn_portal` | Portal breach (`Skuldafn01`); **Legend Ending eligible on Lineage bleedout** |
| **14** | `Sovngarde` | Epilogue | Sovngarde | `0.45` / `0.00` | `4` | `alduin_vanquished` | **Alduin vanquished**; Victory Special Edition *Dispatch* & Epilogue |

### Asymmetric Level Scaling & Act Bounds
Hrolfrik never feels like a fragile babysitting escort or a Level 100 god at Helgen. Every tick calculates his target level dynamically from your player level plus `iAsymmetricLevelOffset` (default `+8`), clamped to Act floors and ceilings ([DragonbornProfile.json](../config/DragonbornProfile.json)):

| Act | Level Floor | Level Ceiling | Armor Progression |
| :--- | :---: | :---: | :--- |
| **Prologue & Act I (`0`–`4`)** | `11` | `24` | Iron & Studded Nord |
| **Act II: Ascent (`5`–`9`)** | `20` | `42` | Steel Plate Vanguard (`HighHrothgar`+) |
| **Act III: Climax (`10`–`13`+) & Epilogue** | `32` | `60` | Nordic Carved (`SkyHavenTemple`+) -> Dragonbone (`DragonsreachTrap`+) |

---

## 7. Persistent Dungeon Aftermath

When you arrive late to a Main Quest dungeon Hrolfrik has already cleared, Skyrim doesn't reset like a theme park ride waiting for you:

<p align="center">
  <img src="images/trueblood_dungeon_aftermath.png" alt="A mortal scout walking through cleared Bleak Falls Barrow past an open dragon-claw puzzle door and silent Word Wall" width="88%">
</p>

When `bEnableDungeonAftermath=true` (default) and you enter a cleared profile dungeon—such as **Bleak Falls Barrow** (`barrow_cleared`, cells `0x000133C6`/`0x000371DD`), **Ustengrav** (`ustengrav_horn`, `0x00015220`/`0x0005D692`), **The Ratway Vaults** (`esbern_vault`, `0x00043B32` — isolated strictly from *The Ragged Flagon*), **Karthspire / Sky Haven Temple** (`alduins_wall`), or **Skuldafn Temple** (`skuldafn_portal`):
- **Claw & Puzzle Doors:** Pre-unlocked cleanly (while entrance/exit load doors with `ExtraTeleport` are strictly **never** triggered, preventing bounce-eject loops!).
- **Dungeon Traps:** Disarmed (`Activate`) so you aren't walking back into an un-sprung tomb.
- **Hostile Garrison (`~80%`):** Representative Draugr/defenders remain slain (`Kill`) along the Dragonborn's path while protected/essential quest NPCs are left untouched.
- **Silenced Word Walls:** Word Walls in Bleak Falls Barrow and Ustengrav are disabled silently for the player (stone Word Wall geometry stays intact; run `tbduninstall` if you ever wish to re-enable them for a vanilla run).

---

## 8. The `0 → 4` Shield-Company Economy, Rivals & Tactical Orders

<p align="center">
  <img src="images/trueblood_shield_company.png" alt="The Four Named Rivals of Hrolfrik's Shield-Company: Torbjorn, Astrid, Bror, and Svenja" width="88%">
</p>

<p align="center">
  <img src="images/diagram_roster_mortality.svg" alt="0 to 4 Follower Telemetry Economy and Dual Mortality State Machine" width="94%">
</p>

### How Organic Telemetry Unlocks Seats
Rather than fixed script quests, real combat telemetry drives Hrolfrik's hiring decisions:
- **Phase `0` (Pre-Watchtower):** `0/4` slots unlocked. Hrolfrik marches alone.
- **Phase `1` (`HighHrothgar` & `Ustengrav`):** Unlocks `2/4` companion slots.
- **Phase `2` (`Kynesgrove`+, or forced full `4/4` by `RiftenRatway` / Act III):** Telemetry flags (`aerialDamageTaken >= 180.0`, `flankStaggers >= 5`, `potionsBurned >= 4`, `ambushCount >= 2`, or node `recommendedParty >= 3`) unlock slots `3` and `4` up to `iMaxFollowers` (hard-capped at `4`).

### The Four Named Rivals

| Companion | Local FormID | Race & Role | Combat Style | Telemetry Need Trigger | Approx. Base Trust* |
| :--- | :--- | :--- | :--- | :--- | :---: |
| **Torbjorn Iron-Shield** | `0x000810` | Nord **Vanguard** | 2H / Heavy Melee (`Stenvar` template) | `>= 5` Flank Staggers on Dragonborn | `~57.0` |
| **Astrid Swift-String** | `0x000811` | Dark Elf **Ranged** | Bow Ranger (`Jenassa` template) | `>= 180` Aerial / Dragon Damage | `~57.6` |
| **Bror Dawn-Keeper** | `0x000812` | Imperial **Healer** | Restoration / Mystic (`Marcurio` template) | `>= 4` Healing Potions Burned | `~54.4` |
| **Svenja Trail-Eye *(v1.2.0)*** | `0x000813` | Nord **Scout** | Light Bow / Recon (`Lydia` Nord template) | `>= 2` Ambushes Absorbed | `~52.4` |

*\*Note: `PartyRosterManager` computes Worthiness as `(baseCombatSkill * 0.60) + (localRenown * 0.40) + 18.0 (if role matches current priority need) + 22.0 (if BattleWitnessed)`.*

### Claiming & Defending Your Seat
- **Apply in-game** via `Ctrl+F8 -> Company & Climax` or console `tbdapply <vanguard|ranged|healer|scout>`.
- **Follower Service Rewards, Plot Artifacts & Need Provisioning (`tbdrewards`):** Surviving inside any of the 4 follower slots earns tiered gifts (**3d** Vigorous Healing Potions x2, **7d** Skyforge Steel Sword, **14d** Elven Sword), major campaign artifacts (**Watchtower** Amulet of Talos, **Ustengrav** Elixirs of Resist Fire x2, **Kynesgrove** Glass Sword, **Throat of the World** Ebony Sword, **Sovngarde** Daedric Sword), and generous emergency rations/weapons when wounded, cold/hungry in Survival Mode, or under-armed.
- **Fly-on-the-Wall Daily Routines & Survival Camping (`tbdwatch`):** Watch Hrolfrik eat, sleep (`22:00–06:00`), pitch real Campfires + Bedrolls outdoors, wield a Torch & hot Venison Stew in snowy holds, brew potions/poisons, forge gear, fish, hunt, pursue `10` Premier Sidequests, and prepare for Guilds/Civil War (`tbdfaction`).
- **Open Slot Thresholds:**
  - Slot #1 requires **`>= 35.0`** Worthiness
  - Slot #2 requires **`>= 45.0`** Worthiness
  - Slot #3 requires **`>= 58.0`** Worthiness
  - Slot #4 requires **`>= 70.0`** Worthiness
- **Standing Ranks (`StandingRank`):**
  - `Outsider` -> `Unproven` (Worthiness `>= 35` / Watchtower) -> **`SwornShield`** (Active roster member, or `>= 50` Worthiness) -> **`Lieutenant`** (`>= 85.0` Worthiness or top-trust company veteran).
- **Worthiness Slot-Challenge (`4/4` Full Roster):** If all 4 seats are already filled by NPC rivals, you are **not locked out**! Reach **`Weakest Rival Trust + 25.0`** Worthiness and apply—the weakest NPC yields their seat, clears `TBD_CompanyFaction`, releases `LinkedRef`, and returns to native Skyrim sandbox life.

### Friendly-Fire Discipline & Tactical Squad Orders (`G`)
- **3-Hit Hostile Grace Buffer (`iFriendlyFireGraceHits=3`):** Accidental hostile weapon hits or damaging spells against Hrolfrik or sworn companions deduct Trust/Worthiness; on strike `4`, you are expelled (`DismissFollower`, removed from `TBD_CompanyFaction`), and strikes reset cleanly to `0` if you earn your way back later. **Non-hostile beneficial spells** (*Healing Hands*, *Heal Other*, *Courage*, *Rally*) are **automatically ignored** so dedicated healers are never punished!
- **Tactical Squad Orders (`G` Hotkey or `tbdorder <mode>`):** Cycle formations cleanly across your sworn company:
  - **`follow`:** Standard company march/follow (`TBD_Pack_FollowLeader`).
  - **`hold`:** Hold current ground (`TBD_Pack_HoldPositionLinkedRef`).
  - **`flank`:** Spread tactical spacing around the area (`TBD_Pack_SandboxCurrent1024`) instead of dogpiling Hrolfrik's exact coordinates.
  - **`rally`:** Regroup immediately on Hrolfrik with package re-evaluation (`Travel` / `Follow`).
- **Corridor Anti-Blocking:** With `bEnableCompanyAntiBlocking=true` (default), sworn company actors inside interiors within `85` units cleanly step aside onto nearby NavMesh (`2.0s` rate-limit cooldown) so nobody traps you in a Nordic doorway.

---

## 9. Mortality, Bleedout, Lineage Mode & Dragonborn Retreat

<p align="center">
  <img src="images/trueblood_bleedout_rescue.png" alt="Hrolfrik Storm-Blade, Torbjorn, and Bror defending and healing a bleeding-out mortal traveler against Draugr" width="88%">
</p>

### Two-Stage Player Mortality
When you take lethal damage (`CombatMortalityHook` on `Character::HandleHealthDamage`):
1. **Stage 1 — Follower Bleedout (`22.0s` default):** Your health clamps safely at `1 HP` and you enter an invulnerable downed state while the real-time timer ticks down.
2. **Rescue Check (`<= 600` units):** If **Hrolfrik**, any sworn **Shield-Company NPC**, or your **personal vanilla follower** is within `600` units and out of combat, they haul you back onto your feet! Rescue applies **Battlefield Trauma** (`TBD_Spell_BleedoutTrauma`, `0x01000832` — `-25 HP` & `-25 Stamina`, clean/painless with zero gory stagger loops) which heals after **`1.5` in-game days**.
3. **Stage 2 — If the `22s` Timer Expires Unrescued:**
   - **`Standard` Mode:** True mortal death (`ExecutePlayerTrueDeath`). Load your last save.
   - **`Lineage` Mode (Safe Soft-Reset in the Same Living World):**
     - Logs your fallen hero (name, level, rank, Hold, node, day) in **Hall of the Fallen** (*Tracker's Ledger*).
     - Drops a **Fallen Remains chest** at your death site containing transferable non-quest gear (**retaining *The Dovahkiin Dispatch* & *The Tracker's Ledger***).
     - Advances `GameDaysPassed` by `+3.5` days (`fLineageClockAdvanceDays`), restores vitals (and zeroes Creation Club Survival Mode `Survival_HungerNeedValue`, `Survival_ExhaustionNeedValue`, `Survival_ColdNeedValue`), teleports you cleanly to **Riverwood**, and opens **`RaceSexMenu`** so a successor picks up the story in the exact same world—without breaking your third-party perk trees, skills, or modded quests.

### Dragonborn Vulnerability (`HeroicRetreat` vs. `HardcoreAlduinEscalation`)
Hrolfrik has no essential invulnerability bypass in combat:
- **Default (`HeroicRetreat`):** Dropping to `0 HP` forces a tactical retreat (`WoundedConvalescing`) to the nearest Hold Inn for `fDragonbornRecoveryDays` (`3.0` base, `2`–`4` days scaled—`+1.0` extra day if fighting solo without followers). His campaign march pauses while he recovers.
- **Optional (`HardcoreAlduinEscalation`):** Every Dragonborn fall permanently raises **Alduin Threat** (`+18%` with companions, `+25%` alone) and accelerates dragon ambush cadence (`ambushCadenceMultiplier`). Reaching **`>= 80%` Threat** activates **World Crisis State**, broadcasting urgent *Dovahkiin Dispatch* war alerts.

---

## 10. Act III Climax: Earned Passage, Legend Ending & Standalone Epilogue

<p align="center">
  <img src="images/trueblood_skuldafn_climax.png" alt="Hrolfrik Storm-Blade and a mortal shield-lieutenant standing before the Sovngarde portal at Skuldafn beneath Odahviing" width="88%">
</p>

Once Hrolfrik binds Odahviing at **Dragonsreach** (`Node 12 — DragonsreachTrap`), three distinct outcomes exist ([ClimaxAndAftermathTests.cpp](../tests/ClimaxAndAftermathTests.cpp)):

1. **Earned Passage (`EarnedPassage`):** Reach **Lieutenant** (`StandingRank::Lieutenant` or `>= 85.0` Worthiness) before `DragonsreachTrap` clears. Press **`Ctrl+F8` -> `Company & Climax` -> `Board Odahviing`** (or type `tbdskuldafn`) to ride north—transitioning you cleanly into **`Skuldafn01`** with Hrolfrik and active company companions arriving beside you.
2. **The Legend Ending (`LegendEnding`):** While sworn in the Shield-Company at **Skuldafn** (`Node 13`), if you suffer lethal bleedout holding the temple portal in Lineage Mode, **Hall of the Fallen** memorializes your sacrifice, a **spectral shader** cloaks your form, and you cross straight into **`Sovngarde01`** beside Hrolfrik to watch Alduin's defeat firsthand before the *Dispatch* prints your eternal tribute.
3. **Standalone Victory Epilogue (`StandaloneVictory`):** Even if you played solo across Skyrim as an alchemist, merchant, or Thief without ever joining Hrolfrik's warband, Alduin eventually falls at `Node 14`. Bards and innkeepers sing of Hrolfrik Storm-Blade's triumph, and *The Dovahkiin Dispatch* publishes the **Victory Special Edition**.

---

## 11. Optional `SkyrimTrueGaze` Cooperation

If [`SkyrimTrueGaze`](https://github.com/kirklasalle/SkyrimTrueGaze) (`TrueGaze.dll` v1.x / v2.x) is active in your load order and `bEnableTrueGazeCooperation=true`:
- Both plugins safely chain `PlayerCharacter::Update` (`0x0AD` SE/AE, `0x0AF` VR) with zero conflicts or link dependencies.
- **Cognitive Expressions:** Hrolfrik's HCEP gaze shifts to **`Spirit`** on recruitment/Watchtower victory, **`Think`** during Heroic Retreat convalescence, and **`Heart`** when watching over a bleeding-out ally.
- **Sustained Eye Contact:** Holding mutual eye contact with Hrolfrik at `Micro` range for **`>= 2.5` seconds** earns **`+5.0` Player Worthiness** once per campaign milestone!

---

## 12. In-Game Configuration Panel (`Ctrl+F8`), INI Precedence & `35` Console Commands

### Precedence Rule (`v1.3.0`)
At load (`kDataLoaded`, `kPreLoadGame`, `kNewGame`, `kPostLoadGame`), settings load from [`DragonbornProfile.json`](../config/DragonbornProfile.json) **first**, and then [`TrueBloodDovahkiin.ini`](../config/TrueBloodDovahkiin.ini) **overrides** matching keys. When you click **`Save Config to INI`** in the `Ctrl+F8` Configuration Panel, your custom settings persist permanently across restarts!

### Complete `Ctrl+F8` Configuration Panel Map
Press **`Ctrl+F8`** (`iConfigPanelHotkey=66`, `iConfigPanelModifier=2`, avoiding Community Shaders `F10` and SkyrimCinema `Shift+F10`—or run `tbdmenu`). All menus use vertical/compact 2–6 button pages with **`Esc`** or **`Ctrl+F8`** to close immediately and **`Tab`** to go back:

- **Hub Page (`Simulation` | `Mortality` | `Company` | `Hrolfrik` | `Save INI` | `Close`):**
  - **`Simulation` (Pages 1/3 – 3/3):** Engine (`ON`/`OFF`), Pacing (`Elastic`/`Strict`), Post-Watchtower Speed (`1.00x`/`1.65x`/`2.25x`), Asymmetric Level Offset (`+4`/`+8`/`+12`), Persistent Dungeon Aftermath, Mid-Save Adoption, Modal Rumor Box, `TrueGaze` Interop, Milestone Autosaves, Last-Known Map Pin, and Panel Hotkey.
  - **`Mortality`:** Cycle Mortality (`Standard`/`Lineage`), Dragonborn Mode (`HeroicRetreat`/`HardcoreAlduinEscalation`), Bleedout Timer (`15s`/`22s`/`35s`), and Dragonborn Recovery Days (`2d`/`3d`/`4d`).
  - **`Company`:** `Apply Slot`, `Poll Quest`, `Skuldafn`, and `Settings` (`Anti-Block`, Follower `Rewards`, `Uninstall...`).
  - **`Hrolfrik`:**
    - `Appearance` -> **`Sculpt (RaceMenu)`** (opens `RaceSexMenu` builder then restores your character), **`Copy My Look`**, and **`Reset Default`** (saved to `Data\SKSE\Plugins\TrueBloodDovahkiin\DragonbornAppearance.json`).
    - `Habits` (Pages 1/2 – 2/2) -> Routine (`Auto`/`Alchemy`/`Cook`/`Fish`/`Hunt`/`Quest`), `Fly-on-Wall Cues`, and `Wilderness Camping & Torch Warmth`.
    - `Factions` -> Cycle Guild, War/Council Stance, Poll Next Premier Quest, and toggle Premier Sidequests.
  - **`Save INI`:** Writes all live values to `Data\SKSE\Plugins\TrueBloodDovahkiin.ini`.

### Complete `35` Console Commands Reference (`tbd*`)

| Command | Arguments | What It Does |
| :--- | :--- | :--- |
| `tbdhelp` | — | Lists all **35** `tbd*` commands in the console. |
| `tbdstatus` | — | Shows DM day, node, pacing, Dragonborn level/armor/status, Alduin threat, roster count, gates, `TrueGaze` version. |
| `tbdai` | *(optional target ref)* | Inspects selected actor (or Hrolfrik): `AIProcess` level, active `TESPackage`, `LinkedRef`, `SimulationTier`, `CombatStyle`, `AIDATA`, stuck watchdog. |
| `tbdroster` | — | Displays `0 -> 4` unlocked slots, occupied seats, Worthiness/Trust scores, StandingRank, Friendly-Fire strikes, telemetry counters. |
| `tbddispatch` | — | Prints the current *Dovahkiin Dispatch* broadsheet text directly to console. |
| `tbdledger` | — | Prints *The Tracker's Ledger*, charted Word Walls, unclaimed dragons, and *Hall of the Fallen*. |
| `tbdadvance` | `[hours]` *(default 24)* | Advances the DM clock by `N` hours to preview pacing & progression live. |
| `tbdfallback` | — | Tests Dragonborn fall -> **Heroic Retreat** or **Hardcore Alduin Escalation**. |
| `tbdspawn` | — | Places/syncs physical Hrolfrik Storm-Blade cleanly at his active Campaign Node. |
| `tbdgoto` | — | Teleports the player beside Hrolfrik for direct AI observation. |
| `tbdgivebooks` | — | Places *The Dovahkiin Dispatch* & *The Tracker's Ledger* into your inventory. |
| `tbdwatchtower` | — | Triggers the Western Watchtower Mirmulnir battle event. |
| `tbdwordwall` | — | Simulates mortal Word Wall suppression and scouting ledger entry. |
| `tbdreport` | — | Reports charted Word Walls & unclaimed dragons to Hrolfrik for Worthiness & soul sync. |
| `tbdrumors` | `[hold]` | Triggers a Hold-scoped Tavern Rumor (same 2-beat HUD / modal setting as innkeepers) and updates the Last-Known Map Pin. |
| `tbdapply` | `[vanguard\|ranged\|healer\|scout]` | Applies for an open Shield-Company seat (or triggers `+25.0` Worthiness Slot-Challenge if `4/4`). |
| `tbdrecruit` | — | Evaluates autonomous NPC rival hiring (`Torbjorn`, `Astrid`, `Bror`, `Svenja`). |
| `tbdorder` | `<follow\|hold\|flank\|rally>` | Issues a tactical Shield-Company order (identical to pressing `G`). |
| `tbdbleedout` | — | Enters Stage 1 `22s` Follower Bleedout test. |
| `tbdrescue` | — | Tests Bleedout rescue & *Battlefield Trauma* (`0x01000832`) application. |
| `tbdlineage` | — | Tests Lineage Mode Remains chest, Hall of the Fallen entry, `+3.5d` clock jump, Survival needs reset, Riverwood move, & `RaceSexMenu`. |
| `tbdmenu` | — | Opens the **`Ctrl+F8`** Configuration Panel. |
| `tbdaftermath` | — | Lists cleared aftermath keys & applied dungeon cell FormIDs. |
| `tbdskuldafn` | — | Boards Odahviing to `Skuldafn01` if Earned Passage is unlocked. |
| `tbdclimax` | `[node]` (`12`/`13`/`14`) | Jumps campaign to `DragonsreachTrap`, `Skuldafn`, or `Sovngarde` for testing. |
| `tbdadopt` | — | Reconciles/previews mid-save adoption on an existing Skyrim save. |
| `tbdsculpt` | — | Opens `RaceSexMenu` builder to customize Hrolfrik's appearance. |
| `tbdsaveappearance` | — | Saves current sculpted face/body preset permanently to `DragonbornAppearance.json`. |
| `tbdresetappearance` | — | Clears saved custom Dragonborn appearance preset. |
| `tbdstrategy` | — | Prints Hrolfrik's gold purse, dragon/chest loot, quest items, and current strategic goal. |
| `tbdpoll` | `[quest]` | Polls the Shield-Company followers on a proposed sidequest detour. |
| `tbdwatch` | `[mode]` | Inspects or overrides Fly-on-the-Wall daily habits (`auto`/`fish`/`hunt`/`alchemy`/`cook`/`sleep`/`quest`/`on`/`off`). |
| `tbdfaction` | `[choice]` | Inspects or steers Guild (`companions`/`dawnguard`/`college`/`vigilant`) & War stance (`neutral`/`imperial`/`stormcloak`). |
| `tbdrewards` | — | Shows accrued follower service days, `3d`/`7d`/`14d` & plot artifact masks, wilderness camp refs, and Last-Known Map Pin. |
| `tbduninstall` | — | Stage 1 clean uninstall preparation (restores vanilla MQ state before plugin removal). |

---

## 13. Safe Mid-Run Uninstallation & Troubleshooting FAQ

### How to Safely Uninstall Mid-Playthrough
1. Open the **`Ctrl+F8`** Configuration Panel -> `Company & Climax` -> **`Prepare Clean Uninstall`** (or run `tbduninstall` in the console).
2. The plugin deletes custom mod books/factions/trauma, removes spawned Dragonborn, rival NPC actors, campfires, bedrolls, and map markers, re-enables any silenced Word Walls, and **restores Skyrim's vanilla Main Quest** cleanly to the node Hrolfrik reached.
3. Make a **new full save**, exit Skyrim completely, and run [TrueBloodManager.bat](../TrueBloodManager.bat) -> **`[3] Clean Uninstall`** (or disable the mod in MO2/Vortex).

### Quick Troubleshooting FAQ
- **Where are the logs?** Runtime logs write to `Documents\My Games\Skyrim Special Edition\SKSE\TrueBloodDovahkiin.log` (automatically rotating `.prev1`–`.prev3`), and installer traces write to `logs\TrueBloodManager.log`.
- **I don't have Fuz Ro D-oh—will dialogue/rumors disappear in 0.1 seconds?** No! [Build-TrueBloodEsl.py](../scripts/Build-TrueBloodEsl.py) generates `36` silent PCM `.wav` voice files (`12` rumor + `24` Hrolfrik `TBD_DB` branches) under `Data\Sound\Voice\TrueBloodDovahkiin.esl\` so subtitles and staggered HUD beats stay readable cleanly out of the box.
- **Why did my `Ctrl+F8` setting revert after restarting?** Remember to click **`Save Config to INI`** on the `Ctrl+F8` Hub page before quitting. (`INI` overrides `JSON` on every load.)
- **Want to verify your installation or run full QA checks?** See the complete [Master Verification & Playtest Checklist](TEST_CHECKLIST.md).
