# Request: B_bestiary_03_refine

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
## SET-04 — score 0/10 (weight 2)
Rule: **Do not settle other open questions** either: the abilities given by Mages, Rogues and Berserkers, the variants, talismans' stats, the boss, the talent list, bull warriors' magic resistance as a combat rule.
Reason: "a wall the cursed arm's spells struggle to break" makes bull-warrior magic resistance a combat rule against the player's spells, which is still open. The Mage, Rogue and Berserker abilities are correctly left "yet to be decided".
Entries: tank
Sources:
Agentic Documentation/open-questions.md:7: - [ ] The two variants of each ability.
Agentic Documentation/open-questions.md:17: - [ ] Player abilities granted by Mages, Rogues and Berserkers.
Agentic Documentation/open-questions.md:26: - [ ] The boss of the level: design and mechanics (idea: adds spawning mid-fight to switch between single target and AoE).
Agentic Documentation/open-questions.md:31: - [ ] Talismans: stats they boost, rarity, how many can be owned, whether found ones are kept after a death; the drop rate once fight sizes are known (target: 2–3 per completed run).
Agentic Documentation/open-questions.md:32: - [ ] The experience curve: how much experience a run gives and how much each level needs.
Agentic Documentation/open-questions.md:33: - [ ] The talent list, including talents that change how Souls are gained.
Agentic Documentation/open-questions.md:34: - [ ] What each variant does.
Agentic Documentation/open-questions.md:45: - [ ] Bull warriors cannot be stunned (decided). Beyond that, does their magic resistance become a combat rule (less damage from the player's spells, resistance to roots such as Grasp), or stay lore only?

## CHR-03 — score 8/10 (weight 3)
Rule: **The arm is the weapon. No blade.** It is not physical: translucent, glowing dark magic, swirling spectral energy drifting off as wisps and particles, long clawed fingers. It still strikes, grabs and holds: that is how it casts, raises and reaps.
Reason: The arm is the only weapon and it casts and raises ("the cursed arm flares at its strongest"); no blade is given to the hero. Weak spot: it is never shown as translucent, wispy or clawed.
Entries: guard, mage, rogue, tank, blademaster, berserker
Sources:
Agentic Documentation/art-direction.md:50: The player fights without a blade. The right arm is not physical: it is pure dark magic, translucent and glowing **cyan-turquoise**, made of swirling spectral energy that drifts off as wisps and particles, with long clawed fingers. Although it is not flesh, it acts like a real arm: it can **strike, grab and hold things**, which is how it casts, raises and reaps.
Agentic Documentation/canon.md:98: - Weapon: a spectral dark-magic arm (no blade): non-physical, translucent, glowing, with wisps and clawed fingers, yet able to strike, grab and hold things; it must stand out in every animation
Agentic Documentation/GDD-full.md:393: - The player fights with no blade. The right arm is **not physical**: translucent, glowing dark magic, swirling spectral energy that drifts off as wisps and particles, with long clawed fingers.
Agentic Documentation/GDD-full.md:394: - It still acts like a real arm: it can **strike, grab and hold things**. That is how it casts, raises and reaps.

## CHR-04 — score 8/10 (weight 2)
Rule: **The arm is the star.** It must stand out in every animation (casting, raising, reaping, idle): every scene and description puts it in focus.
Reason: Every raise opens on the arm and every threat is framed against its cast. Weak spot: the same boilerplate "When the cursed arm flares at its strongest" is reused six times without ever showing the arm itself.
Entries: guard, mage, rogue, tank, blademaster, berserker
Sources:
Agentic Documentation/art-direction.md:56: It is the game's visual signature and **must stand out in every animation**: casting, raising, reaping and idle all need a distinctive effect on the arm.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.
Agentic Documentation/GDD-full.md:395: - It **must stand out in every animation**: casting, raising, reaping and idle.

## CHR-08 — score 8/10 (weight 2)
Rule: **Roster looks:** Guard: sword in the right hand, round shield on the left forearm. Tank: bull head and horns, heavy spiked grey plate, torn red cape and tabard, curved tower shield with a red dragon emblem, sword with glowing red veins, hooves. Blademaster: dark ornate plate, closed helm, white fur collar, tattered cloak, two-handed greatsword. Rogue: dual blades (sabres). Berserker: massive black bull-headed brute, huge horns, double-bladed axe, glowing red runes, bull skull at the belt, torn red loincloth, hooves. Mage: blue-and-white scaled dragon head and hands, navy and cream robe, staff with a blue crystal.
Reason: Guard, Tank, Blademaster, Rogue ("dual sabres") and Mage match their references. Weak spot: the Berserker's look is reduced to "horned corpse" and "hooves", with no axe, runes, skull or loincloth.
Entries: guard, tank, blademaster, rogue, mage, berserker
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

## PAL-02 — score 8/10 (weight 2)
Rule: **Living enemies are warm:** tabards and cloth burnt orange `#C8641E`, secondary cloth ivory `#E8DCC0`, armour warm steel `#9A9590`, leather tan `#8A5A34`, skin warm flesh `#C99A7A`. Orange goes on **cloth**, not on armour.
Reason: The Guard and Tank are correctly warm, with orange on cloth ("warm steel and tan leather under a burnt-orange tabard trimmed with ivory cloth"). Weak spots: the Blademaster's "dark ornate plate" is not warm steel, and the living Rogue and Berserker get no palette.
Entries: guard, tank, mage, blademaster, rogue, berserker
Sources:
Agentic Documentation/art-direction.md:66: | Enemies (living) | Hex | Summons (raised) | Hex |
Agentic Documentation/art-direction.md:67: | --- | --- | --- | --- |
Agentic Documentation/art-direction.md:68: | Tabards and cloth: burnt orange | `#C8641E` | Body and armour: slate grey | `#5E6670` |
Agentic Documentation/art-direction.md:69: | Secondary cloth: ivory | `#E8DCC0` | Cloth: ashen blue-grey | `#3E4650` |
Agentic Documentation/art-direction.md:70: | Armour: warm steel | `#9A9590` | Skin: corpse pale | `#A9B0B0` |
Agentic Documentation/art-direction.md:71: | Leather: tan | `#8A5A34` | Eyes, veins, cracks (emissive): the arm's cyan | `#3FE0D0` |
Agentic Documentation/art-direction.md:72: | Skin: warm flesh | `#C99A7A` | | |
Agentic Documentation/canon.md:188: - Enemy palette (warm): burnt orange #C8641E, ivory #E8DCC0, warm steel #9A9590, tan leather #8A5A34, warm skin #C99A7A

# The draft
```json
{
 "items": [
  {
   "id": "guard",
   "type": "Guard",
   "people": "Human",
   "enemy": "A human footman of Cel'ardor, sword in the right hand and round shield on the left forearm, in warm steel and tan leather under a burnt-orange tabard trimmed with ivory cloth. It trades steady blows and punishes a player who stands still to cast, because every cast is a commitment; its rank shows only on its health bar, never on its body. Every so often a Guard raises its shield and stands its ground, turning slowly to keep the shield between itself and the cursed arm's cyan glow.",
   "raised": "When the cursed arm flares at its strongest, to its own cello motif, and raises the corpse instead of reaping it, the Guard rises slowly in smoke swirling toward the sky and levitates for two seconds while its steel turns slate and ashen blue-grey, its skin corpse-pale, the arm's cyan wakes in its eyes and in the cracks of its armour, and its summon aura appears; then it drops to the ground and stands, keeping a light mist. It fights just as it did in life, sword in hand, shield raised now and then, turning slowly to face the threat; its rank aura, an Asset's purple or a General's deep red, now dominates its palette, while its grades stay hidden. Placed in a golden slot, it lends the player Guard, a brief damage reduction.",
   "example_name": "Konrad"
  },
  {
   "id": "mage",
   "type": "Mage",
   "people": "Dragonkin",
   "enemy": "A dragonkin caster, of the only people of Cel'ardor able to wield magic: blue-and-white scaled dragon head and hands, a navy-and-cream robe with burnt-orange geometric trims, a staff topped with a blue crystal. Mages hang back from the melee and pelt their biggest threat with arcane bolts; their rank shows only on their health bar, never on their body. Now and then a Mage stops to charge a long spell that deals massive damage and stuns whatever it hits, a stun that can break the cursed arm's cast.",
   "raised": "When the cursed arm flares at its strongest, to its own cello motif, and raises the corpse instead of reaping it, the Mage rises slowly in smoke swirling toward the sky and levitates for two seconds while its robe fades to ashen blue-grey, its scales to slate and corpse-pale, the arm's cyan wakes in its eyes and veins, and its summon aura appears; then it drops to the ground and stands, keeping a light mist. It still holds back and aims its arcane bolts at the biggest threat, still charges its long stunning spell; its rank aura, a Shadow's pale green or an Ace's black edged in silver, now dominates its palette, while its grades stay hidden. Whatever ability it grants from a golden slot is yet to be decided.",
   "example_name": "Leandros"
  },
  {
   "id": "rogue",
   "type": "Rogue",
   "people": "Human",
   "enemy": "A human skirmisher of Cel'ardor with dual sabres, faster and deadlier than a Guard but far easier to bring down, its rank shown only on its health bar, never on its body. A Rogue ignores the rank and file and goes straight for the player and the elites, the first to punish a player rooted while the cursed arm casts. After a one-second windup it dashes clean through the normal mobs in its way.",
   "raised": "When the cursed arm flares at its strongest, to its own cello motif, and raises the corpse instead of reaping it, the Rogue rises slowly in smoke swirling toward the sky and levitates for two seconds while its leathers turn ashen blue-grey, its skin corpse-pale, the arm's cyan wakes in its eyes and veins, and its summon aura appears; then it drops to the ground and stands, keeping a light mist. It strikes as it did in life: a one-second windup, then a dash through the normal mobs to reach the most valuable targets; its rank aura, an Ace's black edged in silver or an Asset's purple, now dominates its palette, while its grades stay hidden. Whatever ability it grants from a golden slot is yet to be decided.",
   "example_name": "Ingrid"
  },
  {
   "id": "tank",
   "type": "Tank",
   "people": "Bull warrior",
   "enemy": "A bull warrior, bull head and horns jutting through its helm, in heavy spiked plate of warm steel under a torn red cape and a burnt-orange tabard, a curved tower shield with a red dragon emblem on the left forearm, a sword with glowing red veins in the right hand, and cloven hooves: slow, very tough, and crushing against human flesh. Like all its kind it is strongly resistant to magic, a natural counter to mages, and it cannot be stunned; its rank shows only on its health bar, never on its body. It does not charge ahead; it holds the line and hits hard whatever comes within reach, a wall the cursed arm's spells struggle to break.",
   "raised": "When the cursed arm flares at its strongest, to its own cello motif, and raises the corpse instead of reaping it, the Tank rises slowly in smoke swirling toward the sky and levitates for two seconds while its spiked plates turn slate, its cape and tabard ashen blue-grey, its hide corpse-pale, the arm's cyan wakes in its eyes and in the cracks of its armour, and its summon aura appears; then it drops onto its hooves and stands, keeping a light mist. It still holds the line, slow and unbreakable, and still cannot be stunned; its rank aura, a General's deep red outlined in black or a Shadow's pale green, now dominates its palette, while its grades stay hidden. Placed in a golden slot, it lends the player Taunt, which forces every nearby enemy to focus the Tank, Rogues included, so the player can stand still and commit to a cast.",
   "example_name": "Bogdan"
  },
  {
   "id": "blademaster",
   "type": "Blademaster",
   "people": "Human",
   "enemy": "An elite human swordsman of Cel'ardor in dark ornate plate, closed helm, white fur collar and tattered cloak, wielding a two-handed greatsword: sturdy, hard-hitting and fairly fast. His gear grants him a sliver of magic, and he has trained that sliver to its full potential; his rank shows only on his health bar, never on his body. Every so often, after a visible windup, he parries: the blow is sent back and the attacker is stunned, the cursed arm's cast broken with it.",
   "raised": "When the cursed arm flares at its strongest, to its own cello motif, and raises his corpse instead of reaping it, the Blademaster rises slowly in smoke swirling toward the sky and levitates for two seconds while his dark plate dims to slate, his cloak to ashen blue-grey, his skin corpse-pale, the arm's cyan wakes behind his closed helm and in the cracks of his armour, and his summon aura appears; then he drops to the ground and stands, keeping a light mist. He fights as he did in life, heavy and quick, and still parries after the same telling windup, sending damage back and stunning the attacker; his rank aura, an Ace's black edged in silver or a General's deep red, now dominates his palette, while his grades stay hidden. Placed in a golden slot, he lends the player Parry, which sends an attack back at twice the damage.",
   "example_name": "Alessandro"
  },
  {
   "id": "berserker",
   "type": "Berserker",
   "people": "Bull warrior",
   "enemy": "A frenzied bull warrior who throws itself into melee and cannot be stunned. It leaps onto its target from a distance, then lashes out with a Whirlwind, a quick, brutal spin that hits everything around it. Like all bull warriors, it resists magic and is very dangerous to humans; its rank shows only on its health bar, and once it falls its horned corpse is the first the cursed arm weighs: raise or reap.",
   "raised": "When the cursed arm flares at its strongest, to its own cello motif, and raises the corpse instead of reaping it, the Berserker rises slowly in smoke swirling toward the sky and levitates for two seconds while its hide and gear drain to corpse-pale and ashen grey, the arm's cyan wakes in its eyes and veins, and its summon aura appears; then it drops onto its hooves and stands, keeping a light mist. It fights with the same frenzy, leaping onto a target, spinning its quick Whirlwind, impossible to stun; its rank aura, a General's deep red or an Asset's purple, now dominates its palette, while its grades stay hidden. Whatever ability it grants from a golden slot is yet to be decided.",
   "example_name": "Torvald"
  }
 ]
}
```

