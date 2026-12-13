# SkyrimTrueGaze Cooperation

**True Blood Dovahkiin** features **zero link-time dependency** on **SkyrimTrueGaze** (`TrueGaze.dll`), while automatically detecting and cooperating with it at runtime whenever both SKSE plugins are loaded.

---

## How Detection Works

When SKSE finishes loading plugins, [`TrueGazeBridge::Initialize()`](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/blob/main/src/Integrations/TrueGazeBridge.cpp) inspects the process for `TrueGaze.dll` via `GetModuleHandleW(L"TrueGaze.dll")` and dynamically binds four C ABI exports:

| Exported Symbol | Purpose |
| :--- | :--- |
| `TrueGaze_GetVersion` | Reads packed semantic version (`vMajor.Minor.Patch`). |
| `TrueGaze_IsHcepConnected` | Checks whether the HCEP cognitive pipeline is connected. |
| `TrueGaze_GetActorGaze` | Fetches the packed 28-byte `TrueGazeTelemetry` struct (`actorFormId`, `targetFormId`, `gazePitchDeg`, `gazeYawDeg`, `mutualGazeDurationSec`, `activeMode`, `isMutualGaze`, `isBlinking`, `lodTier`, `gazeRegion`). |
| `TrueGaze_OverrideActorMode` | Issues timed overrides to HCEP cognitive modes (`Logic`, `Affect`, `Spirit`, `Heart`, `Think`). |

If `TrueGaze.dll` is not installed (or exports are absent), True Blood Dovahkiin logs `[TrueBlood::TrueGaze] TrueGaze.dll not loaded (standalone gaze mode)` and runs standalone without warnings or missing-master dependencies.

---

## Cooperative Behaviors When Active

- **Mutual Eye-Contact Worthiness:** Live `mutualGazeDurationSec` and `isMutualGaze` telemetry enrich company interaction awareness when standing alongside **Hrolfrik Storm-Blade** or his four rival companions.
- **Cognitive State Alignment (`HcepCognitiveMode`):** Campaign moments (dragon ambushes, wounded retreats, bleedout triage, victory briefings) can dynamically signal cognitive mode transitions (`Logic`, `Affect`, `Spirit`, `Heart`, `Think`) to keep NPC gaze expression synchronized with Dungeon Master events.
- **Diagnostics:** Check live detection status and HCEP connection state in Skyrim's console (`~`) using `tbdstatus` or in `Documents\My Games\Skyrim Special Edition\SKSE\TrueBloodDovahkiin.log`.

---

## Configuration

Toggle cooperation cleanly without uninstalling either mod in `Data\SKSE\Plugins\TrueBloodDovahkiin.ini`:

```ini
[Integrations]
bEnableTrueGazeCooperation=true
```
