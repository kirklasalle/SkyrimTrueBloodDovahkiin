# Software Architecture Document — *True Blood Dovahkiin* (`v1.2.0`)

![True Blood Dovahkiin Three-Layer Architecture and Hysteresis Seam](images/diagram_architecture_seam.svg)

## 1. Architectural Philosophy: Two-Tier Separation

To achieve **small footprint**, **bulletproof testability**, and **Creation Engine mastery**, the codebase is split strictly into two layers:

1. **`TrueBloodCore` (Pure C++23 Static Library — Zero SDK Dependencies):**
   Contains the entire Dungeon Master simulation: WorldClock, CampaignDirector, PartyRosterManager, MortalityController, DiegeticIntel, CoSaveCodec, and Config. Compiles cleanly under `TRUEBLOOD_STANDALONE=ON` for rapid unit and multi-day campaign simulation testing in CI/CTest without launching Skyrim.
2. **`TrueBloodDovahkiin.dll` (SKSE Plugin — `CommonLibSSE-NG` + `TrueBloodCore`):**
   Connects the pure DM brain to Skyrim’s live memory: event sinks, native AI package/combat inspection, cone-safety checks, stuck watchdog, SKSE Co-Save callbacks, and non-destructive Scaleform console diagnostics.

---

## 2. The Seven-Module Decomposition

```
TrueBloodDovahkiin.dll
├── [Core 1] WorldClock & CampaignDirector      (src/Core/WorldClock.*, CampaignDirector.*)
├── [Core 2] Dragonborn State & Scaling         (src/Core/CampaignDirector.*, Types.hpp)
├── [Core 3] PartyRosterManager (0→4 Economy)   (src/Core/PartyRosterManager.*)
├── [Core 4] MortalityAndLineageController      (src/Core/MortalityController.*)
├── [Core 5] DiegeticIntel & CoSaveCodec        (src/Core/DiegeticIntel.*, CoSaveCodec.*)
├── [Engine 6] AiMasteryBridge & RuntimeDriver  (src/Engine/AiMasteryBridge.*, RuntimeDriver.*)
└── [Engine 7] VanillaWorldBridge & SkseCoSave  (src/Engine/VanillaWorldBridge.*, SkseCoSave.*, Integrations/ConsoleCommands.*)
```

### Module Responsibilities

| Module | Owns | Does NOT Own |
| :--- | :--- | :--- |
| **`DungeonMaster`** | Top-level `Tick()` orchestration, emitting `DMDirective` commands, `ExportState()` / `ImportState()`. | Raw `RE::Actor*` pointers or direct Skyrim memory mutation. |
| **`WorldClock`** | Monotonic `GameDaysPassed` tracking, delta clamping (ignores clock resets/corrupt jumps), Elastic Act-gate hold timers, Lineage clock advances. | Rendering or engine sleeping. |
| **`CampaignDirector`** | 15-node campaign graph, Watchtower Days 2–4 prospect window, rapid post-Watchtower acceleration, Shout/Armor ladder, Asymmetric scaling, Heroic Retreat convalescence, Alduin Threat escalation. | Navmesh pathfinding inside loaded cells. |
| **`PartyRosterManager`** | `0 → 4` slot cap expansion, combat telemetry counters, candidate & player `WorthinessScore`, `StandingRank`, friendly-fire grace/expulsion, slot vacancy churn. | Vanilla `CurrentFollowerFaction` manipulation. |
| **`MortalityController`** | Player Bleedout state machine, trauma debuffs, Standard death vs. Lineage reset payload, Hall of the Fallen ledger, Dragonborn downed resolution. | Hard disk file saves (delegated to `SkseCoSave`). |
| **`DiegeticIntel`** | Dynamic *Dovahkiin Dispatch* book text builder, Hold-scoped Tavern Rumors, Tracker’s Ledger entries, unclaimed dragon & Word Wall scouting records. | Voice audio playback. |
| **`AiMasteryBridge`** | Live `ActorAiSnapshot` inspection (`AIProcess`, `TESPackage`, `TESCombatStyle`, `AIDATA`), 3D Shout cone-safety checks, `StuckWatchdog`, macro↔micro seam validation, `DMDirective` execution. | Campaign pacing policy. |

