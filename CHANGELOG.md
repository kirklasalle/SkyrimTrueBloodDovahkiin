# Changelog

# Changelog

## [1.3.0] - 2026-12-14 (Playtest Wave A+B, Engine Hardening & Survival Companion Release)
### Added
- **Bulletproof Watchtower, Soul Redirection & Bleak Falls Suppression (`CRIT-R01`, `CRIT-R02`):** Added `MQKillDragonFaction` / `MQNoDragonAbsorb` guards, proper `RE::BGSReferenceEffect` -> `artObject` unpacking (`WarmDragonAbsorbAssets`), frame-delta scheduled corpse loot & `SetCriticalStage(3 -> 4)` (replacing detached `std::thread`s cleanly), `ScrubPlayerDragonSoulEffects()`, `0.35d` post-Watchtower Torbjorn grace delay, and Riverwood `MS13` (*The Golden Claw*, `0x00039645`) + `MQ102`/`MQ103` suppression.
- **Permanent Appearance Builder & Interactive `TBD_DB` Dialogue (`CRIT-R04`, `CRIT-R07`):** Added mutex-guarded `AppearanceManager` (`tbdsculpt`, `tbdsaveappearance`, `tbdresetappearance`, `DragonbornAppearance.json`, `std::isfinite` validation, player `fullName` restore, `VTCK 0x00013ADA` voice preservation), `TBD_DB` (`0x01000824`) with HELLO + 7 player topics (`0x000826`–`0x000840`), `8`-byte `.seq`, `24` `.wav` timing files, restored *Astrid Swift-String* (`TBD_NPC_CandRanged`) to Dark Elf / `Jenassa`, and moved default `ConfigPanel` hotkey to **`Ctrl+F8`** (`TrueGazeBridge` updated to `getTelemetrySize() >= sizeof(TrueGazeTelemetry)` across ABI v1/v2).
- **Autonomous Agency, Survival Camping, Map Pin, Autosaves & Follower Rewards (`CRIT-R03`, `CRIT-R05`, `CRIT-R06`, `SEC-R01`):** Added `DragonbornAgency` (chest/corpse/allowlisted-MQ-item looting protecting guild/sidequest objects & `LocTypePlayerHouse`, Septim spending, 4-follower sidequest voting, 24h Fly-on-the-Wall routines, `10` Premier Sidequests, Guild/Civil War/Council prep), outdoor Campfire + Bedroll pitching/pack-up & snowy-hold Torch warmth, Lineage Survival Mode global resets, combat-gated task-deferred milestone autosaves & Dragonborn-only perimeter notices, cell-aware (`MoveTo`) visible-only Last-Known-Sighting `MapMarker` synced across loads, follower service-day (`3d`/`7d`/`14d`), major plot artifact, & need-based gift rewards (`tbdrewards`), and `Manage-TrueBlood.ps1` `DragonbornAppearance.json` Clean Install preservation, persisted in **Co-Save v10** (`35` `tbd*` commands).
- **Vertical Paginated `Ctrl+F8` Menu, `Esc`/`Tab` Dismiss & `Hrolfrik -> Appearance` Studio:** Split overflowing 9–12 button `MessageBoxMenu` screens into compact 2–6 short-button vertical/cancellable pages with instant `Esc` / `Ctrl+F8` dismissal, `Tab` back navigation, deferred `Console`/`RaceSexMenu` switching in `BeginSculptSession()`, and a dedicated top-level `Hrolfrik -> Appearance` page (`Sculpt (RaceMenu)` / `Copy My Look` / `Reset Default`).

