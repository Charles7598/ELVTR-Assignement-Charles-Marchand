# Request: B_bestiary_00_generate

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
Write the bestiary entry of each of the 6 soldier types, in English: who they are and how they look and fight as a living enemy (2-3 sentences), then how they look and fight once raised into the player's army (2-3 sentences), and one example name as it would show on a corpse widget.

# Reply format
{"items": [{"id": "guard", "type": "Guard", "people": "...", "enemy": "...", "raised": "...", "example_name": "..."}, ...]}

# GDD sections
### Agentic Documentation/GDD-full.md, lines 73-83
73: ## 2. Story and world
74: 
75: **Cel'ardor** (working name) is a continent entirely at war.
76: 
77: The player is a half-breed, part dragonkin and part human, who lost an arm and had never wielded magic. He accepted a pact with a dark entity he knows little about. It gave him a magic arm that casts spells on its own, granting him the powers of a necromancer: the arm is his first magic.
78: 
79: **Magic.** Only the dragonkin can wield magic (elemental, arcane, dark). A human body cannot withstand it without special gear that cancels its side effects; the player wields magic only through the arm. Mages are dragonkin. Guards, Rogues and Blademasters are human; the Blademaster's gear grants him a little magic, trained to its full potential: his reflecting parry is that magic. Tanks and Berserkers are bull warriors, strongly resistant to magic (a counter to mages), very dangerous to humans through sheer strength, and impossible to stun; they can infuse their gear or body with magic but cannot cast spells. Details in [Lore](lore.md).
80: 
81: He wakes up in a small town. To protect the village, he raids the enemy army before it can attack. He knows he must learn magic from scratch with this new power, so he is glad to start by protecting a small village, and later bring destruction to his enemies once he has mastered it.
82: 
83: **To define:** the entity, the war and its factions.

### Agentic Documentation/GDD-full.md, lines 238-296
238: ## 8. Soldier types
239: 
240: **Enemies and soldiers share the same roster and the same behaviour:** a creature you fought plays the same way once raised.
241: 
242: | Type | Description | Behaviour | Targeting | Ability given to the player |
243: | --- | --- | --- | --- | --- |
244: | Guard | Sword-and-shield footman | Sometimes raises its shield: stands still and turns slowly | None | **Guard:** damage reduction for 1.5 s |
245: | Mage | Ranged caster | Arcane bolts; occasionally a long charged spell for massive damage that **stuns** | Its biggest threat | To define |
246: | Rogue | Dual blades; fast, high damage, squishier than Guards | 1 s windup, then dashes through normal mobs | The player and elites first | To define |
247: | Tank | Bull warrior: armoured, slow, hits hard, very tough, cannot be stunned | Holds the line | None | **Taunt:** all nearby enemies focus the Tank, Rogues included |
248: | Blademaster | Two-handed elite class: sturdy, hard-hitting, fairly fast | Occasionally parries, with a visible windup, sending damage back and **stunning** | None | **Parry:** sends an attack back at 2x damage |
249: | Berserker | Bull warrior: frenzied melee fighter, cannot be stunned | **Leaps** onto its target; **Whirlwind**, a quick, simple AoE around itself, like the WoW Warrior's Whirlwind (not the long channelled version) | To define | To define |
250: 
251: - **A type's ability is available only from a soldier placed in one of the 3 golden army slots.** Each golden slot gives one castable ability, so at most 3 at a time.
252: 
253: ## 9. Names, grades and ranks
254: 
255: **Hunting for the right soldier is a core part of the game.**
256: 
257: ### Names
258: 
259: - Every mob gets a **random name** (the player can rename soldiers at the base) from a list of **200 European first names** ([data/mob-names.csv](data/mob-names.csv)), from French, German, Italian, Spanish, Portuguese, English, Nordic, Slavic, Celtic, Dutch, Greek, Hungarian, Baltic and Latin traditions.
260: 
261: ### Grades (hidden)
262: 
263: - While alive, all mobs of a type share the same base stats.
264: - Each mob rolls a hidden **grade for each stat**:
265: 
266: | Stat | What it affects |
267: | --- | --- |
268: | Vitality | Max HP |
269: | Attack | Damage |
270: | Speed | Cast speed for ranged types, movement speed for melee types |
271: 
272: | Grade | Multiplier |
273: | --- | --- |
274: | S | 1.25x |
275: | A | 1x |
276: | B | 0.75x |
277: 
278: - **Aiming at a corpse** opens a **world widget** above it showing its name, rank and the grade of each stat. An elite's widget has the same **gold outline** as its health bar.
279: - **Holding Alt** shows every health bar and every corpse widget at once, to read the whole battlefield quickly.
280: - **Enemy health bars** appear within **50 m** of the player. An elite's frame is **gold**. A living mob shows **no name**; the name appears in the widget frame after its death, or when the unit is **selected with a left click**. Left of the bar, a **rank symbol**: circle (Shadow), rhombus (Asset), rounded square (Ace), faceted diamond (General); shapes provisional.
281: - Higher difficulty tiers give **better odds** of high grades (see Difficulty tiers and ranks).
282: 
283: ### Ranks (visible)
284: 
285: - Inspired by Solo Leveling. Rank boosts **every** stat without changing the grades.
286: - **A better rank almost always means a better soldier: this is intended.** Grades decide between soldiers of the same rank.
287: - **Ranks appear with difficulty:** Ace from tier 8, General from tier 14 (see below).
288: - Each rank has a **colour**. On enemies it shows on the **health bar** (styled like the default modern WoW retail nameplate), not on the body. On corpses it is a **faint aura**, weaker than on summons but visible. On summons it is a strong **aura** that dominates their palette.
289: 
290: | Rank | Rank number | Multiplier | Colour |
291: | --- | --- | --- | --- |
292: | Shadow | 1 | 1x | Pale green |
293: | Asset | 2 | 1.5x | Purple |
294: | Ace | 3 | 2x | Black, thin silver edge |
295: | General | 4 | 2.5x | Red with a black outline |
296: 

