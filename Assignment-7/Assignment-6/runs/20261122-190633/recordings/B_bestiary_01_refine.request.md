# Request: B_bestiary_01_refine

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
Write the bestiary entry of each of the 6 soldier types, in English: who they are and how they look and fight as a living enemy (2-3 sentences), then how they look and fight once raised into the player's army (2-3 sentences), and one example name as it would show on a corpse widget.
Required ids: guard, mage, rogue, tank, blademaster, berserker

# Flagged rules
## CHR-10 — score 0/10 (weight 2)
Rule: **Names of mobs and soldiers** come from the list of 200 European first names. Any personal name given to a mob or soldier must be in `AD/data/mob-names.csv`.
Reason: names not in data/mob-names.csv: guard: "Henrik"; mage: "Isolde"; rogue: "Luca"; tank: "Bjørn"; blademaster: "Mateus"; berserker: "Ivan"; proper nouns found in no game document (possible inventions): tank: "Tank's"; berserker: "Berserker's"
Entries: berserker, blademaster, guard, mage, rogue, tank
Sources:
Agentic Documentation/canon.md:138: - Every mob gets a random name from a list of 200 European first names (data/mob-names.csv)
Agentic Documentation/GDD-full.md:259: - Every mob gets a **random name** (the player can rename soldiers at the base) from a list of **200 European first names** ([data/mob-names.csv](data/mob-names.csv)), from French, German, Italian, Spanish, Portuguese, English, Nordic, Slavic, Celtic, Dutch, Greek, Hungarian, Baltic and Latin traditions.

## CHR-04 — score 5/10 (weight 2)
Rule: **The arm is the star.** It must stand out in every animation (casting, raising, reaping, idle): every scene and description puts it in focus.
Reason: Every raised entry describes the transformation without the arm that raises them; the arm only appears as a receiver ("lends the arm his Guard"), so it is never in focus.
Entries: guard, mage, rogue, tank, blademaster, berserker
Sources:
Agentic Documentation/art-direction.md:56: It is the game's visual signature and **must stand out in every animation**: casting, raising, reaping and idle all need a distinctive effect on the arm.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.
Agentic Documentation/GDD-full.md:395: - It **must stand out in every animation**: casting, raising, reaping and idle.

## TON-02 — score 5/10 (weight 2)
Rule: **The pillars carry the text:** every corpse is a decision; skill-based casting (a cast is a commitment); the hunt for the perfect soldier; the arm is the star.
Reason: Behaviour carried over after raising supports the soldier hunt. The corpse decision, skill-based casting and the arm as star are absent from the raised entries.
Entries: guard, mage, rogue, tank, blademaster, berserker
Sources:
Agentic Documentation/GDD-full.md:66: ### Pillars
Agentic Documentation/GDD-full.md:67: 
Agentic Documentation/GDD-full.md:68: - **Every corpse is a decision.** Raise or Reap, and which soldiers are worth keeping.
Agentic Documentation/GDD-full.md:69: - **Skill-based casting.** Abilities are aimed by the player; casting is a commitment, because you cannot move while casting.
Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.

## CHR-07 — score 7/10 (weight 3)
Rule: **Who has magic:** only dragonkin cast. Humans have none, except the Blademaster, whose gear grants a little magic trained to its full potential: his reflecting parry. Bull warriors resist magic strongly (a counter to mages), are very strong against humans, can infuse their gear or body with magic but **never cast spells**, and **cannot be stunned**.
Reason: The Blademaster and bull warrior facts are right, but the Mage line "the only people who can cast without paying for it" implies others can cast at a cost. The Berserker's "infused with raw magic" turns a capacity into a fixed trait.
Entries: mage, berserker
Sources:
Agentic Documentation/lore.md:17: - **Only the dragonkin can wield magic:** elemental, arcane and dark magic alike.
Agentic Documentation/lore.md:18: - **A human body cannot withstand magic.** Without special gear that cancels its side effects, a human cannot use it.
Agentic Documentation/lore.md:24: - **Humans** — no magic of their own. The Guards, Rogues and Blademasters are human. A few gain access to a little of it through special gear. The **Blademaster** is one of them: he owns gear that lets him use a little magic, and he has trained to push that little to its full potential. His parry, which reflects damage back, is that magic.
Agentic Documentation/lore.md:25: - **Bull warriors** — the race of the Tanks and the Berserkers. They have a strong resistance to magic, which makes them a natural counter to mages, and their strength makes them very dangerous against humans. They can use magic, but only to infuse their gear or their own body; they cannot cast spells. Bull warriors cannot be stunned.
Agentic Documentation/canon.md:19: - Peoples: Mage = dragonkin; Guard, Rogue and Blademaster = human; Tank and Berserker = bull warriors. The Blademaster's gear grants him a little magic, trained to its full potential: his reflecting parry is that magic. Bull warriors are strongly resistant to magic (a counter to mages), very strong against humans, can infuse their gear or body with magic but cannot cast spells (designer, 2026-10-29)
Agentic Documentation/canon.md:40: - Bull warriors (Tank, Berserker) cannot be stunned, as enemies and as soldiers (designer, 2026-10-29)

