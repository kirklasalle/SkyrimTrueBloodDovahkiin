# Follower Economy & Mortality

You do **not** start inside the Dragonborn's warband. **Hrolfrik Storm-Blade** caps his shield company at **4 companions total** and expands his ranks as his fame grows—while rival adventurers compete for every seat.

<p align="center">
  <img src="https://raw.githubusercontent.com/kirklasalle/SkyrimTrueBloodDovahkiin/main/docs/images/trueblood_shield_company.png" alt="Hrolfrik Storm-Blade towering over his 0->4 Shield-Company at camp" width="900" />
</p>

---

## The `0 → 2 → 4` Slot Progression

<p align="center">
  <img src="https://raw.githubusercontent.com/kirklasalle/SkyrimTrueBloodDovahkiin/main/docs/images/diagram_roster_mortality.svg" alt="Follower Economy, Rivals, and Mortality State Machine" width="920" />
</p>

| Campaign Stage | Active Slots | How You Earn a Seat |
| :--- | :---: | :--- |
| **Start (`Node 0`)** | `0` | Prove yourself in rumors, road skirmishes, or at the **Western Watchtower**. |
| **Early Campaign (`Post-Watchtower`)** | `2` | Hrolfrik opens his initial 2-person shield vanguard; early Trust earns trial membership. |
| **Mid-to-Late Campaign** | `4` | Full 4-companion warband unlocked as dragons and Thalmor threats escalate. |

### The 4 Named Rival Companions

| Rival Name | Archetype | FormID (`TrueBloodDovahkiin.esl`) | Role in Company |
| :--- | :--- | :--- | :--- |
| **Torbjorn Iron-Shield** | Heavy Vanguard | `0x000810` | Frontline tank & shield wall anchor |
| **Astrid Swift-String** | Ranged Archer | `0x000811` | Flanking bow support & dragon grounding |
| **Bror Dawn-Keeper** | Restoration / Support | `0x000812` | Battlefield wards & bleedout triage |
| **Svenja Trail-Eye** | Recon Scout | `0x000813` | Road scouting & flank watch |

- **Worthiness Slot-Challenge (`+25.0` Trust Margin):** When all `4` slots are occupied by rivals, you can still win your way in by outperforming the weakest-trust rival by a **`+25.0` Trust Margin** (fighting alongside Hrolfrik, reviving fallen allies, surviving Watchtower/dragon battles) or by stepping in when a fatal battle leaves an open vacancy.
- **Follower Service Rewards, Plot Artifacts & Need Provisioning (`tbdrewards`):** Surviving inside any of the 4 company slots accrues service days and unlocks tiered gifts (**3d** Vigorous Healing Potions x2, **7d** Skyforge Steel Sword, **14d** Elven Sword), major campaign artifacts (**Watchtower** Amulet of Talos, **Ustengrav** Elixirs of Resist Fire x2, **Kynesgrove** Glass Sword, **Throat of the World** Ebony Sword, **Sovngarde** Daedric Sword), plus generous emergency provisions (potions when `<55% HP`, Venison Stew + Torch when freezing/starving in Survival Mode, or a spare Skyforge blade if your weapon is weak).
- **Your Own Personal Follower System Stays Intact:** Being the Dragonborn's companion does **not** break Skyrim's vanilla follower mechanics for *your* character—you can still recruit an NPC companion of your own under standard vanilla limits alongside Hrolfrik's company (`tbdorder` manages squad stances cleanly).

---

## Mortality, Bleedout & Lineage Mode

<p align="center">
  <img src="https://raw.githubusercontent.com/kirklasalle/SkyrimTrueBloodDovahkiin/main/docs/images/trueblood_bleedout_rescue.png" alt="Hrolfrik Storm-Blade and Shield-Company defending a wounded mortal traveler in Follower Bleedout" width="900" />
</p>

In **True Blood Dovahkiin**, both **you** and Hrolfrik's **4 NPC rivals** are mortal:

1. **Lethal Hit Interception & Bleedout (`22s` Window):** Incoming lethal hits (`Actor::HandleHealthDamage`) drop the player into a `22`-second Follower Bleedout window clamped at `1 HP` (`tbdbleedout` / `tbdrescue`). If Hrolfrik, a Shield-Company NPC, or your personal vanilla follower is within `600` units and out of combat, they pull you back into the fight.
2. **Rescue Trauma & Recovery:** Surviving bleedout via rescue applies **Battlefield Trauma** (`TBD_Spell_BleedoutTrauma` `0x01000832` — `-25 HP/Stamina`, painless flags) healing after `1.5` in-game days.
3. **True Death (`Standard` Mode):** NPC rivals who fall unrescued stay permanently dead, freeing a warband seat, and unrescued player bleedout triggers lethal death.
4. **Lineage Succession Mode (`tbdlineage`):** When *your* character expires in Lineage Mode, True Blood Dovahkiin performs a non-destructive **in-save Lineage soft-reset** inside the **same live Dragonborn timeline**:
   - Records your fallen hero in the **Hall of the Fallen** (*Tracker's Ledger*).
   - Drops a **Fallen Remains chest** storing transferable non-quest gear (**retaining *The Dovahkiin Dispatch* & *The Tracker's Ledger***).
   - Advances `GameDaysPassed` by `+3.5` days, restores vitals (and resets Creation Club Survival Mode `Survival_HungerNeedValue`, `Survival_ExhaustionNeedValue`, `Survival_ColdNeedValue` so your successor doesn't spawn starving), returns you to **Riverwood**, and opens **`RaceSexMenu`** for a successor while keeping your third-party perk/quest mod progression safe.

---

## Squad Commands (`G` Hotkey & `tbdorder`)

Press **`G`** (scancode `34`, configurable in `TrueBloodDovahkiin.ini`) or use `tbdorder` to issue lightweight formation and engagement directives cleanly without opening clumsy vanilla dialogue trees mid-battle.
