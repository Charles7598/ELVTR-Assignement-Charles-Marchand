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
## SET-04 — score 0/10 (weight 2)
Rule: **Do not settle other open questions** either: the abilities given by Mages, Rogues and Berserkers, the variants, talismans' stats, the boss, the talent list, bull warriors' magic resistance as a combat rule.
Reason: "your spells break against him before they break through" settles bull warriors' magic resistance as a combat rule against the player's spells, which is an open question.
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

## CHR-10 — score 4/10 (weight 2)
Rule: **Names of mobs and soldiers** come from the list of 200 European first names. Any personal name given to a mob or soldier must be in `AD/data/mob-names.csv`.
Reason: names not in data/mob-names.csv: mage: "Isolde"; rogue: "Lucia"
Entries: mage, rogue
Sources:
Agentic Documentation/canon.md:138: - Every mob gets a random name from a list of 200 European first names (data/mob-names.csv)
Agentic Documentation/GDD-full.md:259: - Every mob gets a **random name** (the player can rename soldiers at the base) from a list of **200 European first names** ([data/mob-names.csv](data/mob-names.csv)), from French, German, Italian, Spanish, Portuguese, English, Nordic, Slavic, Celtic, Dutch, Greek, Hungarian, Baltic and Latin traditions.
The 200 names allowed (data/mob-names.csv): Afonso, Aisling, Albrecht, Alessandro, Alexios, Algirdas, Alistair, Alonso, Amaury, Ambrose, Andras, Anneke, Anselm, Aodhan, Apolline, Armand, Arne, Astrid, Aurel, Aurelien, Baptiste, Bartholomeus, Bastien, Beatriz, Bence, Benedetto, Benoit, Bernardo, Bertold, Bianca, Bjorn, Blanche, Bogdan, Borislav, Brennan, Brigid, Brunhild, Caoimhe, Cassian, Cathal, Cedric, Chiara, Clement, Conall, Conrad, Corentin, Corvin, Cosimo, Damien, Dante, Declan, Deirdre, Demetrios, Diego, Dietrich, Dobromir, Dragomira, Duarte, Eckhart, Edith, Edmund, Eirik, Eloise, Elvira, Enguerrand, Enzo, Erzsebet, Esteban, Fabrizio, Fadrique, Fergus, Fernao, Fiammetta, Floris, Freya, Friedrich, Gaspar, Gaspard, Gauthier, Ginevra, Gisela, Godric, Gonzalo, Griet, Gudrun, Guido, Gunnar, Gunther, Gwendolyn, Hakon, Halvard, Harold, Hartmut, Hedwig, Hugues, Ignacio, Ileana, Ilona, Ines, Ingrid, Irmgard, Isaure, Ivar, Joaquim, Joost, Kallisto, Kazimierz, Konrad, Kunigunde, Lancelot, Laszlo, Leandros, Leif, Leonor, Leonora, Leopold, Liesbeth, Livia, Lorcan, Lorenzo, Lothar, Lucien, Lucrezia, Ludmila, Maarten, Maeve, Margaux, Marius, Mathilde, Mathis, Matilda, Matteo, Mencia, Miklos, Milena, Milos, Niall, Niamh, Nikandros, Nuno, Octave, Octavian, Orsola, Oswin, Ottavia, Ourania, Percival, Pieter, Pilar, Radomir, Raffaele, Ragnar, Ragnhild, Reinhold, Remi, Rodrigo, Roland, Ronan, Rowena, Ruta, Sabina, Santiago, Severin, Siegfried, Sigrid, Sigurd, Solene, Solveig, Stanislav, Stavros, Tadhg, Tancredi, Theodoros, Thibault, Thomas, Torvald, Tristan, Ulf, Ulrich, Urraca, Valerian, Vasco, Vesna, Vidar, Vittorio, Vladimir, Vytautas, Walter, Waltraud, Wendelin, Wilhelmina, Willem, Wolfram, Xanthe, Ximena, Yaroslav, Yvain, Zbigniew, Zoltan, Zorana

