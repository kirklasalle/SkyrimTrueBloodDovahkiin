# Development Roadmap — *True Blood Dovahkiin*

## Phase 0 — Architecture, Documentation & Toolchain Foundation *(Completed)*
- [x] Git + `CommonLibSSE-NG v7.5.4` + CMakePresets + `vcpkg.json` manifest
- [x] Complete Software Engineering & Game Design documentation (`PRD`, `ARCHITECTURE`, `SKYRIM_AI_MASTERY`, `WORLD_AND_CAMPAIGN_SPEC`, `WALKTHROUGH_BEGINNERS_GUIDE`)
- [x] Dual-target build (`standalone` pure C++23 tests + full `TrueBloodDovahkiin.dll` SKSE plugin)

## Phase 1 — Core DM Simulation & Skyrim AI Diagnostic Harness *(Completed)*
- [x] SDK-free `TrueBloodCore`: `WorldClock`, `CampaignDirector`, `PartyRosterManager`, `MortalityController`, `DiegeticIntel`, `CoSaveCodec`, `DungeonMaster`
- [x] `VanillaWorldBridge` (`MQ101` exit, hit/combat/death event sinks)
- [x] `AiMasteryBridge` (live `AIProcess` / `TESPackage` / `CombatStyle` / `AIDATA` inspection, Shout cone-safety, `StuckWatchdog`)
- [x] `SkseCoSave` (`'TBDV'` binary serialization) + `ConsoleCommands` (`tbd*` diagnostic suite)
- [x] Automated unit + multi-day campaign simulation test suite

