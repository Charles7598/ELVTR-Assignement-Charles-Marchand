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
## SPL-06 — score 6/10 (weight 3)
Rule: **Raise:** the body rises slowly in smoke swirling toward the sky, levitates for 2 s while its material changes and the summon aura appears, then drops and stands as a soldier, keeping a light mist. Raising is the signature moment: its own cello motif and the strongest arm effect.
Reason: The signature raise is flattened to verbs ("pulls the Rogue back up", "drags the Berserker up"). There is no slow rise in swirling smoke, no 2 s levitation, no cello and no light mist.
Entries: rogue, berserker, guard, mage, tank, blademaster
Sources:
Agentic Documentation/canon.md:73: - Raise look (designer, 2026-11-08): the mob rises slowly in smoke swirling toward the sky, levitates for 2 s while its material gradually changes and the summon aura appears, then drops to the ground and is functional
Agentic Documentation/canon.md:104: - A raised soldier rises in the full corpse mist; once standing it keeps a light mist, the rank style's soldier mist (`SummonMistSystem`): ten times fewer and smaller tongues; its outline overlay stays (designer, 2026-11-11; written here on 2026-11-16 when the Assignment 5 agent found it only in the code)
Agentic Documentation/GDD-full.md:192: - Raising is the signature moment of the game: it has its own iconic cello motif and the strongest visual effect on the arm.

## CHR-04 — score 7/10 (weight 2)
Rule: **The arm is the star.** It must stand out in every animation (casting, raising, reaping, idle): every scene and description puts it in focus.
Reason: The arm is named in every raise, but only as a label ("let the cyan arm raise it"). It is never put in visual focus.
Entries: guard, mage, rogue, tank, blademaster, berserker
Sources:
Agentic Documentation/art-direction.md:56: It is the game's visual signature and **must stand out in every animation**: casting, raising, reaping and idle all need a distinctive effect on the arm.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.
Agentic Documentation/GDD-full.md:395: - It **must stand out in every animation**: casting, raising, reaping and idle.

## CHR-03 — score 8/10 (weight 3)
Rule: **The arm is the weapon. No blade.** It is not physical: translucent, glowing dark magic, swirling spectral energy drifting off as wisps and particles, long clawed fingers. It still strikes, grabs and holds: that is how it casts, raises and reaps.
Reason: The arm grabs and raises ("closes on its corpse", "drags the Berserker up"), and no blade appears. Its spectral, translucent nature is never shown.
Entries: mage, rogue, berserker
Sources:
Agentic Documentation/art-direction.md:50: The player fights without a blade. The right arm is not physical: it is pure dark magic, translucent and glowing **cyan-turquoise**, made of swirling spectral energy that drifts off as wisps and particles, with long clawed fingers. Although it is not flesh, it acts like a real arm: it can **strike, grab and hold things**, which is how it casts, raises and reaps.
Agentic Documentation/canon.md:98: - Weapon: a spectral dark-magic arm (no blade): non-physical, translucent, glowing, with wisps and clawed fingers, yet able to strike, grab and hold things; it must stand out in every animation
Agentic Documentation/GDD-full.md:393: - The player fights with no blade. The right arm is **not physical**: translucent, glowing dark magic, swirling spectral energy that drifts off as wisps and particles, with long clawed fingers.
Agentic Documentation/GDD-full.md:394: - It still acts like a real arm: it can **strike, grab and hold things**. That is how it casts, raises and reaps.

