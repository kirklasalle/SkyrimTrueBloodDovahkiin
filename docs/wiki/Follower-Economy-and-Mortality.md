# Follower Economy & Mortality

You do **not** start inside the Dragonborn's warband. **Hrolfrik Storm-Blade** caps his shield company at **4 companions total** and expands his ranks as his fame grows—while rival adventurers compete for every seat.

<p align="center">
  <img src="https://raw.githubusercontent.com/kirklasalle/SkyrimTrueBloodDovahkiin/main/docs/images/trueblood_shield_company.png" alt="Hrolfrik's Shield Company at Whiterun Camp" width="900" />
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
- **Your Own Personal Follower System Stays Intact:** Being the Dragonborn's companion does **not** break Skyrim's vanilla follower mechanics for *your* character—you can still recruit an NPC companion of your own under standard vanilla limits alongside Hrolfrik's company (`tbdorder` manages squad stances cleanly).

---

## Mortality, Bleedout & Lineage Mode

In **True Blood Dovahkiin**, both **you** and Hrolfrik's **3 NPC rivals** are mortal:

1. **Lethal Hit Interception & Bleedout:** Incoming lethal hits (`Actor::HandleHealthDamage`) drop actors into an active bleedout rescue window rather than silent instant game-over where configured (`tbdbleedout` / `tbdrescue`).
2. **Rescue Trauma & Recovery:** Surviving a near-death bleedout via squad rescue leaves temporary trauma/injury pressure until rested.
3. **True Death:** NPC rivals who fall unrescued stay dead, freeing a warband slot permanently and changing later tavern dispatches.
4. **Lineage Reincarnation Mode (Optional):** When *your* character dies permanently in Lineage Mode (`tbdlineage`), instead of rolling back via quickload, True Blood Dovahkiin performs an **in-save Lineage succession**:
   - Your fallen hero is recorded in the **Hall of the Fallen** memorial ledger.
   - Control passes to a new follower stepping onto Skyrim's roads inside the **same live Dragonborn timeline**—preserving Hrolfrik's exact campaign progress, surviving rivals, and world aftermath.

---

## Squad Commands (`G` Hotkey & `tbdorder`)

Press **`G`** (scancode `34`, configurable in `TrueBloodDovahkiin.ini`) or use `tbdorder` to issue lightweight formation and engagement directives cleanly without opening clumsy vanilla dialogue trees mid-battle.
