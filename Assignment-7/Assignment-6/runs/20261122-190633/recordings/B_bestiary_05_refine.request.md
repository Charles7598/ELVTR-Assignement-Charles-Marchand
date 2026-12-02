# Request: B_bestiary_05_refine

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
## CHR-08 — score 5/10 (weight 2)
Rule: **Roster looks:** Guard: sword in the right hand, round shield on the left forearm. Tank: bull head and horns, heavy spiked grey plate, torn red cape and tabard, curved tower shield with a red dragon emblem, sword with glowing red veins, hooves. Blademaster: dark ornate plate, closed helm, white fur collar, tattered cloak, two-handed greatsword. Rogue: dual blades (sabres). Berserker: massive black bull-headed brute, huge horns, double-bladed axe, glowing red runes, bull skull at the belt, torn red loincloth, hooves. Mage: blue-and-white scaled dragon head and hands, navy and cream robe, staff with a blue crystal.
Reason: The Mage wears "burnt-orange and ivory robes" instead of navy and cream. The Tank's shield has only "a dragon emblem" (not red) and his cape is not red; the Blademaster's "ornate warm-steel plate" drops the dark plate; the Berserker is not black.
Entries: mage, tank, blademaster, berserker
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

## PAL-09 — score 6/10 (weight 2)
Rule: **Elites:** the enemy palette made richer (darker, more saturated orange, dark-bronze armour, bigger trims) and a **gold outline/frame on the health bar** and corpse widget.
Reason: The Blademaster is called "an elite human swordsman" but wears the plain palette, "ornate warm-steel plate" and "burnt-orange cloak", instead of darker orange and dark-bronze armour. No gold frame is mentioned.
Entries: blademaster
Sources:
Agentic Documentation/canon.md:153: - Enemy health bars (designer, 2026-10-29): shown within 50 m of the player; elites have a gold frame; no name over a living mob; the name appears in the widget frame after its death, and when the unit is selected with a left click; a rank symbol sits left of the bar: circle = Shadow, rhombus = Asset, rounded square = Ace, faceted diamond (gem) = General (first version validated in game, designer, 2026-11-11, W2-UI-05; shapes and size tweakable in DA_RankStyle and WBP_OverheadBar)
Agentic Documentation/canon.md:154: - Elites: gold outline on the health bar
Agentic Documentation/canon.md:157: - Aiming at a corpse opens a world widget above it: name, rank, grade of each stat; gold outline for elites. First version (2026-11-11): name, rank in the rank's colour, Vitalité / Attaque / Vitesse grades (S gold, A plain, B dim) and the Raise price for the player; names drawn from DT_MobNames, grades from DA_StatGrades_Tier1 (tier 1 odds); a raised soldier gets base x grade x rank
Agentic Documentation/canon.md:191: - Elites: enemy palette, richer: darker saturated orange, dark-bronze armour, bigger trims
Agentic Documentation/art-direction.md:75: - Elites keep the enemy palette, richer: darker, more saturated orange, heavier dark-bronze armour, bigger trims.
Agentic Documentation/art-direction.md:89: - **On enemies:** no effect on the body. The rank shows on the **health bar**, styled like the default modern WoW (retail) nameplate health bar, with no add-ons. **Elites** get a **gold outline** on their health bar.

## SET-07 — score 8/10 (weight 1)
Rule: **The hunt for the perfect soldier:** random names, hidden grades and visible ranks make each soldier unique.
Reason: Hidden grades and rank auras feed the hunt. But the example names repeat ("Friedrich" three times, "Matteo" three times), which weakens unique random names.
Entries: guard, mage, rogue, tank, blademaster, berserker
Sources:
Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
Agentic Documentation/GDD-full.md:255: **Hunting for the right soldier is a core part of the game.**

