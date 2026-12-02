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
## SPL-13 — score 4/10 (weight 2)
Rule: **Combat truths:** no dodge (answer a windup by stopping the cast and moving away); only stuns interrupt a cast, a hit pushes it back 1.5 s; fillers build Souls, spenders consume them; Spirit is spent only on Raise and revives.
Reason: The text says a cast locks you in, which contradicts the rule that a windup is answered by stopping the cast and moving away. It quotes this lock in three entries: "you cannot move until it is done" (rogue), "once you start a cast you cannot step out of his reach" (blademaster) and "a cast you have started will not let you move clear of it" (berserker).
Entries: rogue, blademaster, berserker
Sources:
Agentic Documentation/canon.md:29: - No dodge: enemy windups are answered by stopping a cast and moving away
Agentic Documentation/canon.md:31: - Taking a hit pushes the current cast back by 1.5 s; each hit pushes back again (no cap on pushbacks per cast); a cast can be pushed back down to 0 s remaining and no further; only stuns interrupt a cast; after a pushback the cast cannot be pushed back again for 0.5 s (hits taken meanwhile cost nothing), a new cast starts unlocked (designer, 2026-11-07)
Agentic Documentation/canon.md:41: - Fillers build Souls, spenders consume them
Agentic Documentation/canon.md:52: - Spirit: spent only on Raise and revives; revive cost = 60% of that soldier's raise cost, rounded down (revivePercent on the economy/spirit doc)
Agentic Documentation/canon.md:53: - Raise cost: Shadow 50, Asset 75, Ace 110, General 150; +10 per S grade, -10 per B grade (so 20 to 180); numbers on the Rank Odds board, economy/spirit doc; no other spell costs Spirit

## CHR-04 — score 6/10 (weight 2)
Rule: **The arm is the star.** It must stand out in every animation (casting, raising, reaping, idle): every scene and description puts it in focus.
Reason: The arm appears in every entry only as a tag ("your cursed arm decides his fate", "the widget your cursed arm opens"), with no visual effect putting it in focus. The soldiers take the spotlight.
Entries: guard, rogue, mage, tank, blademaster, berserker
Sources:
Agentic Documentation/art-direction.md:56: It is the game's visual signature and **must stand out in every animation**: casting, raising, reaping and idle all need a distinctive effect on the arm.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.
Agentic Documentation/GDD-full.md:395: - It **must stand out in every animation**: casting, raising, reaping and idle.