## [1.2.0] - 2026-12-12 (Principal-Engineer Hardening, Full 0->4 Economy & TrueGaze Cooperation)
### Added
- **True Real-Time Heartbeat (`CRIT-01` Fix):** Added non-clobbering `PlayerCharacter::Update(float)` VTable hook (`0x0AD` SE/AE, `0x0AF` VR) driving `RuntimeDriver::OnRealTimeFrameDelta`, updating Bleedout countdowns, ally rescue polling, doorway anti-blocking, and Macro↔Micro seam transitions continuously without requiring menu close events.
- **Main-Thread Task Deferral & Lock-Free Combat Hot Path (`CRIT-02`, `ARCH-01`):** Deferred all `HandleHealthDamage`, `TESDeathEvent`, `TESHitEvent`, and `TESCellFullyLoadedEvent` mutations safely via `SKSE::GetTaskInterface()->AddTask(...)`, and made `SnapshotPlayerHealthState()` lock-free (`std::atomic<uint8_t>`).
- **4th Scout Rival + Slot-Challenge Economy (`ARCH-03`, `DOC-06`):** Added `"Svenja Trail-Eye"` (`TBD_NPC_CandScout`, `0x01000813`) to `Build-TrueBloodEsl.py` and `PartyRosterManager`, plus full-roster worthiness slot-challenge replacement (`TryRecruitPlayer` with `+25` Trust margin).
- **Zero-Link `SkyrimTrueGaze` Cooperation (`NOV-07`):** Added `TrueGazeBridge` dynamically resolving `TrueGaze.dll` at `kDataLoaded` to drive Hrolfrik cognitive gaze overrides (`Spirit`/`Think`/`Heart`), award `+5 Worthiness` for sustained mutual eye contact, and prioritize rescue during Bleedout.
- **Full `JsonLite` Config & Graph Parity (`ARCH-02`, `DOC-05`):** Replaced hand-rolled substring JSON scanning with bounded RFC-8259 `JsonLite.hpp`, honoring `actLevelFloors`, `actLevelCeilings`, `temperament`, `telemetryThresholds`, `minimumWorthinessScore`, `worldPos`, `landmarkMarkerFormId`, `recommendedParty`, and `aftermathKey`.
- **Staggered 2-Beat Readable HUD Rumors & Squad Orders:** Kept `bUseModalRumorDialog=false` as an optional accessibility toggle while staggering crisp two-beat HUD rumor lines (`2.4s` spacing) + automatic Tracker's Ledger archiving, plus `tbdorder <follow|hold|flank|rally>` (`G` hotkey) and wired `ApplyAsymmetricLevel`, `ApplyCompanyAntiBlockingNudge`, and Shout cone-safety evaluation (`CRIT-03`).
- **Pre-GitHub Security, CI & Hardening Suite (`SEC-01`–`SEC-05`, `CRIT-01`–`CRIT-11`, `ARCH-01`–`ARCH-05`):**
  - Co-Save v7 (`'TBDV'`) adds `appliedScaledLevel` persistence to prevent save/reload stat stacking, transactional staging decode, `NaN`/enum/bounds sanitization, and backward-compatible v1–v7 upgrading (`10/10` CTest suites passing).
  - Hardened climax transit via safe `CenterOnCell("Skuldafn01")` / `CenterOnCell("Sovngarde01")` + epoch-guarded companion moves (removing invalid reference FormIDs), `skyrim_cast<RE::HUDData*>` Word Wall null-check, `_sessionEpoch` deferred task cancellation across quick-loads, `AreActorsInSameSpace` cell isolation, and lock-free `HandleHealthDamage` atomic accumulators + `TryBeginDragonbornFall()`.
  - Hardened ESL generation (`MGEF` `0x04000A06` `kPainless`, Nord Lydia `TPLT` `0x000A2C8E` for Svenja, canonical `0x00`/`0x01` Bool `CNAM` on `PACK`), allowlist + reparse-point guards in `Manage-TrueBlood.ps1`, pinned `TrueGaze.dll` C ABI v1 validation, `INI`-over-`JSON` config precedence, and dual-job GitHub Actions CI (`standalone-and-esl` + `skse-plugin-build`).
  - Added comprehensive illustrated [Player Guide](docs/PLAYER_GUIDE.md), [Developer Guide](docs/DEVELOPER_GUIDE.md), [Master Test Checklist](docs/TEST_CHECKLIST.md), 3 new Nordic paintings, and 4 new dark-theme technical SVG diagrams.

