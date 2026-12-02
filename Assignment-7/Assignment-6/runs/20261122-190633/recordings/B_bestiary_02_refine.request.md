# Request: B_bestiary_02_refine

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
Reason: names not in data/mob-names.csv: guard: "[a name from data/mob-names.csv]"; mage: "[a name from data/mob-names.csv]"; rogue: "[a name from data/mob-names.csv]"; tank: "[a name from data/mob-names.csv]"; blademaster: "[a name from data/mob-names.csv]"; berserker: "[a name from data/mob-names.csv]"
Entries: berserker, blademaster, guard, mage, rogue, tank
Sources:
Agentic Documentation/canon.md:138: - Every mob gets a random name from a list of 200 European first names (data/mob-names.csv)
Agentic Documentation/GDD-full.md:259: - Every mob gets a **random name** (the player can rename soldiers at the base) from a list of **200 European first names** ([data/mob-names.csv](data/mob-names.csv)), from French, German, Italian, Spanish, Portuguese, English, Nordic, Slavic, Celtic, Dutch, Greek, Hungarian, Baltic and Latin traditions.

## SPL-06 — score 5/10 (weight 3)
Rule: **Raise:** the body rises slowly in smoke swirling toward the sky, levitates for 2 s while its material changes and the summon aura appears, then drops and stands as a soldier, keeping a light mist. Raising is the signature moment: its own cello motif and the strongest arm effect.
Reason: Raise is reduced to "the cursed arm flares cyan over its corpse and pulls up the same body". The slow rise in smoke swirling skyward, the 2 s levitation, the drop and the light mist are all missing from the signature moment.
Entries: guard, mage, rogue, tank, blademaster, berserker
Sources:
Agentic Documentation/canon.md:73: - Raise look (designer, 2026-11-08): the mob rises slowly in smoke swirling toward the sky, levitates for 2 s while its material gradually changes and the summon aura appears, then drops to the ground and is functional
Agentic Documentation/canon.md:104: - A raised soldier rises in the full corpse mist; once standing it keeps a light mist, the rank style's soldier mist (`SummonMistSystem`): ten times fewer and smaller tongues; its outline overlay stays (designer, 2026-11-11; written here on 2026-11-16 when the Assignment 5 agent found it only in the code)
Agentic Documentation/GDD-full.md:192: - Raising is the signature moment of the game: it has its own iconic cello motif and the strongest visual effect on the arm.

## CHR-04 — score 6/10 (weight 2)
Rule: **The arm is the star.** It must stand out in every animation (casting, raising, reaping, idle): every scene and description puts it in focus.
Reason: The arm appears in a single formulaic clause per entry ("the cursed arm flares cyan over its corpse") and is absent from every enemy paragraph. It is never the focus of the scene.
Entries: guard, mage, rogue, tank, blademaster, berserker
Sources:
Agentic Documentation/art-direction.md:56: It is the game's visual signature and **must stand out in every animation**: casting, raising, reaping and idle all need a distinctive effect on the arm.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.
Agentic Documentation/GDD-full.md:395: - It **must stand out in every animation**: casting, raising, reaping and idle.

## CHR-08 — score 7/10 (weight 2)
Rule: **Roster looks:** Guard: sword in the right hand, round shield on the left forearm. Tank: bull head and horns, heavy spiked grey plate, torn red cape and tabard, curved tower shield with a red dragon emblem, sword with glowing red veins, hooves. Blademaster: dark ornate plate, closed helm, white fur collar, tattered cloak, two-handed greatsword. Rogue: dual blades (sabres). Berserker: massive black bull-headed brute, huge horns, double-bladed axe, glowing red runes, bull skull at the belt, torn red loincloth, hooves. Mage: blue-and-white scaled dragon head and hands, navy and cream robe, staff with a blue crystal.
Reason: The Tank, Berserker and Mage looks are complete. The Guard is only a "sword-and-shield soldier" (no round shield on the left forearm), and the Blademaster has only "a two-handed blade" (no dark ornate plate, closed helm, white fur collar or tattered cloak).
Entries: guard, blademaster, tank, berserker, mage, rogue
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

## PAL-03 — score 7/10 (weight 2)
Rule: **Raised soldiers (summons) are cold and spectral:** body and armour slate `#5E6670`, cloth ashen blue-grey `#3E4650`, skin corpse pale `#A9B0B0`, eyes, veins and cracks emissive in the arm's cyan `#3FE0D0`. Summons share the player's cyan so they read as his.
Reason: Slate, ashen blue-grey, corpse pale and cyan seams match the summon palette. The text invents cyan glow on weapons ("cyan wisps trailing from both blades", "cyan light along the edge of his greatsword", "cyan wisps spinning off its axe"), where the guide gives emissive cyan only to eyes, veins and cracks.
Entries: rogue, blademaster, berserker, guard, tank, mage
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

