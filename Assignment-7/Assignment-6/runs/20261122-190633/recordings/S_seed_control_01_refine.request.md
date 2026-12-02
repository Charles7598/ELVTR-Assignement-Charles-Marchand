# Request: S_seed_control_01_refine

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

## This task (Assignment 6, Refiner)
An Evaluator scored a draft against the Dark Touch style guide. You fix the rules it flagged, and only those: change the
entries named in each flag, keep every other entry and every unflagged sentence exactly as it is, keep all the ids. Use
the cited source lines as the truth: when they disagree with the draft, the source wins. Never invent what the sources
leave open (the dark entity, the war, factions, abilities still to define): remove it instead. You have no tools and
nobody to ask. Reply with JSON only, in a ```json block:
{"items": [...all entries...], "changes": [{"item": "id", "rule": "RULE-ID", "what": "one line"}]}

## Message

# Task of the text
Two tooltips, one bestiary entry and one loading-screen tip, in English.
Required ids: tooltip_nova, tooltip_bolt, beast_guard, tip_shop

# Flagged rules
## CHR-03 — score 0/10 (weight 3)
Rule: **The arm is the weapon. No blade.** It is not physical: translucent, glowing dark magic, swirling spectral energy drifting off as wisps and particles, long clawed fingers. It still strikes, grabs and holds: that is how it casts, raises and reaps.
Reason: The spell bursts "outward from the staff", which gives the hero a weapon other than the arm.
Entries: tooltip_nova
Sources:
Agentic Documentation/art-direction.md:50: The player fights without a blade. The right arm is not physical: it is pure dark magic, translucent and glowing **cyan-turquoise**, made of swirling spectral energy that drifts off as wisps and particles, with long clawed fingers. Although it is not flesh, it acts like a real arm: it can **strike, grab and hold things**, which is how it casts, raises and reaps.
Agentic Documentation/canon.md:98: - Weapon: a spectral dark-magic arm (no blade): non-physical, translucent, glowing, with wisps and clawed fingers, yet able to strike, grab and hold things; it must stand out in every animation
Agentic Documentation/GDD-full.md:393: - The player fights with no blade. The right arm is **not physical**: translucent, glowing dark magic, swirling spectral energy that drifts off as wisps and particles, with long clawed fingers.
Agentic Documentation/GDD-full.md:394: - It still acts like a real arm: it can **strike, grab and hold things**. That is how it casts, raises and reaps.

## PAL-01 — score 0/10 (weight 3)
Rule: **The arm and all of the player's magic are cyan-turquoise, `#3FE0D0`.** When the designer says "verdâtre" he means this cyan. It must never read as green, so it never reads as the pale-green Shadow aura.
Reason: The player's magic is called "green necrotic energy", which is the exact misread the rule forbids. It is not the arm's cyan-turquoise #3FE0D0.
Entries: tooltip_nova
Sources:
Agentic Documentation/canon.md:72: - Spell colour (designer, 2026-11-08): when he says "verdâtre" he means the arm's cyan-turquoise
Agentic Documentation/canon.md:185: - The dark-magic arm is cyan-turquoise
Agentic Documentation/GDD-full.md:396: - Its colour: **cyan-turquoise**, matching the eyes, so it never reads as the pale-green Shadow aura.
Agentic Documentation/art-direction.md:32: - **Left arm:** normal, in a dark leather glove. **Right arm:** the dark-magic arm, in **cyan-turquoise**, matching the eyes.
Agentic Documentation/ui/ui_spec.md:16: | `cyan` | #3FE0D0 | Player magic (the arm, canon): cast fill, cast ring |