## [1.1.2] - 2026-12-12 (Hotfix — Concise Full-Size Gameplay HUD Notifications)
### Changed
- **Normal-Sized Gameplay HUD Notifications (`bUseModalRumorDialog=false` Default):** Replaced the pausing Tavern Rumor popup modal with two concise (`<= 52` char) normal-sized Skyrim gameplay notifications (`DiegeticIntel::FormatConciseRumorHudLines`), while still writing the full detailed rumor to *The Tracker's Ledger* and `TrueBloodDovahkiin.log`.
- Tightened all in-game `ShowHUDMessage` strings (`PlayGreybeardThunder`, `HudAndWordWallHook`, `AiMasteryBridge`) so Skyrim renders them at normal gameplay font size instead of shrinking long banners.

## [1.1.1] - 2026-12-12 (Hotfix — Live Playtest Fixes, Equitable Mid-Save Prompt & Trace Logging)
### Fixed
- **Critical `TESQuest::IsRunning()` Fix on Mid-Save Adoption:** Bypassed CommonLibSSE-NG's `TESQuest::IsRunning()` bug (which returned `true` for unstarted stage-0 quests like `MQ306`) using `IsEnabled() && !IsStopped() && !IsStopping()`, and tightened `PostAlduinEpilogue` detection so early 2-town saves adopt cleanly at Riverwood with 14/14 quests ahead.
- **Readable Modal Tavern Rumors (`kTopicEnd` + `bUseModalRumorDialog=true`):** Innkeeper rumors now open in a centered, large-text `RE::MessageBoxMenu` after the voice greeting finishes, with geographically natural Hold phrasing (`"spotted in Whiterun Hold near Riverwood"`).
- **Transparent Existing-Save Adoption Dialog & Watchtower Window Anchor:** First load of an existing post-Helgen save previews MQ milestones completed vs. remaining quests (`MidSaveAdoptPrompt`) before mutating quests, and anchors Pre-Watchtower adoption to `currentDay` so older exploration saves preserve the Day +2..+4 Watchtower window.
- **Resting Sandbox Package:** Hrolfrik uses `TBD_Pack_SandboxCurrent1024` during `RestingAtHold` instead of standing static.
- **3-Session SKSE Log Rotation + Installer Trace Logging:** Rotates `TrueBloodDovahkiin.log` across `.prev1..prev3.log`, logs vanilla MQ snapshot traces, and adds persistent `logs\TrueBloodManager.log`, `install_trace.log`, and menu `[7] View Recent Trace Logs` in [TrueBloodManager.bat](TrueBloodManager.bat).

## [1.1.0] - 2026-12-12 (Phases 6 & 7 — Any-Save Adoption, Safe Teardown & Managed Installer)
### Added
- **Drop-In Mid-Save Adoption (`SaveStateReconciler`):** Automatically inspects `MQ101`–`MQ306` on first load of any existing `.ess` save and cleanly adopts Pre-Watchtower saves, Mid-Campaign saves (torch-passing remaining quests to Hrolfrik with Veteran Worthiness & preserved existing Shouts), or Post-Alduin saves (interactive `MessageBoxMenu` Epilogue prompt).
- **Master `bEnabled` Guards & Two-Stage Graceful Teardown (`tbduninstall` / `F10`):** Fixed disable guards across `HudAndWordWallHook` and `VanillaWorldBridge`, added Co-Save v6 vanilla MQ baseline snapshots + silenced Word Wall tracking, and added in-game Clean Uninstall teardown restoring vanilla Main Quest ownership, removing custom books/factions/spells, purging spawned NPCs, and re-enabling silenced Word Walls.
- **Managed Menu Launcher & Clean Installer ([TrueBloodManager.bat](TrueBloodManager.bat) + `scripts/Manage-TrueBlood.ps1`):** Full preflight diagnostics (version/SKSE64/Address Library parity, process-lock check, SHA-256 verification), automatic timestamped `Saves/` + `plugins.txt` backups, manifest-tracked Clean Install / Clean Uninstall, and one-click `skse64_loader.exe` play.
- **New Automated Test Suite:** `SaveAdoptionAndUninstallTests` (**9/9 CTest suites passing**).