## TON-02 — score 7/10 (weight 2)
Rule: **The pillars carry the text:** every corpse is a decision; skill-based casting (a cast is a commitment); the hunt for the perfect soldier; the arm is the star.
Reason: The corpse decision and the soldier hunt carry the text. The arm is barely present, and skill-based casting appears only as the tacked-on "a cast the player cannot make while moving".
Entries: guard, tank, blademaster
Sources:
Agentic Documentation/GDD-full.md:66: ### Pillars
Agentic Documentation/GDD-full.md:67: 
Agentic Documentation/GDD-full.md:68: - **Every corpse is a decision.** Raise or Reap, and which soldiers are worth keeping.
Agentic Documentation/GDD-full.md:69: - **Skill-based casting.** Abilities are aimed by the player; casting is a commitment, because you cannot move while casting.
Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.

## CHR-03 — score 8/10 (weight 3)
Rule: **The arm is the weapon. No blade.** It is not physical: translucent, glowing dark magic, swirling spectral energy drifting off as wisps and particles, long clawed fingers. It still strikes, grabs and holds: that is how it casts, raises and reaps.
Reason: The arm "flares cyan" and "pulls up" the body, which fits a grabbing spectral arm with no blade. It is never described as translucent, wispy or clawed.
Entries: guard, mage, rogue, tank, blademaster, berserker
Sources:
Agentic Documentation/art-direction.md:50: The player fights without a blade. The right arm is not physical: it is pure dark magic, translucent and glowing **cyan-turquoise**, made of swirling spectral energy that drifts off as wisps and particles, with long clawed fingers. Although it is not flesh, it acts like a real arm: it can **strike, grab and hold things**, which is how it casts, raises and reaps.
Agentic Documentation/canon.md:98: - Weapon: a spectral dark-magic arm (no blade): non-physical, translucent, glowing, with wisps and clawed fingers, yet able to strike, grab and hold things; it must stand out in every animation
Agentic Documentation/GDD-full.md:393: - The player fights with no blade. The right arm is **not physical**: translucent, glowing dark magic, swirling spectral energy that drifts off as wisps and particles, with long clawed fingers.
Agentic Documentation/GDD-full.md:394: - It still acts like a real arm: it can **strike, grab and hold things**. That is how it casts, raises and reaps.

## SPL-02 — score 8/10 (weight 3)
Rule: **Every spell comes from the arm** and is drawn in its cyan-turquoise; aimed spells leave the hand toward the crosshair's impact point.
Reason: The borrowed abilities go through the arm ("he lends the arm his Guard"), but how they look and leave the hand is not described.
Entries: guard, tank, blademaster
Sources:
Agentic Documentation/canon.md:38: - Aim: fixed crosshair at the exact screen centre (0.5, 0.5) (designer, 2026-10-27, W1-GP-30); the aim trace goes from the camera through the crosshair and its impact point is the target; the spell leaves the character's hand toward that impact point (the offset between camera ray and hand is accepted); the character turns toward the aim when casting and keeps aiming during the cast (designer, 2026-10-27); a switch between raw aim and soft-target assist exists from week 1 for comparison (the final choice is still made in prototyping)
Agentic Documentation/canon.md:72: - Spell colour (designer, 2026-11-08): when he says "verdâtre" he means the arm's cyan-turquoise
Agentic Documentation/GDD-full.md:394: - It still acts like a real arm: it can **strike, grab and hold things**. That is how it casts, raises and reaps.