# The draft
```json
{
 "items": [
  {
   "id": "guard",
   "type": "Guard",
   "people": "Human",
   "enemy": "The Guard is the human footman of the enemy army, with a sword in his right hand and a round shield on his left forearm, in warm steel and burnt-orange cloth over tan leather. He trades blows steadily and sometimes raises his shield, standing still and turning only slowly behind it, which makes him easy to flank for a player who plants his feet and aims the arm's glowing cyan spells past the shield, each cast a commitment.",
   "raised": "Every fallen Guard is a decision: Raise him to add a steady shield to the line, or Reap him to fuel your spells. If you Raise him, the arm's translucent clawed fingers, trailing cyan wisps, grab his corpse, and to the arm's own cello motif the body rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes to slate armour, ashen blue-grey cloth, corpse-pale skin and cyan eyes and veins, and the summon aura appears, all dominated by the strong colour of his rank aura; then he drops and stands as a soldier, keeping a light mist, while his hidden stat grades decide if he is worth keeping. He fights exactly as he did in life, shield raised at times, slow to turn, and in a golden slot he lends the arm his Guard, damage reduction for 1.5 s, drawn from the arm in its cyan-turquoise.",
   "example_name": "Friedrich"
  },
  {
   "id": "mage",
   "type": "Mage",
   "people": "Dragonkin",
   "enemy": "Mages are dragonkin, the only people who can wield magic, with blue-and-white scaled dragon heads and hands, burnt-orange and ivory robes, and a staff topped with a blue crystal. They keep their distance, fire arcane bolts at whoever threatens them most, and sometimes charge a long spell that deals massive damage and stuns, so when the charge begins the player must stop his own cast and move out of its reach before it lands, then plant his feet again and aim the arm's glowing cyan spells through the crosshair.",
   "raised": "Every fallen Mage is a decision: Raise it to keep a dragonkin caster at your back, or Reap it to fuel your spells. If you Raise it, the arm's translucent clawed fingers, trailing cyan wisps, grab its corpse, and to the arm's own cello motif the body rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes to slate and ashen blue-grey with corpse-pale scales and cyan eyes and veins, and the summon aura appears, all dominated by the strong colour of its rank aura; then it drops and stands as a soldier, keeping a light mist, while its hidden stat grades decide if it is worth keeping. Death has not changed how it fights: it still picks out the biggest threat, rains arcane bolts on it, and charges its stunning spell, now aimed at the player's foes.",
   "example_name": "Matteo"
  },
  {
   "id": "rogue",
   "type": "Rogue",
   "people": "Human",
   "enemy": "Rogues are humans who fight with two sabres, lighter and squishier than Guards but faster and far more dangerous, in tan leather and burnt-orange wraps. After a one-second windup they dash straight through the normal mobs in their way, going for the player and elites first, often before the player can finish a cast with the arm.",
   "raised": "Every fallen Rogue is a decision: Raise it to turn its sabres on the enemy's elites, or Reap it to fuel your spells. If you Raise it, the arm's translucent clawed fingers, trailing cyan wisps, grab its corpse, and to the arm's own cello motif the body rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes to slate body and armour, ashen blue-grey cloth, corpse-pale skin and cyan eyes and veins, and the summon aura appears, all dominated by the strong colour of its rank aura; then it drops and stands as a soldier, keeping a light mist, while its hidden stat grades decide if it is worth keeping. It keeps its speed, its one-second windup and its dash through the ranks, and still hunts the most valuable targets first.",
   "example_name": "Matteo"
  },
  {
   "id": "tank",
   "type": "Tank",
   "people": "Bull warrior",
   "enemy": "Tanks are bull warriors, a race strongly resistant to magic, whose sheer strength is deadly to humans. Bull-headed and horned, on cloven hooves, they wear heavy spiked warm-steel plate with a torn burnt-orange cape and tabard, carry a curved warm-steel tower shield with a dragon emblem and a sword with glowing red veins, and move slow and very tough, hitting hard while holding the line. They can never be stunned, so when one winds up a heavy blow the player must stop his cast and step out of reach, then plant his feet again and keep the arm's glowing cyan spells aimed at it, cast after committed cast.",
   "raised": "Every fallen Tank is a decision: Raise it to anchor your front line with bull-warrior strength, or Reap it to fuel your spells. If you Raise it, the arm's translucent clawed fingers, trailing cyan wisps, grab its corpse, and to the arm's own cello motif the body rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes to slate plate, ashen blue-grey cloth, corpse-pale hide and cyan eyes and veins, and the summon aura appears, all dominated by the strong colour of its rank aura; then it drops and stands as a soldier, keeping a light mist, while its hidden stat grades decide if it is worth keeping. It holds the line for the player just as it held it against him, slow, tough and unstunnable, and in a golden slot it lends the arm its Taunt, cast from the arm in its cyan-turquoise: every nearby enemy, Rogues included, turns on it.",
   "example_name": "Friedrich"
  },
  {
   "id": "blademaster",
   "type": "Blademaster",
   "people": "Human",
   "enemy": "The Blademaster is an elite human swordsman in ornate warm-steel plate and a closed helm, with an ivory fur collar, a tattered burnt-orange cloak and a long two-handed greatsword, sturdy, hard-hitting and fairly fast. His gear grants him a little magic, and he has trained it to its full potential. With a visible windup he sometimes parries, sending the damage back and stunning his attacker, a trap for any cast the player commits the arm to at the wrong moment.",
   "raised": "Every fallen Blademaster is a decision: Raise him to keep an elite blade and his parry, or Reap him to fuel your spells. If you Raise him, the arm's translucent clawed fingers, trailing cyan wisps, grab his corpse, and to the arm's own cello motif the body rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes to slate armour, ashen blue-grey cloth and cyan eyes and veins, and the summon aura appears, all dominated by the strong colour of his rank aura; then he drops and stands as a soldier, keeping a light mist, while his hidden stat grades decide if he is worth keeping. His fighting is unchanged, heavy quick strikes and the same telegraphed parry, and in a golden slot he lends the arm his Parry, drawn from the arm in its cyan-turquoise, which sends an attack back at 2x damage.",
   "example_name": "Friedrich"
  },
  {
   "id": "berserker",
   "type": "Berserker",
   "people": "Bull warrior",
   "enemy": "Berserkers are bull warriors gone into frenzy: massive bull-headed brutes with huge horns, glowing red runes, a bull skull on a tan leather belt, a torn burnt-orange loincloth, cloven hooves and a warm-steel double-bladed axe. Resistant to magic, impossible to stun and brutally strong against humans, they can infuse their gear or bodies with magic but never cast spells. They leap onto their target and tear into the crowd with Whirlwind, a quick spin that strikes everything around them, often before the player can finish a cast with the arm.",
   "raised": "Every fallen Berserker is a decision: Raise it to unleash its Whirlwind on the enemy, or Reap it to fuel your spells. If you Raise it, the arm's translucent clawed fingers, trailing cyan wisps, grab its corpse, and to the arm's own cello motif the body rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes to corpse-pale hide, slate gear, ashen blue-grey cloth and cyan eyes and veins, and the summon aura appears, all dominated by the strong colour of its rank aura; then it drops and stands as a soldier, keeping a light mist, while its hidden stat grades decide if it is worth keeping. It fights for the player with the same frenzy, leaping into enemy ranks and spinning through them, and still cannot be stunned.",
   "example_name": "Matteo"
  }
 ]
}
```

