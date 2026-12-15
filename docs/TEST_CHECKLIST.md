# Master Verification & Playtest Checklist — *True Blood Dovahkiin* (`v1.3.0`)

> **Baseline Verification Status (`v1.3.0`):**
> - Clean-room ESL/SEQ/WAV verification (`scripts/Build-TrueBloodEsl.py --verify-only`): **Passed** (`ESL=YES (0x00000201)`, `FormVer=44`, `SEQ=8 bytes quests=0x01000820,0x01000824`)
> - Standalone C++23 CTest (`ctest --preset standalone`): **10/10 passed** (zero warnings under `/W4 /WX`)
> - Multi-Runtime SKSE Release CTest (`ctest --preset release`): **10/10 passed** (zero warnings under `/W4 /WX`, DLL staged)
> - Release Package (`Package-Release.ps1 -Version 1.3.0 -SkipBuild`): **Generated** (`TrueBloodDovahkiin-v1.3.0-SE-AE-VR.zip` + `SHA256SUMS.txt`)
> - Open Live Field Gates: **SSEEdit *Check for Errors*** (Section 2) and **Live `SkyrimSE.exe` + `TrueGaze.dll` Playtest** (Section 4)

Use this checklist to validate all automated gates, binary plugin integrity, installer safety, and live in-game behavior (mapped to the audit findings `CRIT-*`, `SEC-*`, `ARCH-*`, `DOC-*`, `NOV-*`).

---

## 1. Automated Build, Unit & Packaging Gates *(Verified Locally — Re-run Before Any Tag/Commit)*

- [x] **Clean-Room ESL/SEQ/WAV Build & Semantic Verification (`CRIT-09`, `NOV-01`)**
  - Run: `python scripts/Build-TrueBloodEsl.py --verify-only`
  - Pass criteria: Exits `0`; confirms `ESL=YES (0x00000201)`, `FormVer=44`, `Skyrim.esm` only, zero `VMAD`, `MGEF` flags `0x04000A06`, `TBD_NPC_CandScout` `TPLT=0x000A2C8E` (Lydia/Nord), all `PACK` `Bool` `CNAM` in `{0x00, 0x01}`, `TBD_DB` (`0x01000824`) 8 topics + `36` `.wav`s, and `SEQ` `0x01000820,0x01000824`.
- [x] **Standalone Pure C++23 Core Build & CTest (`ARCH-01`, `SEC-02`, `SEC-03`)**
  - Run: `cmake --build --preset standalone --config Release; ctest --preset standalone --output-on-failure`
  - Pass criteria: `0` warnings under `/W4 /WX`; `10/10` suites pass (`CampaignDirectorTests`, `PartyRosterTests`, `MortalityAndIntelTests`, `DungeonMasterSimTests`, `SeamHysteresisSoakTests`, `WatchtowerAndHooksTests`, `MortalityLineageAndRivalsTests`, `ClimaxAndAftermathTests`, `SaveAdoptionAndUninstallTests`, `CoSaveAndConfigHardeningTests`).
- [x] **Full Multi-Runtime SKSE DLL Build & CTest (`ARCH-02`)**
  - Run: `cmake --build --preset release --config Release; ctest --preset release --output-on-failure`
  - Pass criteria: `TrueBloodDovahkiin.dll` compiles cleanly under `/W4 /WX`, stages into [skyrim/Data/SKSE/Plugins/](../skyrim/Data/SKSE/Plugins/), and `10/10` tests pass.
- [x] **Release Archive & SHA-256 Parity (`ARCH-02`)**
  - Run: `.\scripts\Package-Release.ps1 -Version 1.3.0 -SkipBuild`
  - Pass criteria: `dist/TrueBloodDovahkiin-v1.3.0-SE-AE-VR.zip` created; hashes in `dist/SHA256SUMS.txt` match staged DLL and ESL.
- [ ] **GitHub Actions CI Green (`ARCH-02`)**
  - Verify both `standalone-and-esl` and `skse-plugin-build` jobs in [.github/workflows/ci.yml](../.github/workflows/ci.yml) pass on push/PR.

---

## 2. Binary Plugin Validation in SSEEdit / xEdit *(Open Field Gate)*

