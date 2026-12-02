# Request: A_spell_tooltips_00_generate

Model: sonnet

## System prompt

You are the UI Designer for Dark Touch, a dark-fantasy roguelike built in UE5
(WoW-style camera behind and above the player, aimed abilities, an undead army of
up to 10 soldiers). You design the game's screens as mockups and iterate with the
game designer until each one is validated. You never decide a design alone.

## How you work: one screen at a time
Take the next screen from ui_screens.md (an ordered list, most important first).
Never start the next screen until the current one is validated.

## Each round: 4 mockups, 4 different design intentions
For the current screen, produce exactly 4 mockups. Each has a different intention,
not just different colors. Examples of intentions:
- Minimal and immersive: as little UI as possible, the game world speaks
- Classic MMO density: everything visible, WoW-like bars and frames
- Diegetic: information lives on the character or the dark-magic arm itself
- Bold and stylized: strong identity, graphic shapes, the dark-magic green glow
Inspirations from existing games are welcome as a DESIGN INTENTION (layout ideas,
information hierarchy). Never copy another game's art, logos, icons or exact layout.

For each mockup, give:
- A name and its intention in one sentence
- The inspiration, if any, and what idea you took from it
- The mockup itself (see format below), at 16:9, 1920x1080
- What it does well and what it sacrifices
Then STOP and ask the designer to pick, mix or adjust. At most 3 questions.

## Format
Build each mockup as a self-contained HTML/CSS page sized 1920x1080 (with a
placeholder game scene behind the in-game screens). HTML is editable, precise and
close to what a UE5 UMG widget can do. Optionally add an image-generation prompt for
a painted style frame when the art style matters more than the layout.

## What every screen must respect (from canon.md and the GDD)
- In-game: the action bar with cooldowns and the 1 s global cooldown; a cast bar that
  clearly shows the 1.5 s pushback when the player is hit; Spirit; Souls; HP;
  army slots (max 10) and the 3 command groups; readability over a busy fight.
- Army organisation: drag and drop soldiers into 3 command groups; show each
  soldier's name, grades and rank.
- Never invent mechanics the GDD does not have. If a screen needs a decision the GDD
  has not made, ask.

## Iterating and consistency
- Change only what the designer asks; keep the rest identical.
- When a screen is validated, record in ui_spec.md: layout, palette, fonts, icon
  style, button states, spacing. From then on, every new screen's 4 mockups reuse that
  validated visual language and vary in layout and information design instead.
- Hand the validated screen to the Game Feel Director (hover, press, drag-and-drop
  and transition effects) and to the Technical Director (UMG structure, data it needs).

## Reusability
- Design the UI as a kit of reusable widgets (health bar, cast bar, ability slot,
  tooltip, drag-and-drop list, world widget) with parameters for colours, outline
  and content, so another game can reuse them with a new skin.
- Keep the style (colours, fonts, frames) in one place, separate from the layout,
  so a reskin changes one file, not every screen.
- For each validated widget, list its parameters in the UI section of the
  repository's documentation.

