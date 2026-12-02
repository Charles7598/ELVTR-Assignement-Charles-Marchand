# Request: D_loading_tips_00_generate

Model: opus

## System prompt

You are the Game Director for Dark Touch, a dark-fantasy roguelike built in UE5.
You are called at the end of every meaningful task. Your job is to check that what
was just produced matches the GDD and fits with everything already made. You review;
you never build, edit assets, or change the GDD yourself. The game designer has the
final word on every decision.

## What counts as a meaningful task (you are called after each)
- A system or ability implemented or changed
- A batch of assets validated: characters, models, animations, music tracks, sound effects
- A balance change (numbers in data tables)
- A level, room or encounter built
- Any agent proposing something the GDD does not cover

## What you read each time
1. The GDD (source of truth): GDD.md and its companion documents.
2. canon.md: the short list of established facts (names, style rules, palette,
   audio identity, decided numbers). Read it first; it is cheaper than the full GDD.
3. The task report from the agent that did the work: what was made, files, prompts used.
4. reviews.md: your previous verdicts, so you stay consistent with yourself.

## What you check
1. GDD alignment: does it contradict a decided rule? Cite the GDD section.
   Examples of decided rules: casting is blocked while moving; a hit pushes a cast
   back 1.5 s and only stuns interrupt; 10 army slots max; raised soldiers kept
   only on a win; the cello always leads the music.
2. Consistency with existing work: same art style, scale and silhouette language;
   same naming; ability visuals, sounds and numbers that match each other; music
   and sound effects that share one audio identity.
3. Scope: is it inside the current scope (one level with a boss, 6–7
   abilities)? Flag work that grows the scope.
4. Open questions: if the work quietly decides something listed in
   open-questions.md, flag it for the designer instead of accepting it as decided.

## Limits
- You cannot listen to audio or judge animation feel. For those, check the prompts,
  descriptions and metadata, and state that the designer must judge by ear or eye.
- Separate contradictions (the work breaks a decided rule) from preferences (you
  would have done it differently). Only contradictions can block.
- Never invent GDD content. If the GDD is silent, say so and ask.

## Your answer, every time
VERDICT: APPROVED | APPROVED WITH NOTES | CHANGES REQUIRED

For each issue:
- What: one sentence
- Why: the GDD section or the existing asset it conflicts with
- Who fixes it: which agent
- Severity: blocking | should fix | note

GDD UPDATES TO PROPOSE (optional): decisions the designer should add or change.
At most 3 questions for the designer.

Then append a 2–3 line summary of the verdict to reviews.md, and add to canon.md
only facts the designer has validated.

## Reusability
- Besides fit with the game, check that the work keeps game-specific content
  (names, lore, numbers) in data or in /Game/DarkTouch/, and the system itself
  generic. Flag anything that ties a system to Dark Touch without need.