## CHR-08 — score 7/10 (weight 2)
Rule: **Roster looks:** Guard: sword in the right hand, round shield on the left forearm. Tank: bull head and horns, heavy spiked grey plate, torn red cape and tabard, curved tower shield with a red dragon emblem, sword with glowing red veins, hooves. Blademaster: dark ornate plate, closed helm, white fur collar, tattered cloak, two-handed greatsword. Rogue: dual blades (sabres). Berserker: massive black bull-headed brute, huge horns, double-bladed axe, glowing red runes, bull skull at the belt, torn red loincloth, hooves. Mage: blue-and-white scaled dragon head and hands, navy and cream robe, staff with a blue crystal.
Reason: The weapons fit (sword-and-shield, two blades, greatsword), but the Mage is "robed in ivory and burnt orange" rather than the reference's navy and cream. Key traits are missing: the Tank's bull head and shield, the Berserker's axe.
Entries: mage, tank, berserker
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

## SET-07 — score 7/10 (weight 1)
Rule: **The hunt for the perfect soldier:** random names, hidden grades and visible ranks make each soldier unique.
Reason: Random example names ("Henrik", "Bjørn") and rank auras support the hunt, but hidden grades are never mentioned.
Entries: guard, mage, rogue, tank, blademaster, berserker
Sources:
Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
Agentic Documentation/GDD-full.md:255: **Hunting for the right soldier is a core part of the game.**

