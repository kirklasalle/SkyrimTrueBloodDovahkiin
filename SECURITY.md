# Security Policy

## Supported Versions

Only the latest release branch (`main`, currently **v1.2.x**) receives active patches and security hardening.

| Version | Supported |
| :--- | :--- |
| `1.2.x` (`main`) | Yes |
| `< 1.2.0` | No (upgrade via `TrueBloodManager.bat`) |

---

## Scope & Threat Model

**True Blood Dovahkiin** ships as:

1. A native C++23 SKSE64 plugin DLL (`TrueBloodDovahkiin.dll`) running inside the *Skyrim Special Edition / Anniversary Edition / VR* process (`SkyrimSE.exe` / `SkyrimVR.exe`).
2. A lightweight plugin (`TrueBloodDovahkiin.esl`) compiled deterministically via [`scripts/Build-TrueBloodEsl.py`](scripts/Build-TrueBloodEsl.py).
3. Local Windows deployment helpers (`TrueBloodManager.bat` and [`scripts/Manage-TrueBlood.ps1`](scripts/Manage-TrueBlood.ps1)).

Because SKSE DLLs execute native x86-64 code with full user-session privileges and parse external files (INI configuration, JSON/save co-save streams, and cross-mod plugin records), security reports regarding memory safety, save-file corruption, parser edge cases, or installer path handling are treated seriously.

---

## Reporting a Vulnerability

**Please do not disclose security vulnerabilities or crash/memory-corruption exploits in public GitHub Issues.**

Instead, please report them privately via:

1. **GitHub Private Vulnerability Reporting** (*Security → Advisories → Report a vulnerability*) on [`kirklasalle/SkyrimTrueBloodDovahkiin`](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/security/advisories/new), or
2. Direct contact with the repository maintainer (`@kirklasalle`) with `[SECURITY]` in the subject line.

Please include:

- Skyrim runtime version (`1.5.97`, `1.6.x`, `1.7.104.0`, VR) and mod version
- Minimal reproduction steps or malformed input (`INI` / co-save / command string)
- Crash log (`CrashLogger` / `NetScriptFramework`) and `TrueBloodDovahkiin.log`

You can expect an initial acknowledgment within **72 hours** and coordinated fix + release notes prior to public disclosure.