## Phase 2 — Thin `.esl` Stub & Physical Dragonborn Placement *(Completed)*
- [x] Author `TrueBloodDovahkiin.esl` via clean-room `scripts/Build-TrueBloodEsl.py` (Nord Dragonborn `TESNPC`, `TBD_CompanyFaction`, 4 native AI Package templates, *The Dovahkiin Dispatch* & *Tracker's Ledger* `BOOK`s, and 3 mortal companion candidates)
- [x] Wire live `AIProcess::SetRunOncePackage` + `LinkedRef` travel/hold/sandbox handoff across `HelgenExit → Riverwood → Whiterun → WesternWatchtower`
- [x] Implement `SimulationSeamController` 1500-unit hysteresis band (`4500..6000`), `BookMenu` live Scaleform text injection, and automated 10,000-frame seam soak tests (`SeamHysteresisSoakTests`)

## Phase 3 — Western Watchtower Vertical Slice & Soul Redirection *(Completed)*
- [x] Live `WesternWatchtower` Mirmulnir battle event (`MQ104Dragon` at `0x000DB889`), `TESHitEvent` battle-witnessed recognition, and `VanillaWorldBridge` Whiterun gate (`DialogueWhiterunGuardGateStop`) + random dragon globals (`DragonsReturned` / `MQ106TurnOffRandomDragons`) + Civil War (`CW03`) clean isolation
- [x] C++ Dragon Soul redirection (`TESDeathEvent` radius check, `DragonPowerAbsorbFXS` dual-actor shader, `DragonSoulsGained` zeroing, unclaimed corpses when absent)
- [x] C++ Word Wall & vanilla MQ HUD suppression (`HUDNotifications::ProcessMessage` vtable hook clearing `kKnown`, logging Word Wall sightings, suppressing vanilla MQ HUD banners)
- [x] Innkeeper rumor dialogue (`TBD_AskDB` / `JobInnkeeperFaction` + `TrueBloodDovahkiin.seq` + clean-room timing WAVs) & courier dispatch audio/HUD notice

## Phase 4 — `0 → 4` Follower Economy, Bleedout & Lineage Mode *(Completed)*
- [x] Lethal damage hook (`Actor::HandleHealthDamage` on Player & Character) implementing Stage 1 Follower Bleedout + `Battlefield Trauma` debuff (`TBD_Spell_BleedoutTrauma` `-25` Health/Stamina until healed)
- [x] Full `Lineage Mode` in-save reset (`PersonalChestSmall` Fallen Memorial chest preserving quest items, Hall of the Fallen entry, `GameDaysPassed` advance, Riverwood relocation, `RaceSex Menu` re-creation)
- [x] Live `0 → 4` NPC rivals recruitment (`Torbjorn`, `Astrid`, `Bror`) driven by real combat telemetry + permanent companion mortality + `TBD_CompanyFaction` friendly-fire isolation (leaving vanilla `CurrentFollowerFaction` intact for the player!)
- [x] Live Dragonborn Heroic Retreat / Hardcore Alduin Escalation execution via `CombatMortalityHook`

## Phase 5 — Full Main Quest Graph, Aftermath & Climax *(Completed)*
- [x] Complete all 15 nodes through `Skuldafn` & `Sovngarde` (`StandaloneVictory`, `EarnedPassage`, and `LegendEnding` + Victory Special Edition dispatch/rumors)
- [x] Dungeon aftermath world persistence (claw/puzzle doors unlocked, traps disarmed, Draugr culled deterministically, spent Word Walls silenced across cleared nodes)
- [x] Native in-game Configuration Panel (`ConfigPanel`, `F10` / `tbdmenu`, zero Papyrus/SkyUI), Co-Save v5, FOMOD installer, and `v1.0.0` public release packaging (`Package-Release.ps1`)

## Phase 6 — Mid-Save Adoption, Master Disable Guards & Graceful Teardown *(Completed)*
- [x] Master `bEnabled` & `uninstallPrepared` guards across `HudAndWordWallHook`, `CombatMortalityHook`, `DungeonAftermathApplier`, and all `VanillaWorldBridge` sinks so disabling restores vanilla behavior immediately
- [x] Pure C++23 `SaveStateReconciler` (`src/Core/SaveStateReconciler.*`) reconciling New Game, Pre-Watchtower, Mid-Campaign Torch-Passing (`MQ104`–`MQ304`), and Post-Alduin Epilogue saves onto the 15-node `CampaignGraph`
- [x] Co-Save v6 baseline vanilla MQ snapshot + Two-Stage Safe Uninstall teardown (`AiMasteryBridge::ExecuteCleanUninstallTeardown`, `F10 -> Prepare Clean Uninstall`, `tbdadopt`, `tbduninstall`) + `SaveAdoptionAndUninstallTests`

## Phase 7 — Managed Installer / Launcher Utility & Verified Clean Install *(Completed)*
- [x] Interactive [TrueBloodManager.bat](file:///d:/Projects/GameDevelopment/SkyrimTrueBloodDovahkiin/TrueBloodManager.bat) + [Manage-TrueBlood.ps1](file:///d:/Projects/GameDevelopment/SkyrimTrueBloodDovahkiin/scripts/Manage-TrueBlood.ps1) menu (`Play`, `Clean Install`, `Clean Uninstall`, `Preflight`, `Backup`, `Rebuild`) with `install_manifest.json` SHA-256 verification and automatic `Saves/` + `plugins.txt` backup
- [x] Verified live Clean Install onto `Skyrim Special Edition` (`1.7.104.0` + `skse64_1_7_104.dll` + `versionlib-1-7-104-0.bin`) with `*TrueBloodDovahkiin.esl` activated cleanly in `plugins.txt`

## Phase 8 — Principal-Engineer Hardening, `0 → 4` Economy Closure & `TrueGaze` Cooperation *(Completed — v1.2.0)*
- [x] Real-time `PlayerCharacter::Update` heartbeat (`0x0AD`/`0x0AF`), `SKSE::GetTaskInterface()->AddTask` deferral for combat/death/cell-load mutations, and lock-free `SnapshotPlayerHealthState()` + `Is3DLoaded()` visual refresh guard (`CRIT-01`, `CRIT-02`, `CRIT-04`)
- [x] Complete `0 → 4` rival economy with 4th Scout candidate (`Svenja Trail-Eye`, `0x01000813`) + Worthiness Slot-Challenge displacement (`ARCH-03`), live `ApplyAsymmetricLevel` NPC scaling, corridor anti-blocking nudge, and `tbdorder` / `G` tactical squad orders (`CRIT-03`)
- [x] First-class optional `SkyrimTrueGaze` (`TrueGaze.dll`) cooperation via dynamic `TrueGazeBridge` ABI, plus bounded `JsonLite` parsing of all `DragonbornProfile.json` / `CampaignGraph.json` fields and `CoSaveCodec` / `WorldClock` corruption hardening (`CRIT-05`, `ARCH-02`)
- [x] Staggered 2-beat readable HUD rumors (preserving optional modal accessibility toggle), path-traversal/argument-injection hardening (`SEC-01`, `SEC-03`), MIT `LICENSE`, `.gitignore` save protection (`SEC-02`), GitHub Actions CI, `RD_INNOVATION_PROGRAM.md`, and `CoSaveAndConfigHardeningTests` (**10/10 CTest suites**)
