# Troubleshooting & FAQ

---

## Where Are the Log Files?

| Log | Path | When to Check |
| :--- | :--- | :--- |
| **SKSE Plugin Runtime Log** | `Documents\My Games\Skyrim Special Edition\SKSE\TrueBloodDovahkiin.log` | Crashes, campaign node state, quest adoption, soul absorption hooks, or TrueGaze detection. |
| **Installer & Preflight Trace Log** | `C:\ProgramData\TrueBloodDovahkiin\logs\` | `TrueBloodManager.bat` / `Manage-TrueBlood.ps1` SHA-256 verification, `plugins.txt` edits, or permission errors. |

You can view recent entries from both logs directly from **`TrueBloodManager.bat` → Option `[7]`**.

---

## Frequently Asked Questions

### Can I install True Blood Dovahkiin on an existing Skyrim save?
**Yes.** On load, the Dungeon Master inspects your actual completed vanilla Main Quest stages (`MQ101`–`MQ305`) and places Hrolfrik proportionally so early-game saves (e.g., having only cleared Helgen and visited a town or two) keep the Watchtower, High Hrothgar, and most of the Main Quest ahead of you. See [[Installation & Mid-Save Adoption|Installation-and-Mid-Save-Adoption]].

### Alduin / Main Quest felt too fast or already finished on an older save—what happened?
Earlier prototypes fixed that exact edge case! As of `v1.1.2` / `v1.2.0`, mid-save adoption scales from **real vanilla Main Quest completion** rather than elapsed player days alone. Use `tbdstatus` to inspect your live campaign node and `tbdfallback` / `tbdadopt` if testing recovery scenarios.

### Rumor text in the top-left corner vanishes too fast or gets truncated
`v1.2.0+` defaults `bUseModalRumorDialog=false` for clean, non-intrusive gameplay notifications, replacing long single-line truncation with **two staggered HUD beats (`2.4s` apart)** plus full archival in *The Tracker's Ledger*. If you prefer modal reading boxes for accessibility, toggle `bUseModalRumorDialog=true` in `TrueBloodDovahkiin.ini` or press **`Ctrl+F8`** in-game.

### Are M1 / M2 mouse buttons swapped by True Blood Dovahkiin?
**No.** True Blood Dovahkiin does not hook mouse buttons (`M1`/`M2`) or combat attack bindings. Only optional keyboard scancodes (`Ctrl+F8` = `66` with modifier `2`, `G` = `34` by default) are listened to, and both can be changed or unbound in `TrueBloodDovahkiin.ini`. If mouse inputs appear swapped, test launching with `TrueBloodDovahkiin.esl` / `.dll` disabled or check your Skyrim `ControlMap_Custom.txt` / ENB / overlay settings.

### Can I still recruit my own personal Skyrim follower?
**Yes.** Your vanilla follower slot remains intact alongside Hrolfrik's `0 → 2 → 4` shield company.

### How does SSEEdit (`xEdit`) treat `TrueBloodDovahkiin.esl`?
`TrueBloodDovahkiin.esl` is compiled from scratch by `scripts/Build-TrueBloodEsl.py` (`FormVer 44`, `ESL` flag `0x201`, sole master `Skyrim.esm`). If you inspect or check it in SSEEdit (`Check for Errors`) on your local modlist, please share any findings on [GitHub Issues](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/issues/new/choose).

### How do I uninstall cleanly without corrupting my save?
1. Run `tbduninstall` in the Skyrim console (`~`), save your game, and exit to desktop.
2. Run **`TrueBloodManager.bat` → Option `[3]` Clean Uninstall / Remove from Skyrim**.
3. Your `backups\` folder under the mod directory retains automatic timestamped backups of your saves and `plugins.txt` created prior to installation.