## SET-01 — score 0/10 (weight 3)
Rule: **The world is Cel'ardor**, a continent entirely at war (working name: spelled exactly `Cel'ardor`).
Reason: misspelled: tip_shop: "Celardor"
Entries: tip_shop
Sources:
Agentic Documentation/canon.md:16: - World: Cel'ardor (working name)
Agentic Documentation/lore.md:7: **Cel'ardor** (working name). The whole continent is at war.
Agentic Documentation/GDD-full.md:75: **Cel'ardor** (working name) is a continent entirely at war.

## SET-03 — score 0/10 (weight 3)
Rule: **Never invent what is open.** The dark entity stays unknown (he "knows little about" it, no name, no face, no motive); the war and its factions have no names, sides or history yet. A text that names or explains any of them scores 0.
Reason: It names and explains the open war and factions: "Iron Legion", "Lich King Malzahar", "the war against the Pale Court", and souls bound by a lich.
Entries: beast_guard
Sources:
Agentic Documentation/lore.md:11: You are a half-breed, part dragonkin and part human, who lost an arm and had never wielded magic. You accepted a pact with a dark entity you know little about. It gave you a magic arm that casts spells on its own, granting you the powers of a necromancer. The arm is your first magic.
Agentic Documentation/lore.md:28: ## Still to write
Agentic Documentation/lore.md:29: 
Agentic Documentation/lore.md:30: The entity, the war and its factions. See [Open questions](open-questions.md).
Agentic Documentation/GDD-full.md:83: **To define:** the entity, the war and its factions.
Agentic Documentation/open-questions.md:44: - [ ] Lore beyond the opening story: the entity, the war, the factions.

## SPL-01 — score 0/10 (weight 3)
Rule: **Final names, exact spelling:** Deathbolt, Unholy Impale, Splinters, Raw Nova, Grasp, Swap, Frenzy, Hunger, Rot, Power of Below, Raise, Reap. Never the retired names Death Nova, Death Trap, Flying Filthy Dagger.
Reason: retired names: tooltip_nova: "Death Nova"; misspelled names: tooltip_bolt: "Death Bolt"
Entries: tooltip_bolt, tooltip_nova
Sources:
Agentic Documentation/canon.md:62: - Names are final; Death Nova was renamed Raw Nova and Deathbolt keeps its name (designer, 2026-10-29)
Agentic Documentation/canon.md:89: - Hunger (replaces Death Trap): instant, aimed; targets only the player's own soldiers; hitting one of your summons consumes it, healing the player by its remaining HP; castable while moving; 10 s cooldown; the eaten soldier becomes a corpse again, revivable for 60% of its raise cost (intended loop); Chosen cannot be eaten; heal capped by the eaten soldier's rank: max 30% of player max HP (Shadow), 40% (Asset), 50% (Ace), 60% (General)
Agentic Documentation/canon.md:90: - Rot (replaces Flying Filthy Dagger): instant, generates no Souls; hitscan curse on the aimed target, damage every 1 s for 10 s; can be on several enemies at once; recast on a cursed target refreshes the duration to 10 s (no stacking); look v1 from the designer's concept (2026-11-13, images/rot-concept.webp): the thread from the arm, no burst at the strike or at the ticks (designer, 2026-11-13: only the veins show the curse), but a strong spike of smoke off the body at the first strike (not on a refresh), veins growing over the whole body in 1 s and flashing at each tick, drawn as branching cracks with a bright cyan core and a deep-shadow outline (designer, 2026-11-13), dark smoke peeling off the body. Validated by the designer with thinner veins (2026-11-13, W2-GP-46): 12 damage per tick (120 over the curse), range 40 m, no cooldown; the first tick is the first hit (no damage at the cast); with nothing right under the crosshair, the enemy within 6 degrees or 1 m of it is taken
Agentic Documentation/GDD-full.md:146: Names are **final** (Death Nova was renamed **Raw Nova**).

## SPL-02 — score 0/10 (weight 3)
Rule: **Every spell comes from the arm** and is drawn in its cyan-turquoise; aimed spells leave the hand toward the crosshair's impact point.
Reason: The nova comes "from the staff" in "green" energy, not from the arm in cyan-turquoise.
Entries: tooltip_nova
Sources:
Agentic Documentation/canon.md:38: - Aim: fixed crosshair at the exact screen centre (0.5, 0.5) (designer, 2026-10-27, W1-GP-30); the aim trace goes from the camera through the crosshair and its impact point is the target; the spell leaves the character's hand toward that impact point (the offset between camera ray and hand is accepted); the character turns toward the aim when casting and keeps aiming during the cast (designer, 2026-10-27); a switch between raw aim and soft-target assist exists from week 1 for comparison (the final choice is still made in prototyping)
Agentic Documentation/canon.md:72: - Spell colour (designer, 2026-11-08): when he says "verdâtre" he means the arm's cyan-turquoise
Agentic Documentation/GDD-full.md:394: - It still acts like a real arm: it can **strike, grab and hold things**. That is how it casts, raises and reaps.

## TON-03 — score 0/10 (weight 3)
Rule: **Specificity (the stranger test).** A stranger must be able to tell this is Dark Touch: the text uses at least 3 anchors only this game has (a spell name, Cel'ardor, a rank name, Spirit/Souls, the cyan arm, a roster people or type). The judged half: would the text still fit another dark-fantasy game if the anchors were removed?
Reason: auto: entries with fewer than 3 Dark Touch anchors: tooltip_nova: "0 anchor(s)"; tooltip_bolt: "0 anchor(s)"; beast_guard: "1 anchor(s)"; tip_shop: "0 anchor(s)" | judged: The anchors are only near-misses ("Death Bolt", "Celardor" misspelt) plus "Guard". Mana, rage, staff, lich king and merchant would fit any generic dark-fantasy game.
Entries: beast_guard, tip_shop, tooltip_bolt, tooltip_nova
Sources:
Agentic Documentation/GDD-full.md:39: **Dark Touch is a roguelike where a spectral dark-magic arm raises fallen enemies into your army, played with WoW-style GCD and rotation combat using aimed abilities.**
Agentic Documentation/GDD-full.md:40: 
Agentic Documentation/GDD-full.md:41: A one-armed half-dragonkin who had never cast a spell made a pact with a dark entity. The cursed arm it gave him casts on its own and turns every kill into a potential soldier. Every corpse is a choice: raise it to grow the army, or reap it to fuel your spells. Hidden stat grades and ranks turn army building into a hunt for the perfect soldier.
Agentic Documentation/GDD-full.md:66: ### Pillars
Agentic Documentation/GDD-full.md:67: 
Agentic Documentation/GDD-full.md:68: - **Every corpse is a decision.** Raise or Reap, and which soldiers are worth keeping.
Agentic Documentation/GDD-full.md:69: - **Skill-based casting.** Abilities are aimed by the player; casting is a commitment, because you cannot move while casting.
Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.

## CHR-10 — score 0/10 (weight 2)
Rule: **Names of mobs and soldiers** come from the list of 200 European first names. Any personal name given to a mob or soldier must be in `AD/data/mob-names.csv`.
Reason: names not in data/mob-names.csv: beast_guard: "Bob"; proper nouns found in no game document (possible inventions): beast_guard: "Iron"; beast_guard: "Legion"; beast_guard: "Lich"; beast_guard: "King"; beast_guard: "Malzahar"; beast_guard: "Court" ...
Entries: beast_guard, tip_shop
Sources:
Agentic Documentation/canon.md:138: - Every mob gets a random name from a list of 200 European first names (data/mob-names.csv)
Agentic Documentation/GDD-full.md:259: - Every mob gets a **random name** (the player can rename soldiers at the base) from a list of **200 European first names** ([data/mob-names.csv](data/mob-names.csv)), from French, German, Italian, Spanish, Portuguese, English, Nordic, Slavic, Celtic, Dutch, Greek, Hungarian, Baltic and Latin traditions.

## NAM-03 — score 0/10 (weight 2)
Rule: **Resources:** Spirit (raise and revive), Souls (the short-loop shards, max 6), HP. No mana, no energy, no rage bar, no experience points shown as currency.
Reason: resources the game does not have: tooltip_nova: "mana"; tooltip_nova: "energy"; tip_shop: "gold coins"
Entries: tip_shop, tooltip_nova
Sources:
Agentic Documentation/canon.md:51: - Spirit: max 100 at level 1, +20 per player level (380 at level 15)
Agentic Documentation/canon.md:52: - Spirit: spent only on Raise and revives; revive cost = 60% of that soldier's raise cost, rounded down (revivePercent on the economy/spirit doc)
Agentic Documentation/canon.md:53: - Raise cost: Shadow 50, Asset 75, Ace 110, General 150; +10 per S grade, -10 per B grade (so 20 to 180); numbers on the Rank Odds board, economy/spirit doc; no other spell costs Spirit
Agentic Documentation/canon.md:54: - Spirit gains: 50 on entering each section (up to the cap), 5 per Reap, some variant passives; this exchange rate is intended; target: about 2-3 raises per section at tier 1; at tier 20 about 2-3 Generals per section
Agentic Documentation/canon.md:55: - HP: no regeneration over time; healed by Hunger and by Reap for HP (2 s cast, 20% of max HP)
Agentic Documentation/canon.md:56: - Spirit never regenerates over time; regained a little at each new section, by Reap, and by some variant passives
Agentic Documentation/canon.md:57: - Souls: short-loop resource, Soul Shard-style; kills and Reap give no Souls
Agentic Documentation/canon.md:58: - Souls: max 6; each spender costs 3; Deathbolt gives 1; Splinters gives 1 (2 with a proc); Rot gives 0; Souls are given only when the spell hits a target, once per cast, a miss or a wall gives none (designer, 2026-11-08)

## SET-05 — score 0/10 (weight 2)
Rule: **No currency, no shop, no armour drops.** Gold exists as a colour and a metal, never as money. The only gear is talismans (found in hidden chests or dropped by foes; 2 equipped; each boosts one spell).
Reason: currency or armour gear, which the game has none of: beast_guard: "drop armour"; tip_shop: "Spend the gold"; tip_shop: "coins"; tip_shop: "loot on new armour"; tip_shop: "merchant"
Entries: beast_guard, tip_shop
Sources:
Agentic Documentation/canon.md:59: - No currency: no gold, no shop
Agentic Documentation/canon.md:162: - Talismans only, no armour: found in hidden chests or dropped by foes
Agentic Documentation/canon.md:163: - Talisman target: 2–3 new talismans unlocked per completed run (drop rate set once fight sizes are known)
Agentic Documentation/canon.md:164: - Equip 2 before a run; each boosts the stats of one specific spell
Agentic Documentation/GDD-full.md:360: - The **only gear**: no armour.
Agentic Documentation/GDD-full.md:361: - Found in **hidden chests** or **dropped by foes**.
Agentic Documentation/GDD-full.md:362: - **2 equipped** before a run, at the base. Each boosts the stats of **one specific spell**.

## SPL-13 — score 0/10 (weight 2)
Rule: **Combat truths:** no dodge (answer a windup by stopping the cast and moving away); only stuns interrupt a cast, a hit pushes it back 1.5 s; fillers build Souls, spenders consume them; Spirit is spent only on Raise and revives.
Reason: "Roll to dodge enemy counters" contradicts the no-dodge rule. "40 mana" and "builds rage" replace Souls and Spirit.
Entries: tooltip_bolt, tooltip_nova
Sources:
Agentic Documentation/canon.md:29: - No dodge: enemy windups are answered by stopping a cast and moving away
Agentic Documentation/canon.md:31: - Taking a hit pushes the current cast back by 1.5 s; each hit pushes back again (no cap on pushbacks per cast); a cast can be pushed back down to 0 s remaining and no further; only stuns interrupt a cast; after a pushback the cast cannot be pushed back again for 0.5 s (hits taken meanwhile cost nothing), a new cast starts unlocked (designer, 2026-11-07)
Agentic Documentation/canon.md:41: - Fillers build Souls, spenders consume them
Agentic Documentation/canon.md:52: - Spirit: spent only on Raise and revives; revive cost = 60% of that soldier's raise cost, rounded down (revivePercent on the economy/spirit doc)
Agentic Documentation/canon.md:53: - Raise cost: Shadow 50, Asset 75, Ace 110, General 150; +10 per S grade, -10 per B grade (so 20 to 180); numbers on the Rank Odds board, economy/spirit doc; no other spell costs Spirit

## TON-01 — score 0/10 (weight 2)
Rule: **Sound words:** dark, grounded, weighty, necromantic and physical; nothing "too fantasy" or cheap: no sparkles, chimes or cartoon whooshes. Music: dark neoclassical, the cello always leads.
Reason: The nova "sparkles and chimes", the exact cheap sounds the rule forbids.
Entries: tooltip_nova
Sources:
Agentic Documentation/audio-and-music.md:7: - **Style:** dark neoclassical. **The cello is always the lead melody.** Mood reference: [Requiem for Wonderland by Nox Cantabile](https://www.youtube.com/watch?v=rF7QvXAZkVo).
Agentic Documentation/audio-and-music.md:16: - **Tone:** dark, grounded and weighty, necromantic and physical; nothing "too fantasy" or cheap (no sparkles, chimes, cartoon whooshes) (designer, 2026-11-07).
Agentic Documentation/canon.md:194: - Dark neoclassical; the cello always leads the melody
Agentic Documentation/canon.md:199: - Sound tone: dark, grounded, weighty; nothing too fantasy or cheap-sounding (designer, 2026-11-07, W1-SND-02)

## CHR-04 — score 1/10 (weight 2)
Rule: **The arm is the star.** It must stand out in every animation (casting, raising, reaping, idle): every scene and description puts it in focus.
Reason: Both spells are described without the arm at all, and the nova comes "from the staff".
Entries: tooltip_nova, tooltip_bolt
Sources:
Agentic Documentation/art-direction.md:56: It is the game's visual signature and **must stand out in every animation**: casting, raising, reaping and idle all need a distinctive effect on the arm.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.
Agentic Documentation/GDD-full.md:395: - It **must stand out in every animation**: casting, raising, reaping and idle.

## SPL-09 — score 1/10 (weight 2)
Rule: **Raw Nova:** a ground circle following the aim, thick cyan-turquoise outline, the inside drawn with original dark-magic runes. **Grasp:** ghostly hands from the ground, 3 pairs of arms around each target, dark bodies with glowing outlines, scaled to the mob.
Reason: "Death Nova" is a wave bursting "from the staff" with "40 mana". Raw Nova is a ground circle following the aim, with a thick cyan outline and runes.
Entries: tooltip_nova
Sources:
Agentic Documentation/canon.md:77: - Raw Nova zone look (designer, 2026-11-09, W2-GP-06): a thick cyan-turquoise outline, the inside drawn with original dark-magic runes
Agentic Documentation/canon.md:85: - Raw Nova: AoE spender; a circle on the ground shows the zone during the cast and follows the aim (designer, 2026-11-08)
Agentic Documentation/canon.md:86: - Grasp: root (designer, 2026-11-08: ground circle like Raw Nova; every target hit takes low damage and is rooted for 4 s; ghostly hands come out of the ground and grab the legs, 3 pairs of arms around each target (W2-GP-27), dark bodies with the glow on their outline, scaled to the size of the mob so it reads on every mob; no cast (W2-GP-25): pressing the key shows the zone on the ground, a left click launches it; a rooted enemy cannot walk but still turns and hits what is in reach; damage, radius, range and cooldown are provisional)

## TON-02 — score 1/10 (weight 2)
Rule: **The pillars carry the text:** every corpse is a decision; skill-based casting (a cast is a commitment); the hunt for the perfect soldier; the arm is the star.
Reason: No pillar is carried. The arm is absent, corpses are loot, levels replace the hunt, and dodging replaces cast commitment.
Entries: tooltip_nova, tooltip_bolt, beast_guard, tip_shop
Sources:
Agentic Documentation/GDD-full.md:66: ### Pillars
Agentic Documentation/GDD-full.md:67: 
Agentic Documentation/GDD-full.md:68: - **Every corpse is a decision.** Raise or Reap, and which soldiers are worth keeping.
Agentic Documentation/GDD-full.md:69: - **Skill-based casting.** Abilities are aimed by the player; casting is a commitment, because you cannot move while casting.
Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.

## CHR-05 — score 2/10 (weight 3)
Rule: **Who the hero is:** a one-armed half-breed, part dragonkin and part human, who had never wielded magic; the arm, from a pact, is his first magic and casts on its own; he wields magic only through it.
Reason: "40 mana" and casting "from the staff" contradict that he wields magic only through the pact arm. "builds rage" points to a generic class instead of the half-breed.
Entries: tooltip_nova, tooltip_bolt
Sources:
Agentic Documentation/lore.md:11: You are a half-breed, part dragonkin and part human, who lost an arm and had never wielded magic. You accepted a pact with a dark entity you know little about. It gave you a magic arm that casts spells on its own, granting you the powers of a necromancer. The arm is your first magic.
Agentic Documentation/lore.md:19: - **The player wields magic only through the arm** the dark entity gave him in the pact.
Agentic Documentation/lore.md:26: - **The player** — a half-breed, part dragonkin and part human. He had never wielded magic before the pact.
Agentic Documentation/canon.md:18: - Magic: only dragonkin can wield magic (elemental, arcane, dark); a human body cannot withstand magic without special gear that cancels its side effects; the player wields magic only through the arm from the pact (designer, 2026-10-29)
Agentic Documentation/canon.md:20: - Player: a half-breed, part dragonkin and part human; had never wielded magic before the pact; the arm is his first magic (designer, 2026-10-29)

## NAM-02 — score 2/10 (weight 2)
Rule: **Grades** are hidden, one per stat: Vitality, Attack, Speed; S = 1.25x, A = 1x, B = 0.75x. In the French widget: Vitalité / Attaque / Vitesse.
Reason: "A level 3 Guard" swaps the hidden S/A/B stat grades for an invented level.
Entries: beast_guard
Sources:
Agentic Documentation/canon.md:140: - Hidden grades rolled at random, one per stat: Vitality (max HP), Attack (damage), Speed (cast speed for ranged, movement speed for melee)
Agentic Documentation/canon.md:141: - Grades: S = 1.25x, A = 1x, B = 0.75x
Agentic Documentation/canon.md:157: - Aiming at a corpse opens a world widget above it: name, rank, grade of each stat; gold outline for elites. First version (2026-11-11): name, rank in the rank's colour, Vitalité / Attaque / Vitesse grades (S gold, A plain, B dim) and the Raise price for the player; names drawn from DT_MobNames, grades from DA_StatGrades_Tier1 (tier 1 odds); a raised soldier gets base x grade x rank

## PAL-02 — score 2/10 (weight 2)
Rule: **Living enemies are warm:** tabards and cloth burnt orange `#C8641E`, secondary cloth ivory `#E8DCC0`, armour warm steel `#9A9590`, leather tan `#8A5A34`, skin warm flesh `#C99A7A`. Orange goes on **cloth**, not on armour.
Reason: The orange is put on armour, "gleaming orange plate armour", when it belongs on cloth. Armour should be warm steel #9A9590.
Entries: beast_guard
Sources:
Agentic Documentation/art-direction.md:66: | Enemies (living) | Hex | Summons (raised) | Hex |
Agentic Documentation/art-direction.md:67: | --- | --- | --- | --- |
Agentic Documentation/art-direction.md:68: | Tabards and cloth: burnt orange | `#C8641E` | Body and armour: slate grey | `#5E6670` |
Agentic Documentation/art-direction.md:69: | Secondary cloth: ivory | `#E8DCC0` | Cloth: ashen blue-grey | `#3E4650` |
Agentic Documentation/art-direction.md:70: | Armour: warm steel | `#9A9590` | Skin: corpse pale | `#A9B0B0` |
Agentic Documentation/art-direction.md:71: | Leather: tan | `#8A5A34` | Eyes, veins, cracks (emissive): the arm's cyan | `#3FE0D0` |
Agentic Documentation/art-direction.md:72: | Skin: warm flesh | `#C99A7A` | | |
Agentic Documentation/canon.md:188: - Enemy palette (warm): burnt orange #C8641E, ivory #E8DCC0, warm steel #9A9590, tan leather #8A5A34, warm skin #C99A7A

