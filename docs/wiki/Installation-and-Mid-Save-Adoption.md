# Installation & Mid-Save Adoption

**True Blood Dovahkiin** (`v1.2.0`) installs cleanly into any *Skyrim Special Edition*, *Anniversary Edition*, or *Skyrim VR* setup that has **SKSE64** and **Address Library for SKSE Plugins**, and works equally well on a **brand-new Helgen Cart start** or an **existing mid-game save**.

---

## Requirements

| Component | Notes |
| :--- | :--- |
| **Skyrim SE / AE / VR** | Verified on Steam SE/AE `1.7.104.0` (CommonLibSSE-NG multi-runtime support for `1.5.97`, `1.6.x`, `1.7.x`, VR). |
| **SKSE64** | Loader matching your `SkyrimSE.exe` runtime version (`skse64_loader.exe`). |
| **Address Library** | Matches your runtime (e.g., `versionlib-1-7-104-0.bin` for `1.7.104.0`). **Skyrim VR** also requires *VR Address Library* and *Skyrim VR ESL Support* so `.esl` light masters load cleanly. |
| **VC++ 2022 Redistributable (x64)** | Standard Windows x64 runtime for native C++23 DLLs. |

No Papyrus frameworks (`MCM`, `SkyUI`, `JContainers`, `PapyrusUtil`) are strictly required, and `TrueBloodDovahkiin.esl` depends **only** on `Skyrim.esm`.

---

## Recommended Setup with `TrueBloodManager.bat`

For Windows users, [`TrueBloodManager.bat`](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/blob/main/TrueBloodManager.bat) runs preflight verification, SHA-256 integrity checks, automatic backups, and trace logging.

```text
============================================================
 True Blood Dovahkiin - Preflight & Health Check
============================================================
  [1] Play Skyrim (via skse64_loader.exe)
  [2] Clean Install / Update True Blood Dovahkiin
  [3] Clean Uninstall / Remove from Skyrim
  [4] Re-run Preflight & Health Diagnostics
  [5] Backup Skyrim Saves & plugins.txt Now
  [6] Rebuild ESL + Release DLL + CTest from Source
  [7] View Recent Trace Logs (Installer + Skyrim Plugin)
  [0] Exit
```

### Deployed File Footprint

When installed (`Option [2]` or [`scripts/Manage-TrueBlood.ps1`](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/blob/main/scripts/Manage-TrueBlood.ps1)), the mod places a minimal set of files into your Skyrim `Data\` folder:

- `Data\TrueBloodDovahkiin.esl` — Light plugin (`0x201` / ESL-flagged, zero Papyrus scripts)
- `Data\SEQ\TrueBloodDovahkiin.seq` — Dialogue start-enabled sequence file
- `Data\SKSE\Plugins\TrueBloodDovahkiin.dll` — Native C++23 Dungeon Master runtime
- `Data\SKSE\Plugins\TrueBloodDovahkiin.ini` — User-editable configuration file
- `Data\Sound\Voice\TrueBloodDovahkiin.esl\...` — Silent dialogue timing placeholders so subtitle lines stay readable

Installer trace logs and automatic save backups are stored under the repository's `logs\` and `backups\` directories (and `Data\SKSE\Plugins\TrueBloodDovahkiin\install_manifest.json`).

---

## New Game vs. Mid-Save Adoption

### Option A: Traditional New Game (Helgen Cart Start)

1. Launch Skyrim via `skse64_loader.exe` (`Option [1]` in `TrueBloodManager.bat`).
2. Ride the prison cart into Helgen and escape normally—nothing breaks the opening sequence.
3. Once you step into Skyrim (`Riverwood` / `Whiterun`), the **Living-World Campaign** begins at **Day 0–1**:
   - Visit inns (`The Bannered Mare`, `Sleeping Giant Inn`) and ask `"Any word on the Nord Dragonborn?"` to hear live campaign rumors.
   - Receive or read **The Dovahkiin Dispatch** (courier broadsheet) and **The Tracker's Ledger** to track Hrolfrik's travel vector.
   - Intercept the **Western Watchtower dragon attack** around **Days 2–4** to prove yourself under fire.

### Option B: Existing Mid-Game Save Adoption

True Blood Dovahkiin inspects your save's **real completed vanilla Main Quest stages** (`MQ101` through `MQ305`) before Hrolfrik takes over:

- **Proportional Sync:** If you have only cleared Helgen and visited a couple of towns, Hrolfrik starts near the beginning (`Watchtower` / `High Hrothgar`) so you still experience the vast majority of the campaign at his side—never immediately skipping to Alduin's death on an early save.
- **Post-Watchtower Saves:** If you already defeated Mirmulnir or visited High Hrothgar yourself, the Dungeon Master maps your exact vanilla progress onto the corresponding campaign node (`Node 2+`) and carries forward cleanly.
- **Manual Adoption Command:** You can also trigger or inspect adoption timing using the `tbdadopt` console command.

---

## Clean & Graceful Uninstall (`tbduninstall`)

Because True Blood Dovahkiin runs with **zero baked Papyrus scripts**, you can remove it safely even mid-playthrough:

1. *(Optional, in-game)* Open the console (`~`) and run `tbduninstall` before saving. This cleanly disengages Hrolfrik's packages, releases rival followers, clears custom global overrides, and hands Main Quest continuity back to vanilla Skyrim. Save your game.
2. Quit Skyrim to desktop.
3. Run `TrueBloodManager.bat` → **Option `[3]` Clean Uninstall / Remove from Skyrim** (or disable `TrueBloodDovahkiin.esl` and `TrueBloodDovahkiin.dll` in your mod manager).

For full migration flow details, see [[Architecture & Developer Guide|Architecture-and-Developer-Guide]].
