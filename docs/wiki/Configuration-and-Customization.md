# Configuration & Customization

**True Blood Dovahkiin** is configured through `Data\SKSE\Plugins\TrueBloodDovahkiin.ini` or in-game via the native **Dungeon Master Configuration Panel** (`F10` / `tbdmenu`). Presets are also bundled in [`fomod/presets/`](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/tree/main/fomod/presets) (`ClassicHeroic.ini`, `HardcoreAlduin.ini`, `LineageSaga.ini`).

---

## In-Game Hotkeys (`[UI]`)

| Key | Default Scancode | Action | Console Equivalent |
| :--- | :---: | :--- | :--- |
| **`F10`** | `68` (`iConfigPanelHotkey`) | Opens the native in-game **DM Configuration Panel** (set to `0` to disable) | `tbdmenu` |
| **`G`** | `34` (`iSquadOrderHotkey`) | Issues tactical **Squad Orders** (`follow`, `hold`, `flank`, `rally`; set to `0` to disable) | `tbdorder <mode>` |

> Note: True Blood Dovahkiin only binds keyboard scancodes (`iConfigPanelHotkey`, `iSquadOrderHotkey`). It never hooks or swaps mouse buttons (`M1`/`M2`).

---

## Full `TrueBloodDovahkiin.ini` Reference

### `[General]`

| Key | Default | Values / Description |
| :--- | :--- | :--- |
| `bEnabled` | `true` | Master toggle for the Dungeon Master simulation. |
| `sPacingMode` | `Elastic` | `Elastic` (Act-gate rest holds, missable early events) or `Strict` (pure calendar simulation). |
| `sMortalityMode` | `Standard` | `Standard` (bleedout then normal reload on death) or `Lineage` (bleedout then non-destructive soft successor transition in the same living world). |
| `sDragonbornVulnerability` | `HeroicRetreat` | `HeroicRetreat` (2–4 day inn convalescence) or `HardcoreAlduinEscalation` (Alduin threat spikes when Hrolfrik falls). |
| `fTickIntervalSeconds` | `1.50` | Evaluation heartbeat interval in real-time seconds. |
| `iLogLevel` | `2` | SKSE log verbosity (`0=trace`, `1=debug`, `2=info`, `3=warn`, `4=error`). |
| `bEnableDungeonAftermath` | `true` | Persists unlocked claw doors, disarmed traps, slain Draugr, and silenced Word Walls cleared by Hrolfrik's campaign. |
| `bEnableMidSaveAdoption` | `true` | Automatically reconciles existing non-Helgen saves on first load proportionally to completed vanilla Main Quest stages. |
| `bPreserveExistingPlayerShoutsOnMidSave` | `true` | Preserves Shouts you already unlocked prior to adoption while routing future Dragon Souls to Hrolfrik. |

### `[Console]` & `[UI]`

| Key | Default | Values / Description |
| :--- | :--- | :--- |
| `bEnableConsoleCommands` | `true` | Enables all 27 `tbd*` diagnostic & DM inspection commands via Skyrim's `~` console. |
| `iConfigPanelHotkey` | `68` | DirectInput scancode for the Configuration Panel (`68` = `F10`, `0` = disabled). |
| `iSquadOrderHotkey` | `34` | DirectInput scancode for Squad Orders (`34` = `G`, `0` = disabled). |
| `bUseModalRumorDialog` | `false` | `false` displays non-blocking 2-beat HUD notifications + logs entries into **Tracker's Ledger**; `true` pauses gameplay with a modal MessageBox (useful as an accessibility toggle). |

### `[Integrations]`

| Key | Default | Values / Description |
| :--- | :--- | :--- |
| `bEnableTrueGazeCooperation` | `true` | Enables dynamic HCEP gaze overrides & mutual eye-contact worthiness telemetry when `TrueGaze.dll` (`SkyrimTrueGaze`) is loaded. |

### `[Progression]`

| Key | Default | Description |
| :--- | :--- | :--- |
| `fWatchtowerWindowStartDays` | `2.0` | Earliest in-game day (from Helgen exit) when the Western Watchtower prospect begins. |
| `fWatchtowerWindowEndDays` | `4.0` | Latest day of the Watchtower prospect window before the DM resolves it autonomously. |
| `fPostWatchtowerSpeedMultiplier` | `1.65` | Campaign march and Shout/gear progression multiplier after Watchtower victory. |
| `iAsymmetricLevelOffset` | `8` | Asymmetric level advantage for Hrolfrik above the player (clamped by Act floors/ceilings). |

### `[Roster]` & `[Mortality]`

| Key | Default | Description |
| :--- | :--- | :--- |
| `iMaxFollowers` | `4` | Strict hard cap: 1 Dragonborn + up to 4 companions (`0 → 2 → 4` organic growth). |
| `iFriendlyFireGraceHits` | `3` | Accidental player hits tolerated before Trust penalty / dismissal escalation. |
| `bEnableCompanyAntiBlocking` | `true` | Lightweight collision pass-through among TrueBlood squad members to prevent corridor/doorway gridlock. |
| `fPlayerBleedoutSeconds` | `22.0` | Seconds the player stays in Follower Bleedout rescue window before death / Lineage succession. |
| `fDragonbornRecoveryDays` | `3.0` | Days Hrolfrik convalesces at the nearest Hold inn after a Heroic Retreat. |
| `fLineageClockAdvanceDays` | `3.5` | Campaign days elapsed when rolling a Lineage successor. |

### `[Forms]`

Advanced FormID bindings pointing to `TrueBloodDovahkiin.esl` (`0x000800`–`0x000832`). Leave at defaults unless building a custom ESL override.