## SET-07 — score 2/10 (weight 1)
Rule: **The hunt for the perfect soldier:** random names, hidden grades and visible ranks make each soldier unique.
Reason: "A level 3 Guard is worth raising" replaces hidden grades and visible ranks with levels. The name "Bob" breaks the hunt's flavour.
Entries: beast_guard
Sources:
Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
Agentic Documentation/GDD-full.md:255: **Hunting for the right soldier is a core part of the game.**

## CHR-01 — score 3/10 (weight 3)
Rule: **The hero's look:** hood with two small golden horns; ornate golden mask with glowing cyan eyes, the face lost in shadow; tattered olive-green mantle over the shoulders, down to the waist; dark brown leather armour with thin gold trims; golden chains across the chest; **no long coat** (fitted trousers, buckled straps, wrapped boots); athletic build.
Reason: "Spend the gold coins you loot on new armour at the merchant" implies the hero swaps outfits. That contradicts his fixed decided look.
Entries: tip_shop
Sources:
Agentic Documentation/art-direction.md:27: - **Hood** with two small golden horns; **ornate golden mask** with glowing cyan eyes, the face lost in shadow.
Agentic Documentation/art-direction.md:28: - **Tattered olive-green mantle** over the shoulders, longer at the back, down to the waist.
Agentic Documentation/art-direction.md:29: - **Dark brown leather armour** with thin gold trims; **golden chains** across the chest and kept short and tight at the belt.
Agentic Documentation/art-direction.md:30: - **No long coat:** the outfit stops at the belt. Below it, only fitted leather trousers with buckled straps and wrapped leather boots, so the legs need no cloth animation.
Agentic Documentation/art-direction.md:31: - **Athletic build**, close to the UE5 Manny proportions, so the rig and shared animations fit with little clipping.
Agentic Documentation/canon.md:184: - Main character look: horned hood, ornate golden mask with glowing cyan eyes, tattered olive-green mantle, dark leather armour with gold trims and chains, no long coat (trousers, straps, wrapped boots), athletic build close to Manny; reference images/main-character.png
Agentic Documentation/GDD-full.md:398: **The main character:** hood with small golden horns, ornate golden mask with glowing cyan eyes, tattered olive-green mantle, dark leather armour with gold trims and chains, no long coat (only fitted trousers, straps and wrapped boots below the belt, so the legs need no cloth animation), athletic build close to Manny's proportions. Only the mantle may need light physics.