## [1.0.0] - 2026-12-12 (Phase 5 — Public Release)
### Added
- **Full 15-Node Climax (`Skuldafn` & `Sovngarde`):** Implemented `ClimaxOutcome` (`StandaloneVictory`, `EarnedPassage`, `LegendEnding`), Odahviing passage gating (`Lieutenant` / `85+` Worthiness), Sahloknir Kynesgrove soul progression, `ExecuteLegendEndingVisuals` spectral Sovngarde awakening, `Victory Special Edition` *Dovahkiin Dispatch* & celebratory tavern rumors, and `CampaignGraph.json` timing overrides.
- **Persistent Dungeon Aftermath (`DungeonAftermathRegistry` & `DungeonAftermathApplier`):** Subscribes to `TESCellFullyLoadedEvent` to unlock puzzle/claw doors, disarm traps, deterministically cull cleared dungeon Draugr (~80%), silence spent Word Walls, and mark locations cleared across `Bleak Falls Barrow`, `Ustengrav`, `Kynesgrove`, `Riften Ratway`, `Karthspire / Sky Haven`, and `Skuldafn`.
- **Native In-Game Configuration Panel (`ConfigPanel`):** Zero-Papyrus, zero-SkyUI SE/AE/VR interactive modal UI opened via `F10` (configurable `[UI] iConfigPanelHotkey`) or `tbdmenu`, with live rule toggles and direct INI saving (`RuntimeConfig::SaveToIni`).
- **Co-Save v5, Diagnostics & Release Packaging:** Persists `climaxOutcome`, `earnedSkuldafnPassage`, `legendEndingTriggered`, `sovngardeVictoryDay`, and `appliedAftermathCellIds`; adds `tbdmenu`, `tbdaftermath`, `tbdskuldafn`, and `tbdclimax`; adds `ClimaxAndAftermathTests` (8/8 test suites); adds MO2/Vortex FOMOD installer (`fomod/`) and `scripts/Package-Release.ps1` producing `dist/TrueBloodDovahkiin-v1.0.0-SE-AE-VR.zip` + `SHA256SUMS.txt`.

## [0.4.0] - 2026-12-12 (Phase 4)
### Added
- `CombatMortalityHook` (`Actor::HandleHealthDamage` vtable hooks on `PlayerCharacter` and `Character`) enabling live mortal Follower Bleedout interception, Dragonborn combat telemetry capture, and live Heroic Retreat / Hardcore Alduin Escalation triggers.
- Battlefield Trauma ability (`TBD_MGEF_BleedoutTraumaHP/ST` + `TBD_Spell_BleedoutTrauma` in `TrueBloodDovahkiin.esl`) applied on bleedout rescue and cleared automatically upon recovery.
- Full `Lineage Mode` in-save reset (`PersonalChestSmall` Fallen Memorial chest storing non-quest gear, `GameDaysPassed` advance, Riverwood relocation, and `RaceSex Menu` launch).
- Autonomous `0 → 4` NPC rival recruitment (`Torbjorn Iron-Shield`, `Astrid Swift-String`, `Bror Dawn-Keeper`) bound to `TBD_CompanyFaction` + `TBD_Pack_FollowLeader`, permanent companion death handling, and Co-Save v4 persistence of fallen rivals.
- Bleedout rescue recognition for the Dragonborn, company companions, AND the player's own personal vanilla follower (`CurrentFollowerFaction`, read-only — zero interference with vanilla followers).
- New console commands (`tbdapply`, `tbdrecruit`, `tbdbleedout`, `tbdrescue`, `tbdlineage`) and `MortalityLineageAndRivalsTests`.

## [0.3.0] - 2026-12-12 (Phase 3)
### Added
- Live Western Watchtower vertical slice (`TriggerWatchtowerLive`, `SpawnOrLocateMirmulnir`, `TESHitEvent` battle-witnessed detection, and `OnMirmulnirSlain`).
- `VanillaWorldBridge` world-state synchronization: stops/disables `MQ102..MQKillDragon` and `DialogueWhiterunGuardGateStop`, enables `DragonsReturned`, unlocks Civil War `CW03` without player MQ pollution, and plays Greybeard sky-thunder audio.
- `HudAndWordWallHook` (`HUDNotifications::ProcessMessage` vtable hook) suppressing mortal player Word Wall learning (`kKnown` cleared), zeroing `kDragonSouls`, swallowing vanilla MQ HUD banners, and logging Word Wall scouting leads.
- Live Dragon Soul redirection (`DragonPowerAbsorbFXS` shader + `NPCDragonDeathSequenceExplosionSD` on the Nord Dragonborn when nearby; intact Unclaimed Dragon Corpses when absent).
- Innkeeper rumor dialogue (`TBD_Rumor` / `TBD_AskDB` on `JobInnkeeperFaction`) + `TrueBloodDovahkiin.seq` + 12 clean-room timing `.wav` files, plus `TESTopicInfoEvent` live Hold rumor generation.
- Co-Save v3 (`mirmulnirRefFormId`, `wordsSuppressedCount`, `soulsRedirectedCount`), new console commands (`tbdwatchtower`, `tbdwordwall`, `tbdreport`, `tbdrumors`), and `WatchtowerAndHooksTests`.

