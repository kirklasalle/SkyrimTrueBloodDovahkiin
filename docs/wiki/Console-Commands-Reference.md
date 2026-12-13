# Console Commands Reference

Open Skyrim's developer console (`~`) with `bEnableConsoleCommands=true` (enabled by default) to inspect or test any Dungeon Master subsystem. All **27 commands** are prefixed with `tbd`.

---

## Diagnostics & Inspection

| Command | Syntax | Description |
| :--- | :--- | :--- |
| **`tbdhelp`** | `tbdhelp` | Lists all TrueBlood console commands in the console log. |
| **`tbdstatus`** | `tbdstatus` | Shows DM clock, current campaign node, pacing mode, Dragonborn state, and Alduin threat. |
| **`tbdai`** | `tbdai` | Inspects live `AIProcess`, active `TESPackage`, `LinkedRef`, and hysteresis seam state. |
| **`tbdroster`** | `tbdroster` | Displays the `0 → 4` follower roster, active seats, Trust scores, and telemetry deficits. |
| **`tbdaftermath`** | `tbdaftermath` | Lists cleared dungeon aftermath keys and applied dungeon cells. |
| **`tbdadopt`** | `tbdadopt` | Reconciles or inspects mid-save vanilla Main Quest adoption on the current save. |

---

## Narrative, Books & Rumors

| Command | Syntax | Description |
| :--- | :--- | :--- |
| **`tbddispatch`** | `tbddispatch` | Prints the latest *Dovahkiin Dispatch* broadsheet summary. |
| **`tbdledger`** | `tbdledger` | Prints the *Tracker's Ledger* and *Hall of the Fallen* memorial entries. |
| **`tbdgivebooks`** | `tbdgivebooks` | Grants *The Dovahkiin Dispatch* (`0x000801`) and *Tracker's Ledger* (`0x000802`) directly to your inventory. |
| **`tbdrumors`** | `tbdrumors [hold]` | Requests a live Hold-scoped Tavern Rumor (respecting `bUseModalRumorDialog`). |
| **`tbdreport`** | `tbdreport` | Reports charted Word Walls and dragon sightings to Hrolfrik for Trust & campaign sync. |

---

## Follower Economy, Squad Orders & Mortality

| Command | Syntax | Description |
| :--- | :--- | :--- |
| **`tbdapply`** | `tbdapply [role]` | Applies for an open Dragonborn companion slot (`vanguard`, `ranged`, `healer`, or `scout`). |
| **`tbdrecruit`** | `tbdrecruit` | Evaluates autonomous `0 → 4` NPC rival recruitment (Torbjorn, Astrid, Bror, Svenja). |
| **`tbdorder`** | `tbdorder <mode>` | Issues a tactical squad order (`follow`, `hold`, `flank`, or `rally`). Same as pressing `G`. |
| **`tbdbleedout`** | `tbdbleedout` | Tests Stage 1 mortal Follower Bleedout entry. |
| **`tbdrescue`** | `tbdrescue` | Tests bleedout rescue and applies the Battlefield Trauma debuff (`0x000832`). |
| **`tbdlineage`** | `tbdlineage` | Tests Lineage Mode memorial chest entry, clock advance (`3.5` days default), and RaceMenu succession. |

---

## Campaign & Runtime Controls

| Command | Syntax | Description |
| :--- | :--- | :--- |
| **`tbdmenu`** | `tbdmenu` | Opens the native in-game DM Configuration Panel (same as `F10`). |
| **`tbdspawn`** | `tbdspawn` | Ensures the physical Nord Dragonborn (`Hrolfrik Storm-Blade`) is placed and packaged. |
| **`tbdgoto`** | `tbdgoto` | Teleports your character near the physical Nord Dragonborn for live observation. |
| **`tbdadvance`** | `tbdadvance [hours]` | Advances the DM campaign clock by `N` in-game hours (defaults to `24h`). |
| **`tbdfallback`** | `tbdfallback` | Tests Dragonborn **Heroic Retreat** recovery or **Hardcore Alduin Escalation**. |
| **`tbdwatchtower`** | `tbdwatchtower` | Triggers the live Western Watchtower Mirmulnir battle encounter. |
| **`tbdwordwall`** | `tbdwordwall` | Tests Word Wall player-absorption suppression & scouting ledger logging. |
| **`tbdskuldafn`** | `tbdskuldafn` | Boards Odahviing for Skuldafn once **Earned Passage** is unlocked. |
| **`tbdclimax`** | `tbdclimax [node]` | Jumps campaign directly to node `12`, `13`, or `14` for climax/Sovngarde testing. |
| **`tbduninstall`** | `tbduninstall` | Prepares a clean save and restores vanilla Main Quest globals/state prior to removing the mod. |