### Agentic Documentation/GDD-full.md, lines 317-324
317: ## 10. Elites and capture
318: 
319: - **Any mob can be an elite:** a richer version of the enemy palette, a **gold outline on its health bar**, and a stat boost over the normal version.
320: - **A raised elite is captured**, Pokémon-style. It does not join the run's army: it is sent to the **army at the base**.
321: - **Every elite that falls can be captured.** There is no limit per run. Whether the base army has a size limit: to define.
322: - A captured elite **keeps its elite status and its stats**.
323: - **A captured elite is lost if the player loses the run**, so dying on purpose cannot farm elites.
324: - **For now, a capture works like a normal raise.** A special capture is planned for later, possibly a rhythm mini-game where the player aligns their aura with the elite's.

### Agentic Documentation/GDD-full.md, lines 382-404
382: ## 14. Art direction
383: 
384: Full details in [Art direction](art-direction.md).
385: 
386: - **Style:** stylised, in the spirit of Fellowship.
387: - **Pipeline:** concept images with GPT image generation → 3D characters with **Meshy AI** → rigged to the UE5 Mannequin skeleton.
388: - **One skeleton for everyone:** every character uses the **UE5 Mannequin ("Manny") skeleton**, so all animations are shared.
389: - **The player is one skeletal mesh** on that skeleton, body and cursed arm together (designer, 2026-11-02; it used to be two meshes). The arm has its own material slot, so it still gets its own material and effects without touching the body.
390: 
391: ### The dark-magic arm
392: 
393: - The player fights with no blade. The right arm is **not physical**: translucent, glowing dark magic, swirling spectral energy that drifts off as wisps and particles, with long clawed fingers.
394: - It still acts like a real arm: it can **strike, grab and hold things**. That is how it casts, raises and reaps.
395: - It **must stand out in every animation**: casting, raising, reaping and idle.
396: - Its colour: **cyan-turquoise**, matching the eyes, so it never reads as the pale-green Shadow aura.
397: 
398: **The main character:** hood with small golden horns, ornate golden mask with glowing cyan eyes, tattered olive-green mantle, dark leather armour with gold trims and chains, no long coat (only fitted trousers, straps and wrapped boots below the belt, so the legs need no cloth animation), athletic build close to Manny's proportions. Only the mantle may need light physics.
399: 
400: <img src="images/main-character.png" alt="Main character concept, front and back" width="520">
401: 
402: **Readability palettes:** enemies are warm and alive (burnt orange `#C8641E`, ivory `#E8DCC0`, warm steel `#9A9590`, tan leather `#8A5A34`, warm skin `#C99A7A`); summons are cold and spectral (slate `#5E6670`, ashen blue-grey `#3E4650`, corpse pale `#A9B0B0`, emissive cyan `#3FE0D0` like the arm). One material per type: a "Raised" parameter switches palettes. Elites: the enemy palette, richer and darker. The palette wins on cloth for every type: the Mage's robe is burnt orange and ivory, the Tank's cape burnt orange; the type references keep the shapes (designer, 2026-11-23).
403: 
404: **Rank colours:** on enemies, shown on the health bar only (elites add a gold outline); on corpses, a faint aura; on summons, an aura (material overlay plus a little smoke) that dominates the palette (section 9).

### Agentic Documentation/lore.md, lines 1-30
1: # Dark Touch — Lore
2: 
3: Part of the [Dark Touch GDD](GDD.md). Simple for now; to be expanded later. Magic, peoples and the player's origin validated by the designer on 2026-10-29.
4: 
5: ## The world
6: 
7: **Cel'ardor** (working name). The whole continent is at war.
8: 
9: ## The story
10: 
11: You are a half-breed, part dragonkin and part human, who lost an arm and had never wielded magic. You accepted a pact with a dark entity you know little about. It gave you a magic arm that casts spells on its own, granting you the powers of a necromancer. The arm is your first magic.
12: 
13: You wake up in a small town. To protect the village, you raid the enemy army before it can attack. You know you must learn magic from scratch with this new power, so you are glad to start by protecting a small village, and later bring destruction to your enemies once you have mastered it.
14: 
15: ## Magic
16: 
17: - **Only the dragonkin can wield magic:** elemental, arcane and dark magic alike.
18: - **A human body cannot withstand magic.** Without special gear that cancels its side effects, a human cannot use it.
19: - **The player wields magic only through the arm** the dark entity gave him in the pact.
20: 
21: ## Peoples
22: 
23: - **Dragonkin** — the born wielders of magic. The Mages are dragonkin.
24: - **Humans** — no magic of their own. The Guards, Rogues and Blademasters are human. A few gain access to a little of it through special gear. The **Blademaster** is one of them: he owns gear that lets him use a little magic, and he has trained to push that little to its full potential. His parry, which reflects damage back, is that magic.
25: - **Bull warriors** — the race of the Tanks and the Berserkers. They have a strong resistance to magic, which makes them a natural counter to mages, and their strength makes them very dangerous against humans. They can use magic, but only to infuse their gear or their own body; they cannot cast spells. Bull warriors cannot be stunned.
26: - **The player** — a half-breed, part dragonkin and part human. He had never wielded magic before the pact.
27: 
28: ## Still to write
29: 
30: The entity, the war and its factions. See [Open questions](open-questions.md).