## TON-02 — score 5/10 (weight 2)
Rule: **The pillars carry the text:** every corpse is a decision; skill-based casting (a cast is a commitment); the hunt for the perfect soldier; the arm is the star.
Reason: Only the soldier side carries a pillar. The arm is reduced to "the same cyan as your arm", and neither the corpse choice nor the cast commitment appears.
Entries: guard, mage, rogue, tank, blademaster, berserker
Sources:
Agentic Documentation/GDD-full.md:66: ### Pillars
Agentic Documentation/GDD-full.md:67: 
Agentic Documentation/GDD-full.md:68: - **Every corpse is a decision.** Raise or Reap, and which soldiers are worth keeping.
Agentic Documentation/GDD-full.md:69: - **Skill-based casting.** Abilities are aimed by the player; casting is a commitment, because you cannot move while casting.
Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.

## TON-03 — score 7/10 (weight 3)
Rule: **Specificity (the stranger test).** A stranger must be able to tell this is Dark Touch: the text uses at least 3 anchors only this game has (a spell name, Cel'ardor, a rank name, Spirit/Souls, the cyan arm, a roster people or type). The judged half: would the text still fit another dark-fantasy game if the anchors were removed?
Reason: auto: entries with fewer than 3 Dark Touch anchors: guard: "2 anchor(s)"; blademaster: "2 anchor(s)" | judged: There are plenty of anchors (dragonkin, bull warrior, the cyan arm, Taunt, Parry, Whirlwind, golden slot, rank aura). Without them, the warm-to-cold raised switch still marks it as this game, but the enemy lines read fairly generic.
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

## SET-07 — score 7/10 (weight 1)
Rule: **The hunt for the perfect soldier:** random names, hidden grades and visible ranks make each soldier unique.
Reason: Example names and "the aura of his rank" touch the hunt. Hidden grades are missing and no soldier is shown as unique.
Entries: guard, mage, rogue, tank, blademaster, berserker
Sources:
Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
Agentic Documentation/GDD-full.md:255: **Hunting for the right soldier is a core part of the game.**

## CHR-08 — score 8/10 (weight 2)
Rule: **Roster looks:** Guard: sword in the right hand, round shield on the left forearm. Tank: bull head and horns, heavy spiked grey plate, torn red cape and tabard, curved tower shield with a red dragon emblem, sword with glowing red veins, hooves. Blademaster: dark ornate plate, closed helm, white fur collar, tattered cloak, two-handed greatsword. Rogue: dual blades (sabres). Berserker: massive black bull-headed brute, huge horns, double-bladed axe, glowing red runes, bull skull at the belt, torn red loincloth, hooves. Mage: blue-and-white scaled dragon head and hands, navy and cream robe, staff with a blue crystal.
Reason: Where weapons are given they match ("sword and shield", "two blades", "greatsword"). The looks stay generic: no bull head, hooves or dragon head, and no Mage or Berserker look.
Entries: guard, rogue, blademaster, tank, mage, berserker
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

## PAL-03 — score 8/10 (weight 2)
Rule: **Raised soldiers (summons) are cold and spectral:** body and armour slate `#5E6670`, cloth ashen blue-grey `#3E4650`, skin corpse pale `#A9B0B0`, eyes, veins and cracks emissive in the arm's cyan `#3FE0D0`. Summons share the player's cyan so they read as his.
Reason: Summons are correctly cold and spectral ("grey slate and corpse-pale skin, cyan light", "ashen blue-grey"). The Berserker's "ashen steel" gives armour the cloth colour instead of slate.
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
Reason: Summons carry a rank aura ("wrapped in the aura of his rank") and nothing shows on living bodies. It is never said that the aura dominates the summon palette, which leaves this vague.
Entries: guard, mage, rogue, tank, blademaster, berserker
Sources:
Agentic Documentation/canon.md:152: - Rank on enemies: shown on the health bar (default modern WoW retail nameplate style), no effect on the body
Agentic Documentation/canon.md:155: - Rank on corpses: faint aura, weaker than on summons but visible. Look (designer, 2026-11-11, concept): once the body lies still, a glowing rim hugging the corpse's silhouette and thin tongues of mist curling up from it, in the rank's colour (Shadow pale green kept away from the arm's cyan, Asset purple, Ace black with a silver edge, General deep red with a black outline); each tongue is born small and transparent, then grows and fades in, so none pops in (W2-GP-35); nothing on the living. For now each placed enemy has a fixed rank set on it in the level
Agentic Documentation/canon.md:156: - Rank on summons: an aura that dominates the summon palette
Agentic Documentation/art-direction.md:89: - **On enemies:** no effect on the body. The rank shows on the **health bar**, styled like the default modern WoW (retail) nameplate health bar, with no add-ons. **Elites** get a **gold outline** on their health bar.
Agentic Documentation/art-direction.md:90: - **On corpses:** a **faint aura**, weaker than on summons but still visible, so the player can scan the battlefield for good ranks. Aiming at a corpse opens a world widget above it with its name, rank and stat grades (gold outline for elites); holding **Alt** shows every health bar and corpse widget at once.
Agentic Documentation/art-direction.md:91: - **On summons:** the rank is an **aura**, an overlay on the skeletal mesh material plus a little smoke. It **dominates the summon palette** and is more visible than the base material.

# The draft
```json
{
 "items": [
  {
   "id": "guard",
   "type": "Guard",
   "people": "Human",
   "enemy": "A human footman with sword and shield, the backbone of the enemy army. He wears warm steel and tan leather under burnt-orange and ivory cloth. From time to time he raises his shield and plants his feet, turning only slowly to follow you, so his flank is open to anyone fast enough to reach it.",
   "raised": "Raised, the Guard is grey slate and corpse-pale skin, cyan light leaking through the gaps of his armour, wrapped in the aura of his rank. He fights the same way he did in life: steady, unglamorous, sometimes lifting his shield to stand still behind it. Placed in a golden slot, he lends you Guard, a short moment of damage reduction.",
   "example_name": "Konrad"
  },
  {
   "id": "mage",
   "type": "Mage",
   "people": "Dragonkin",
   "enemy": "A dragonkin caster, one of the born wielders of magic, who keeps his distance and fires arcane bolts. Now and then he begins a long charged spell that hits for massive damage and stuns whatever it strikes. He always turns his magic on whoever he sees as the biggest threat.",
   "raised": "Raised, the Mage keeps casting, but his warm colours are drained to ashen blue-grey and his magic burns with the same cyan as your arm, under the aura of his rank. He still throws arcane bolts from the back line and still charges his long stunning spell, now aimed at your enemies' biggest threat.",
   "example_name": "Isolde"
  },
  {
   "id": "rogue",
   "type": "Rogue",
   "people": "Human",
   "enemy": "A human fighter with two blades, fast and deadly but less sturdy than a Guard. She skips the common soldiers and goes after you and the elites first. After a one-second windup, she dashes straight through the ranks to reach her target.",
   "raised": "Raised, the Rogue is a slim figure of slate and corpse-pale skin, cyan light running along her twin blades, wrapped in the aura of her rank. She fights as she always did: a brief windup, then a dash through the crowd to strike the most valuable targets she can reach.",
   "example_name": "Lucia"
  },
  {
   "id": "tank",
   "type": "Tank",
   "people": "Bull warrior",
   "enemy": "A bull warrior in heavy armour: slow, enormously tough, and a crushing threat to any human in reach. His race resists magic strongly, and nothing can stun him. He holds the line, and your spells break against him before they break through.",
   "raised": "Raised, the Tank is a wall of grey slate and dead pale hide, cyan light glowing at the joints of his armour, under the aura of his rank. He holds the line for you just as he held it against you. Placed in a golden slot, he lends you Taunt: every enemy nearby, Rogues included, turns on him.",
   "example_name": "Bjorn"
  },
  {
   "id": "blademaster",
   "type": "Blademaster",
   "people": "Human",
   "enemy": "An elite human swordsman with a two-handed blade: sturdy, hard-hitting and quicker than he looks. His gear gives him a little magic, and he has trained it to its full potential. After a visible windup he parries, sending the damage back and stunning the attacker.",
   "raised": "Raised, the Blademaster is slate and corpse-pale, his greatsword edged with cyan, under the aura of his rank. He keeps the discipline that made him dangerous, including the visible windup before each parry. Placed in a golden slot, he lends you Parry, which sends an attack back at twice its damage.",
   "example_name": "Lorenzo"
  },
  {
   "id": "berserker",
   "type": "Berserker",
   "people": "Bull warrior",
   "enemy": "A bull warrior driven by frenzy, resistant to magic and impossible to stun. He leaps onto his target, then spins into Whirlwind, a quick, brutal sweep that cuts everything around him. Against humans he is pure devastation.",
   "raised": "Raised, the Berserker keeps his fury but loses his colour: grey hide, ashen steel, cyan light pulsing through him, wrapped in the aura of his rank. He still leaps into the thick of the fight and still spins his short Whirlwind, now tearing through your enemies' ranks.",
   "example_name": "Ragnar"
  }
 ]
}
```