---

## 3. The `DMDirective` Command Bus (Clean Core ↔ Engine Boundary)

`TrueBloodCore` never calls Skyrim APIs directly. Every `DungeonMaster::Tick(...)` returns a `std::vector<DMDirective>` describing *what* changed in world state so `AiMasteryBridge` executes it safely on Skyrim’s main thread:

| DirectiveType | Emitted When | Engine Action (`AiMasteryBridge`) |
| :--- | :--- | :--- |
| `SyncCampaignNode` | Dragonborn moves to a new node off-screen or transitions Macro↔Micro. | Updates Travel/Sandbox package target if safe (`distance > 6000` or out of LoS); evaluates packages. |
| `UnlockDragonbornShout` | Dragonborn absorbs a soul or reaches a Shout milestone. | Teaches Shout / adds spell to Dragonborn `TESNPC`/`Actor` and logs event. |
| `UpgradeDragonbornGear` | Armor tier advances (`IronStudded` → `SteelPlate` → `NordicCarved` → `Dragonbone`). | Equips corresponding outfit/leveled kit when out of combat. |
| `ApplyAsymmetricLevel` | Player level or Act floor shifts Dragonborn target level. | Synchronizes Dragonborn permanent Health, Stamina, and Magicka offsets cleanly (`ApplyHeroLevelScaling`). |
| `TriggerWatchtowerEvent` | Days 2–4 Watchtower prospect fires or player arrives early. | Enables Watchtower dragon spawn / updates Whiterun gate & Balgruuf CW bridge. |
| `IssueSquadOrder` | Combat telemetry warrants a tactical callout or player presses `G` / `tbdorder`. | Commands company companions via `HoldPosition`, `TravelToNode`, or `FollowLeader` packages and posts tactical HUD feedback. |
| `RecruitFollower` / `DismissFollower` | Roster slot fills or opens via Worthiness / friendly fire / death. | Adds/removes `TBD_CompanyFaction`, evaluates follow/sandbox package. |
| `DispatchCourierBrief` | Major milestone, casualty, or open role vacancy occurs. | Updates *The Dovahkiin Dispatch* text buffer and schedules Skyrim Courier delivery. |
| `ExecuteHeroicRetreat` | Dragonborn drops to 0 HP under `HeroicRetreat`. | Places Dragonborn in convalescence package at nearest Hold inn for 2–4 days. |
| `EscalateAlduinThreat` | Dragonborn falls under `HardcoreAlduinEscalation`. | Updates threat tier, increases ambush cadence, issues urgent broadsheet warning. |
| `TriggerLineageReset` | Player bleedout expires in `Lineage` mode. | Spawns Fallen Remains chest (preserving Dispatch/Ledger), restores vitals, advances clock, relocates to Riverwood, and opens `RaceSexMenu` (soft successor transition preserving third-party perk/quest mods). |

---

## 4. Dual-Layer Simulation Seam Rules

```
Player Distance to Dragonborn (D)
  ├── D >= 6000 units (Off-Screen / Unloaded)
  │     └── SimulationTier::Macro
  │         • WorldClock advances travel & encounter resolution
  │         • Aftermath keys recorded on cleared nodes
  │         • Off-screen Dragonborn position interpolated to current node marker
  │
  ├── 4500 <= D < 6000 (Approach Buffer / Hysteresis Zone)
  │     └── SimulationTier::SeamHandoff
  │         • Macro node teleports FROZEN
  │         • Validate valid NavMesh placement before handoff
  │
  └── D < 4500 units (Loaded Cell Grid)
        └── SimulationTier::Micro
            • Native Creation Engine AI owns 100% of movement & combat
            • AiMasteryBridge runs Cone-Safety, StuckWatchdog & Telemetry capture
```