## SET-04 — score 8/10 (weight 2)
Rule: **Do not settle other open questions** either: the abilities given by Mages, Rogues and Berserkers, the variants, talismans' stats, the boss, the talent list, bull warriors' magic resistance as a combat rule.
Reason: No open ability, variant, talisman or boss is settled, and magic resistance stays lore. The text adds a rule the documents do not state: Guard, Taunt and Parry are each "a cast the player cannot make while moving".
Entries: guard, tank, blademaster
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
   "id": "guard",
   "type": "Guard",
   "people": "Human",
   "enemy": "The Guard is the human footman of the enemy army, a sword-and-shield soldier in warm steel and burnt-orange cloth over tan leather. He trades blows steadily and sometimes raises his shield, standing still and turning only slowly behind it, which makes him easy to flank.",
   "raised": "Every fallen Guard is a decision: Raise him or Reap him to fuel your spells. If you Raise him, the cursed arm flares cyan over his corpse and pulls up the same body with its palette switched: slate armour, ashen blue-grey cloth, corpse-pale skin, cyan light in the seams, all dominated by the strong colour of his rank aura, while his hidden stat grades decide if he is worth keeping. He fights exactly as he did in life, shield raised at times, slow to turn, and in a golden slot he lends the arm his Guard, damage reduction for 1.5 s, a cast the player cannot make while moving.",
   "example_name": "[a name from data/mob-names.csv]"
  },
  {
   "id": "mage",
   "type": "Mage",
   "people": "Dragonkin",
   "enemy": "Mages are dragonkin, the only people who can wield magic, with blue-and-white scaled dragon heads and hands, navy and cream robes, and a staff topped with a blue crystal. They keep their distance, fire arcane bolts at whoever threatens them most, and sometimes charge a long spell that deals massive damage and stuns.",
   "raised": "Every fallen Mage is a decision: Raise it or Reap it to fuel your spells. If you Raise it, the cursed arm flares cyan over its corpse and pulls up the same dragonkin with its palette switched to slate and ashen blue-grey, cyan light stirring where its magic once burned, all dominated by the strong colour of its rank aura, while its hidden stat grades decide if it is worth keeping. Death has not changed how it fights: it still picks out the biggest threat, rains arcane bolts on it, and charges its stunning spell, now aimed at the player's foes.",
   "example_name": "[a name from data/mob-names.csv]"
  },
  {
   "id": "rogue",
   "type": "Rogue",
   "people": "Human",
   "enemy": "Rogues are humans who fight with two blades, lighter and squishier than Guards but faster and far more dangerous, in tan leather and burnt-orange wraps. After a one-second windup they dash straight through the normal mobs in their way, going for the player and elites first.",
   "raised": "Every fallen Rogue is a decision: Raise it or Reap it to fuel your spells. If you Raise it, the cursed arm flares cyan over its corpse and pulls up the same human with its palette switched: slate body and armour, ashen blue-grey cloth, corpse-pale skin, cyan wisps trailing from both blades, all dominated by the strong colour of its rank aura, while its hidden stat grades decide if it is worth keeping. It keeps its speed, its one-second windup and its dash through the ranks, and still hunts the most valuable targets first.",
   "example_name": "[a name from data/mob-names.csv]"
  },
  {
   "id": "tank",
   "type": "Tank",
   "people": "Bull warrior",
   "enemy": "Tanks are bull warriors, a race strongly resistant to magic, whose sheer strength is deadly to humans. Bull-headed and horned, on cloven hooves, they wear heavy spiked grey plate with a torn red cape and tabard, carry a curved tower shield with a red dragon emblem and a sword with glowing red veins, and move slow and very tough, hitting hard while holding the line. They can never be stunned.",
   "raised": "Every fallen Tank is a decision: Raise it or Reap it to fuel your spells. If you Raise it, the cursed arm flares cyan over its corpse and pulls up the same bull warrior with its palette switched: slate plate, ashen blue-grey cloth, corpse-pale hide, cyan light from the joints of its armour, all dominated by the strong colour of its rank aura, while its hidden stat grades decide if it is worth keeping. It holds the line for the player just as it held it against him, slow, tough and unstunnable, and in a golden slot it lends the arm its Taunt, a cast the player cannot make while moving: every nearby enemy, Rogues included, turns on it.",
   "example_name": "[a name from data/mob-names.csv]"
  },
  {
   "id": "blademaster",
   "type": "Blademaster",
   "people": "Human",
   "enemy": "The Blademaster is an elite human swordsman with a two-handed blade, sturdy, hard-hitting and fairly fast. His gear grants him a little magic, and he has trained it to its full potential. With a visible windup he sometimes parries, sending the damage back and stunning his attacker.",
   "raised": "Every fallen Blademaster is a decision: Raise him or Reap him to fuel your spells. If you Raise him, the cursed arm flares cyan over his corpse and pulls up the same body with its palette switched: slate armour, ashen blue-grey cloth, cyan light along the edge of his greatsword, all dominated by the strong colour of his rank aura, while his hidden stat grades decide if he is worth keeping. His fighting is unchanged, heavy quick strikes and the same telegraphed parry, and in a golden slot he lends the arm his Parry, a cast the player cannot make while moving, which sends an attack back at 2x damage.",
   "example_name": "[a name from data/mob-names.csv]"
  },
  {
   "id": "berserker",
   "type": "Berserker",
   "people": "Bull warrior",
   "enemy": "Berserkers are bull warriors gone into frenzy: massive black bull-headed brutes with huge horns, glowing red runes, a bull skull at the belt, a torn red loincloth, cloven hooves and a double-bladed axe. Resistant to magic, impossible to stun and brutally strong against humans, they can infuse their gear or bodies with magic but never cast spells. They leap onto their target and tear into the crowd with Whirlwind, a quick spin that strikes everything around them.",
   "raised": "Every fallen Berserker is a decision: Raise it or Reap it to fuel your spells. If you Raise it, the cursed arm flares cyan over its corpse and pulls up the same bull warrior with its palette switched: corpse-pale hide, slate gear, ashen blue-grey cloth, cyan wisps spinning off its axe with every Whirlwind, all dominated by the strong colour of its rank aura, while its hidden stat grades decide if it is worth keeping. It fights for the player with the same frenzy, leaping into enemy ranks and spinning through them, and still cannot be stunned.",
   "example_name": "[a name from data/mob-names.csv]"
  }
 ]
}
```

