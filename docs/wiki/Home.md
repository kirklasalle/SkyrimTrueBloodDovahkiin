# True Blood Dovahkiin Wiki

<p align="center">
  <img src="https://raw.githubusercontent.com/kirklasalle/SkyrimTrueBloodDovahkiin/main/docs/images/trueblood_hero_banner.png" alt="True Blood Dovahkiin Hero Banner" width="900" />
</p>

Welcome to the official documentation Wiki for **True Blood Dovahkiin** (`SkyrimTrueBloodDovahkiin`)—a native **C++23 / SKSE64 / CommonLibSSE-NG** mod for *The Elder Scrolls V: Skyrim* (SE, AE, and VR) with **zero Papyrus scripts** and a single clean-room light plugin (`TrueBloodDovahkiin.esl`, `Skyrim.esm` master only).

Instead of making you the chosen hero of legend, an AI-driven Nord Dragonborn named **Hrolfrik Storm-Blade** walks Skyrim right alongside—and ahead of—you. You survive Helgen in the prison cart, lose access to the Main Questline as your birthright, and **earn your seat** among Hrolfrik's growing shield company (`0 → 2 → 4` follower slots) by tracking tavern rumors, broadsheet dispatches, and battlefield courage.

---

## Quick Navigation

| Guide | What You'll Learn |
| :--- | :--- |
| [[Installation & Mid-Save Adoption|Installation-and-Mid-Save-Adoption]] | Clean setup via `TrueBloodManager.bat`, preflight checks, New Game vs. Mid-Save adoption, and reversible `tbduninstall`. |
| [[Campaign & World Timeline|Campaign-and-World-Timeline]] | The 15-node living-world campaign, Western Watchtower Days 2–4 prospect, asymmetric scaling, and Skuldafn climax. |
| [[Follower Economy & Mortality|Follower-Economy-and-Mortality]] | The `0 → 2 → 4` slot progression, four named rivals, `+25.0` Worthiness Slot-Challenge, True Death vs. Lineage, and Dragonborn Heroic Retreat. |
| [[Configuration & Customization|Configuration-and-Customization]] | Complete `TrueBloodDovahkiin.ini` reference, `F10` Configuration Panel, `G` Squad Orders, and 2-line paged HUD rumors. |
| [[Console Commands Reference|Console-Commands-Reference]] | All 27 live `tbd*` diagnostic, campaign, follower, and lifecycle commands. |
| [[SkyrimTrueGaze Cooperation|SkyrimTrueGaze-Cooperation]] | Automatic soft-integration when `SkyrimTrueGaze.dll` / `SkyrimTrueGaze.esp` is installed. |
| [[Architecture & Developer Guide|Architecture-and-Developer-Guide]] | Deep dive into `src/Core/`, `src/Engine/`, `DMDirective` bus, hysteresis seam, Co-Save v7 `'TBDV'` format, and clean-room Python ESL compiler. |
| [Complete Player Guide (`docs/PLAYER_GUIDE.md`)](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/blob/main/docs/PLAYER_GUIDE.md) | Exhaustive illustrated player handbook covering every mechanic, rival, node, console command & climax path. |
| [Comprehensive Developer Guide (`docs/DEVELOPER_GUIDE.md`)](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/blob/main/docs/DEVELOPER_GUIDE.md) | Verbose C++23, SKSE64 hook/concurrency, Co-Save v7, ESL binary spec & `TrueGaze` ABI reference. |
| [Master Test Checklist (`docs/TEST_CHECKLIST.md`)](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/blob/main/docs/TEST_CHECKLIST.md) | Full automated, SSEEdit, installer security & live in-game QA checklist. |
| [[Troubleshooting & FAQ|Troubleshooting-and-FAQ]] | Log locations (`SKSE` & installer traces), mouse/HUD tips, SSEEdit checks, and common save-sync answers. |

---

## Core Design Pillars (v1.2.0)

1. **You Are Not the Dragonborn:** Mirmulnir's soul and Word Wall absorption are redirected cleanly to **Hrolfrik Storm-Blade** when he fights beside you (or remain unclaimed when he is absent).
2. **Engine-Native Skyrim AI:** Built directly on vanilla `TESPackage`, `AIProcess`, and `TESCombatStyle` primitives—plus custom cone-safety and doorway anti-blocking logic—rather than heavyweight Papyrus polling loops.
3. **Mortal Stakes:** In Hardcore / Lineage modes, lethal damage triggers real bleedout rescue windows, **True Death**, or **Lineage Reincarnation** with a **Hall of the Fallen** memorial—and if Hrolfrik falls to `0 HP` unrescued, he executes a **Heroic Retreat** (2–4 days wounded recovery) or escalates Alduin's threat.
4. **Mid-Save Respect & Clean Removal:** Adopts any existing save proportionally based on actual vanilla quests already completed (`MQ101`–`MQ305`), and cleanly restores vanilla control if you uninstall.

---

> **Official Website:** [skyrimtrueblooddovahkiin.com](https://skyrimtrueblooddovahkiin.com) · **Source Repository:** [kirklasalle/SkyrimTrueBloodDovahkiin](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin)