The **1500-unit hysteresis band (`4500..6000`)** prevents rapid oscillation when the player hovers near cell boundaries.

---

## 5. SKSE Co-Save Binary Format (`'TBDV'`)

Registered via `SKSE::GetSerializationInterface()` with unique plugin ID `0x54424456` (`'TBDV'`):

| Chunk Tag | Version | Contents |
| :--- | :---: | :--- |
| `'TBDM'` (`0x5442444D`) | `1..7` | `WorldClock` (`gameDaysPassed`, `helgenExitDay`, `nodeEnteredDay`, `restHoldUntilDay`), `CampaignDirector` (current node, Helgen/Watchtower flags, Dragonborn state + `appliedScaledLevel`, Alduin threat, aftermath keys, Climax outcome, applied cells, v6 mid-save adoption + vanilla MQ snapshot + silenced Word Walls). |
| `'TBDR'` (`0x54424452`) | `1..7` | `PartyRosterManager` (`maxUnlockedSlots`, 4 `FollowerSlot` entries, `CombatTelemetry`, player `WorthinessScore`, `StandingRank`, friendly-fire strikes, `battleWitnessedWatchtower`, v4 fallen NPC candidates). |
| `'TBDO'` (`0x5442444F`) | `1..7` | `MortalityController` (`playerHealthState`, bleedout/injury timers, `HallOfTheFallen` vector of `FallenCharacterRecord`). |
| `'TBDI'` (`0x54424449`) | `1..7` | `DiegeticIntel` (unclaimed dragon corpse records, Word Wall sightings, Tracker’s Ledger entries, latest Broadsheet issue number & text). |

Every string, enum discriminant, float/double (`std::isfinite`), and vector length in `CoSaveCodec` (`kSerializationVersion = 7`) is transactionally decoded and bounds-checked against maximum sanity limits (`kMaxRecordBytes = 4 MiB`, `kMaxVecItems = 4096`) to guarantee corrupt/truncated saves fail safely without undefined behavior or torn state.

---

## 6. Thread Safety, Logging Ownership & Lifecycle

* **Single-Owner `spdlog` Sink:** `Main.cpp` creates `g_logSink` (`TrueBloodDovahkiin.log`), installs it as `spdlog::default_logger()` with 3-session `.prev1..prev3` rotation, and passes `SKSE::InitInfo{ .log = false }` to `SKSE::Init()` so SKSE never re-opens or truncates our log.
* **Real-Time Heartbeat & Deferred Main-Thread Execution:** `CombatMortalityHook` installs a zero-clobber `PlayerCharacter::Update(float)` VTable hook (`0x0AD` SE/AE, `0x0AF` VR) throttling `RuntimeDriver::OnPlayerTick()` (`0.50s` Micro/Bleedout, `fTickIntervalSeconds` Macro) and staggered `2.4s` Beat-2 HUD notifications. All combat, death, hit, and cell-load (`TESCellFullyLoadedEvent`) world mutations dispatch through `SKSE::GetTaskInterface()->AddTask(...)` guarded by a monotonic `_sessionEpoch`, while `SnapshotPlayerHealthState()` reads an atomic lock-free state.
* **Bounded Configuration & Zero-Link Interop:** `JsonLite.hpp` parses `DragonbornProfile.json` and `CampaignGraph.json` strictly within a 1 MiB / depth-32 ceiling without third-party runtime overhead in `TrueBloodCore` (with `TrueBloodDovahkiin.ini` layered on top as user overrides). `TrueGazeBridge` probes and pins `TrueGaze.dll` dynamically via `GetModuleHandleExW`/`GetProcAddress` at `kDataLoaded` with major-version ABI checking.
* **Clean Session Boundaries:** `kPreLoadGame` / `kNewGame` reset transient runtime state and watchdog/hero-scaling caches; `kPostLoadGame` reconciles Co-Save state or opens existing-save adoption prompts; `kSaveGame` flushes clean state before Skyrim writes `.ess` + `.skse`.
