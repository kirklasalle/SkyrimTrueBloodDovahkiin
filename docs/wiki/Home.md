# True Blood Dovahkiin Wiki

<p align="center">
  <img src="https://raw.githubusercontent.com/kirklasalle/SkyrimTrueBloodDovahkiin/main/docs/images/trueblood_hero_banner.png" alt="True Blood Dovahkiin Hero Banner" width="900" />
</p>

Welcome to the official documentation Wiki for **True Blood Dovahkiin** (`SkyrimTrueBloodDovahkiin`).

**Play *Skyrim* as a mortal follower—not the Dragonborn.** An autonomous Nord warrior (**Hrolfrik Storm-Blade**) walks Skyrim as the True Dragonborn, claiming the Main Quest and Dragon Souls on a living calendar. Ride out of Helgen (`MQ101`) or adopt any existing save, track him through courier broadsheets and innkeeper rumors, fight beside him at the Western Watchtower, outplay four named rivals (`Torbjorn`, `Astrid`, `Bror`, `Svenja`) for one of **4 seats** in his Shield-Company (while keeping your personal vanilla followers), survive mortal Bleedout or Lineage succession, and march all the way to Skuldafn and Sovngarde.

### Classic Skyrim, Re-Engineered for 2026
- **Zero-Papyrus C++23 Engine:** Pure SDK-free simulation (`src/Core/`, `10/10` CTest) + multi-runtime `CommonLibSSE-NG v7.5.4` SKSE64 DLL for SE, AE (`1.7.104+`), and VR.
- **Native AI Mastery & 1500u Seam:** Conducts Skyrim's native `AIProcess`, `TESPackage`, `LinkedRef`, and `TESCombatStyle` with a `0.50s` VTable heartbeat (`0x0AD`/`0x0AF`), 3D Shout cone-safety, and corridor anti-blocking.
- **Lock-Free Combat Atomics & Transactional Co-Save v10 (`'TBDV'`):** Combat telemetry runs lock-free on `HandleHealthDamage` (`0x104`/`0x106`), quick-load tasks cancel deterministically via `_sessionEpoch`, *The Dovahkiin Dispatch* & *Tracker's Ledger* render dynamically via live Scaleform `BookMenu` text injection, and a zero-SkyUI **`Ctrl+F8`** configuration panel (avoiding Community Shaders `F10` / SkyrimCinema `Shift+F10`) + **`G`** tactical squad orders control everything in-game.
- **Clean-Room Python ESL, Dialogue & `SkyrimTrueGaze` v1/v2 AI:** Deterministic `Build-TrueBloodEsl.py` (`0x201`, `FormVer 44`, `Skyrim.esm` only, `8`-byte `.seq`, `36` timing `.wav`s across Innkeeper rumors & Hrolfrik's `TBD_DB` 7 dialogue branches) + dynamic C ABI v1/v2 cooperation with `TrueGaze.dll`.
- **Living-World Agency, Survival Mode & Follower Rewards:** Fly-on-the-Wall daily circadian routines (sleep, cook/eat, alchemy potions & poisons, smithing, fishing, hunting), wilderness Campfire+Bedroll pitching & cold-hold warmth, `10` Premier Sidequests, Guild/War readiness, strategic milestone autosaves, a diegetic Last-Known-Sighting map pin (Dispatch / Rumor / LoS only), and follower service-day (`3d`/`7d`/`14d`) & plot artifact rewards (`35` `tbd*` console commands).

---

## Quick Navigation

| Guide | What You'll Learn |
| :--- | :--- |
| [[Installation & Mid-Save Adoption|Installation-and-Mid-Save-Adoption]] | Clean setup via `TrueBloodManager.bat`, preflight checks, New Game vs. Mid-Save adoption, and reversible `tbduninstall`. |
| [[Campaign & World Timeline|Campaign-and-World-Timeline]] | The 15-node living-world campaign, Western Watchtower Days 2–4 prospect, asymmetric scaling, and Skuldafn climax. |
| [[Follower Economy & Mortality|Follower-Economy-and-Mortality]] | The `0 → 2 → 4` slot progression, four named rivals, `+25.0` Worthiness Slot-Challenge, True Death vs. Lineage, and Dragonborn Heroic Retreat. |
| [[Configuration & Customization|Configuration-and-Customization]] | Complete `TrueBloodDovahkiin.ini` reference, `Ctrl+F8` Configuration Panel, `G` Squad Orders, Agency, Survival Camping & Rewards. |
| [[Console Commands Reference|Console-Commands-Reference]] | All **35** live `tbd*` diagnostic, campaign, follower, appearance, agency, and lifecycle commands. |
| [[SkyrimTrueGaze Cooperation|SkyrimTrueGaze-Cooperation]] | Automatic soft-integration when `TrueGaze.dll` (v1/v2 ABI) is installed. |
| [[Architecture & Developer Guide|Architecture-and-Developer-Guide]] | Deep dive into `src/Core/`, `src/Engine/`, `DMDirective` bus, hysteresis seam, Co-Save v10 `'TBDV'` format, and clean-room Python ESL compiler. |
| [Complete Player Guide (`docs/PLAYER_GUIDE.md`)](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/blob/main/docs/PLAYER_GUIDE.md) | Exhaustive illustrated player handbook covering every mechanic, rival, node, console command & climax path. |
| [Comprehensive Developer Guide (`docs/DEVELOPER_GUIDE.md`)](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/blob/main/docs/DEVELOPER_GUIDE.md) | Verbose C++23, SKSE64 hook/concurrency, Co-Save v10, ESL binary spec & `TrueGaze` v1/v2 ABI reference. |
| [Master Test Checklist (`docs/TEST_CHECKLIST.md`)](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin/blob/main/docs/TEST_CHECKLIST.md) | Full automated, SSEEdit, installer security & live in-game QA checklist. |
| [[Troubleshooting & FAQ|Troubleshooting-and-FAQ]] | Log locations (`SKSE` & installer traces), mouse/HUD tips, SSEEdit checks, and common save-sync answers. |

---

## Core Design Pillars (v1.3.0)

1. **You Are Not the Dragonborn:** Mirmulnir's soul and Word Wall absorption are redirected cleanly to **Hrolfrik Storm-Blade** when he fights beside you (or remain unclaimed when he is absent).
2. **Engine-Native Skyrim AI:** Built directly on vanilla `TESPackage`, `AIProcess`, and `TESCombatStyle` primitives—plus custom cone-safety and doorway anti-blocking logic—rather than heavyweight Papyrus polling loops.
3. **Mortal Stakes:** In Hardcore / Lineage modes, lethal damage triggers real bleedout rescue windows, **True Death**, or **Lineage Reincarnation** with a **Hall of the Fallen** memorial—and if Hrolfrik falls to `0 HP` unrescued, he executes a **Heroic Retreat** (2–4 days wounded recovery) or escalates Alduin's threat.
4. **Mid-Save Respect & Clean Removal:** Adopts any existing save proportionally based on actual vanilla quests already completed (`MQ101`–`MQ305`), and cleanly restores vanilla control if you uninstall.

---

> **Official Website:** [skyrimtrueblooddovahkiin.com](https://skyrimtrueblooddovahkiin.com) · **Source Repository:** [kirklasalle/SkyrimTrueBloodDovahkiin](https://github.com/kirklasalle/SkyrimTrueBloodDovahkiin)
