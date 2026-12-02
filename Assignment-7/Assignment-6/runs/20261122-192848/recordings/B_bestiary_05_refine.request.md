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

# Note from the loop
Your last version scored 90.0, lower than the best (93.6), and was dropped. Rules it made worse: PAL-03 9->8, PAL-04 9->8, PAL-07 10->9, CHR-04 9->8, CHR-07 10->9, NAM-02 10->9, NAM-03 10->0, NAM-04 10->9, TON-02 10->9, TON-03 9->8. Start again from this best version.

# Flagged rules
## CHR-08 — score 6/10 (weight 2)
Rule: **Roster looks:** Guard: sword in the right hand, round shield on the left forearm. Tank: bull head and horns, heavy spiked grey plate, torn red cape and tabard, curved tower shield with a red dragon emblem, sword with glowing red veins, hooves. Blademaster: dark ornate plate, closed helm, white fur collar, tattered cloak, two-handed greatsword. Rogue: dual blades (sabres). Berserker: massive black bull-headed brute, huge horns, double-bladed axe, glowing red runes, bull skull at the belt, torn red loincloth, hooves. Mage: blue-and-white scaled dragon head and hands, navy and cream robe, staff with a blue crystal.
Reason: The Guard, Tank, Blademaster, Rogue and Berserker match their references. The Mage's 'warm-toned scaled dragon head and hands, a burnt-orange and ivory robe' contradicts the blue-and-white scales and navy and cream robe.
Entries: mage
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

## CHR-03 — score 7/10 (weight 3)
Rule: **The arm is the weapon. No blade.** It is not physical: translucent, glowing dark magic, swirling spectral energy drifting off as wisps and particles, long clawed fingers. It still strikes, grabs and holds: that is how it casts, raises and reaps.
Reason: The arm is the only weapon ('the arm Raises him or Reaps him', 'every spell your cursed arm aims'), with no blade. But 'its cyan veins flare' gives it veins like flesh instead of translucent spectral energy with wisps and clawed fingers.
Entries: guard, mage, tank, blademaster
Sources:
Agentic Documentation/art-direction.md:50: The player fights without a blade. The right arm is not physical: it is pure dark magic, translucent and glowing **cyan-turquoise**, made of swirling spectral energy that drifts off as wisps and particles, with long clawed fingers. Although it is not flesh, it acts like a real arm: it can **strike, grab and hold things**, which is how it casts, raises and reaps.
Agentic Documentation/canon.md:98: - Weapon: a spectral dark-magic arm (no blade): non-physical, translucent, glowing, with wisps and clawed fingers, yet able to strike, grab and hold things; it must stand out in every animation
Agentic Documentation/GDD-full.md:393: - The player fights with no blade. The right arm is **not physical**: translucent, glowing dark magic, swirling spectral energy that drifts off as wisps and particles, with long clawed fingers.
Agentic Documentation/GDD-full.md:394: - It still acts like a real arm: it can **strike, grab and hold things**. That is how it casts, raises and reaps.