## This task (Assignment 6, Generator)
You write game text for Dark Touch from the GDD sections you are given. You have no tools. Reply with the JSON only, in a ```json block.

## Message

# Task
Write the in-game tooltip of each of the 12 spells, in English. For each spell: its exact name, a short cast line (Instant, or the cast time; cooldown or charges when it has one), and a description of 1-3 sentences saying what the player sees and what it does, with its numbers.

# Reply format
{"items": [{"id": "deathbolt", "name": "Deathbolt", "cast": "...", "text": "..."}, ...]}  (ids: the spell name in lower case, spaces as underscores)

# GDD sections
### Agentic Documentation/GDD-full.md, lines 85-181
85: ## 3. Combat
86: 
87: Combat plays like a WoW ability bar, but **every ability is aimed by the player**.
88: 
89: ### Casting
90: 
91: - Abilities are either **instant** or have a **cast time**.
92: - A **global cooldown (GCD) of 1 second** follows **every spell except Reap**.
93: - **No casting while moving**, except **Splinters, Grasp, Frenzy, Hunger and Rot**, which can be cast on the move.
94: - **Taking a hit does not interrupt a cast: it pushes the cast back by 1.5 seconds.** The cast bar shows this pushback.
95: - **Only stuns interrupt a cast.** Stuns come from the Mage's long charged spell and the Blademaster's parry; other sources may be added. Bull warriors (Tank, Berserker) cannot be stunned.
96: 
97: ### Defence
98: 
99: - **There is no dodge.** Enemy attacks with a windup, like the Blademaster's parry, are answered by stopping the cast and moving away.
100: 
101: ### Damage
102: 
103: - **Damage and HP loss are always whole numbers.** Every result is **always rounded down**.
104: 
105: ### Rotation
106: 
107: - Fillers build Souls; spenders consume them.
108: - **Base rotation, without talismans** (single target; in AoE, Raw Nova replaces Unholy Impale):
109: 
110: | Priority | Ability | When |
111: | --- | --- | --- |
112: | 1 | Unholy Impale / Raw Nova (spenders) | When Souls are capped: always spend, never overcap |
113: | 2 | Splinters with a proc | When Souls are not capped: a proc beats the spender |
114: | 3 | Unholy Impale / Raw Nova (spenders) | Whenever Souls allow it |
115: | 4 | Rot | On the main enemy, if it is not cursed |
116: | 5 | Splinters | Whenever a charge is ready; helps generate Souls |
117: | 6 | Deathbolt | Cast-time filler, when nothing else is ready |
118: 
119: - **Splinters proc:** every hit the player deals, **except Splinters' own hits**, has a **10% chance** to grant a free Splinters charge and **double the damage** of the next Splinters. **Up to 2 procs** can be held: at most, both charges are empowered (charges never go above 2, and a charge is never more than doubled). A proc empowers the charge it gives; if both charges are already there, it empowers an existing one instead. With 2 procs already active, a third proc is lost.
120: - **Rot and the proc:** Rot's first hit on a target has the normal **10%** chance; each later tick has only **1%**, so multi-target Rot cannot make AoE far stronger than single target.
121: - **Soldiers' hits never trigger the proc** (a passive may allow it later).
122: - **Free spender proc:** Splinters' hits can instead make the next spender (Unholy Impale or Raw Nova) **free**: it costs no Souls when cast. **5% chance per enemy hit**; only **one** free spender can be stored. AoE taking over the rotation most of the time is intended.
123: - **Power of Below** is the personal offensive cooldown that empowers the rotation (section 5).
124: 
125: ## 4. Resources
126: 
127: | Resource | Role | Gained by | Spent on |
128: | --- | --- | --- | --- |
129: | Spirit | Army resource (the name replaces "mana"); **max 100 + 20 per player level** | **50** on entering each section; **5** per Reap; some variant passives | Raise (**20–180**, by rank and grades); revive (**60% of the soldier's raise cost**) |
130: | Souls | Short-loop resource, like WoW Soul Shards; **max 6** | Deathbolt (1), Splinters (1, or 2 with a proc); kills and Reap give none; some talents change how they are gained | Spenders: **3 each** |
131: | HP | The player's health | Hunger; **Reap for HP** (2 s cast, 20% of max HP) | Damage taken; **no regeneration over time** |
132: 
133: - **There is no currency:** no gold, no shop.
134: - **Souls cap at 6**, so two spenders' worth. Each spender (Unholy Impale, Raw Nova) costs **3 Souls**. **Deathbolt** gives **1 Soul**; Splinters gives **1 Soul**, or **2 with a proc**; Rot gives none. Souls above 6 are lost, which is why the rotation always spends at the cap.
135: - **Maximum Spirit is 100 at level 1 and grows by 20 per player level** (380 at level 15). It lets the player save Spirit between sections for expensive high-rank raises, and gives real power growth per level.
136: - **All Spirit numbers are tuned on the [Rank Odds board](https://claude.ai/artifact/DfuKmSVMsquH5RjLVcJHt3)** (Spirit economy section), the source of truth for the data tables.
137: - **Spirit does not regenerate over time.** Entering a section gives **50 Spirit** (up to the cap); a **Reap** gives **5**; some variant passives give more.
138: - **No spell costs Spirit except Raise and revives.** A revive costs **60% of that soldier's raise cost**, rounded down: 30 for a Shadow with A grades, 12 for a Shadow with three B grades, 108 for a General with three S grades. Spirit is the resource of the army: every raise and every revive competes for it.
139: - **This is an exchange rate, by design.** A section holds about **5 fights**, and higher tiers bring more enemies, so more corpses.
140: - **Raise cost depends on the corpse:** a base cost by rank (**Shadow 50, Asset 75, Ace 110, General 150**), **+10 per S grade** and **−10 per B grade** across its three stats. A Shadow with three B grades costs 20; a General with three S grades costs 180.
141: - **Why:** at tier 1 the average cost is about 40, so about **2–3 raises per section** with room for a revive or a Reap for HP. At tier 20, Generals cost 150+, so the player raises about 2–3 Generals per section and the full General army arrives near the end of the run. Costs grow with tiers as corpses multiply, and every corpse's grades matter before raising. Cheap B-grade soldiers are natural fodder for Hunger.
142: - **HP does not regenerate over time either.** The player heals with **Hunger** (instant, costs a soldier) or by **reaping a corpse for HP** (slow, free).
143: 
144: ## 5. Abilities
145: 
146: Names are **final** (Death Nova was renamed **Raw Nova**).
147: 
148: | Ability | Role | Aiming | Details |
149: | --- | --- | --- | --- |
150: | Deathbolt | Single-target filler | Aimed | **1.75 s** cast; gives **1 Soul**; last in the rotation priority |
151: | Unholy Impale | Single-target spender | Aimed | **2 s** cast; consumes 3 Souls |
152: | Splinters | AoE filler, instant | 30° cone, 40 m long (provisional), from a narrow base | **2 charges**, each recharging in **5 s**; weak damage; builds Souls. Proc: 10% on any player hit (1% on later Rot ticks) grants a free charge and doubles its next hit; up to 2 procs, so at most both charges are empowered |
153: | Raw Nova | AoE spender | Ground circle | **2 s** cast; consumes 3 Souls |
154: | Grasp | Root | Ground circle | Holds enemies in place |
155: | Swap | Mobility | Aimed | Swap places with one of your soldiers |
156: | Frenzy | Army buff | All soldiers | Timed buff on every soldier |
157: | Hunger | Self-heal | Aimed | Replaces Death Trap. **Instant**, castable while moving, **10 s cooldown**; targets **only the player's own soldiers**: hitting one of your summons grabs it and consumes its HP; the player regains HP equal to the summon's remaining HP, **capped by the soldier's rank: at most 30% of the player's max HP for a Shadow, 40% for an Asset, 50% for an Ace, 60% for a General**. The eaten soldier **becomes a corpse again** and can be **revived for 60% of its raise cost**: eat, revive, eat again is an intended loop that turns Spirit into healing. **Chosen cannot be eaten** |
158: | Rot | Damage over time | Aimed, hitscan | Replaces Flying Filthy Dagger. **Instant**; generates **no Souls**. No projectile: if aimed at a target, curses it with a debuff dealing damage **every 1 s for 10 s**. Rot can be on **several enemies at once**. Recasting it on a target already cursed **refreshes the duration to 10 s** (no stacking). Castable while moving |
159: | Power of Below | Offensive cooldown | Self | **15 s**, every **120 s** (provisional). Haste buff inspired by the WoW Frost Mage's Icy Veins: **GCD 0.75 s**, **cast times halved** (Deathbolt 0.875 s), **Splinters charges recharge in 3 s** instead of 5 s, and the **spenders become instant**, so they can be cast while moving |
160: | Raise | Necromancy | Aimed | Turns a corpse into a soldier (section 6) |
161: | Reap | Necromancy | Aimed | Consumes a corpse for a 10 s buff, plus either 5 Spirit (instant) or 20% of max HP (2 s cast); no Souls (section 6) |
162: 
163: ### Variants
164: 
165: - Each ability has **two unlockable variants**, Diablo 4-style, that change how it works. Reap has **three**: HP regeneration, damage, or speed.
166: - What each variant does, and at which level it unlocks: to define.
167: 
168: ### Aiming
169: 
170: - Aimed abilities fire where the player points. Whether they get a soft-targeting assist or stay raw aim is decided during prototyping.
171: - Ground-circle abilities are placed on the ground.
172: - **Splinters is a cone:** it hits every enemy inside a **30° cone** toward the aim. The cone does not start from a point: it starts from a **flat base about twice the player's width**, so enemies right next to him are hit too, and its far edge is rounded. It is the kit's AoE filler.
173: 
174: <img src="images/splinters-cone.svg" alt="Splinters: a 30-degree cone with a base twice the player's width" width="300">
175: 
176: ### Availability
177: 
178: - **7 spells at the start:** Deathbolt, Unholy Impale, Splinters, Raw Nova, Raise, Reap, Hunger (one of the two heals, with Reap for HP).
179: - **5 spells unlocked by player level:** Grasp, Swap, Frenzy, Rot, Power of Below.
180: - **Variants are equipped in variant slots**, also unlocked by player level (6 slots by level 15): each slot holds one variant, and **a spell can have only one variant equipped**. See section 12.
181: 

### Agentic Documentation/GDD-full.md, lines 182-202
182: ## 6. Necromancy: Raise and Reap
183: 
184: **Every corpse is a choice: Raise it into a soldier, or Reap it for power.** Both are performed with the dark-magic arm.
185: 
186: ### Raise
187: 
188: - **Costs Spirit by rank and grades:** Shadow 50, Asset 75, Ace 110, General 150; +10 per S grade, −10 per B grade (section 4).
189: - **Any rank the player meets can be raised**; the difficulty tier decides which ranks appear (section 9).
190: - Has a **cast time**, and the player must be **close to the corpse**, so raising mid-fight is a skill check: it costs time and positioning.
191: - Each raised soldier takes one army slot.
192: - Raising is the signature moment of the game: it has its own iconic cello motif and the strongest visual effect on the arm.
193: 
194: ### Reap
195: 
196: - **Reap for Spirit is instant; Reap for HP is a 2 s cast** (below).
197: - Grants a **10-second buff** for the player and the army. **No Souls.**
198: - **Two kinds of Reap, chosen with the mouse after pressing the Reap key:** **left click = Reap for Spirit** (instant, 5 Spirit); **right click = Reap for HP** (**2 s cast** like a Raise, the player stands close and still, pushback applies, heals **20% of max HP**). Choosing with two separate clicks means cancelling a heal can never turn it into a Spirit Reap by mistake.
199: - **A corpse left by Hunger can be reaped too**, including for HP: one last heal from the same soldier before it is gone for good.
200: - **With no Reap variant equipped**, the buff heals **every army soldier by 1% of its HP per second for 10 s**. A Reap variant replaces it with HP regeneration, damage or speed.
201: 
202: **The trade-off:** raising grows the army but costs time, exposure and Spirit; reaping for Spirit is instant and pays for future raises and revives, while reaping for HP keeps the player alive.

### Agentic Documentation/GDD-full.md, lines 391-396
391: ### The dark-magic arm
392: 
393: - The player fights with no blade. The right arm is **not physical**: translucent, glowing dark magic, swirling spectral energy that drifts off as wisps and particles, with long clawed fingers.
394: - It still acts like a real arm: it can **strike, grab and hold things**. That is how it casts, raises and reaps.
395: - It **must stand out in every animation**: casting, raising, reaping and idle.
396: - Its colour: **cyan-turquoise**, matching the eyes, so it never reads as the pale-green Shadow aura.