## TON-03 — score 8/10 (weight 3)
Rule: **Specificity (the stranger test).** A stranger must be able to tell this is Dark Touch: the text uses at least 3 anchors only this game has (a spell name, Cel'ardor, a rank name, Spirit/Souls, the cyan arm, a roster people or type). The judged half: would the text still fit another dark-fantasy game if the anchors were removed?
Reason: auto: every entry has at least 3 anchors only Dark Touch has | judged: There are many anchors: Spirit, the cyan arm, dragonkin, bull warriors, Taunt and Parry, golden slots. The repeated stock line "Its rank aura dominates the rest, while its grades stay hidden" makes the raised halves generic.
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

## CHR-08 — score 8/10 (weight 2)
Rule: **Roster looks:** Guard: sword in the right hand, round shield on the left forearm. Tank: bull head and horns, heavy spiked grey plate, torn cape and tabard (burnt orange, PAL-02), curved tower shield with a red dragon emblem, sword with glowing red veins, hooves. Blademaster: dark ornate plate, closed helm, white fur collar, tattered cloak, two-handed greatsword. Rogue: dual blades (sabres). Berserker: massive black bull-headed brute, huge horns, double-bladed axe, glowing red runes, bull skull at the belt, torn loincloth (burnt orange, PAL-02), hooves. Mage: blue-and-white scaled dragon head and hands, robe with geometric trims (burnt orange and ivory, PAL-02), staff with a blue crystal.
Reason: The Tank, Blademaster, Berserker, Mage and Rogue match their references. The Guard is only "sword and shield", with no sword in the right hand and no round shield on the left forearm.
Entries: guard, tank, blademaster, berserker, mage, rogue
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
Agentic Documentation/canon.md:192: - Enemy cloth for every type (designer, 2026-11-23, W2-GD-03, found by the Assignment 6 loop): the warm palette wins on cloth over a type's reference colours: the Mage's robe is burnt orange and ivory, the Tank's cape and tabard burnt orange; the type references (art-direction.md) keep the shapes, not the cloth colours

## PAL-03 — score 8/10 (weight 2)
Rule: **Raised soldiers (summons) are cold and spectral:** body and armour slate `#5E6670`, cloth ashen blue-grey `#3E4650`, skin corpse pale `#A9B0B0`, eyes, veins and cracks emissive in the arm's cyan `#3FE0D0`. Summons share the player's cyan so they read as his.
Reason: Summons get slate, ashen blue-grey, corpse pale and cyan eyes, veins and cracks throughout. The raised Blademaster is vaguer: "slate and corpse pale, with cyan light running along the gear" leaves its cloak uncoloured and moves the emissive onto the gear.
Entries: guard, mage, rogue, tank, berserker, blademaster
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

# The draft
```json
{
 "items": [
  {
   "id": "guard",
   "type": "Guard",
   "people": "Human",
   "enemy": "A human footman with sword and shield, the steady backbone of the line. Living Guards wear warm steel plates over tan leather, with burnt-orange and ivory cloth. From time to time a Guard plants its feet and raises its shield, standing still and turning slowly to keep the blow in front of it. Every sword blow that lands on you pushes your cast back 1.5 s, because a cast is a commitment and you cannot move while casting.",
   "raised": "Its corpse is a choice: spend Spirit to let the cyan arm raise it, or reap it to fuel your spells. Raised, the Guard keeps its sword, shield and footman's silhouette, but its colours drain to slate, ashen blue-grey and corpse pale, lit with cyan like the arm. Its rank aura dominates the rest, while its grades stay hidden. It fights as it did in life, raising its shield to hold its ground, and from a golden slot it lends the player Guard: damage reduction for 1.5 s.",
   "example_name": "Konrad"
  },
  {
   "id": "mage",
   "type": "Mage",
   "people": "Dragonkin",
   "enemy": "A dragonkin, one of the born wielders of magic, with a blue-and-white scaled dragon head and hands, casting from the back of the line in a robe of burnt orange and ivory with geometric trims, a staff topped with a blue crystal in hand. It fires arcane bolts at whatever it judges its biggest threat. Now and then it holds a long charged spell that deals massive damage and stuns, and since you cannot move while casting, each bolt that hits you pushes your own cast back 1.5 s.",
   "raised": "The cyan arm closes on its corpse and spends Spirit to raise it, a corpse you could have reaped instead. Raised, the robe, staff and caster's shape stay, but the scales turn corpse pale and the robe ashen blue-grey, with the arm's cyan glowing in its eyes, veins and cracks. Its rank aura dominates the rest, while its grades stay hidden. It still picks the biggest threat, fires arcane bolts at it, and now and then holds its long charged spell that stuns.",
   "example_name": "Lucien"
  },
  {
   "id": "rogue",
   "type": "Rogue",
   "people": "Human",
   "enemy": "A human with two blades, fast and deadly but squishier than a Guard, in light tan leather and burnt-orange cloth. A Rogue goes after the player and elites first. It telegraphs its attack with a 1 s windup, then dashes straight through normal mobs to reach its mark, so stop your cast and move away when the windup starts.",
   "raised": "Raise or Reap: if you pay the Spirit, the cyan arm pulls the Rogue back up from its corpse. Raised, the Rogue keeps its lean, dual-sabre silhouette, its body slate and its cloth ashen blue-grey, with the arm's cyan glowing in its eyes, veins and cracks. Its rank aura dominates the rest, while its grades stay hidden. It still winds up for 1 s and dashes through the crowd, now hunting the enemy's elites first.",
   "example_name": "Dante"
  },
  {
   "id": "tank",
   "type": "Tank",
   "people": "Bull warrior",
   "enemy": "A bull warrior with bull head and horns through the helm, in heavy spiked grey plate under a torn burnt-orange cape and tabard, standing on hooves behind a curved tower shield with a red dragon emblem, a sword with glowing red veins in hand. It is slow, very tough and hits hard. It cannot be stunned, and its strength crushes the humans in front of it, every blow pushing back the cast you committed to.",
   "raised": "The cyan arm spends Spirit to raise its corpse rather than reap it for your spells. Raised, the Tank keeps its massive horned bull frame and tower shield, but its plate goes slate and its cape and tabard ashen blue-grey, with the arm's cyan glowing in its eyes, veins and cracks. Its rank aura dominates the rest, while its grades stay hidden. It still holds the line, unstunnable, and from a golden slot it gives the player Taunt: all nearby enemies focus the Tank, Rogues included.",
   "example_name": "Bjorn"
  },
  {
   "id": "blademaster",
   "type": "Blademaster",
   "people": "Human",
   "enemy": "An elite human class in dark ornate plate, closed helm, white fur collar and tattered cloak, wielding a two-handed greatsword: sturdy, hard-hitting and fairly fast. Its gear grants it a little magic, trained to its full potential. With a visible windup it readies a parry that sends the damage back and stuns the attacker, so watch for the stance before you strike.",
   "raised": "Its corpse is worth a hard look: spend Spirit and the cyan arm raises it, or reap it to fuel your spells. Raised, the Blademaster keeps its greatsword, closed helm and proud stance, now in slate and corpse pale, with cyan light running along the gear that holds its magic. Its rank aura dominates the rest, while its grades stay hidden. It still parries with the same visible windup, and from a golden slot it gives the player Parry: an attack sent back at 2x damage.",
   "example_name": "Siegfried"
  },
  {
   "id": "berserker",
   "type": "Berserker",
   "people": "Bull warrior",
   "enemy": "A frenzied bull warrior, a massive black bull-headed brute with huge horns, glowing red runes, a bull skull at the belt, a torn burnt-orange loincloth and hooves, swinging a double-bladed axe. Like all its race it resists magic and cannot be stunned. It leaps onto its target and tears into anything nearby with Whirlwind, a quick spin that strikes everything around it.",
   "raised": "When you choose to raise rather than reap, the cyan arm spends Spirit and drags the Berserker up from its corpse. Raised, it keeps its hulking horned silhouette and double-bladed axe, its body slate and its loincloth ashen blue-grey, with the arm's cyan glowing in its eyes, veins and cracks. Its rank aura dominates the rest, while its grades stay hidden. It still leaps into the enemy ranks and spins its quick Whirlwind, and it still cannot be stunned.",
   "example_name": "Ragnar"
  }
 ]
}
```

