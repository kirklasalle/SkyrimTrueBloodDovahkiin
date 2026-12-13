# World, Campaign & Mortality Specification — *True Blood Dovahkiin*

## 1. The 15-Node Canonical Campaign Graph

The DM drives the Dragonborn along 15 canonical milestones defined in [CampaignGraph.json](file:///d:/Projects/GameDevelopment/SkyrimTrueBloodDovahkiin/config/CampaignGraph.json):

![15-Node Campaign Graph Diagram](images/diagram_campaign_graph.svg)

| # | Node ID | Act | Hold | Recommended Party | Key World / Story Beat |
| :-: | :--- | :--- | :--- | :-: | :--- |
| 0 | `HelgenExit` | Prologue | Falkreath | 0 | Player exits cave; `MQ101` ends; player MQ suppressed. |
| 1 | `Riverwood` | Act 1 | Whiterun | 0 | First rumors circulate of a lone Nord warrior asking after the dragon. |
| 2 | `BleakFallsBarrow` | Act 1 | Whiterun | 0 | Dragonborn braves the barrow alone for the Dragonstone (interceptable if player sprints!). |
| 3 | `WhiterunGate` | Act 1 | Whiterun | 0 | Reports to Dragonsreach; Whiterun gate guard state opens cleanly. |
| 4 | **`WesternWatchtower`** | **Act 1** | **Whiterun** | **0** | **Days 2–4 Prospect:** Mirmulnir attacks; Dragonborn absorbs first soul; player can earn `BattleWitnessed`. |
| 5 | `HighHrothgar` | Act 2 | Whiterun | 2 | Rapid ascent begins; Greybeards’ sky-thunder rings; Dragonborn unlocks `0 → 2` follower slots. |
| 6 | `Ustengrav` | Act 2 | Hjaalmarch | 2 | Horn of Jurgen Windcaller recovered; Delphine contact established. |
| 7 | `Kynesgrove` | Act 2 | Eastmarch | 3 | Sahloknir resurrected by Alduin and slain; party expands toward 3 slots. |
| 8 | `ThalmorEmbassy` | Act 2 | Haafingar | 3 | Dragonborn infiltrates Embassy with Blades intelligence. |
| 9 | `RiftenRatway` | Act 2 | The Rift | 4 | Esbern extracted; company reaches full `4/4` warband capacity. |
| 10 | `SkyHavenTemple` | Act 3 | The Reach | 4 | Alduin’s Wall deciphered; Dragonbone/Nordic gear tier unlocked. |
| 11 | `ThroatOfTheWorld` | Act 3 | Whiterun | 4 | Elder Scroll vision & `Dragonrend` duel against Alduin. |
| 12 | `DragonsreachTrap` | Act 3 | Whiterun | 4 | Odahviing trapped and bound in Dragonsreach. |
| 13 | `Skuldafn` | Act 3 | Eastmarch | 4 | Final portal breach; high-Trust companions earn passage. |
| 14 | `Sovngarde` | Act 3 | Sovngarde | 4 | Final battle in the Hall of Valor against Alduin. |

---

## 2. Keeping the Watchtower Prospect + Rapid Post-Watchtower Ascent

* **Pre-Watchtower (`HelgenExit` → `WesternWatchtower`):** Deliberately paced inside a **Day 2.0 to Day 4.0** window (`fWatchtowerWindowStartDays` / `fWatchtowerWindowEndDays`). The Nord Dragonborn begins at **Level 11** with **0 followers**, making Mirmulnir a terrifying, winnable-with-help baptism of fire.
* **Post-Watchtower (`HighHrothgar` → `Sovngarde`):** Once Mirmulnir’s soul is absorbed, travel and progression accelerate by `fPostWatchtowerSpeedMultiplier` (`1.65x` default). Shouts unlock rapidly (`UnrelentingForce` → `WhirlwindSprint` → `FireBreath` → `BecomeEthereal` → `ClearSkies` → `Dragonrend` → `CallDragon`), and armor tiers step up across Acts (`IronAndStuddedNord` → `SteelPlateVanguard` → `NordicCarvedWarlord` → `DragonboneDovahkiin`).
* **Asymmetric Mythic Scaling:**
  $$\text{DragonbornLevel} = \text{clamp}\big(\max(\text{ActFloor},\ \text{PlayerLevel} + \text{Offset}),\ \text{ActFloor},\ \text{ActCeiling}\big)$$
  With `Offset = +8`, he fights like a mythic hero against dragons while still needing his four followers to watch his flanks and sustain prolonged dungeon battles.

---

## 3. Vanilla Main Quest Bridge (`VanillaMQBridge`) Rules

1. **Zero Vanilla Quest Pollution:** `MQ102`–`MQ306` never activate in the player’s journal. Guards do not falsely hail the player as Dovahkiin.
2. **Engine World-State Sync:** When the Dragonborn reaches `WhiterunGate` / `WesternWatchtower`, C++ unlocks Whiterun access, enables random dragon encounters, fires Greybeard sky-thunder, and lifts Jarl Balgruuf’s Civil War prerequisite gate.
3. **Dragon Soul Redirection:** Dying dragons check proximity of the Nord Dragonborn:
   - *Dragonborn Present:* Soul absorption FX + Shout progression route to the Dragonborn NPC.
   - *Dragonborn Absent:* Soul remains locked; corpse stays fleshed as an **Unclaimed Dragon Corpse** the player can report in person for Trust + Dragonborn growth.
4. **Word Wall Suppression:** Player approaching a Word Wall sees the glowing runes but cannot absorb them; instead, logging a **Word Wall Sighting** lets the player guide or inform the Dragonborn.

---

## 4. Dual Mortality & Vulnerability Matrix

### 4.1 Player Mortality (`MortalityMode`)
* **Stage 1 (Always Active):** Lethal hits stop at `1 HP` and force **Follower Bleedout** (`22s` default). If the Dragonborn or squadmates stabilize you or clear combat, you stand up with a lingering **Trauma/Wound** penalty.
* **Stage 2 (`Standard`):** Bleedout expiry or execution → true player death (reload save).
* **Stage 2 (`Lineage`):** Bleedout expiry → logs `FallenCharacterRecord` in **Hall of the Fallen**, drops a persistent Fallen Remains chest preserving non-quest gear (while retaining *The Dovahkiin Dispatch* & *The Tracker's Ledger*), advances the DM clock by `3.5` days (the Dragonborn marches on!), restores vitals, relocates you to Riverwood, and opens character creation (`RaceSexMenu`) as a non-destructive soft successor transition in the **same living timeline**.

### 4.2 Dragonborn Combat Vulnerability (`VulnerabilityMode`)
* **`HeroicRetreat` *(Default)*:** If the Dragonborn hits `0 HP` in live combat or fails a severe macro encounter, he enters prolonged second-wind bleedout; if unsupported, he executes a tactical withdrawal to the nearest Hold inn for **2–4 days of Wounded Recovery** (`fDragonbornRecoveryDays = 3.0`), stalling campaign momentum and risking companion attrition without soft-locking Skyrim.
* **`HardcoreAlduinEscalation` *(Optional)*:** Every time the Dragonborn falls in combat, `AlduinThreatState` spikes (`+18%` to `+25%`), escalating world danger, raising macro encounter lethality, shortening safe recovery windows, and publishing urgent warnings in *The Dovahkiin Dispatch*. Reaching `100%` Alduin Threat triggers World-Crisis state.

---

## 5. Skuldafn & Sovngarde Dual Climax

* **Earned Passage:** Reaching `Lieutenant` rank / high Trust before `DragonsreachTrap` earns the player and surviving squadmates passage to Skuldafn alongside the Dragonborn, facing Tsun’s test at the Whalebone Bridge together.
* **The Legend Ending:** If a sworn player dies heroically holding Skuldafn’s courtyard gate while the Dragonborn enters the portal, the player awakens in **Sovngarde in spirit** to fight beside the Dragonborn in the final stand against Alduin.

---

## 6. `0 → 4` Shield-Company Economy & Any-Save Adoption (`v1.2.0`)

![0 to 4 Roster and Dual Mortality Diagram](images/diagram_roster_mortality.svg)

* **Four Named Rivals:** Post-Watchtower combat telemetry dynamically recruits **Torbjorn Iron-Shield** (Vanguard, `0x000810`), **Astrid Swift-String** (Ranged, `0x000811`), **Bror Dawn-Keeper** (Healer, `0x000812`), and **Svenja Trail-Eye** (Scout, `0x000813`).
* **Worthiness Slot-Challenge:** When all 4 slots are occupied by NPC rivals, a player whose Worthiness exceeds the weakest NPC's Trust by at least `+25.0` can win their seat in the Shield-Company via Slot-Challenge.
* **Any-Save Adoption & `TrueGaze` Synergy:** Existing saves reconcile equitably via `SaveStateReconciler` without corrupting completed vanilla progress (post-Watchtower adoption grants `+25` Watchtower merit plus `+45..+90` veteran renown so late-game players immediately qualify for `Sworn Shield`/`Lieutenant`), and optional `SkyrimTrueGaze` cooperation awards `+5 Worthiness` per milestone for sustained mutual eye contact with the Dragonborn.