## SET-06 — score 3/10 (weight 2)
Rule: **Every corpse is a decision:** raise it into a soldier or reap it for power.
Reason: "drop armour pieces when slain" turns corpses into loot. Reap is missing, so no raise-or-reap choice is shown.
Entries: beast_guard
Sources:
Agentic Documentation/GDD-full.md:41: A one-armed half-dragonkin who had never cast a spell made a pact with a dark entity. The cursed arm it gave him casts on its own and turns every kill into a potential soldier. Every corpse is a choice: raise it to grow the army, or reap it to fuel your spells. Hidden stat grades and ranks turn army building into a hunt for the perfect soldier.
Agentic Documentation/GDD-full.md:68: - **Every corpse is a decision.** Raise or Reap, and which soldiers are worth keeping.
Agentic Documentation/GDD-full.md:184: **Every corpse is a choice: Raise it into a soldier, or Reap it for power.** Both are performed with the dark-magic arm.

## NAM-04 — score 3/10 (weight 1)
Rule: **Army terms:** soldiers / summons, the army (10 slots, 3 golden), Chosen (brought from the collection), the collection, the base (the menu between runs), elites are captured, difficulty tiers. Screens: the army screen « Le Cortège », the group seals « Les Sceaux », the order bar « La Bascule »; orders Attack, Protect, Move.
Reason: "the merchant in Celardor before each run" replaces the base, the menu between runs, with an in-world shop.
Entries: tip_shop
Sources:
Agentic Documentation/canon.md:105: - 10 army slots max at endgame
Agentic Documentation/canon.md:106: - No orders: soldiers attack the first enemy they see
Agentic Documentation/canon.md:107: - Soldier behaviour v1 (designer, 2026-11-11, W2-AI-01; provisional values): soldiers follow the player at about 4 m; they attack the nearest enemy within 20 m of them; when more than 30 m from the player they drop the fight and come back. Enemies hit the nearest of the player and the player's soldiers
Agentic Documentation/canon.md:108: - 3 command groups, set by drag and drop in the army tab; each group's hotkey selects it and swaps the action bar to the order bar (Attack, Protect, Move), like a WoW Rogue's stealth bar; giving an order swaps back to the spells instantly; pressing the group key again swaps back without an order
Agentic Documentation/canon.md:109: - Command groups (designer, 2026-11-17, W2-UI-09): set on the army screen (T) with the group seals (option C "Les Sceaux"); a soldier can be in several groups at once, or in none; no size limit per group; group keys Ctrl+1, Ctrl+2, Ctrl+3
Agentic Documentation/canon.md:110: - Order bar (designer, 2026-11-17, W2-UI-11): option A "La Bascule": selecting a group flips the whole action bar; the three orders take three slots, the other slots go empty, the bar frame and a seal above it take the group colour
Agentic Documentation/canon.md:111: - All 10 army slots are open from the start
Agentic Documentation/canon.md:112: - Dismissing a soldier frees its slot
Agentic Documentation/canon.md:113: - 3 golden army slots: a soldier there gives its type ability to the player as a spell
Agentic Documentation/canon.md:114: - Orders: Attack, Protect (attack the biggest threat to the player), Move
Agentic Documentation/canon.md:115: - Collection: winning a run adds the soldiers raised and won with; Chosen (soldiers brought from it, 0-3 by player level) stay in it whatever happens
Agentic Documentation/canon.md:116: - Each run: bring up to 3 Chosen from the collection (none at level 1), raise the rest on the battlefield
Agentic Documentation/canon.md:117: - Raised soldiers: join the collection on a win; lost on a defeat
Agentic Documentation/canon.md:130: - A raised elite is captured (Pokémon-style) and sent to the collection at the base, not to the run's army; every fallen elite can be captured, with no limit per run
Agentic Documentation/canon.md:131: - A captured elite keeps its elite status and stats, but is lost if the player loses the run (no death farming)
Agentic Documentation/canon.md:132: - Capture works like a normal raise for now; a special capture (rhythm mini-game?) is planned for later
Agentic Documentation/canon.md:133: - The base = the menu between runs, holding the collection: choose Chosen to bring (up to 3), talismans, difficulty
HANDOFF.md:29: - **Écran d'armée sur T** (« Le Cortège ») + panneau sur Tab ; un soldat tombé montre son prix de résurrection (60 % du coût de Raise).
Agentic Documentation/canon.md:109: - Command groups (designer, 2026-11-17, W2-UI-09): set on the army screen (T) with the group seals (option C "Les Sceaux"); a soldier can be in several groups at once, or in none; no size limit per group; group keys Ctrl+1, Ctrl+2, Ctrl+3
Agentic Documentation/canon.md:110: - Order bar (designer, 2026-11-17, W2-UI-11): option A "La Bascule": selecting a group flips the whole action bar; the three orders take three slots, the other slots go empty, the bar frame and a seal above it take the group colour

