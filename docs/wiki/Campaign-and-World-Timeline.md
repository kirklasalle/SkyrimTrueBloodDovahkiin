# Campaign & World Timeline

The **Dungeon Master (DM)** orchestrates Skyrim's Main Quest as a **15-node living-world campaign** (`Node 0` through `Node 14`) led by Nord Dragonborn **Hrolfrik Storm-Blade** (`0x000800`), rather than waiting eternally on the player.

<p align="center">
  <img src="https://raw.githubusercontent.com/kirklasalle/SkyrimTrueBloodDovahkiin/main/docs/images/trueblood_watchtower_battle.png" alt="Western Watchtower Battle - Follower Perspective" width="900" />
</p>

---

## Living-World Campaign Graph & Gameplay Loop

<p align="center">
  <img src="https://raw.githubusercontent.com/kirklasalle/SkyrimTrueBloodDovahkiin/main/docs/images/diagram_campaign_graph.svg" alt="15-Node Campaign Graph and Pacing Diagram" width="920" />
</p>

<p align="center">
  <img src="https://raw.githubusercontent.com/kirklasalle/SkyrimTrueBloodDovahkiin/main/docs/images/diagram_player_gameplay_loop.svg" alt="End-to-End Player Gameplay and Decision Flowchart" width="920" />
</p>

### Key Campaign Beats

1. **Days 0–1 (Helgen → Riverwood → Whiterun Prospect):**
   While you survive Helgen, Hrolfrik moves along the Whiterun road, secures early supplies, and builds momentum toward Dragonsreach.
2. **Days 2–4 (The Western Watchtower Prospect):**
   The Watchtower encounter is intentionally **anchored** (`Days 2–4`) so an alert follower who reads courier broadsheets or asks innkeepers can arrive outside Whiterun in time to witness and fight **Mirmulnir** alongside Hrolfrik and Whiterun's guard.
   - When **Hrolfrik is present**, Mirmulnir's Dragon Soul absorption is intercepted and routed to **Hrolfrik**, triggering his Thu'um awakening while syncing Whiterun gate & Civil War prerequisites without polluting your player quest log.
   - If **Hrolfrik is absent**, a slain dragon corpse stays unclaimed until the true Dragonborn claims it.
3. **Word Walls & Greybeards:**
   Player Word Wall absorption is suppressed (`tbdwordwall` for diagnostics); Skyrim recognizes Hrolfrik as the Dragonborn ascending High Hrothgar (`Ustengrav`, `Kynesgrove`, `Sky Haven Temple`).
4. **Act II–III & Asymmetric Pacing:**
   - The DM advances the timeline in background ticks (`tbdadvance` / `tbdfallback` to step manually in testing) balanced by **asymmetric scaling**: early-game pacing gives the player breathing room to catch up, while unassisted milestones gradually accelerate Alduin's threat.
   - Quests that canonically exclude companions (e.g., *Diplomatic Immunity* infiltration or solo spirit trials) keep you waiting cleanly at the rally point, then brief you afterward via courier dispatches and tavern song/rumor updates (`tbdaftermath`).
5. **The Skuldafn & Sovngarde Climax:**
   Culminates in the assault on **`Skuldafn01`** and **`Sovngarde01`** (`tbdskuldafn` / `tbdclimax`). Reaching Lieutenant / `85+` Worthiness before Dragonsreach unlocks **Earned Passage** via Odahviing; falling while sworn at Skuldafn in Lineage Mode triggers the spectral **Legend Ending** in Sovngarde; and solo players still receive the Victory Special Edition epilogue.

<p align="center">
  <img src="https://raw.githubusercontent.com/kirklasalle/SkyrimTrueBloodDovahkiin/main/docs/images/trueblood_skuldafn_climax.png" alt="Hrolfrik Storm-Blade and a mortal shield-lieutenant before the Skuldafn portal beneath Odahviing" width="880" />
</p>

<p align="center">
  <img src="https://raw.githubusercontent.com/kirklasalle/SkyrimTrueBloodDovahkiin/main/docs/images/trueblood_dungeon_aftermath.png" alt="Mortal scout walking through cleared Bleak Falls Barrow past open claw doors and silent Word Wall" width="880" />
</p>

---

## Tracking the Dragonborn in Skyrim

Because no quest markers point straight to Hrolfrik by default, you hunt his trail organically using three in-world channels:

<p align="center">
  <img src="https://raw.githubusercontent.com/kirklasalle/SkyrimTrueBloodDovahkiin/main/docs/images/trueblood_dispatch_ledger.png" alt="Northern Chronicle Broadsheet and Skyrim Map" width="840" />
</p>

1. **Innkeeper & Tavern Rumors:** Ask any innkeeper (`"Any word on the Nord Dragonborn?"`) or check `tbdrumors` / hotkeyed notifications for hold-level sightings, recent dragon fights, and wounded retreats.
2. **Courier Broadsheets (*Northern Chronicle*):** Periodic dispatches name Hrolfrik's current campaign arc, active companion roster, and recent losses (`tbddispatch` / `tbdledger` / `tbdgivebooks`).
3. **Direct Scouting & Sighting:** Cross paths with his company on Skyrim's roads, inns, and dragon shrines—fighting cleanly alongside them triggers **Trust**, **Combat Synergy**, and **Slot Advancement**.

---

## When the Dragonborn Falls in Combat

Unlike the immortal vanilla player-Dragonborn, Hrolfrik faces real danger:

- **Default — Heroic Retreat & Wounded Recovery:** If overwhelmed to `0 HP` and you cannot rescue him during bleedout, Hrolfrik falls back wounded to the nearest safe Hold or Inn for **2–4 in-game days**. His injuries stall campaign momentum and risk losing followers during the retreat—without hard-locking Skyrim's timeline.
- **Optional Hardcore Twist — Alduin Escalation:** Enable strict escalation in `TrueBloodDovahkiin.ini` so unrescued defeats accelerate Alduin's devastation across the campaign graph.

For follower slots, rivalry challenges, and mortality modes, see [[Follower Economy & Mortality|Follower-Economy-and-Mortality]].
