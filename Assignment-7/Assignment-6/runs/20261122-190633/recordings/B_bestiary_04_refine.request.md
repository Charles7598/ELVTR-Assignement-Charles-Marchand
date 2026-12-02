# Request: B_bestiary_04_refine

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
Your last version scored 91.0, lower than the best (92.2), and was dropped. Rules it made worse: PAL-07 9->8, CHR-03 10->9, CHR-04 9->8, CHR-08 10->4, SET-04 9->6, SET-07 9->8, SPL-06 9->8, NAM-02 9->8, NAM-04 10->6. Start again from this best version.

# Flagged rules
## CHR-10 — score 0/10 (weight 2)
Rule: **Names of mobs and soldiers** come from the list of 200 European first names. Any personal name given to a mob or soldier must be in `AD/data/mob-names.csv`.
Reason: names not in data/mob-names.csv: guard: "Pierre"; mage: "Dimitri"; tank: "Sven"; berserker: "Olaf"
Entries: berserker, guard, mage, tank
Sources:
Agentic Documentation/canon.md:138: - Every mob gets a random name from a list of 200 European first names (data/mob-names.csv)
Agentic Documentation/GDD-full.md:259: - Every mob gets a **random name** (the player can rename soldiers at the base) from a list of **200 European first names** ([data/mob-names.csv](data/mob-names.csv)), from French, German, Italian, Spanish, Portuguese, English, Nordic, Slavic, Celtic, Dutch, Greek, Hungarian, Baltic and Latin traditions.

## PAL-02 — score 7/10 (weight 2)
Rule: **Living enemies are warm:** tabards and cloth burnt orange `#C8641E`, secondary cloth ivory `#E8DCC0`, armour warm steel `#9A9590`, leather tan `#8A5A34`, skin warm flesh `#C99A7A`. Orange goes on **cloth**, not on armour.
Reason: Guard ("warm steel and burnt-orange cloth over tan leather") and Rogue ("tan leather and burnt-orange wraps") use the warm palette with orange on cloth. Tank, Mage, Blademaster and Berserker are described only in their reference colours ("spiked grey plate", "navy and cream robes", "dark ornate plate", "black"), with no warm-palette cue.
Entries: tank, mage, blademaster, berserker
Sources:
Agentic Documentation/art-direction.md:66: | Enemies (living) | Hex | Summons (raised) | Hex |
Agentic Documentation/art-direction.md:67: | --- | --- | --- | --- |
Agentic Documentation/art-direction.md:68: | Tabards and cloth: burnt orange | `#C8641E` | Body and armour: slate grey | `#5E6670` |
Agentic Documentation/art-direction.md:69: | Secondary cloth: ivory | `#E8DCC0` | Cloth: ashen blue-grey | `#3E4650` |
Agentic Documentation/art-direction.md:70: | Armour: warm steel | `#9A9590` | Skin: corpse pale | `#A9B0B0` |
Agentic Documentation/art-direction.md:71: | Leather: tan | `#8A5A34` | Eyes, veins, cracks (emissive): the arm's cyan | `#3FE0D0` |
Agentic Documentation/art-direction.md:72: | Skin: warm flesh | `#C99A7A` | | |
Agentic Documentation/canon.md:188: - Enemy palette (warm): burnt orange #C8641E, ivory #E8DCC0, warm steel #9A9590, tan leather #8A5A34, warm skin #C99A7A