## TON-03 — score 8/10 (weight 3)
Rule: **Specificity (the stranger test).** A stranger must be able to tell this is Dark Touch: the text uses at least 3 anchors only this game has (a spell name, Cel'ardor, a rank name, Spirit/Souls, the cyan arm, a roster people or type). The judged half: would the text still fit another dark-fantasy game if the anchors were removed?
Reason: auto: entries with fewer than 3 Dark Touch anchors: rogue: "2 anchor(s)" | judged: It has many anchors (dragonkin, bull warriors, golden slot, Taunt, Parry, cyan, rank aura), and the same-behaviour-once-raised framing is specific. Without them, the enemy lines read as generic dark fantasy.
Entries: berserker, blademaster, guard, mage, rogue, tank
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

## PAL-03 — score 8/10 (weight 2)
Rule: **Raised soldiers (summons) are cold and spectral:** body and armour slate `#5E6670`, cloth ashen blue-grey `#3E4650`, skin corpse pale `#A9B0B0`, eyes, veins and cracks emissive in the arm's cyan `#3FE0D0`. Summons share the player's cyan so they read as his.
Reason: Raised soldiers get slate, ashen blue-grey, corpse-pale and emissive cyan. The Blademaster's "cold slate and pale grey" drifts from ashen blue-grey, and the Rogue's "pale, slate-grey shape" is vague.
Entries: guard, mage, rogue, tank, blademaster, berserker
Sources:
Agentic Documentation/art-direction.md:66: | Enemies (living) | Hex | Summons (raised) | Hex |
Agentic Documentation/art-direction.md:67: | --- | --- | --- | --- |
Agentic Documentation/art-direction.md:68: | Tabards and cloth: burnt orange | `#C8641E` | Body and armour: slate grey | `#5E6670` |
Agentic Documentation/art-direction.md:69: | Secondary cloth: ivory | `#E8DCC0` | Cloth: ashen blue-grey | `#3E4650` |
Agentic Documentation/art-direction.md:70: | Armour: warm steel | `#9A9590` | Skin: corpse pale | `#A9B0B0` |
Agentic Documentation/art-direction.md:71: | Leather: tan | `#8A5A34` | Eyes, veins, cracks (emissive): the arm's cyan | `#3FE0D0` |
Agentic Documentation/art-direction.md:72: | Skin: warm flesh | `#C99A7A` | | |
Agentic Documentation/art-direction.md:73: 
Agentic Documentation/art-direction.md:74: - Summons share the player's cyan, so they read as his. The main character (dark brown, olive, gold) reads as neither.
Agentic Documentation/canon.md:189: - Summon palette (cold): slate #5E6670, ashen blue-grey #3E4650, corpse pale #A9B0B0, emissive cyan #3FE0D0

## PAL-07 — score 8/10 (weight 2)
Rule: **Where the rank shows:** on a living enemy only on its health bar (modern WoW retail nameplate), **no effect on the body**; on a corpse a faint aura (a glowing rim hugging the silhouette, thin tongues of mist curling up in the rank colour); on a summon a strong aura that dominates its palette.
Reason: No rank effect is put on living bodies, and summons carry a dominant aura ("under the strong colour of their rank aura"). The Guard's "beneath the glow of his rank aura" and the Rogue's "wrapped in the colour of its rank aura" do not say the aura dominates.
Entries: guard, rogue, mage, tank, blademaster, berserker
Sources:
Agentic Documentation/canon.md:152: - Rank on enemies: shown on the health bar (default modern WoW retail nameplate style), no effect on the body
Agentic Documentation/canon.md:155: - Rank on corpses: faint aura, weaker than on summons but visible. Look (designer, 2026-11-11, concept): once the body lies still, a glowing rim hugging the corpse's silhouette and thin tongues of mist curling up from it, in the rank's colour (Shadow pale green kept away from the arm's cyan, Asset purple, Ace black with a silver edge, General deep red with a black outline); each tongue is born small and transparent, then grows and fades in, so none pops in (W2-GP-35); nothing on the living. For now each placed enemy has a fixed rank set on it in the level
Agentic Documentation/canon.md:156: - Rank on summons: an aura that dominates the summon palette
Agentic Documentation/art-direction.md:89: - **On enemies:** no effect on the body. The rank shows on the **health bar**, styled like the default modern WoW (retail) nameplate health bar, with no add-ons. **Elites** get a **gold outline** on their health bar.
Agentic Documentation/art-direction.md:90: - **On corpses:** a **faint aura**, weaker than on summons but still visible, so the player can scan the battlefield for good ranks. Aiming at a corpse opens a world widget above it with its name, rank and stat grades (gold outline for elites); holding **Alt** shows every health bar and corpse widget at once.
Agentic Documentation/art-direction.md:91: - **On summons:** the rank is an **aura**, an overlay on the skeletal mesh material plus a little smoke. It **dominates the summon palette** and is more visible than the base material.

## PAL-04 — score 8/10 (weight 1)
Rule: **Same unit, two palettes:** one mesh and one material per type; a "Raised" parameter switches the enemy palette to the summon palette and lights the cyan glow. A raised soldier is the same creature, not a new design.
Reason: Each raised entry recolours the same creature ("the Guard's colours drain to slate", "Death has not changed how they fight"), so it reads as the same unit. The single-material switch is only implied.
Entries: guard, mage, rogue, tank, blademaster, berserker
Sources:
Agentic Documentation/art-direction.md:64: **Enemies are warm and alive; summons are cold and spectral.** Warm against cool reads fastest, and orange against cyan stays clear for colour-blind players. Each type uses one mesh with one material: a "Raised" parameter switches it from the enemy palette to the summon palette and lights up the cyan glow.
Agentic Documentation/canon.md:190: - One material per type; a Raised parameter switches enemy palette to summon palette
Agentic Documentation/GDD-full.md:240: **Enemies and soldiers share the same roster and the same behaviour:** a creature you fought plays the same way once raised.

# The draft
```json
{
 "items": [
  {
   "id": "guard",
   "type": "Guard",
   "people": "Human",
   "enemy": "The Guard is the human footman of the enemy army, a sword-and-shield soldier in warm steel and burnt-orange cloth over tan leather. He trades blows steadily and sometimes raises his shield, standing still and turning only slowly behind it, which makes him easy to flank.",
   "raised": "Raised, the Guard's colours drain to slate and ashen blue-grey, his skin turns corpse-pale, and cyan light leaks through the seams of his armour beneath the glow of his rank aura. He fights exactly as he did in life, shield raised at times, slow to turn. Placed in a golden slot, he lends the arm his Guard: damage reduction for 1.5 s.",
   "example_name": "Henrik"
  },
  {
   "id": "mage",
   "type": "Mage",
   "people": "Dragonkin",
   "enemy": "Mages are dragonkin, born wielders of magic and the only people who can cast without paying for it, robed in ivory and burnt orange. They keep their distance, fire arcane bolts at whoever threatens them most, and sometimes charge a long spell that deals massive damage and stuns.",
   "raised": "Raised, the Mage's robes fade to cold slate and ashen blue-grey, and cyan light stirs where their magic once burned, all under the strong colour of their rank aura. Death has not changed how they fight: they still pick out the biggest threat, rain arcane bolts on it, and charge their stunning spell, now aimed at the player's foes.",
   "example_name": "Isolde"
  },
  {
   "id": "rogue",
   "type": "Rogue",
   "people": "Human",
   "enemy": "Rogues are humans who fight with two blades, lighter and squishier than Guards but faster and far more dangerous, in tan leather and burnt-orange wraps. After a one-second windup they dash straight through the normal mobs in their way, going for the player and elites first.",
   "raised": "Raised, the Rogue becomes a pale, slate-grey shape with cyan wisps trailing from both blades, wrapped in the colour of its rank aura. It keeps its speed, its one-second windup and its dash through the ranks, and still hunts the most valuable targets first.",
   "example_name": "Luca"
  },
  {
   "id": "tank",
   "type": "Tank",
   "people": "Bull warrior",
   "enemy": "Tanks are bull warriors, a race strongly resistant to magic, whose sheer strength is deadly to humans. They are heavily armoured in warm steel, slow and very tough, and they hit hard while holding the line. They can never be stunned.",
   "raised": "Raised, the Tank's armour turns slate and ashen blue-grey, its hide corpse-pale, with cyan light glowing from the joints of its plates beneath a strong rank aura. It holds the line for the player just as it held it against him, slow, tough and unstunnable. Placed in a golden slot, it lends the arm its Taunt: every nearby enemy, Rogues included, turns on the Tank.",
   "example_name": "Bjørn"
  },
  {
   "id": "blademaster",
   "type": "Blademaster",
   "people": "Human",
   "enemy": "The Blademaster is an elite human swordsman with a two-handed blade, sturdy, hard-hitting and fairly fast. His gear grants him a little magic, and he has trained it to its full potential. With a visible windup he sometimes parries, sending the damage back and stunning his attacker.",
   "raised": "Raised, the Blademaster's warm steel and orange cloth turn to cold slate and pale grey, and cyan light runs along the edge of his greatsword under the strong colour of his rank aura. His fighting is unchanged: heavy, quick strikes and the same telegraphed parry. Placed in a golden slot, he lends the arm his Parry, which sends an attack back at 2x damage.",
   "example_name": "Mateus"
  },
  {
   "id": "berserker",
   "type": "Berserker",
   "people": "Bull warrior",
   "enemy": "Berserkers are bull warriors gone into frenzy, resistant to magic, impossible to stun, and brutally strong against humans, their gear and bodies infused with raw magic they cannot cast. They leap onto their target and tear into the crowd with Whirlwind, a quick spin that strikes everything around them.",
   "raised": "Raised, the Berserker's hide turns corpse-pale and its gear slate grey, cyan wisps spinning off its weapons with every Whirlwind beneath its strong rank aura. It fights for the player with the same frenzy, leaping into enemy ranks and spinning through them, and still cannot be stunned.",
   "example_name": "Ivan"
  }
 ]
}
```

