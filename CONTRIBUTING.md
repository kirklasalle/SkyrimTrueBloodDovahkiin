# Contributing to True Blood Dovahkiin

Thank you for helping improve **True Blood Dovahkiin** (`SkyrimTrueBloodDovahkiin`)—the C++23 / SKSE / CommonLibSSE-NG Dungeon Master & Living-World Follower mod for *The Elder Scrolls V: Skyrim* (SE / AE / VR).

---

## Ground Rules & Architecture Contract

Before opening a Pull Request, please keep these architectural invariants intact:

1. **Zero-Papyrus Runtime:** Do **not** introduce `.pex` / `.psc` Papyrus quest or AI controller scripts. All campaign logic, follower slots, mortality, and AI packages run natively in C++23 via SKSE + CommonLibSSE-NG (`DMDirective` bus + deferred task execution).
2. **Clean-Room Binary ESL:** `TrueBloodDovahkiin.esl` is compiled deterministically by [`scripts/Build-TrueBloodEsl.py`](scripts/Build-TrueBloodEsl.py). Never commit opaque binary edits to the `.esl` without matching updates to the Python compiler and `--verify-only` checks.
3. **Vanilla Master Discipline:** Keep `Skyrim.esm` as the sole master record in `TrueBloodDovahkiin.esl`. Soft cross-mod integrations (such as SkyrimTrueGaze / TrueGaze) are discovered at runtime by plugin lookup and must degrade cleanly when absent.
4. **Co-Save Safety & Uninstall Integrity:** Every serialization change to the `TBDH` SKSE co-save chunk must preserve backward-compatible version handling and cleanly restore vanilla globals/quests when `tbduninstall` runs.

---

## Development Setup & Build Verification

### Prerequisites

- Windows 10/11 + Visual Studio 2022 (`MSVC` with C++23 support)
- CMake `>= 3.24` & `Ninja` (or Visual Studio generator)
- Python `3.10+` (for [`scripts/Build-TrueBloodEsl.py`](scripts/Build-TrueBloodEsl.py))
- *Optional:* Local Skyrim SE/AE/VR installation + SKSE64 + Address Library for live runtime testing

### Build & Run Tests Locally

```powershell
# 1. Configure & build Release (includes CommonLibSSE-NG DLL when dependencies are present)
cmake --preset release
cmake --build --preset release

# 2. Run the standalone CTest unit & domain simulation suite (no Skyrim install required)
ctest --preset release --output-on-failure

# 3. Verify deterministic ESL binary compilation
python scripts/Build-TrueBloodEsl.py --verify-only
```

For clean deployment into a local Skyrim installation, run `TrueBloodManager.bat` (Option `[6]` rebuilds ESL + Release DLL + CTest, Option `[2]` performs a SHA-256 verified install).

---

## Pull Request Checklist

- [ ] All standalone unit tests pass (`ctest --preset release --output-on-failure`).
- [ ] `python scripts/Build-TrueBloodEsl.py --verify-only` passes cleanly.
- [ ] No Skyrim save files (`.ess`, `.skse`), local build directories (`build/`), or personal logs are committed.
- [ ] Documentation in `docs/`, `docs/wiki/`, or `README.md` is updated if behavior, INI keys, or `tbd*` console commands changed.
- [ ] Commit messages use concise imperative subjects (e.g., `Fix Western Watchtower dragon landing hysteresis`).

---

## Reporting Bugs & Suggesting Features

- Use our structured GitHub Issue Forms (`Bug Report` / `Feature Request`) under `.github/ISSUE_TEMPLATE/`.
- For runtime bugs, please attach `TrueBloodDovahkiin.log` (`Documents\My Games\Skyrim Special Edition\SKSE\TrueBloodDovahkiin.log`) and your active mod/plugin order.
