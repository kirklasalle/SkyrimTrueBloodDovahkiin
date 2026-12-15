# *Skyrim: True Blood Dovahkiin* — Comprehensive Developer & Architecture Guide (`v1.3.0`)

This guide is the authoritative engineering reference for **True Blood Dovahkiin** (`v1.3.0`)—covering every layer from the pure SDK-free C++23 domain engine (`TrueBloodCore`) and SKSE64 / CommonLibSSE-NG v7.5.4 bridge (`TrueBloodDovahkiin.dll`) to Co-Save **v10** serialization, lock-free concurrency contracts, clean-room Python binary `.esl` compilation, installer security, `10/10` CTest verification, and extension patterns.

<p align="center">
  <img src="images/diagram_architecture_seam.svg" alt="True Blood Dovahkiin Three-Layer Architecture and 1500u Hysteresis Seam" width="100%">
</p>

---

## Table of Contents

1. [Architectural Philosophy & Trust Boundaries](#1-architectural-philosophy--trust-boundaries)
2. [Repository Layout & Complete Source Inventory](#2-repository-layout--complete-source-inventory)
3. [Build Toolchains, CMake Presets & CI Pipeline](#3-build-toolchains-cmake-presets--ci-pipeline)
4. [`TrueBloodCore` Domain Subsystems (`src/Core/`)](#4-truebloodcore-domain-subsystems-srccore)
5. [Runtime Execution, VTable Hooks & Concurrency Model](#5-runtime-execution-vtable-hooks--concurrency-model)
6. [Native Skyrim AI Mastery (`AiMasteryBridge` & `VanillaWorldBridge`)](#6-native-skyrim-ai-mastery-aimasterybridge--vanillaworldbridge)
7. [SKSE Co-Save v10 (`'TBDV'`) & Mid-Save Reconciliation](#7-skse-co-save-v10-tbdv--mid-save-reconciliation)
8. [Clean-Room Python ESL Compiler (`Build-TrueBloodEsl.py`)](#8-clean-room-python-esl-compiler-build-truebloodeslpy)
9. [`SkyrimTrueGaze` Zero-Link C ABI v1/v2 Cooperation](#9-skyrimtruegaze-zero-link-c-abi-v1v2-cooperation)
10. [Configuration Precedence, Validation & Installer Security](#10-configuration-precedence-validation--installer-security)
11. [Automated Testing (`10/10` CTest) & Extension Patterns](#11-automated-testing-1010-ctest--extension-patterns)

---

## 1. Architectural Philosophy & Trust Boundaries

The fundamental design invariant of *True Blood Dovahkiin* is **strict separation between deterministic simulation state and Creation Engine mutation**:

1. **`TrueBloodCore` (`src/Core/`, Pure C++23 Static Library):**
   - Zero Windows headers, zero SKSE headers, zero `CommonLibSSE-NG` headers, and zero `RE::*` pointers.
   - Entire 30-day Skyrim campaigns, Watchtower windows, `0 -> 4` recruitment economies, Co-Save round-trips, and hysteresis transitions execute in **microseconds** inside native standalone CTest binaries without launching Skyrim.
   - Communicates outward **exclusively** via typed value-struct directives (`std::vector<DMDirective>`) and `SeamDecision` records.
2. **`TrueBloodDovahkiin.dll` (`src/Engine/`, `src/Integrations/`, `src/Main.cpp`):**
   - Thin, defensive SKSE64 / CommonLibSSE-NG (`v7.5.4`) runtime adapter supporting **SE (`1.5.97`)**, **AE (`1.6.x` / `1.7.104+`)**, and **VR (`1.4.15`)** from a single binary via Address Library + `REL::VariantOffset` VTable slots.
   - All engine mutations are dispatched cleanly to Skyrim's main frame boundary via `SKSE::GetTaskInterface()->AddTask(...)` and guarded against quick-load/cross-save UAF races by a monotonic `_sessionEpoch` token.
3. **`TrueBloodDovahkiin.esl` (`scripts/Build-TrueBloodEsl.py`):**
   - Deterministic clean-room light master (`0x00000201`, `FormVer 44`, sole master `Skyrim.esm`), containing **zero vanilla record overrides** and **zero `VMAD` Papyrus scripts**.

```mermaid
classDiagram
  class DungeonMaster {
    +WorldClock _clock
    +CampaignDirector _campaign
    +PartyRosterManager _roster
    +MortalityController _mortality
    +DiegeticIntel _intel
    +Tick(hours, dist, los, allowBleedout, directives)
    +ExportState() PersistentState
    +ImportState(state)
  }
  class RuntimeDriver {
    -std::mutex _mutex
    -std::atomic~uint64_t~ _sessionEpoch
    -std::atomic~double~ _pendingAerialDamage
    -std::atomic_flag _fallProcessing
    +OnUpdateTick(elapsedSec)
    +ExecuteDirectives(directives, epoch)
    +LoadConfigurations()
  }
  class AiMasteryBridge {
    -std::mutex _stateMutex
    +SyncDragonbornInWorld(state, node, tier, allowMacro)
    +ApplyAsymmetricLevel(actor, state)
    +EvaluateShoutSafetyInCombat(db, company)
    +BoardSkuldafnPassage(db, state, company)
    +MoveToSovngardeFinal(db, state, company)
  }
  RuntimeDriver *-- DungeonMaster : owns under _mutex
  RuntimeDriver --> AiMasteryBridge : SKSE::AddTask (epoch-checked)
```

---

## 2. Repository Layout & Complete Source Inventory

| Path | Role & Key Files |
| :--- | :--- |
| **`src/Core/`** | Pure C++23 DM Core: `Types.hpp`, `Config.hpp/.cpp`, `JsonLite.hpp`, `WorldClock.hpp/.cpp`, `SimulationSeam.hpp/.cpp`, `CampaignDirector.hpp/.cpp`, `DragonbornAgency.hpp/.cpp`, `PartyRosterManager.hpp/.cpp`, `MortalityController.hpp/.cpp`, `DiegeticIntel.hpp/.cpp`, `DungeonAftermath.hpp/.cpp`, `SaveStateReconciler.hpp/.cpp`, `CoSaveCodec.hpp/.cpp` (**v10**), `DungeonMaster.hpp/.cpp` |
| **`src/Engine/`** | SKSE64 / CommonLibSSE-NG Runtime Adapter: `PluginForms.hpp/.cpp`, `RuntimeDriver.hpp/.cpp`, `AiMasteryBridge.hpp/.cpp`, `AppearanceManager.hpp/.cpp`, `VanillaWorldBridge.hpp/.cpp`, `CombatMortalityHook.hpp/.cpp`, `HudAndWordWallHook.hpp/.cpp`, `DungeonAftermathApplier.hpp/.cpp`, `SkseCoSave.hpp/.cpp` |
| **`src/Integrations/`** | UI, Console & External Interop: `ConfigPanel.hpp/.cpp` (`Ctrl+F8` / `G`), `ConsoleCommands.hpp/.cpp` (**`35`** `tbd*` commands), `TrueGazeBridge.hpp/.cpp` (`TrueGaze.dll` ABI v1/v2) |
| **`src/Main.cpp` & `src/PCH.h`** | `SKSEPluginLoad()`, `1024`-byte trampoline allocation, log rotation (`.prev1`..`.prev3`), `SKSE::MessagingInterface` & Serialization registration |
| **`tests/`** | `10` CTest suites: `CampaignDirectorTests`, `PartyRosterTests`, `MortalityAndIntelTests`, `DungeonMasterSimTests`, `SeamHysteresisSoakTests`, `WatchtowerAndHooksTests`, `MortalityLineageAndRivalsTests`, `ClimaxAndAftermathTests`, `SaveAdoptionAndUninstallTests`, `CoSaveAndConfigHardeningTests` |
| **`scripts/`** | `Build-TrueBloodEsl.py`, `Build-Project.ps1`, `Package-Release.ps1`, `Manage-TrueBlood.ps1`, `Publish-GitHubWiki.ps1` |
| **`config/` & `fomod/`** | `TrueBloodDovahkiin.ini`, `DragonbornProfile.json`, `CampaignGraph.json`, `fomod/ModuleConfig.xml`, `fomod/presets/{ClassicHeroic,HardcoreAlduin,LineageSaga}.ini` |
| **`skyrim/Data/`** | Staged output tree: `TrueBloodDovahkiin.esl`, `SEQ/TrueBloodDovahkiin.seq`, `Sound/Voice/TrueBloodDovahkiin.esl/...`, and (post-build) `SKSE/Plugins/TrueBloodDovahkiin.dll` |
| **`.github/workflows/ci.yml`** | Dual-job Windows CI (`standalone-and-esl` + `skse-plugin-build`) |

---

## 3. Build Toolchains, CMake Presets & CI Pipeline

Compiler strictness is enforced at **`/W4 /WX`** (MSVC C++23, zero warnings permitted).

### A. Standalone Core Build (Zero Skyrim / Zero `vcpkg` Required)
Used for rapid domain iteration and Linux/CI-equivalent clean verification:
```powershell
cmake --preset standalone
cmake --build --preset standalone --config Release
ctest --preset standalone --output-on-failure
```

### B. Full Multi-Runtime SKSE64 Build (`TrueBloodDovahkiin.dll`)
Requires Visual Studio 2022+ (MSVC v143+ x64), CMake `>= 3.23`, Python `>= 3.10`, and `VCPKG_ROOT` (with `CommonLibSSE-NG v7.5.4`, `spdlog`, `fmt` per [vcpkg.json](../vcpkg.json)):
```powershell
python scripts/Build-TrueBloodEsl.py --verify-only
cmake --preset windows-release
cmake --build --preset release --config Release
ctest --preset release --output-on-failure
```
`CMakeLists.txt` automatically copies the compiled `TrueBloodDovahkiin.dll` and `config/*` files into `skyrim/Data/SKSE/Plugins/`.

### C. Release Packaging & GitHub Actions CI
Run `.\scripts\Package-Release.ps1 -Version 1.3.0` to validate the binary ESL, build Release, package `dist/TrueBloodDovahkiin-v1.3.0-SE-AE-VR.zip` (with `fomod/` + `Data/`), and compute `dist/SHA256SUMS.txt`.
On push/PR to `main`, [.github/workflows/ci.yml](../.github/workflows/ci.yml) runs two independent jobs on `windows-latest`:
1. **`standalone-and-esl`:** Verifies Python ESL invariants (`--verify-only`) and runs `10/10` standalone CTests.
2. **`skse-plugin-build`:** Uses `lukka/run-vcpkg` with cached dependencies to compile the full `TrueBloodDovahkiin.dll` (`SKSEPlugin`) and execute all `10/10` release CTests.

---

## 4. `TrueBloodCore` Domain Subsystems (`src/Core/`)

### `SimulationSeam` — 1500-Unit Hysteresis Deadband
To eliminate package thrashing when the player walks back and forth across cell boundaries (`4500u`–`6000u`), [SimulationSeam.cpp](../src/Core/SimulationSeam.cpp) maintains stateful hysteresis:
- **Valid Inputs:** Rejects non-finite (`NaN`/`Inf`) or negative distance readings safely.
- **`Macro` -> `SeamHandoff`:** Enters handoff when distance drops `< 6000.0u`. Macro teleports freeze immediately so the actor never visibly pops in while loading.
- **`SeamHandoff` -> `Micro`:** Promotes to full native `AIProcess` (`kHigh`) when distance `< 4500.0u` (or in the same interior/loaded grid).
- **`Micro` -> `SeamHandoff` -> `Macro`:** Demotes only past `5200.0u`, and returns to off-screen `Macro` simulation only once `distance >= 6000.0u` **and** `!playerLineOfSight` (prevents pop-out in front of a sniper player).
- **Single-Evaluation Guard:** `CampaignDirector::EvaluateStep` computes `_seam.Evaluate(...)` once per step and updates `_seam.RefreshPackageIntent(...)` without double-counting transition telemetry (`ARCH-01`).

### `CampaignDirector` & `WorldClock`
- **Pacing Modes:**
  - `Elastic`: Honors `restHoldUntilDay` Act-gate holds and advances at most **1 node per tick**, preserving early prospects across long player waits/crafts.
  - `Strict`: Skips Act-gate stalls and loops (`MarkNodeEnteredAt`) proportionally through multiple nodes if the player sleeps/waits across multi-day spans.
- **Scale & Progression:** Evaluates `ApplyAsymmetricLevel` target level `clamp(playerLevel + offset, actFloor, actCeiling)`. `DragonbornState::appliedScaledLevel` tracks the exact level previously applied to Hrolfrik's ActorValues so `ApplyAsymmetricLevel` applies only the delta (`+12 HP`, `+6 Stamina`, `+6 Magicka` per new level)—eliminating save/reload stat stacking (`CRIT-04`).
- **Node Override Preservation:** `CampaignDirector::ImportFromState` preserves custom node overrides loaded from `CampaignGraph.json` while importing `visited`/`cleared` bits (`nodeStates` array).

### `PartyRosterManager`
- **Hard Invariant:** Never exceeds `std::clamp(maxFollowers, 1, 4)` total slots (`0` pre-Watchtower, `2` at High Hrothgar/Ustengrav, up to `4` driven by telemetry/Act).
- **Configured Threshold Propagation:** `PartyRosterManager::ApplyConfig(RuntimeConfig)` binds configurable thresholds (`aerialDamageThreshold`, `flankStaggerThreshold`, `potionsBurnedThreshold`, `ambushThreshold`, `slotWorthinessMinimums[0..3]`) from `DragonbornProfile.json` -> `TrueBloodDovahkiin.ini` (`ARCH-01`).
- **Dismissal Payload Integrity:** On Worthiness Slot-Challenge displacement or Friendly-Fire expulsion, `DismissFollower` directives store the target `actorFormId` in `scalarValue` and reset `_friendlyFireStrikes = 0`, ensuring clean faction removal and full grace-buffer restoration upon re-joining (`CRIT-05`, `CRIT-11`).

### `DungeonAftermath` Registry
[DungeonAftermath.cpp](../src/Core/DungeonAftermath.cpp) scopes each aftermath profile strictly by `cellFormIds`, `locationFormId`, and disambiguated `nameTokens`:
- For `esbern_vault` (*Riften Ratway Vaults*), tokens are intentionally tightened to `{"RatwayVaults", "Ratway Vaults"}` (and cell `0x00043B32u`) so entering *The Ragged Flagon* or generic *Ratway* warrens never prematurely marks Esbern's vault cleared (`CRIT-01`).

### `JsonLite` & `Config` Validation
- [JsonLite.hpp](../src/Core/JsonLite.hpp): Iterative bounded RFC-8259 parser (max recursion depth `64`, max file read `1 MiB`). `AsInt()` verifies `std::isfinite` and IEEE-754 exact safe integer bounds (`[-2^53, 2^53]`), and internal allocation methods drop `noexcept` so `ParseJsonString` catches exceptions cleanly (`SEC-03`).
- [Config.cpp](../src/Core/Config.cpp): Rejects non-finite INI floats (`std::isfinite`), guards `LoadFromIni`/`SaveToIni`/`LoadProfileJson` with `try/catch`, and clamps post-load invariants (`watchtowerWindowEndDays >= watchtowerWindowStartDays + 0.5` and `actLevelCeilings[i] >= actLevelFloors[i]`).

---

## 5. Runtime Execution, VTable Hooks & Concurrency Model

<p align="center">
  <img src="images/diagram_runtime_frame_pipeline.svg" alt="SKSE Runtime Lifecycle, VTable Hooks and Main-Thread Deferred Task Pipeline" width="100%">
</p>

### Concurrency Rules (Zero-Deadlock & UAF-Safe)
1. **Combat Hot Path (`CombatMortalityHook`):** `HandleHealthDamage` (`0x104` SE/AE, `0x106` VR) executes **lock-free**—NEVER acquiring `RuntimeDriver::_mutex`. Incoming aerial damage, flank staggers, and friendly fire accumulate into `std::atomic` counters drained safely on the next update tick, and Dragonborn zero-HP retreat transitions use `std::atomic_flag::test_and_set()` (`TryBeginDragonbornFall()`) to prevent burst-damage duplicate escalations (`CRIT-07`).
2. **UI & Input Hot Paths (`ConfigPanel::ProcessEvent`):** DirectInput scancode comparisons read lock-free atomic cached hotkeys (`_configPanelHotkey`, `_squadOrderHotkey`) and defer `Open(Page::Hub)` / squad orders via `_sessionEpoch`-checked `AddTask` (`ARCH-03`).
3. **Short-Lock Tick + Outside-Lock AI Queries:** `RuntimeDriver::OnUpdateTick` updates `StuckWatchdog` via `AiMasteryBridge` **outside** `_mutex`, holds `_mutex` briefly only for `DungeonMaster::Tick(...)` and `SnapshotPersistentState()`, releases `_mutex`, and pushes `DMDirective[]` onto `SKSE::TaskInterface::AddTask`.
4. **Session Epoch Cancellation (`_sessionEpoch`):** Incremented monotonically on every `kPreLoadGame` and `kNewGame` (as well as `ResetSession`). Every deferred lambda captures `const auto epoch = driver.SessionEpoch();` and aborts immediately if `epoch != drv.SessionEpoch()`, preventing cross-save FormID leaks or stale HUD alerts (`CRIT-06`).

### Installed Engine Hooks

| Hook / Sink | File | Target | Notes |
| :--- | :--- | :--- | :--- |
| **`PlayerCharacter::Update`** | `RuntimeDriver.cpp` | VTable `0x0AD` (`0x0AF` VR) | `0.50s` `Micro`/Bleedout heartbeat + configurable `Macro` tick |
| **`Character::HandleHealthDamage`** | `CombatMortalityHook.cpp` | VTable `0x104` (`0x106` VR) | Mortal lethal-hit intercept, `TryBeginDragonbornFall`, friendly-fire filter (excludes non-hostile magic) |
| **`HUDMenu::ProcessMessage`** | `HudAndWordWallHook.cpp` | `HUDMenu` VTable `0x04` | Blocks player `WordBurned` banners using `skyrim_cast<RE::HUDData*>` + null check (`CRIT-02`) |
| **`BookMenu::ProcessMessage`** | `HudAndWordWallHook.cpp` | `BookMenu` VTable `0x04` | Injects live Scaleform text into *Dovahkiin Dispatch* (`0x000801`) & *Tracker's Ledger* (`0x000802`) |
| **`Console::Accept` (`Execute` & `ExecuteCommand`)** | `ConsoleCommands.cpp` | Scaleform `FxDelegate` | Separate preserved original pointers `g_originalExecute` / `g_originalExecuteCommand` (`ARCH-03`) |
| **World Event Sinks** | `VanillaWorldBridge.cpp` | `TESDeathEvent`, `TESHitEvent`, `TESCellFullyLoadedEvent`, `TESTopicInfoEvent`, `MenuOpenCloseEvent`, `DragonSoulsGained` | `AreActorsInSameSpace` dragon soul guard (`CRIT-08`), `TBD_AskDB` 2-beat HUD + ledger |

```mermaid
sequenceDiagram
  participant Engine as Skyrim Main Thread
  participant Hook as HandleHealthDamage / Update Hook
  participant Driver as RuntimeDriver (_mutex + _sessionEpoch)
  participant DM as DungeonMaster (Core C++23)
  participant TaskQ as SKSE::TaskInterface

  Hook->>Driver: Lock-free atomic increment / Update heartbeat
  Engine->>Driver: OnUpdateTick(elapsed)
  Driver->>Driver: UpdateStuckWatchdog() OUTSIDE _mutex
  Driver->>DM: Lock _mutex -> drain atomics -> Tick() -> directives[]
  DM-->>Driver: Return DMDirective[] & unlock _mutex
  Driver->>TaskQ: AddTask([epoch, directives] { ... })
  Engine->>TaskQ: Flush tasks on frame boundary
  TaskQ->>Driver: Check (epoch == SessionEpoch())
  TaskQ->>Engine: Apply AI packages, scaling, CenterOnCell, HUD safely
```

---

## 6. Native Skyrim AI Mastery (`AiMasteryBridge` & `VanillaWorldBridge`)

- **Thread-Safe Actor Tracking:** Internal maps (`_lastAppliedPackages`, `_stuckTracker`, `_nudgeCooldowns`, `_silencedWalls`) are guarded by `_stateMutex` (`ARCH-03`).
- **Package & Companion Lifecycle:** `ApplyCompanionFollowOrder` adds sworn NPCs to `TBD_CompanyFaction`, writes `LinkedRef` (`extraLists.SetLinkedRef(dragonborn)`), and runs `SetRunOncePackage` (`FollowLeader` / `HoldLinked` / `SandboxCurrent` for `"flank"`). Dismissal clears `TBD_CompanyFaction`, clears `LinkedRef`, and assigns `SandboxCurrent` so displaced rivals stop trailing immediately (`CRIT-11`).
- **Same-Space Verification (`AreActorsInSameSpace`):** Both `SimulationSeam` distance checks and `TESDeathEvent` dragon soul capture verify identical `TESWorldSpace` or identical interior `TESObjectCELL`, returning sentinel `50000.0` across unrelated cells (`CRIT-08`).
- **Doorway Anti-Blocking & Cone-Safety:**
  - `EvaluateShoutSafetyInCombat` checks dot product (`halfAngle` forward cone within `1200u`) against `TBD_CompanyFaction` allies.
  - `ApplyCompanyAntiBlockingNudge` rate-limits (`2.0s` cooldown) `MoveToNearestNavmesh(110.0f)` when interior spacing `< 85u`.
- **Safe Climax Cell Transit & Perimeter Gating (`CRIT-03`):** Broken placeholder reference FormIDs were purged completely from `PluginForms`. Both `BoardSkuldafnPassage` and `MoveToSovngardeFinal` call `player->CenterOnCell("Skuldafn01")` / `"Sovngarde01"`, then execute an `_sessionEpoch`-guarded deferred task moving Hrolfrik and active company members onto `player`. Non-Dragonborn players receive Dragonborn-only perimeter notices at `Ustengrav`, `ThalmorEmbassy`, and locked `Skuldafn`, plus optional strategic `TrueBlood_<Milestone>` autosaves.
- **Agency, Survival Camping & Diegetic Map Pin (`AiMasteryBridge`):** Implements dragon/chest/quest-item looting, outdoor Campfire + Bedroll `PlaceObjectAtMe` pitching & pack-up, snowy-hold Torch (`0x0001D4EC`) + Venison Stew warmth, Lineage Survival Mode global resets (`Survival_*NeedValue`), and a visible-only persistent `MapMarker` (`0x00000010`) updated strictly on Dispatch, Tavern Rumor, or LoS visual sighting (zero fast-travel).
- **Dungeon Aftermath Guards (`CRIT-01`):** `DungeonAftermathApplier` explicitly skips any reference carrying `ExtraTeleport` (never triggers interior/exterior load doors), avoids targeting raw `WordWall` structural stone meshes, and skips `IsProtected()`/`IsEssential()`/`IsCommandedActor()` targets.

---

## 7. SKSE Co-Save v10 (`'TBDV'`) & Mid-Save Reconciliation

<p align="center">
  <img src="images/diagram_cosave_binary_layout.svg" alt="SKSE Co-Save Binary Chunk Layout and SaveStateReconciler Map" width="100%">
</p>

- **Unique Plugin Serialization ID:** `0x54424456u` (`'TBDV'`).
- **Four Binary Chunks (`kSerializationVersion = 10u`, backward-compatible v1–v10):**
  - `'TBDM'` (`0x5442444D`): Clock, node index, Dragonborn level + `appliedScaledLevel` (v7), economy & loot/goal state (v8), circadian routine/hobbies + Guild + War stance + Premier Sidequests (v9), wilderness camp refs + milestone autosave mask + Last-Known-Sighting `MapMarker` + follower service/plot/need reward state (v10).
  - `'TBDR'` (`0x54424452`): `maxUnlockedSlots` (`<= 4`), `4` `FollowerSlot` structs (`slotIndex < 4`), `CombatTelemetry`, player Worthiness/StandingRank/FriendlyFire strikes.
  - `'TBDO'` (`0x5442444F`): `PlayerHealthState`, bleedout/trauma timers, Alduin threat & `ambushCadenceMultiplier` (`> 0.0`), adoption kind, uninstall flags, `silencedWordWallRefIds`.
  - `'TBDI'` (`0x54424449`): Cleared aftermath keys, `appliedAftermathCellIds`, Word Wall sightings, unclaimed dragon records, ledger entries, Hall of the Fallen records.
- **Transactional Hardening (`SEC-02`):** `SkseCoSave::OnLoad` decodes all chunks into a local staging `PersistentState` before committing to `RuntimeDriver`. Unknown chunk tags never mark `anyLoaded = true`. Every dynamic FormID (`dragonbornRefFormId`, `mirmulnirRefFormId`, `campFireRefFormId`, `campBedrollRefFormId`, `lastKnownSighting.markerRefFormId`, companions, aftermath/walls) passes `SKSE::SerializationInterface::ResolveFormID(...)` on load so `.esl` `FE` slot shifts remap seamlessly.

---

## 8. Clean-Room Python ESL Compiler (`Build-TrueBloodEsl.py`)

<p align="center">
  <img src="images/diagram_truegaze_and_esl_pipeline.svg" alt="Clean-Room ESL Compiler and SkyrimTrueGaze Zero-Link C ABI Diagram" width="100%">
</p>

Running `python scripts/Build-TrueBloodEsl.py` deterministically synthesizes:
- `skyrim/Data/TrueBloodDovahkiin.esl` (`0x00000201` Light Master, `FormVer 44`, sole master `Skyrim.esm`, `0` `VMAD` subrecords)
- `skyrim/Data/SEQ/TrueBloodDovahkiin.seq` (`8` bytes registering `0x01000820` & `0x01000824`)
- `36` silent `44.1 kHz` 16-bit mono PCM `.wav` timing files (`12` Innkeeper rumor `.wav`s for `0x000823` + `24` Hrolfrik `TBD_DB` timing `.wav`s across `0x000827`–`0x00083F`)

### Deterministic FormID Table

| Local Hex ID | Editor ID | Type | Key Binary Properties Verified (`--verify-only`) |
| :--- | :--- | :--- | :--- |
| `0x000800` | `TBD_NPC_Dragonborn` | `NPC_` | Nord Dragonborn, 2H Boss CombatStyle (`0x0003DECF`) |
| `0x000801` | `TBD_Book_DovahkiinDispatch` | `BOOK` | `Note01.nif`, `KWDA = VendorItemBook` |
| `0x000802` | `TBD_Book_TrackersLedger` | `BOOK` | `Book01` variant, live `BookMenu` target |
| `0x000803` | `TBD_CompanyFaction` | `FACT` | Shield-Company faction membership |
| `0x000804`–`807` | `TBD_Pack_{SandboxCurrent1024,TravelToLinkedRef,HoldPositionLinkedRef,FollowLeader}` | `PACK` | Native `PKDT`/`PSDT`/`PKCU`/`PLDT`/`PTDA`; Bool `CNAM` strictly in `{0x00, 0x01}` |
| `0x000810`–`813` | `TBD_NPC_Cand{Vanguard,Ranged,Healer,Scout}` | `NPC_` | Rivals (`Torbjorn`, `Astrid`, `Bror`, `Svenja` w/ Lydia Nord `TPLT 0x000A2C8E`) |
| `0x000820`–`823` | `TBD_Rumor` / `TBD_InnRumorBranch` / `TBD_AskDB` / `INFO` | `QUST`+ | `TBD_AskDB` filtered by `GetInFaction JobInnkeeperFaction == 1.0` |
| `0x000824`–`840` | `TBD_DB` / `TBD_DBHello` / 7 Branches (`Status`..`Faction`) | `QUST`+ | Hrolfrik direct conversation (`GetIsID TBD_NPC_Dragonborn == 1.0`) + 24 `.wav`s |
| `0x000830`–`832` | `TBD_MGEF_BleedoutTrauma{HP,ST}` & `TBD_Spell_BleedoutTrauma` | `MGEF`/`SPEL` | `MGEF` flags `0x04000A06` (`Recover \| Detrimental \| NoDuration \| NoArea \| Painless`) |

---

## 9. `SkyrimTrueGaze` Zero-Link C ABI v1/v2 Cooperation

[TrueGazeBridge.cpp](../src/Integrations/TrueGazeBridge.cpp) binds dynamically at `kDataLoaded` without `.lib` or header coupling:
1. Calls `GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN, L"TrueGaze.dll", &mod)`—pinning `TrueGaze.dll` in process memory so hot-unload cannot dangle resolved function pointers (`SEC-04`).
2. Resolves `TrueGaze_GetVersion`, `TrueGaze_IsHcepConnected`, `TrueGaze_GetActorGaze`, `TrueGaze_OverrideActorMode`, and optional `TrueGaze_GetTelemetryStructSize`.
3. Validates **ABI major version `1` or `2`** (`major == 1u || major == 2u`) and asserts `structSize >= sizeof(TrueGazeTelemetry)` (`28` bytes, `#pragma pack(1)`).
4. Publishes readiness atomically via `std::memory_order_release` (`Load` via `std::memory_order_acquire`).

---

## 10. Configuration Precedence, Validation & Installer Security

- **Load Order (`RuntimeDriver::LoadConfigurations`):** Loads `DragonbornProfile.json` first as baseline profile defaults, then loads `TrueBloodDovahkiin.ini` so INI / in-game **`Ctrl+F8` -> Save Config to INI** edits **always** override JSON (`CRIT-10`).
- **Installer/Uninstaller Hardening ([Manage-TrueBlood.ps1](../scripts/Manage-TrueBlood.ps1)):**
  - `Test-AllowedOwnedRelPath`: Validates every manifest removal target against a strict prefix/file allowlist (never arbitrary paths like `Skyrim.esm` or `..\SkyrimSE.exe`).
  - `Test-IsReparsePoint`: Rejects NTFS junctions/symlinks before `Remove-Item` (`SEC-01`).
  - No hardcoded personal drive paths (`G:\` removed); requires explicit `-SkyrimDir` / Registry detection / documented prompt.

---

## 11. Automated Testing (`10/10` CTest) & Extension Patterns

### Running All Unit & Integration Suites
```powershell
ctest --preset standalone --output-on-failure
ctest --preset release --output-on-failure
```
Key regression coverage includes `CoSaveAndConfigHardeningTests` (Co-Save v1–v6 -> v7 upgrade, `NaN`/enum/oversized rejections, `AsInt()` overflow protection, UTF-8 dispatch markup, Strict multi-day wait), `ClimaxAndAftermathTests` (Ratway vs. Ratway Vaults isolation, Bleak Falls doors, Skuldafn/Sovngarde end states), and `SaveAdoptionAndUninstallTests` (`MQ303`/`MQ304` -> Node 13, banked soul preservation, clean uninstall restoration).

### Safe Extension Checklists
- **Adding a Campaign Node:** Update [CampaignGraph.json](../config/CampaignGraph.json) and `CampaignDirector::BuildDefaultGraph()`, wire any new aftermath profile in [DungeonAftermath.cpp](../src/Core/DungeonAftermath.cpp), and verify `SaveStateReconciler::Analyze` stage thresholds.
- **Adding a Co-Save Field:** Increment `CoSaveCodec::kSerializationVersion` (`7 -> 8`), encode trailing bytes, preserve fallback handling for `a_version < 8` in `Decode*`, and add a backward-compatibility test stripping the new trailing bytes in `SaveAdoptionAndUninstallTests.cpp`.
- **Adding a Console Command:** Register the command handler in [ConsoleCommands.cpp](../src/Integrations/ConsoleCommands.cpp), wrap formatting in `try/catch`, execute world mutations inside an `_sessionEpoch`-checked `AddTask`, and document it in `CmdHelp` and [PLAYER_GUIDE.md](PLAYER_GUIDE.md).
- **Adding an ESL Form:** Add constants + builder in [Build-TrueBloodEsl.py](../scripts/Build-TrueBloodEsl.py), add invariant assertions in `verify_plugin()`, regenerate `TrueBloodDovahkiin.esl`, add local FormID lookup in `RuntimeConfig`/`PluginForms`, and run SSEEdit *Check for Errors* per [TEST_CHECKLIST.md](TEST_CHECKLIST.md).