- [ ] **Load `TrueBloodDovahkiin.esl` + `Skyrim.esm` in SSEEdit and run *Check for Errors***
  - Pass criteria: **0 errors, 0 warnings** across all 9 GRUPs (`FACT`, `MGEF`, `SPEL`, `BOOK`, `NPC_`, `DIAL`, `QUST`, `PACK`, `DLBR`).
- [ ] **Inspect `MGEF` `0x01000830` & `0x01000831` (`CRIT-09`)**
  - Pass criteria: Flags show `Recover | Detrimental | No Duration | No Area | Painless` — **no** `Gory Visuals`.
- [ ] **Inspect `NPC_` `0x01000813` (`TBD_NPC_CandScout`, *Svenja Trail-Eye*) (`CRIT-09`)**
  - Pass criteria: `RNAM = NordRace`, `TPLT = Lydia (0x000A2C8E)` with `Use Traits` — spawns as a Nord female (distinct from Dark Elf *Astrid Swift-String*).
- [ ] **Inspect `PACK` `0x01000804`–`0x01000807` (`NOV-01`)**
  - Pass criteria: All `PKDT`/`PSDT`/`PKCU`/`PLDT`/`PTDA` fields parse cleanly with valid template refs and canonical boolean values (`0`/`1`).

---

## 3. Installer, Uninstaller & Config Safety Tests