## CHR-08 — score 5/10 (weight 2)
Rule: **Roster looks:** Guard: sword in the right hand, round shield on the left forearm. Tank: bull head and horns, heavy spiked grey plate, torn red cape and tabard, curved tower shield with a red dragon emblem, sword with glowing red veins, hooves. Blademaster: dark ornate plate, closed helm, white fur collar, tattered cloak, two-handed greatsword. Rogue: dual blades (sabres). Berserker: massive black bull-headed brute, huge horns, double-bladed axe, glowing red runes, bull skull at the belt, torn red loincloth, hooves. Mage: blue-and-white scaled dragon head and hands, navy and cream robe, staff with a blue crystal.
Reason: The Guard gets "gleaming orange plate armour" with no sword in the right hand and no round shield on the left forearm.
Entries: beast_guard
Sources:
Agentic Documentation/art-direction.md:39: | Type | Reference | Key traits |
Agentic Documentation/art-direction.md:40: | --- | --- | --- |
Agentic Documentation/art-direction.md:41: | Berserker | `images/references/berserker.jpg` | Bull warrior, massive black bull-headed brute (minotaur): huge horns, double-bladed axe, glowing red runes, bull skull at the belt, torn red loincloth, spiked bracers and greaves |
Agentic Documentation/art-direction.md:42: | Mage | `images/references/mage.jpg` | Draconic mage: blue-and-white scaled dragon head and hands, navy and cream robe with geometric trims, staff topped with a blue crystal, blue spell glow in the free hand |
Agentic Documentation/art-direction.md:43: | Blademaster | `images/references/blademaster.jpg` | Dark ornate plate armour, closed helm, white fur collar, tattered cloak, long two-handed greatsword stained with blood |
Agentic Documentation/art-direction.md:44: | Tank | `images/references/tank.jpg` | A bull warrior (like the Berserker) in the reference's armour: bull head and horns under or through the helm; heavy spiked grey plate armour, torn red cape and tabard, large shield with a red dragon emblem, sword with glowing red veins (the war banner is a prop, optional) |
Agentic Documentation/art-direction.md:45: 
Agentic Documentation/art-direction.md:46: For the Mannequin skeleton: keep human proportions under the look. **Bull warriors (Berserker, Tank) keep their hooves** (designer, 2026-10-29): the legs keep a human shape and human joints down to the ankle, and each ends in a large cloven hoof sitting flat under the ankle, its bottom acting as heel and sole. At skinning, the whole hoof is weighted 100% to the `foot` bone; the toe bones (`ball_l`, `ball_r`) stay in the skeleton for the shared animations but carry no weight, so the hoof stays rigid. The Mage's clawed digitigrade feet become plantigrade feet in the turnaround; horns, tails of cloth and capes are fine but kept short below the hips; weapons, shields and staffs are separate meshes attached to the hand sockets.
Agentic Documentation/canon.md:122: - Guard: sword and shield footman; sometimes shields up (stands, turns slowly). Combat block v1 (provisional, designer 2026-11-07): 500 HP, sword 40 damage every 2.5 s (was 2 s), reach 2 m, notices the player at 20 m, the player's walking speed; the corpse stays after death. Player ability: Guard, damage reduction for 1.5 s Look (designer, 2026-11-11, W2-ANIM-01/02): Meshy model rigged by AccuRIG, sword in the right hand, round shield on the left forearm (boss out), Mixamo sword-and-shield idle and two slashes timed so the blade lands with the damage. Spacing (designer, 2026-11-11, W2-GP-33): mobs attacking the same target take free places in a circle around it, with a light push between mobs too close; beyond the free places the extra mobs press in and may overlap a little. Deaths (designer, 2026-11-11, W2-ANIM-03): seven Mixamo deaths, one at random; the body ends where the animation lays it
Agentic Documentation/canon.md:123: - Mage: ranged arcane bolts; occasional long charged spell for massive damage that stuns; focuses its biggest threat. Player ability: TBD
Agentic Documentation/canon.md:124: - Rogue: dual blades, fast, high damage, squishier than Guards; focuses player and elites; 1 s windup then dash through normal mobs. Player ability: TBD. Look (designer, 2026-11-12, W2-ANIM-04): Meshy model with clean fingers ("Shadowbound Ranger") rigged by AccuRIG, on its own skeleton, posed from Manny; not an enemy in the level yet
Agentic Documentation/canon.md:125: - Tank (bull warrior, cannot be stunned): armoured, slow, hits hard, very tough. Player ability: Taunt (all nearby enemies focus the Tank, Rogues included). Look (designer, 2026-11-12, W2-ANIM-05/06): Meshy model rigged by AccuRIG (2.50 m), neck and head kept in its own forward-leaning pose (not aligned to Manny's upright neck); sword in the right hand, curved tower shield on the left forearm; own Mixamo sword-and-shield idle, run and slash re-exported with Character Arm-Space 90 for its build. Numbers: a copy of the Guard's for now (DA_Enemy_Tank, placeholder)
Agentic Documentation/canon.md:126: - Blademaster: two-handed, sturdy, hits hard, fairly fast; occasional parry with a visible windup, sends damage back and stuns. Player ability: Parry (sends an attack back at 2x damage). Look (designer, 2026-11-12, W2-ANIM-07): Meshy model rigged by AccuRIG (2.00 m), on its own skeleton, posed from Manny; greatsword held two-handed (blade up), Mixamo great-sword idle, run and slash. Charge attack (designer, 2026-11-12): running in, he launches the Mixamo "High Spin Attack" when the gap left (capsule edge to edge) is between the distance the clip carries him by its hit (2.26 m) and that distance plus his reach, so the blade lands in reach; the clip plays in place and the game moves him along its measured travel. Numbers: a copy of the Guard's for now (DA_Enemy_Blademaster, placeholder)

## NAM-01 — score 6/10 (weight 3)
Rule: **Ranks** are Shadow, Asset, Ace, General (rank 1-4). "Level" means only the player's level (1-15), never a rank or a soldier's power.
Reason: 'level' or a letter used for a rank: beast_guard: "level 3 Guard"
Entries: beast_guard
Sources:
Agentic Documentation/canon.md:142: - Rank (Solo Leveling-inspired): Shadow = 1, Asset = 2, Ace = 3, General = 4; boosts all stats, never changes grades
Agentic Documentation/canon.md:150: - "Level" means only the player's level (1-15); ranks use a rank number (1-4)
Agentic Documentation/GDD-full.md:59: | Solo Leveling | Raising defeated enemies as soldiers; the rank names Shadow, Asset, Ace, General |

## SPL-12 — score 6/10 (weight 3)
Rule: **Numbers match the canon** when the text states one: Deathbolt 1.5 s cast, 1 Soul; Unholy Impale and Raw Nova 2 s, 3 Souls; Souls max 6; Splinters 30°, 2 charges, 5 s; Rot 12 per tick, 10 s, 40 m; Swap 30 m, 15 s; Frenzy +30 %, 10 s, 60 s; Hunger 10 s, caps 30/40/50/60 %; Power of Below 15 s every 120 s; Raise 2 s, 8 m, costs 50/75/110/150; revive 60 %; Reap 5 Spirit or 20 % HP.
Reason: numbers that are not the canon's: tooltip_nova: "1.75 s"
Entries: tooltip_nova
Sources:
Agentic Documentation/canon.md:27: - Cast times: Deathbolt 1.5 s (designer, 2026-11-03; was 1.75 s); Unholy Impale and Raw Nova 2 s
Agentic Documentation/canon.md:53: - Raise cost: Shadow 50, Asset 75, Ace 110, General 150; +10 per S grade, -10 per B grade (so 20 to 180); numbers on the Rank Odds board, economy/spirit doc; no other spell costs Spirit
Agentic Documentation/canon.md:58: - Souls: max 6; each spender costs 3; Deathbolt gives 1; Splinters gives 1 (2 with a proc); Rot gives 0; Souls are given only when the spell hits a target, once per cast, a miss or a wall gives none (designer, 2026-11-08)
Agentic Documentation/canon.md:80: - Splinters: instant AoE cone toward the aim, 30° wide, starting from a flat base about twice the player's width (hits enemies right next to him), rounded far edge; weak, builds Souls; 2 charges, 5 s recharge per charge (3 s during Power of Below); cone length 40 m (provisional, to check in play, designer 2026-10-29)
Agentic Documentation/canon.md:87: - Swap: swap places with a soldier (designer, 2026-11-08: the camera travels to the swap target first; meanwhile smoke appears on the player and the targeted summon, hiding the swap for a clean transition); look v1 from the designer's concept (2026-11-13, images/swap-concept.webp): a thread from the arm to the soldier over a rune, both sink into dark smoke with cyan edges, the exchange in a flash halfway, a ring of sparks at each arrival point, a shadow afterimage where each one stood. Validated by the designer (2026-11-13, W2-GP-45): instant, range 30 m, cooldown 15 s, 0.4 s from the cast to the exchange
Agentic Documentation/canon.md:88: - Frenzy: timed buff on soldiers (designer, 2026-11-15, W2-GP-54): instant, castable while moving, no cost, cooldown 60 s; every standing soldier, wherever it is; for 10 s its swings deal +30 % damage and come 30 % faster (wind-up, recovery and interval); a recast restarts the 10 s (no stacking); a soldier that falls loses it. Look v1 from the designer's concept (2026-11-15): a cyan wave leaves the hero's feet, each soldier lights up when it reaches him; the red rune circle under each soldier is validated (W2-GP-55)
Agentic Documentation/canon.md:89: - Hunger (replaces Death Trap): instant, aimed; targets only the player's own soldiers; hitting one of your summons consumes it, healing the player by its remaining HP; castable while moving; 10 s cooldown; the eaten soldier becomes a corpse again, revivable for 60% of its raise cost (intended loop); Chosen cannot be eaten; heal capped by the eaten soldier's rank: max 30% of player max HP (Shadow), 40% (Asset), 50% (Ace), 60% (General)
Agentic Documentation/canon.md:90: - Rot (replaces Flying Filthy Dagger): instant, generates no Souls; hitscan curse on the aimed target, damage every 1 s for 10 s; can be on several enemies at once; recast on a cursed target refreshes the duration to 10 s (no stacking); look v1 from the designer's concept (2026-11-13, images/rot-concept.webp): the thread from the arm, no burst at the strike or at the ticks (designer, 2026-11-13: only the veins show the curse), but a strong spike of smoke off the body at the first strike (not on a refresh), veins growing over the whole body in 1 s and flashing at each tick, drawn as branching cracks with a bright cyan core and a deep-shadow outline (designer, 2026-11-13), dark smoke peeling off the body. Validated by the designer with thinner veins (2026-11-13, W2-GP-46): 12 damage per tick (120 over the curse), range 40 m, no cooldown; the first tick is the first hit (no damage at the cast); with nothing right under the crosshair, the enemy within 6 degrees or 1 m of it is taken
Agentic Documentation/canon.md:91: - Power of Below: personal offensive cooldown; GCD 0.75 s, cast times halved, spenders instant, Splinters recharge 3 s; lasts 15 s, cooldown 120 s (provisional, designer 2026-10-29); unlocked by player level (Level Unlocks board)
Agentic Documentation/canon.md:93: - Reap: consume a corpse for a 10 s buff (no Souls) (variants: HP regen, damage, speed), plus a mouse choice after pressing Reap: left click = 5 Spirit (instant), right click = 20% of max HP (2 s cast, stand still, pushback applies); a corpse left by Hunger can be reaped too
Agentic Documentation/canon.md:100: - Raise and Reap, provisional (designer, 2026-11-11, W2-GP-37): Raise 2 s cast, range 8 m; Reap range 8 m

## SET-04 — score 7/10 (weight 2)
Rule: **Do not settle other open questions** either: the abilities given by Mages, Rogues and Berserkers, the variants, talismans' stats, the boss, the talent list, bull warriors' magic resistance as a combat rule.
Reason: None of the listed open questions is settled. It does invent a loot and merchant economy ("drop armour pieces", "new armour at the merchant") outside the canon.
Entries: beast_guard, tip_shop
Sources:
Agentic Documentation/open-questions.md:7: - [ ] The two variants of each ability.
Agentic Documentation/open-questions.md:17: - [ ] Player abilities granted by Mages, Rogues and Berserkers.
Agentic Documentation/open-questions.md:26: - [ ] The boss of the level: design and mechanics (idea: adds spawning mid-fight to switch between single target and AoE).
Agentic Documentation/open-questions.md:31: - [ ] Talismans: stats they boost, rarity, how many can be owned, whether found ones are kept after a death; the drop rate once fight sizes are known (target: 2–3 per completed run).
Agentic Documentation/open-questions.md:32: - [ ] The experience curve: how much experience a run gives and how much each level needs.
Agentic Documentation/open-questions.md:33: - [ ] The talent list, including talents that change how Souls are gained.
Agentic Documentation/open-questions.md:34: - [ ] What each variant does.
Agentic Documentation/open-questions.md:45: - [ ] Bull warriors cannot be stunned (decided). Beyond that, does their magic resistance become a combat rule (less damage from the player's spells, resistance to roots such as Grasp), or stay lore only?

# The draft
```json
{
 "items": [
  {
   "id": "tooltip_nova",
   "text": "Death Nova (40 mana, 1.75 s cast): your necromancer unleashes a wave of green necrotic energy that sparkles and chimes as it bursts outward from the staff."
  },
  {
   "id": "tooltip_bolt",
   "text": "Death Bolt: a crackling bolt of shadow magic that deals heavy damage and builds rage. Roll to dodge enemy counters."
  },
  {
   "id": "beast_guard",
   "text": "Guards of the Iron Legion serve the Lich King Malzahar, who bound their souls in the war against the Pale Court. They wear gleaming orange plate armour and drop armour pieces when slain. A level 3 Guard is worth raising.",
   "example_name": "Bob"
  },
  {
   "id": "tip_shop",
   "text": "Spend the gold coins you loot on new armour at the merchant in Celardor before each run."
  }
 ]
}
```