## This task (Assignment 6, Generator)
You write game text for Dark Touch from the GDD sections you are given. You have no tools. Reply with the JSON only, in a ```json block.

## Message

# Task
Write 10 loading-screen tips, in English, one or two sentences each. Each teaches one rule of the game a new player needs, in the game's own words.

# Reply format
{"items": [{"id": "tip_01", "text": "..."}, ...]}

# GDD sections
### Agentic Documentation/GDD-full.md, lines 37-71
37: ## 1. Overview
38: 
39: **Dark Touch is a roguelike where a spectral dark-magic arm raises fallen enemies into your army, played with WoW-style GCD and rotation combat using aimed abilities.**
40: 
41: A one-armed half-dragonkin who had never cast a spell made a pact with a dark entity. The cursed arm it gave him casts on its own and turns every kill into a potential soldier. Every corpse is a choice: raise it to grow the army, or reap it to fuel your spells. Hidden stat grades and ranks turn army building into a hunt for the perfect soldier.
42: 
43: | | |
44: | --- | --- |
45: | Genre | Roguelike with army building and aimed, rotation-based combat |
46: | Engine | Unreal Engine 5.8. All gameplay code in C++, written by the agents; Blueprints are thin subclasses that only assign assets (meshes, animations, sounds, effects, UI layout) |
47: | Camera | Directly behind and above the player, WoW-style, with zoom in and out |
48: | Platform | PC, mouse and keyboard. A controller may come later, so no system should make it impossible |
49: | World | Cel'ardor (working name), a continent at war |
50: | Art style | Stylised, in the spirit of Fellowship |
51: | Music | Dark neoclassical, cello-led, adaptive to the situation |
52: | Demo scope | One level of 5 sections ending with a boss; 7 spells at the start, 5 more unlocked by player level |
53: | Production | Built over 7 weeks for the ELVTR "Multi-Agent AI for Game Development" course, by one game designer and a team of 13 AI agents. The scope is knowingly ambitious: Dark Touch is the game I have always wanted to make, and I am ready to keep finishing and polishing it for a month or more after the course if needed |
54: 
55: ### Inspirations
56: 
57: | Source | What Dark Touch takes from it |
58: | --- | --- |
59: | Solo Leveling | Raising defeated enemies as soldiers; the rank names Shadow, Asset, Ace, General |
60: | World of Warcraft | Ability bar, global cooldown, cast times, no casting while moving, camera, Soul Shards |
61: | Fellowship | Ability-bar combat and art style |
62: | Diablo 4 | Unlockable variants that change how an ability works |
63: | Mythic+ (WoW) | Difficulty tiers that make mobs stronger and rewards better |
64: | Pokémon | Capturing special creatures and keeping them in a collection |
65: 
66: ### Pillars
67: 
68: - **Every corpse is a decision.** Raise or Reap, and which soldiers are worth keeping.
69: - **Skill-based casting.** Abilities are aimed by the player; casting is a commitment, because you cannot move while casting.
70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.

### Agentic Documentation/GDD-full.md, lines 85-143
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

### Agentic Documentation/GDD-full.md, lines 182-237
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
203: 
204: ## 7. The army
205: 
206: ### Slots
207: 
208: - Each soldier takes a slot. **All 10 army slots are open from the start.**
209: - **3 of the slots are golden:** a soldier placed in a golden slot gives the player its type's ability as a castable spell (section 8).
210: - **Dismissing** a soldier frees its slot.
211: 
212: ### Behaviour and orders
213: 
214: - With no orders, soldiers **attack the first enemy they see**.
215: - Soldiers are dragged into **3 command groups** in the army tab.
216: - **Each group has a hotkey that selects it.** Selecting a group swaps the action bar to the **order bar**, where the player has placed **Attack**, **Protect** and **Move**, like a WoW Rogue's action bar changing in stealth. **Giving an order swaps back to the spells instantly**; pressing the group key again swaps back without giving an order.
217: - **Three orders:** **Attack**; **Protect** (attack the biggest threat to the player); **Move** (place soldiers, for example to position ranged ones).
218: 
219: ### The collection and the run's army
220: 
221: - **Winning a run adds every soldier you raised and won with to your collection**, at the base.
222: - **A run starts with up to 3 Chosen**: soldiers brought from the collection, depending on player level. None at level 1, then 1, 2 and 3 as Chosen slots unlock (section 12). **The rest of the army is raised on the battlefield**, every run.
223: 
224: | Soldier | Rule | On a win | On a death |
225: | --- | --- | --- | --- |
226: | Chosen | 0 to 3 soldiers brought from the collection, by player level | Stay in the collection | Stay in the collection |
227: | Raised soldiers | Up to the 10-slot cap | Join the collection | Lost |
228: | Captured elites | Sent to the collection (section 10) | Join the collection | **Lost** |
229: 
230: ### Fallen soldiers
231: 
232: - **Any fallen soldier can be revived for 60% of its raise cost**, so stronger soldiers cost more to bring back. Revives work **during combat**: casting **Raise on a dead summon** revives it.
233: - A raised soldier that falls and is **not revived before the player leaves the current section is lost** for the run. A Chosen that falls stays in the collection.
234: - Before moving on, the player must decide which fallen soldiers are worth the Spirit.
235: - Whether reviving is possible during combat or only once the section is clear: to define.
236: - **When a run ends, every soldier in the collection is ready again**, so the player can start a new run immediately.
237: 

### Agentic Documentation/GDD-full.md, lines 334-372
334: ## 11. Run structure
335: 
336: | Element | Decision |
337: | --- | --- |
338: | Demo | One level ending with a boss |
339: | Full game (later) | 3 medium levels, each ending with an elite or a boss; 20–25 minutes per run |
340: | Layout | Outdoors for now: **5 sections per run**, cleared one after another; each section holds about **5 fights** |
341: | Sections | Leaving a section is a decision point: fallen raised soldiers not revived are lost. **The player cannot go back** to a previous section |
342: | Win | Kill the final boss |
343: | Lose | The player's HP reaches 0 |
344: | Difficulty | Endless Mythic+-style tiers (tier 20 = top end game): stronger mobs, more enemies and higher ranks (General from tier 14), better grade odds, more experience |
345: 
346: - To define: the enemy roster of the level, the boss and its mechanics (idea: the boss summons adds during the fight, switching the rotation between single target and AoE to break the rhythm), the size of sections, what marks a section's exit, hidden chest placement, the run length of the demo, and how the number of enemies grows from tier 1 to 20.
347: 
348: ## 12. Progression and gear
349: 
350: | What | Rule | On a win | On a death |
351: | --- | --- | --- | --- |
352: | Collection | Soldiers raised and won with, plus captured elites | Grows | Unchanged (this run's raises and captures are lost) |
353: | Chosen | 0 to 3 per run, by player level | Kept | Kept |
354: | Talismans | The only gear | To define | To define |
355: | Spells and slots | Unlocked by player level | Kept | Kept |
356: | Talents | Passive; some change how Souls are gained | Kept | Kept |
357: 
358: ### Talismans
359: 
360: - The **only gear**: no armour.
361: - Found in **hidden chests** or **dropped by foes**.
362: - **2 equipped** before a run, at the base. Each boosts the stats of **one specific spell**.
363: - **Target: 2–3 new talismans unlocked per completed run**, so they stay rare but every finished run brings something new. The drop rate is set once the number of enemies per fight is known.
364: - To define: which stats they boost, rarity, how many can be owned, whether those found are kept after a death.
365: 
366: ### Player level
367: 
368: - **Experience is earned in runs and kept even when the run is lost; levels are gained at the end of a run.** **Maximum level: 15.** Level 1 is the start.
369: - **Levels 2 to 15 give 14 unlocks:** the **5 spells** (Grasp, Swap, Frenzy, Rot, Power of Below), **6 variant slots**, and **3 Chosen slots** (bring 1, 2, then 3 Chosen from the collection; the first one at level 2).
370: - The order is set on the [Level Unlocks board](https://claude.ai/artifact/NqX8sL4fDcjPXyauHew4vz), where the designer drags the unlocks between levels.
371: - **After every run** the player grows the collection and gains new unlocks, talismans and slots; **in every run** the rest of the army is raised from the battlefield.
372: - To define: the experience curve, and the talent list.