## CHR-09 — score 8/10 (weight 2)
Rule: **Roster behaviour:** Guard sometimes raises its shield; Mage casts arcane bolts and a long charged spell that stuns; Rogue 1 s windup then dashes through normal mobs; Tank slow, armoured, very tough; Blademaster parries with a visible windup, sends damage back and stuns; Berserker leaps onto its target and spins a quick Whirlwind. Enemies and soldiers share the roster: a creature fights the same way once raised.
Reason: Behaviours match and carry over once raised. Weak spot: the Guard entry invents a flank opening ("his flank is open to anyone fast enough to reach it") that no rule supports.
Entries: guard, mage, rogue, tank, blademaster, berserker
Sources:
Agentic Documentation/GDD-full.md:240: **Enemies and soldiers share the same roster and the same behaviour:** a creature you fought plays the same way once raised.
Agentic Documentation/GDD-full.md:241: 
Agentic Documentation/GDD-full.md:242: | Type | Description | Behaviour | Targeting | Ability given to the player |
Agentic Documentation/GDD-full.md:243: | --- | --- | --- | --- | --- |
Agentic Documentation/GDD-full.md:244: | Guard | Sword-and-shield footman | Sometimes raises its shield: stands still and turns slowly | None | **Guard:** damage reduction for 1.5 s |
Agentic Documentation/GDD-full.md:245: | Mage | Ranged caster | Arcane bolts; occasionally a long charged spell for massive damage that **stuns** | Its biggest threat | To define |
Agentic Documentation/GDD-full.md:246: | Rogue | Dual blades; fast, high damage, squishier than Guards | 1 s windup, then dashes through normal mobs | The player and elites first | To define |
Agentic Documentation/GDD-full.md:247: | Tank | Bull warrior: armoured, slow, hits hard, very tough, cannot be stunned | Holds the line | None | **Taunt:** all nearby enemies focus the Tank, Rogues included |
Agentic Documentation/GDD-full.md:248: | Blademaster | Two-handed elite class: sturdy, hard-hitting, fairly fast | Occasionally parries, with a visible windup, sending damage back and **stunning** | None | **Parry:** sends an attack back at 2x damage |
Agentic Documentation/GDD-full.md:249: | Berserker | Bull warrior: frenzied melee fighter, cannot be stunned | **Leaps** onto its target; **Whirlwind**, a quick, simple AoE around itself, like the WoW Warrior's Whirlwind (not the long channelled version) | To define | To define |
Agentic Documentation/canon.md:122: - Guard: sword and shield footman; sometimes shields up (stands, turns slowly). Combat block v1 (provisional, designer 2026-11-07): 500 HP, sword 40 damage every 2.5 s (was 2 s), reach 2 m, notices the player at 20 m, the player's walking speed; the corpse stays after death. Player ability: Guard, damage reduction for 1.5 s Look (designer, 2026-11-11, W2-ANIM-01/02): Meshy model rigged by AccuRIG, sword in the right hand, round shield on the left forearm (boss out), Mixamo sword-and-shield idle and two slashes timed so the blade lands with the damage. Spacing (designer, 2026-11-11, W2-GP-33): mobs attacking the same target take free places in a circle around it, with a light push between mobs too close; beyond the free places the extra mobs press in and may overlap a little. Deaths (designer, 2026-11-11, W2-ANIM-03): seven Mixamo deaths, one at random; the body ends where the animation lays it
Agentic Documentation/canon.md:123: - Mage: ranged arcane bolts; occasional long charged spell for massive damage that stuns; focuses its biggest threat. Player ability: TBD
Agentic Documentation/canon.md:124: - Rogue: dual blades, fast, high damage, squishier than Guards; focuses player and elites; 1 s windup then dash through normal mobs. Player ability: TBD. Look (designer, 2026-11-12, W2-ANIM-04): Meshy model with clean fingers ("Shadowbound Ranger") rigged by AccuRIG, on its own skeleton, posed from Manny; not an enemy in the level yet
Agentic Documentation/canon.md:125: - Tank (bull warrior, cannot be stunned): armoured, slow, hits hard, very tough. Player ability: Taunt (all nearby enemies focus the Tank, Rogues included). Look (designer, 2026-11-12, W2-ANIM-05/06): Meshy model rigged by AccuRIG (2.50 m), neck and head kept in its own forward-leaning pose (not aligned to Manny's upright neck); sword in the right hand, curved tower shield on the left forearm; own Mixamo sword-and-shield idle, run and slash re-exported with Character Arm-Space 90 for its build. Numbers: a copy of the Guard's for now (DA_Enemy_Tank, placeholder)
Agentic Documentation/canon.md:126: - Blademaster: two-handed, sturdy, hits hard, fairly fast; occasional parry with a visible windup, sends damage back and stuns. Player ability: Parry (sends an attack back at 2x damage). Look (designer, 2026-11-12, W2-ANIM-07): Meshy model rigged by AccuRIG (2.00 m), on its own skeleton, posed from Manny; greatsword held two-handed (blade up), Mixamo great-sword idle, run and slash. Charge attack (designer, 2026-11-12): running in, he launches the Mixamo "High Spin Attack" when the gap left (capsule edge to edge) is between the distance the clip carries him by its hit (2.26 m) and that distance plus his reach, so the blade lands in reach; the clip plays in place and the game moves him along its measured travel. Numbers: a copy of the Guard's for now (DA_Enemy_Blademaster, placeholder)
Agentic Documentation/canon.md:127: - Idle break (designer, 2026-11-12): a unit with an idle-break clip (the Blademaster first) plays it after a random 10 to 20 s with nothing happening to it, enemy or soldier (no target, standing still, no swing); anything happening restarts the count and stops the clip
Agentic Documentation/canon.md:128: - Berserker (bull warrior, cannot be stunned): leaps onto its target; Whirlwind, a quick simple AoE around itself (not a long channel). Targeting: fights melee soldiers first, the strongest first (designer, 2026-10-29); leap range and Whirlwind details TBD. Player ability: TBD

## PAL-02 — score 8/10 (weight 2)
Rule: **Living enemies are warm:** tabards and cloth burnt orange `#C8641E`, secondary cloth ivory `#E8DCC0`, armour warm steel `#9A9590`, leather tan `#8A5A34`, skin warm flesh `#C99A7A`. Orange goes on **cloth**, not on armour.
Reason: The Guard follows the warm palette exactly ("warm steel and tan leather under burnt-orange and ivory cloth"), with orange on cloth. Weak spot: the other living enemies get only their reference colours, and the Mage's warmth appears only after death as "his warm colours are drained".
Entries: guard, mage
Sources:
Agentic Documentation/art-direction.md:66: | Enemies (living) | Hex | Summons (raised) | Hex |
Agentic Documentation/art-direction.md:67: | --- | --- | --- | --- |
Agentic Documentation/art-direction.md:68: | Tabards and cloth: burnt orange | `#C8641E` | Body and armour: slate grey | `#5E6670` |
Agentic Documentation/art-direction.md:69: | Secondary cloth: ivory | `#E8DCC0` | Cloth: ashen blue-grey | `#3E4650` |
Agentic Documentation/art-direction.md:70: | Armour: warm steel | `#9A9590` | Skin: corpse pale | `#A9B0B0` |
Agentic Documentation/art-direction.md:71: | Leather: tan | `#8A5A34` | Eyes, veins, cracks (emissive): the arm's cyan | `#3FE0D0` |
Agentic Documentation/art-direction.md:72: | Skin: warm flesh | `#C99A7A` | | |
Agentic Documentation/canon.md:188: - Enemy palette (warm): burnt orange #C8641E, ivory #E8DCC0, warm steel #9A9590, tan leather #8A5A34, warm skin #C99A7A

## TON-02 — score 8/10 (weight 2)
Rule: **The pillars carry the text:** every corpse is a decision; skill-based casting (a cast is a commitment); the hunt for the perfect soldier; the arm is the star.
Reason: Three pillars come through: the corpse decision, casting as a commitment, and the hunt for unique soldiers. Weak spot: the arm-is-the-star pillar is only a passing tag.
Entries: guard, mage, tank
Sources:
Agentic Documentation/GDD-full.md:66: ### Pillars
Agentic Documentation/GDD-full.md:67: 
Agentic Documentation/GDD-full.md:68: - **Every corpse is a decision.** Raise or Reap, and which soldiers are worth keeping.
Agentic Documentation/GDD-full.md:69: - **Skill-based casting.** Abilities are aimed by the player; casting is a commitment, because you cannot move while casting.
Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.

# The draft
```json
{
 "items": [
  {
   "id": "guard",
   "type": "Guard",
   "people": "Human",
   "enemy": "A human footman with a sword in the right hand and a round shield on the left forearm, in warm steel and tan leather under burnt-orange and ivory cloth; even an Ace shows his rank only on his health bar, never on his body. From time to time he raises his shield and plants his feet, turning only slowly to follow you, so his flank is open to anyone fast enough to reach it. You cannot move while you cast, so every spell you aim at him is a commitment.",
   "raised": "When he falls, your cursed arm decides his fate: aim at his corpse and its widget shows his name, his rank and the stat grades hidden in him, a mix no other Guard shares, then Raise him or Reap him to fuel your spells. Raised, the Guard is grey slate and corpse-pale skin, cyan light leaking through the gaps of his armour, his rank aura dominating that palette, and he fights as he did in life, sometimes lifting his shield to stand still behind it. Placed in a golden slot, he lends you Guard, a short moment of damage reduction.",
   "example_name": "Konrad"
  },
  {
   "id": "mage",
   "type": "Mage",
   "people": "Dragonkin",
   "enemy": "A dragonkin caster, one of the born wielders of magic, with a blue-and-white scaled dragon head and hands, a navy and cream robe and a staff topped with a blue crystal; he keeps his distance and fires arcane bolts. Now and then he begins a long charged spell that hits for massive damage and stuns whatever it strikes, and since you cannot move while casting, trading casts with him is a commitment. He always turns his magic on whoever he sees as the biggest threat.",
   "raised": "Aim your cursed arm at his corpse and its widget shows his name, his rank and the stat grades he hid in life, which make him unlike any other Mage; then Raise him or Reap him to fuel your spells. Raised, the Mage keeps casting, but his warm colours are drained to ashen blue-grey and his magic burns with the same cyan as your arm, under a rank aura that dominates his palette. He still throws arcane bolts from the back line and still charges his long stunning spell, now aimed at your enemies' biggest threat.",
   "example_name": "Corvin"
  },
  {
   "id": "rogue",
   "type": "Rogue",
   "people": "Human",
   "enemy": "A human fighter with two sabres, fast and deadly but less sturdy than a Guard, who skips the common soldiers and goes after you and the elites first. After a one-second windup, she dashes straight through the ranks to reach her target. Start a cast as she winds up and you cannot move until it is done.",
   "raised": "Over her corpse, the widget your cursed arm opens shows her name, her rank and the stat grades hidden in her, hers alone, and you choose to Raise her or Reap her to fuel your spells. Raised, the Rogue is a slim figure of slate and corpse-pale skin, cyan light running along her twin sabres, her rank aura dominating that palette. She fights as she always did: a brief windup, then a dash through the crowd to strike the most valuable targets she can reach.",
   "example_name": "Ximena"
  },
  {
   "id": "tank",
   "type": "Tank",
   "people": "Bull warrior",
   "enemy": "A bull warrior, bull head and horns rising through his helm, in heavy spiked grey plate with a torn red cape and tabard, a curved tower shield bearing a red dragon emblem and a sword with glowing red veins, standing on hooves. Slow and enormously tough, he is a crushing threat to any human in reach; his race resists magic strongly, and nothing can stun him. He holds the line, and every cast you aim at him keeps you standing still in front of it.",
   "raised": "His corpse is a decision: once its widget has shown his name, his rank and the stat grades hidden in him, a mix no other Tank shares, your cursed arm can Raise him or Reap him to fuel your spells. Raised, the Tank is a wall of grey slate and dead pale hide, cyan light glowing at the joints of his armour, his rank aura dominating that palette, holding the line for you just as he held it against you. Placed in a golden slot, he lends you Taunt: every enemy nearby, Rogues included, turns on him.",
   "example_name": "Bjorn"
  },
  {
   "id": "blademaster",
   "type": "Blademaster",
   "people": "Human",
   "enemy": "An elite human swordsman in dark ornate plate, closed helm, white fur collar and tattered cloak, with a two-handed greatsword: sturdy, hard-hitting and quicker than he looks. His gear gives him a little magic, and he has trained it to its full potential; even a General shows his rank only on his health bar. After a visible windup he parries, sending the damage back and stunning the attacker, and once you start a cast you cannot step out of his reach.",
   "raised": "Aim your cursed arm at his corpse and its widget shows his name, his rank and the stat grades he hid in life, which make him unlike any other Blademaster; then Raise him or Reap him to fuel your spells. Raised, the Blademaster is slate and corpse-pale, his greatsword edged with cyan, his rank aura dominating that palette, and he keeps the discipline that made him dangerous, including the visible windup before each parry. Placed in a golden slot, he lends you Parry, which sends an attack back at twice its damage.",
   "example_name": "Lorenzo"
  },
  {
   "id": "berserker",
   "type": "Berserker",
   "people": "Bull warrior",
   "enemy": "A bull warrior driven by frenzy, a massive black bull-headed brute with huge horns, glowing red runes, a bull skull at the belt, a torn red loincloth and hooves, swinging a double-bladed axe; he is resistant to magic and impossible to stun. He leaps onto his target, then spins into Whirlwind, a quick, brutal sweep that cuts everything around him, and a cast you have started will not let you move clear of it. Against humans he is pure devastation.",
   "raised": "Fallen, he is a decision for your cursed arm: his corpse widget shows his name, his rank and the stat grades hidden in him, a mix no other Berserker shares, and you Raise him or Reap him to fuel your spells. Raised, the Berserker keeps his fury but loses his colour: grey hide, slate armour, cyan light pulsing through him, his rank aura dominating it all. He still leaps into the thick of the fight and still spins his short Whirlwind, now tearing through your enemies' ranks.",
   "example_name": "Ragnar"
  }
 ]
}
```