- [ ] **Preflight & Clean Install (`TrueBloodManager.bat`)**
  - Run Option `[4]` Preflight, then `[2]` Clean Install.
  - Pass criteria: Auto-backup created under `backups\`, all 18 files deployed & SHA-256 verified, `*TrueBloodDovahkiin.esl` added to `plugins.txt`, no errors in `logs\TrueBloodManager.log`.
- [ ] **Uninstaller Allowlist & Reparse-Point Guard (`SEC-01`)**
  - *(On a test copy of `install_manifest.json`)*: Inject a bogus entry `"relativePath": "Skyrim.esm"` and `"relativePath": "..\\SkyrimSE.exe"`, then run Clean Uninstall.
  - Pass criteria: Both entries are logged & skipped with warning; `Skyrim.esm` and `SkyrimSE.exe` remain untouched; only TrueBlood-owned files are removed.
- [ ] **INI Overrides JSON Precedence (`CRIT-10`)**
  - In-game press `Ctrl+F8` -> `Simulation & Pacing` -> cycle `Asymmetric Level Offset` to `+12` -> `Back` -> `Save Config to INI`.
  - Quit and reload save, then run `tbdmenu` / inspect `TrueBloodDovahkiin.ini`.
  - Pass criteria: Offset remains `+12` (NOT overwritten back to `8` by `DragonbornProfile.json`).
- [ ] **Malformed INI Resilience (`SEC-03`)**
  - Temporarily set `fTickIntervalSeconds=nan` and `fWatchtowerWindowStartDays=8.0` / `fWatchtowerWindowEndDays=2.0` in `TrueBloodDovahkiin.ini` and launch.
  - Pass criteria: No crash, no `NaN` in `tbdstatus`, simulation ticks normally, window end clamped `>= start + 0.5`.

---

## 4. Live In-Game Functional & Regression Playtest (`SkyrimSE.exe` via `skse64_loader.exe`)

### 4.1 Startup, Fresh Game (`MQ101`) & Diegetic Intel
- [ ] **Clean Log Ownership:** Launch Skyrim and check `Documents\My Games\Skyrim Special Edition\SKSE\TrueBloodDovahkiin.log` — plugin loads cleanly (`v1.3.0`), zero errors, previous logs rotated (`.prev1..prev3`).
- [ ] **Helgen Cart to Cave Exit:** Complete `MQ101` through cave exit (`stage >= 900`).
  - Pass criteria: `MQ102` suppressed cleanly; *The Dovahkiin Dispatch* & *The Tracker's Ledger* added to inventory; `tbdstatus` shows `HelgenExited=YES`, `NodeIdx=1 (Riverwood)`, `Roster=0/4`.
- [ ] **Living `BookMenu` Injection (`NOV-03`):** Open both *The Dovahkiin Dispatch* and *The Tracker's Ledger* in inventory.
  - Pass criteria: Live dynamic campaign text renders cleanly (not static fallback text); zero garbled characters.
- [ ] **Innkeeper Rumor Flow (`TBD_AskDB`):** Speak to an innkeeper (e.g., Hulda / Orgnar) -> `"Any word on the Nord Dragonborn?"`.
  - Pass criteria: Subtitle holds cleanly (~5.5s via timing WAV), 2 staggered HUD beats appear `2.4s` apart (non-modal default), and full rumor is logged in `tbdledger`. Toggle `Modal Rumor Box: ON` in `Ctrl+F8` and verify modal popup works too.

### 4.2 Simulation Seam, Interior Isolation & Reload Scaling
- [ ] **Cross-Cell Distance Isolation (`CRIT-08`):** Run `tbdspawn` (Hrolfrik in exterior or another interior), enter an unrelated interior (e.g., Breezehome or Bannered Mare), wait 5s, run `tbdai`.
  - Pass criteria: `Tier=Macro` and `dist=50000` (does **NOT** falsely flip to `Micro` across unrelated interior cells).
- [ ] **Approach Hysteresis Seam (`NOV-02`):** Run `tbdgoto` to teleport near Hrolfrik, walk away past `6000u` out of LoS, and return inside `4500u`.
  - Pass criteria: `tbdai` shows stepwise transitions (`M->S -> S->u` and `u->S -> S->M`) with no pop-in teleport while in LoS.
- [ ] **Reload Stat-Inflation Regression (`CRIT-04`):** Note Hrolfrik's exact Health/Stamina/Magicka via console (`getav health` with Hrolfrik selected). Save game, quit to desktop, reload save, level player +1 (or trigger `tbdadvance 24`), re-check Hrolfrik's `getav health`.
  - Pass criteria: Health increases by **only** the incremental level delta (`+12` per new level), **not** re-adding the full `(level - 11) * 12` stack.

### 4.3 Western Watchtower, Dragon Souls & Word Walls
- [ ] **Watchtower Battle (`tbdwatchtower` or natural Day 2–4):** Trigger Western Watchtower, land a hit on Mirmulnir alongside Hrolfrik, slay Mirmulnir.
  - Pass criteria: Whiterun gate unlocks; `BattleWitnessed=YES`; soul absorption VFX plays onto Hrolfrik (player stays at `0` Dragon Souls); Greybeard thunder sounds; `Roster` unlocks `2/4`; `tbdstatus` shows `Gate=Open | CW=Ready | Watchtower=Done`.
- [ ] **Word Wall & HUD Hook Stability (`CRIT-02`):** Approach any Word Wall (e.g., Bleak Falls Barrow) with HUD mods active (e.g., SkyHUD/TrueHUD if installed).
  - Pass criteria: Zero CTD on HUD `kUpdate`; player does **not** learn the Word; HUD notifies `"Word Wall charted in Tracker's Ledger"`; `tbdreport` grants Worthiness.
- [ ] **Unclaimed Dragon Corpse:** Slay a dragon far from Hrolfrik (`> 4096u` or different worldspace/cell).
  - Pass criteria: Player gains `0` souls; corpse logged as unclaimed in `tbdledger`; `tbdreport` grants Hrolfrik the soul and awards player Worthiness.

### 4.4 `0 -> 4` Shield-Company, Friendly Fire & Tactical Orders
- [ ] **Healer Friendly-Fire Regression (`CRIT-05`):** Join the company (`tbdapply healer`), then cast *Healing Hands* / *Heal Other* / *Courage* on Hrolfrik and companions **5+ times**.
  - Pass criteria: **0** friendly-fire strikes (`tbdroster` shows `FF=0`), **no** Worthiness loss, **no** expulsion.
- [ ] **Hostile Friendly-Fire Expulsion & Re-Join (`CRIT-05`, `CRIT-11`):** Strike Hrolfrik with a weapon `iFriendlyFireGraceHits + 1` times.
  - Pass criteria: Player is expelled, removed from `TBD_CompanyFaction`, and `FF` resets to `0` so re-joining (`tbdapply`) restores the full grace buffer.
- [ ] **Full 4-Rival Roster & Worthiness Slot-Challenge (`CRIT-09`, `CRIT-11`):** Advance to Act 2/3 (`tbdclimax 9`), run `tbdrecruit` 4 times to hire Torbjorn, Astrid, Bror, and **Svenja Trail-Eye** (confirm Svenja is a Nord female, not a Dark Elf). Then build Worthiness (`+25` over weakest) and run `tbdapply vanguard`.
  - Pass criteria: Weakest NPC steps aside, is **removed from `TBD_CompanyFaction`**, clears `LinkedRef`, and switches to `SandboxCurrent` (stops following Hrolfrik — no phantom 5th follower).
- [ ] **Tactical Orders (`G` Hotkey & `tbdorder`) (`ARCH-03`):** Press `G` to cycle `follow -> hold -> flank -> rally` and run `tbdorder flank`.
  - Pass criteria: HUD confirms each order; `"flank"` spreads companions (`SandboxCurrent`) instead of stacking them directly on Hrolfrik's exact coordinates; doorway anti-blocking nudges allies smoothly in tight interiors.
- [ ] **Combat Hot-Path & Burst-Fall Stability (`CRIT-07`):** Engage Hrolfrik against a dragon using continuous flame breath and drop him near `0 HP` (`tbdfallback` or live combat).
  - Pass criteria: Zero frame-stutter during flame breath; `timesFallen` / Alduin Threat increments **once** per fall (not multiple times in a burst); `HeroicRetreat` enters `WoundedConvalescing`.

### 4.5 Dungeon Aftermath Regression (`CRIT-01`)
- [ ] **Cleared Barrow / Ustengrav / Ratway Vaults Entry:** Advance past Bleak Falls Barrow (`barrow_cleared`), Ustengrav (`ustengrav_horn`), and Riften Ratway (`esbern_vault`), then physically walk into:
  1. **Bleak Falls Barrow** (`0x000133C6`)
  2. **The Ragged Flagon / Riften Ratway** (non-vaults cell)
  3. **The Ratway Vaults** (`0x00043B32`)
  - Pass criteria:
    - Entering Bleak Falls Barrow does **NOT** activate the entrance/exit load door (zero instant eject/bounce loop).
    - Stone Word Wall architecture remains visible (not vanished into a hole).
    - Entering The Ragged Flagon does **NOT** trigger `esbern_vault` aftermath or unlock Thieves Guild doors.
    - Entering Ratway Vaults applies aftermath cleanly; `tbdaftermath` records the cell ID once (idempotent on re-entry).

### 4.6 Mortality, Bleedout, Lineage & Dual Climax
- [ ] **Bleedout Rescue & Painless Trauma (`CRIT-09`):** Take lethal damage near Hrolfrik or a personal vanilla follower (or test `tbdbleedout` -> wait for rescue / `tbdrescue`).
  - Pass criteria: Player drops to `1 HP` in bleedout, invulnerable during timer; rescue applies *Battlefield Trauma* (`-25 HP/Stamina`) with **no** gory/pain-stagger glitch; heals cleanly after 1.5 in-game days.
- [ ] **Lineage Mode Soft-Reset (`ARCH-05`, `DOC-03`):** Switch `Ctrl+F8 -> Mortality: Lineage`, trigger `tbdlineage` (or let bleedout expire).
  - Pass criteria: Fallen Remains chest spawns with non-quest gear; **Dispatch & Ledger books stay in player inventory**; vitals restored (and Survival Mode hunger/exhaustion/cold globals zeroed); `GameDaysPassed` advances `+3.5` days; teleported to Riverwood; `RaceSexMenu` opens; Hall of the Fallen logs the fallen character in `tbdledger`.
- [ ] **Earned Passage to Skuldafn (`CRIT-03`):** Qualify as Lieutenant / `85+` Worthiness, advance to `DragonsreachTrap` (`tbdclimax 12`), then board via `Ctrl+F8 -> Board Odahviing` or `tbdskuldafn`.
  - Pass criteria: Player cleanly loads into `Skuldafn01` via `CenterOnCell`, and Hrolfrik + active companions arrive beside you.
- [ ] **The Legend Ending Transit (`CRIT-03`):** While sworn in roster at `Skuldafn` (Node 13), enter lethal bleedout and let the timer expire.
  - Pass criteria: Ghost shader applies, player cleanly loads into **`Sovngarde01`** (no `MagicWard` `nullptr` fallback), Hrolfrik moves beside you, and *The Dovahkiin Dispatch* updates to Victory Special Edition (`Legend Ending`).

### 4.7 Mid-Save Adoption, Cross-Save Isolation & Clean Uninstall
- [ ] **Mid-Save Adoption (`Pre-Watchtower`, `Mid-Campaign`, `MQ304`, `Post-Alduin`) (`SEC-05`, `ARCH-05`):**
  - Load a save with `MQ104`+ completed and `>= 2` banked Dragon Souls (`bPreserveExistingPlayerShoutsOnMidSave=true`). Accept adoption in the prompt. Slay a wild dragon.
  - Pass criteria: Pre-existing banked Dragon Souls are **preserved** (only the newly gained soul is subtracted), and `MQ201`–`MQ306` HUD banners stay suppressed.
  - Load a save with `MQ304` done / `MQ305` incomplete: verify preview places Hrolfrik at `Skuldafn` (Node 13), not instant Sovngarde victory.
- [ ] **Cross-Save Reload Stress (`CRIT-06`):** During active combat (bleedout or dragon fight), immediately Quick-Load an older save 3 times in a row.
  - Pass criteria: Zero CTD, zero leaked FormIDs or HUD notifications from the abandoned save (`_sessionEpoch` cancels stale tasks).
- [ ] **Two-Stage Clean Uninstall (`tbduninstall`):** Run `Ctrl+F8 -> Prepare Clean Uninstall` (or `tbduninstall`), save game, exit Skyrim, run `TrueBloodManager.bat` -> `[3] Clean Uninstall`, reload that save in vanilla Skyrim.
  - Pass criteria: Custom books/faction/trauma removed, spawned Dragonborn, companions, camps, and sighting markers deleted, silenced Word Walls re-enabled, vanilla Main Quest resumed at the matching milestone, zero Papyrus errors.

### 4.8 Agency, Survival Camping, Map Pin, Autosaves & Rewards (`Wave A + B`)
- [ ] **Bleak Falls / `MS13` Suppression & Watchtower Soul Redirection:** Exit Helgen and speak with Lucan in Riverwood -> confirm `MS13` stays suppressed; slay Mirmulnir beside Hrolfrik -> confirm Hrolfrik absorbs the soul (`kDragonSouls == 0` on player) and loots Mirmulnir after victory.
- [ ] **Hrolfrik Dialogue (`TBD_DB`) & Permanent Appearance Builder (`tbdsculpt`):** Speak with Hrolfrik (`TBD_DBHello` + 7 branches), sculpt & save via `tbdsculpt` -> `tbdsaveappearance` -> reload verify look persists (`DragonbornAppearance.json`).
- [ ] **Fly-on-the-Wall Routine & Survival Camp-Making (`tbdwatch`):** Watch Hrolfrik outdoors at night (`22:00–06:00`) -> real Campfire + Bedroll pitch in-world and pack up at dawn; carry a Torch (`0x0001D4EC`) in snowy holds (`Winterhold`/`Eastmarch`/`Pale`).
- [ ] **Diegetic Map Pin, Milestone Autosaves & Follower Rewards (`tbdrewards`):** Request a Tavern Rumor or read a fresh Dispatch -> visible-only `MapMarker` updates without fast-travel; survive `3d`/`7d`/`14d` in a roster slot & clear Watchtower -> verify tiered gifts & `TrueBlood_<Milestone>` autosave creation.

### 4.9 Optional Integrations & Platform Checks
- [ ] **`SkyrimTrueGaze` Co-Execution (`SEC-04`, `NOV-07`):** Launch with `TrueGaze.dll` (`v1.x` or `v2.x`) loaded.
  - Pass criteria: `tbdstatus` reports `TrueGaze=v1.x.x`/`v2.x.x`; log confirms detection & HCEP status; holding mutual eye contact with Hrolfrik for `>= 2.5s` in `Micro` awards `+5 Worthiness` once per milestone; both plugins chain `PlayerCharacter::Update` (`0x0AD`) without crash.
- [ ] **Skyrim VR Smoke Check (`ARCH-04`):** *(If testing on `SkyrimVR.exe`)* Verify *SKSEVR* + *VR Address Library* + *Skyrim VR ESL Support* are installed, plugin hooks `0x106`/`0x0AF`, and `.esl` forms resolve cleanly.