## [0.2.0] - 2026-12-11 (Phase 2)
### Added
- Clean-room Python binary plugin builder ([Build-TrueBloodEsl.py](scripts/Build-TrueBloodEsl.py)) generating verified `skyrim/Data/TrueBloodDovahkiin.esl` (`0x00000201` ESL-flagged master, zero vanilla edits, zero Papyrus, `TPLT` FaceGen traits).
- `SimulationSeamController` (`src/Core/SimulationSeam.*`) enforcing the 1500-unit (`4500..6000`) Macro/SeamHandoff/Micro hysteresis state machine and `PackageIntent` selection.
- `PluginForms` (`src/Engine/PluginForms.*`) resolving `.esl` records, Skyrim Shouts, Armor outfits, and verified Tamriel Landmark MapMarkers across all 15 campaign nodes.
- Physical Nord Dragonborn spawning (`EnsureDragonbornActor`), native `LinkedRef` + `SetRunOncePackage` AI handoff, starter book delivery, and live Scaleform `BookMenu` text injection for *The Dovahkiin Dispatch* and *The Tracker's Ledger*.
- SKSE Co-Save v2 persistence of `dragonbornRefFormId` with automatic `ResolveFormID` load-order remapping.
- New diagnostic console commands: `tbdspawn`, `tbdgoto`, `tbdgivebooks`, plus `LinkedRef` & seam transition counters in `tbdai`.
- `SeamHysteresisSoakTests` verifying 10,000-frame seam jitter stability and BookMenu ASCII safety.

## [0.1.0] - 2026-12-11
### Added
- Initialized repository with `CommonLibSSE-NG` (`v7.5.4`) and C++23 dual-mode CMake build (`standalone` + full SE/AE/VR SKSE plugin).
- Authored full Software Engineering & Game Design documentation suite (`README.md`, `PRD.md`, `ARCHITECTURE.md`, `SKYRIM_AI_MASTERY.md`, `WORLD_AND_CAMPAIGN_SPEC.md`, `WALKTHROUGH_BEGINNERS_GUIDE.md`, `ROADMAP.md`).
- Implemented pure C++23 `TrueBloodCore` Dungeon Master engine:
  - `WorldClock` & Dual-Pacing (`Elastic` vs. `Strict`)
  - `CampaignDirector` (15-node Main Quest graph, Day 2–4 Watchtower prospect, rapid post-Watchtower Shout/armor ascent, Asymmetric Hero Scaling, Heroic Retreat, Hardcore Alduin Escalation)
  - `PartyRosterManager` (organic `0 → 4` telemetry-driven expansion, Worthiness scoring, Standing ranks, friendly-fire tolerance, companion mortality vacancies)
  - `MortalityController` (Two-stage Bleedout, `Standard` vs. `Lineage` reset + Hall of the Fallen)
  - `DiegeticIntel` (dynamic *Dovahkiin Dispatch* broadsheet, Hold tavern rumors, Tracker's Ledger, unclaimed dragon corpses, Word Wall scouting)
  - `CoSaveCodec` (bounds-checked versioned binary persistence)
- Implemented SKSE engine integration (`SkseCoSave`, `AiMasteryBridge`, `VanillaWorldBridge`, `RuntimeDriver`, `ConsoleCommands`, `Main.cpp`).
- Added comprehensive unit and full-campaign simulation tests in `tests/`.