## TON-03 — score 8/10 (weight 3)
Rule: **Specificity (the stranger test).** A stranger must be able to tell this is Dark Touch: the text uses at least 3 anchors only this game has (a spell name, Cel'ardor, a rank name, Spirit/Souls, the cyan arm, a roster people or type). The judged half: would the text still fit another dark-fantasy game if the anchors were removed?
Reason: auto: every entry has at least 3 anchors only Dark Touch has | judged: There are many anchors (Raise/Reap, cyan arm, dragonkin, bull warriors, Taunt, Parry), so the text is clearly Dark Touch. The raised paragraphs are near-identical boilerplate across all six entries, which weakens their specificity.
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

## SPL-13 — score 8/10 (weight 2)
Rule: **Combat truths:** no dodge (answer a windup by stopping the cast and moving away); only stuns interrupt a cast, a hit pushes it back 1.5 s; fillers build Souls, spenders consume them; Spirit is spent only on Raise and revives.
Reason: Casting as a commitment ("plant his feet") and the parry stun as a cast trap are both correct. The Tank's "can never be stunned, so the player must plant his feet" is a non sequitur, and the Mage's "stand and answer... before the charge lands" skips the stop-and-move answer to a windup.
Entries: tank, mage
Sources:
Agentic Documentation/canon.md:29: - No dodge: enemy windups are answered by stopping a cast and moving away
Agentic Documentation/canon.md:31: - Taking a hit pushes the current cast back by 1.5 s; each hit pushes back again (no cap on pushbacks per cast); a cast can be pushed back down to 0 s remaining and no further; only stuns interrupt a cast; after a pushback the cast cannot be pushed back again for 0.5 s (hits taken meanwhile cost nothing), a new cast starts unlocked (designer, 2026-11-07)
Agentic Documentation/canon.md:41: - Fillers build Souls, spenders consume them
Agentic Documentation/canon.md:52: - Spirit: spent only on Raise and revives; revive cost = 60% of that soldier's raise cost, rounded down (revivePercent on the economy/spirit doc)
Agentic Documentation/canon.md:53: - Raise cost: Shadow 50, Asset 75, Ace 110, General 150; +10 per S grade, -10 per B grade (so 20 to 180); numbers on the Rank Odds board, economy/spirit doc; no other spell costs Spirit

# The draft
```json
{
 "items": [
  {
   "id": "guard",
   "type": "Guard",
   "people": "Human",
   "enemy": "The Guard is the human footman of the enemy army, with a sword in his right hand and a round shield on his left forearm, in warm steel and burnt-orange cloth over tan leather. He trades blows steadily and sometimes raises his shield, standing still and turning only slowly behind it, which makes him easy to flank for a player who plants his feet and aims the arm's glowing cyan spells past the shield, each cast a commitment.",
   "raised": "Every fallen Guard is a decision: Raise him or Reap him to fuel your spells. If you Raise him, the arm's translucent clawed fingers, trailing cyan wisps, grab his corpse, and to the arm's own cello motif the body rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes to slate armour, ashen blue-grey cloth, corpse-pale skin and cyan eyes and veins, and the summon aura appears, all dominated by the strong colour of his rank aura; then he drops and stands as a soldier, keeping a light mist, while his hidden stat grades decide if he is worth keeping. He fights exactly as he did in life, shield raised at times, slow to turn, and in a golden slot he lends the arm his Guard, damage reduction for 1.5 s, drawn from the arm in its cyan-turquoise.",
   "example_name": "Pierre"
  },
  {
   "id": "mage",
   "type": "Mage",
   "people": "Dragonkin",
   "enemy": "Mages are dragonkin, the only people who can wield magic, with blue-and-white scaled dragon heads and hands, navy and cream robes, and a staff topped with a blue crystal. They keep their distance, fire arcane bolts at whoever threatens them most, and sometimes charge a long spell that deals massive damage and stuns, so the player must stand and answer with the arm, aiming its glowing cyan spells through the crosshair before the charge lands.",
   "raised": "Every fallen Mage is a decision: Raise it or Reap it to fuel your spells. If you Raise it, the arm's translucent clawed fingers, trailing cyan wisps, grab its corpse, and to the arm's own cello motif the body rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes to slate and ashen blue-grey with corpse-pale scales and cyan eyes and veins, and the summon aura appears, all dominated by the strong colour of its rank aura; then it drops and stands as a soldier, keeping a light mist, while its hidden stat grades decide if it is worth keeping. Death has not changed how it fights: it still picks out the biggest threat, rains arcane bolts on it, and charges its stunning spell, now aimed at the player's foes.",
   "example_name": "Dimitri"
  },
  {
   "id": "rogue",
   "type": "Rogue",
   "people": "Human",
   "enemy": "Rogues are humans who fight with two sabres, lighter and squishier than Guards but faster and far more dangerous, in tan leather and burnt-orange wraps. After a one-second windup they dash straight through the normal mobs in their way, going for the player and elites first, often before the player can finish a cast with the arm.",
   "raised": "Every fallen Rogue is a decision: Raise it or Reap it to fuel your spells. If you Raise it, the arm's translucent clawed fingers, trailing cyan wisps, grab its corpse, and to the arm's own cello motif the body rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes to slate body and armour, ashen blue-grey cloth, corpse-pale skin and cyan eyes and veins, and the summon aura appears, all dominated by the strong colour of its rank aura; then it drops and stands as a soldier, keeping a light mist, while its hidden stat grades decide if it is worth keeping. It keeps its speed, its one-second windup and its dash through the ranks, and still hunts the most valuable targets first.",
   "example_name": "Matteo"
  },
  {
   "id": "tank",
   "type": "Tank",
   "people": "Bull warrior",
   "enemy": "Tanks are bull warriors, a race strongly resistant to magic, whose sheer strength is deadly to humans. Bull-headed and horned, on cloven hooves, they wear heavy spiked grey plate with a torn red cape and tabard, carry a curved tower shield with a red dragon emblem and a sword with glowing red veins, and move slow and very tough, hitting hard while holding the line. They can never be stunned, so the player must plant his feet and keep the arm's glowing cyan spells aimed at them, cast after committed cast.",
   "raised": "Every fallen Tank is a decision: Raise it or Reap it to fuel your spells. If you Raise it, the arm's translucent clawed fingers, trailing cyan wisps, grab its corpse, and to the arm's own cello motif the body rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes to slate plate, ashen blue-grey cloth, corpse-pale hide and cyan eyes and veins, and the summon aura appears, all dominated by the strong colour of its rank aura; then it drops and stands as a soldier, keeping a light mist, while its hidden stat grades decide if it is worth keeping. It holds the line for the player just as it held it against him, slow, tough and unstunnable, and in a golden slot it lends the arm its Taunt, cast from the arm in its cyan-turquoise: every nearby enemy, Rogues included, turns on it.",
   "example_name": "Sven"
  },
  {
   "id": "blademaster",
   "type": "Blademaster",
   "people": "Human",
   "enemy": "The Blademaster is an elite human swordsman in dark ornate plate and a closed helm, with a white fur collar, a tattered cloak and a long two-handed greatsword, sturdy, hard-hitting and fairly fast. His gear grants him a little magic, and he has trained it to its full potential. With a visible windup he sometimes parries, sending the damage back and stunning his attacker, a trap for any cast the player commits the arm to at the wrong moment.",
   "raised": "Every fallen Blademaster is a decision: Raise him or Reap him to fuel your spells. If you Raise him, the arm's translucent clawed fingers, trailing cyan wisps, grab his corpse, and to the arm's own cello motif the body rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes to slate armour, ashen blue-grey cloth and cyan eyes and veins, and the summon aura appears, all dominated by the strong colour of his rank aura; then he drops and stands as a soldier, keeping a light mist, while his hidden stat grades decide if he is worth keeping. His fighting is unchanged, heavy quick strikes and the same telegraphed parry, and in a golden slot he lends the arm his Parry, drawn from the arm in its cyan-turquoise, which sends an attack back at 2x damage.",
   "example_name": "Friedrich"
  },
  {
   "id": "berserker",
   "type": "Berserker",
   "people": "Bull warrior",
   "enemy": "Berserkers are bull warriors gone into frenzy: massive black bull-headed brutes with huge horns, glowing red runes, a bull skull at the belt, a torn red loincloth, cloven hooves and a double-bladed axe. Resistant to magic, impossible to stun and brutally strong against humans, they can infuse their gear or bodies with magic but never cast spells. They leap onto their target and tear into the crowd with Whirlwind, a quick spin that strikes everything around them, often before the player can finish a cast with the arm.",
   "raised": "Every fallen Berserker is a decision: Raise it or Reap it to fuel your spells. If you Raise it, the arm's translucent clawed fingers, trailing cyan wisps, grab its corpse, and to the arm's own cello motif the body rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes to corpse-pale hide, slate gear, ashen blue-grey cloth and cyan eyes and veins, and the summon aura appears, all dominated by the strong colour of its rank aura; then it drops and stands as a soldier, keeping a light mist, while its hidden stat grades decide if it is worth keeping. It fights for the player with the same frenzy, leaping into enemy ranks and spinning through them, and still cannot be stunned.",
   "example_name": "Olaf"
  }
 ]
}
```