## PAL-02 — score 7/10 (weight 2)
Rule: **Living enemies are warm:** tabards and cloth burnt orange `#C8641E`, secondary cloth ivory `#E8DCC0`, armour warm steel `#9A9590`, leather tan `#8A5A34`, skin warm flesh `#C99A7A`. Orange goes on **cloth**, not on armour.
Reason: The Guard ('warm steel and tan leather under burnt-orange and ivory cloth') and the Mage's 'burnt-orange and ivory robe' apply the warm palette with orange on cloth. The Tank's 'heavy spiked grey plate' and 'torn red cape and tabard' and the Berserker's 'torn red loincloth' use grey and red rather than warm steel and burnt orange.
Entries: guard, mage, tank, berserker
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
   "enemy": "A human footman with a sword in the right hand and a round shield on the left forearm, in warm steel and tan leather under burnt-orange and ivory cloth; even an Ace shows his rank only on his health bar, never on his body. From time to time he raises his shield and plants his feet, turning only slowly to follow you. You cannot move while you cast, so every spell your cursed arm aims at him is a commitment.",
   "raised": "When he falls, your cursed arm decides his fate: its cyan veins flare as you aim it at his corpse, and the widget it opens shows his name, his rank and the stat grades hidden in him, a mix no other Guard shares; then the arm Raises him or Reaps him to fuel your spells. Raised, the Guard is grey slate and corpse-pale skin, cyan light leaking through the gaps of his armour, his rank aura dominating that palette, and he fights as he did in life, sometimes lifting his shield to stand still behind it. Placed in a golden slot, he lends you Guard, a short moment of damage reduction.",
   "example_name": "Konrad"
  },
  {
   "id": "mage",
   "type": "Mage",
   "people": "Dragonkin",
   "enemy": "A dragonkin caster, one of the born wielders of magic, with a warm-toned scaled dragon head and hands, a burnt-orange and ivory robe and a staff topped with a blue crystal; he keeps his distance and fires arcane bolts. Now and then he begins a long charged spell that hits for massive damage and stuns whatever it strikes, and since you cannot move while casting, trading casts with him is a commitment. He always turns his magic on whoever he sees as the biggest threat.",
   "raised": "Aim your cursed arm at his corpse and its cyan veins flare as its widget shows his name, his rank and the stat grades he hid in life, which make him unlike any other Mage; then the arm Raises him or Reaps him to fuel your spells. Raised, the Mage keeps casting, but his warm colours are drained to ashen blue-grey and his magic burns with the same cyan as your arm, under a rank aura that dominates his palette. He still throws arcane bolts from the back line and still charges his long stunning spell, now aimed at your enemies' biggest threat.",
   "example_name": "Corvin"
  },
  {
   "id": "rogue",
   "type": "Rogue",
   "people": "Human",
   "enemy": "A human fighter with two sabres, fast and deadly but less sturdy than a Guard, who skips the common soldiers and goes after you and the elites first. After a one-second windup, she dashes straight through the ranks to reach her target. There is no dodge: if you are casting when she winds up, stop the cast and move away.",
   "raised": "Over her corpse, your cursed arm flares with cyan light and opens a widget that shows her name, her rank and the stat grades hidden in her, hers alone, and with that glowing arm you choose to Raise her or Reap her to fuel your spells. Raised, the Rogue is a slim figure of slate and corpse-pale skin, cyan light running along her twin sabres, her rank aura dominating that palette. She fights as she always did: a brief windup, then a dash through the crowd to strike the most valuable targets she can reach.",
   "example_name": "Ximena"
  },
  {
   "id": "tank",
   "type": "Tank",
   "people": "Bull warrior",
   "enemy": "A bull warrior, bull head and horns rising through his helm, in heavy spiked grey plate with a torn red cape and tabard, a curved tower shield bearing a red dragon emblem and a sword with glowing red veins, standing on hooves. Slow and enormously tough, he is a crushing threat to any human in reach; his race resists magic strongly, and nothing can stun him. He holds the line, and every cast your cursed arm aims at him keeps you standing still in front of it.",
   "raised": "His corpse is a decision held in your cursed arm: its cyan veins flare as its widget shows his name, his rank and the stat grades hidden in him, a mix no other Tank shares, and the arm Raises him or Reaps him to fuel your spells. Raised, the Tank is a wall of grey slate and dead pale hide, cyan light glowing at the joints of his armour, his rank aura dominating that palette, holding the line for you just as he held it against you. Placed in a golden slot, he lends you Taunt: every enemy nearby, Rogues included, turns on him.",
   "example_name": "Bjorn"
  },
  {
   "id": "blademaster",
   "type": "Blademaster",
   "people": "Human",
   "enemy": "An elite human swordsman in dark ornate plate, closed helm, white fur collar and tattered cloak, with a two-handed greatsword: sturdy, hard-hitting and quicker than he looks. His gear gives him a little magic, and he has trained it to its full potential; even a General shows his rank only on his health bar. After a visible windup he parries, sending the damage back and stunning the attacker; when you see that windup, stop your cast and move away.",
   "raised": "Aim your cursed arm at his corpse and its cyan veins flare as its widget shows his name, his rank and the stat grades he hid in life, which make him unlike any other Blademaster; then the arm Raises him or Reaps him to fuel your spells. Raised, the Blademaster is slate and corpse-pale, his greatsword edged with cyan, his rank aura dominating that palette, and he keeps the discipline that made him dangerous, including the visible windup before each parry. Placed in a golden slot, he lends you Parry, which sends an attack back at twice its damage.",
   "example_name": "Lorenzo"
  },
  {
   "id": "berserker",
   "type": "Berserker",
   "people": "Bull warrior",
   "enemy": "A bull warrior driven by frenzy, a massive black bull-headed brute with huge horns, glowing red runes, a bull skull at the belt, a torn red loincloth and hooves, swinging a double-bladed axe; he is resistant to magic and impossible to stun. He leaps onto his target, then spins into Whirlwind, a quick, brutal sweep that cuts everything around him; answer it by stopping your cast and moving clear. Against humans he is pure devastation.",
   "raised": "Fallen, he is a decision for your cursed arm: its cyan light flares as his corpse widget shows his name, his rank and the stat grades hidden in him, a mix no other Berserker shares, and with that arm you Raise him or Reap him to fuel your spells. Raised, the Berserker keeps his fury but loses his colour: grey hide, slate armour, cyan light pulsing through him, his rank aura dominating it all. He still leaps into the thick of the fight and still spins his short Whirlwind, now tearing through your enemies' ranks.",
   "example_name": "Ragnar"
  }
 ]
}
```

