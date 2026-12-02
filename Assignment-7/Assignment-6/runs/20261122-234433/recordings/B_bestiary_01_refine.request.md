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
Reason: names not in data/mob-names.csv: guard: "Henrik"; rogue: "Dario"; blademaster: "Matthias"; berserker: "Tomasz"
Entries: berserker, blademaster, guard, rogue
Sources:
Agentic Documentation/canon.md:138: - Every mob gets a random name from a list of 200 European first names (data/mob-names.csv)
Agentic Documentation/GDD-full.md:259: - Every mob gets a **random name** (the player can rename soldiers at the base) from a list of **200 European first names** ([data/mob-names.csv](data/mob-names.csv)), from French, German, Italian, Spanish, Portuguese, English, Nordic, Slavic, Celtic, Dutch, Greek, Hungarian, Baltic and Latin traditions.
The 200 names allowed (data/mob-names.csv): Afonso, Aisling, Albrecht, Alessandro, Alexios, Algirdas, Alistair, Alonso, Amaury, Ambrose, Andras, Anneke, Anselm, Aodhan, Apolline, Armand, Arne, Astrid, Aurel, Aurelien, Baptiste, Bartholomeus, Bastien, Beatriz, Bence, Benedetto, Benoit, Bernardo, Bertold, Bianca, Bjorn, Blanche, Bogdan, Borislav, Brennan, Brigid, Brunhild, Caoimhe, Cassian, Cathal, Cedric, Chiara, Clement, Conall, Conrad, Corentin, Corvin, Cosimo, Damien, Dante, Declan, Deirdre, Demetrios, Diego, Dietrich, Dobromir, Dragomira, Duarte, Eckhart, Edith, Edmund, Eirik, Eloise, Elvira, Enguerrand, Enzo, Erzsebet, Esteban, Fabrizio, Fadrique, Fergus, Fernao, Fiammetta, Floris, Freya, Friedrich, Gaspar, Gaspard, Gauthier, Ginevra, Gisela, Godric, Gonzalo, Griet, Gudrun, Guido, Gunnar, Gunther, Gwendolyn, Hakon, Halvard, Harold, Hartmut, Hedwig, Hugues, Ignacio, Ileana, Ilona, Ines, Ingrid, Irmgard, Isaure, Ivar, Joaquim, Joost, Kallisto, Kazimierz, Konrad, Kunigunde, Lancelot, Laszlo, Leandros, Leif, Leonor, Leonora, Leopold, Liesbeth, Livia, Lorcan, Lorenzo, Lothar, Lucien, Lucrezia, Ludmila, Maarten, Maeve, Margaux, Marius, Mathilde, Mathis, Matilda, Matteo, Mencia, Miklos, Milena, Milos, Niall, Niamh, Nikandros, Nuno, Octave, Octavian, Orsola, Oswin, Ottavia, Ourania, Percival, Pieter, Pilar, Radomir, Raffaele, Ragnar, Ragnhild, Reinhold, Remi, Rodrigo, Roland, Ronan, Rowena, Ruta, Sabina, Santiago, Severin, Siegfried, Sigrid, Sigurd, Solene, Solveig, Stanislav, Stavros, Tadhg, Tancredi, Theodoros, Thibault, Thomas, Torvald, Tristan, Ulf, Ulrich, Urraca, Valerian, Vasco, Vesna, Vidar, Vittorio, Vladimir, Vytautas, Walter, Waltraud, Wendelin, Wilhelmina, Willem, Wolfram, Xanthe, Ximena, Yaroslav, Yvain, Zbigniew, Zoltan, Zorana

## CHR-04 — score 5/10 (weight 2)
Rule: **The arm is the star.** It must stand out in every animation (casting, raising, reaping, idle): every scene and description puts it in focus.
Reason: The arm appears once, as a colour comparison ("like the arm") in the Guard entry. No raised entry shows the arm doing the raising, so it is not in focus.
Entries: mage, rogue, tank, blademaster, berserker
Sources:
Agentic Documentation/art-direction.md:56: It is the game's visual signature and **must stand out in every animation**: casting, raising, reaping and idle all need a distinctive effect on the arm.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.
Agentic Documentation/GDD-full.md:395: - It **must stand out in every animation**: casting, raising, reaping and idle.

## PAL-03 — score 5/10 (weight 2)
Rule: **Raised soldiers (summons) are cold and spectral:** body and armour slate `#5E6670`, cloth ashen blue-grey `#3E4650`, skin corpse pale `#A9B0B0`, eyes, veins and cracks emissive in the arm's cyan `#3FE0D0`. Summons share the player's cyan so they read as his.
Reason: The Tank swaps the summon roles: "the steel goes ashen blue-grey and the cape slate", when armour should be slate and cloth ashen blue-grey. The Mage's cloth "turns slate and corpse pale", and the cyan sits on hands, blades and weapon edges ("blades edged with cyan") instead of eyes, veins and cracks.
Entries: tank, mage, rogue, berserker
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

## SPL-13 — score 5/10 (weight 2)
Rule: **Combat truths:** no dodge (answer a windup by stopping the cast and moving away); only stuns interrupt a cast, a hit pushes it back 1.5 s; fillers build Souls, spenders consume them; Spirit is spent only on Raise and revives.
Reason: "That cast is worth interrupting" implies an interrupt the player does not have, since only stuns interrupt a cast. "Watch for the stance before you strike" fits the no-dodge rule.
Entries: mage
Sources:
Agentic Documentation/canon.md:29: - No dodge: enemy windups are answered by stopping a cast and moving away
Agentic Documentation/canon.md:31: - Taking a hit pushes the current cast back by 1.5 s; each hit pushes back again (no cap on pushbacks per cast); a cast can be pushed back down to 0 s remaining and no further; only stuns interrupt a cast; after a pushback the cast cannot be pushed back again for 0.5 s (hits taken meanwhile cost nothing), a new cast starts unlocked (designer, 2026-11-07)
Agentic Documentation/canon.md:41: - Fillers build Souls, spenders consume them
Agentic Documentation/canon.md:52: - Spirit: spent only on Raise and revives; revive cost = 60% of that soldier's raise cost, rounded down (revivePercent on the economy/spirit doc)
Agentic Documentation/canon.md:53: - Raise cost: Shadow 50, Asset 75, Ace 110, General 150; +10 per S grade, -10 per B grade (so 20 to 180); numbers on the Rank Odds board, economy/spirit doc; no other spell costs Spirit

## TON-02 — score 5/10 (weight 2)
Rule: **The pillars carry the text:** every corpse is a decision; skill-based casting (a cast is a commitment); the hunt for the perfect soldier; the arm is the star.
Reason: Only the hunt for the soldier shows weakly, through names and rank auras. The corpse decision and casting as a commitment are absent, and the arm appears only once.
Entries: guard, mage, rogue, tank, blademaster, berserker
Sources:
Agentic Documentation/GDD-full.md:66: ### Pillars
Agentic Documentation/GDD-full.md:67: 
Agentic Documentation/GDD-full.md:68: - **Every corpse is a decision.** Raise or Reap, and which soldiers are worth keeping.
Agentic Documentation/GDD-full.md:69: - **Skill-based casting.** Abilities are aimed by the player; casting is a commitment, because you cannot move while casting.
Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.

## SET-04 — score 6/10 (weight 2)
Rule: **Do not settle other open questions** either: the abilities given by Mages, Rogues and Berserkers, the variants, talismans' stats, the boss, the talent list, bull warriors' magic resistance as a combat rule.
Reason: The abilities of the Mage, Rogue and Berserker stay unstated. The Tank's "holds the line against spells that would drop a human" leans toward making bull warriors' magic resistance a combat rule.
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

## CHR-08 — score 7/10 (weight 2)
Rule: **Roster looks:** Guard: sword in the right hand, round shield on the left forearm. Tank: bull head and horns, heavy spiked grey plate, torn cape and tabard (burnt orange, PAL-02), curved tower shield with a red dragon emblem, sword with glowing red veins, hooves. Blademaster: dark ornate plate, closed helm, white fur collar, tattered cloak, two-handed greatsword. Rogue: dual blades (sabres). Berserker: massive black bull-headed brute, huge horns, double-bladed axe, glowing red runes, bull skull at the belt, torn loincloth (burnt orange, PAL-02), hooves. Mage: blue-and-white scaled dragon head and hands, robe with geometric trims (burnt orange and ivory, PAL-02), staff with a blue crystal.
Reason: Nothing contradicts the references, but the looks are vague: there is no bull head or tower shield on the Tank, no dragon head or staff on the Mage, and no axe, runes or hooves on the Berserker ("in warm steel and burnt-orange cloth").
Entries: tank, mage, berserker, blademaster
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

## TON-03 — score 8/10 (weight 3)
Rule: **Specificity (the stranger test).** A stranger must be able to tell this is Dark Touch: the text uses at least 3 anchors only this game has (a spell name, Cel'ardor, a rank name, Spirit/Souls, the cyan arm, a roster people or type). The judged half: would the text still fit another dark-fantasy game if the anchors were removed?
Reason: auto: entries with fewer than 3 Dark Touch anchors: blademaster: "2 anchor(s)" | judged: There are many anchors: dragonkin, bull warriors, rank aura, the cyan arm, golden slots, Taunt, Parry and Whirlwind. Without them, the enemy halves would read like generic fantasy units.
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

## CHR-09 — score 8/10 (weight 2)
Rule: **Roster behaviour:** Guard sometimes raises its shield; Mage casts arcane bolts and a long charged spell that stuns; Rogue 1 s windup then dashes through normal mobs; Tank slow, armoured, very tough; Blademaster parries with a visible windup, sends damage back and stuns; Berserker leaps onto its target and spins a quick Whirlwind. Enemies and soldiers share the roster: a creature fights the same way once raised.
Reason: The behaviours match the roster and carry over once raised. The raised Mage adds a habit the enemy does not have ("saves its long stunning spell for the worst of the fight"), against "now and then" when alive.
Entries: mage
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

## SET-07 — score 8/10 (weight 1)
Rule: **The hunt for the perfect soldier:** random names, hidden grades and visible ranks make each soldier unique.
Reason: Each entry has a random European example name and a visible rank aura. Hidden grades are never mentioned.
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
   "enemy": "A human footman with sword and shield, the steady backbone of the line. Living Guards wear warm steel plates over tan leather, with burnt-orange and ivory cloth. From time to time a Guard plants its feet and raises its shield, standing still and turning slowly to keep the blow in front of it.",
   "raised": "Raised, the Guard keeps its sword, shield and footman's silhouette, but its colours drain to slate, ashen blue-grey and corpse pale, lit with cyan like the arm. Its rank aura dominates the rest. It fights as it did in life, raising its shield to hold its ground, and from a golden slot it lends the player Guard: damage reduction for 1.5 s.",
   "example_name": "Henrik"
  },
  {
   "id": "mage",
   "type": "Mage",
   "people": "Dragonkin",
   "enemy": "A dragonkin, one of the born wielders of magic, casting from the back of the line in a robe of burnt orange and ivory. It fires arcane bolts at whatever it judges its biggest threat. Now and then it holds a long charged spell that deals massive damage and stuns, and that cast is worth interrupting.",
   "raised": "Raised, the robe and the caster's shape stay, but the warm cloth turns slate and corpse pale, with cold cyan light in the hands. Its rank aura dominates the rest. It still picks the biggest threat, fires arcane bolts at it, and saves its long stunning spell for the worst of the fight.",
   "example_name": "Lucien"
  },
  {
   "id": "rogue",
   "type": "Rogue",
   "people": "Human",
   "enemy": "A human with two blades, fast and deadly but squishier than a Guard, in light tan leather and burnt-orange cloth. A Rogue goes after the player and elites first. It telegraphs its attack with a 1 s windup, then dashes straight through normal mobs to reach its mark.",
   "raised": "Raised, the Rogue keeps its lean, dual-blade silhouette in slate and ashen blue-grey, its blades edged with cyan. Its rank aura dominates the rest. It still winds up for 1 s and dashes through the crowd, now hunting the enemy's elites first.",
   "example_name": "Dario"
  },
  {
   "id": "tank",
   "type": "Tank",
   "people": "Bull warrior",
   "enemy": "A bull warrior in heavy armour under a burnt-orange cape. It is slow, very tough and hits hard. Its race resists magic and cannot be stunned, so it holds the line against spells that would drop a human, and its strength crushes the humans in front of it.",
   "raised": "Raised, the Tank keeps its massive armoured bull frame, but the steel goes ashen blue-grey and the cape slate, with cyan glowing at the seams. Its rank aura dominates the rest. It still holds the line, unstunnable, and from a golden slot it gives the player Taunt: all nearby enemies focus the Tank, Rogues included.",
   "example_name": "Bjorn"
  },
  {
   "id": "blademaster",
   "type": "Blademaster",
   "people": "Human",
   "enemy": "An elite human class with a two-handed blade: sturdy, hard-hitting and fairly fast. Its gear grants it a little magic, trained to its full potential. With a visible windup it readies a parry that sends the damage back and stuns the attacker, so watch for the stance before you strike.",
   "raised": "Raised, the Blademaster keeps its two-handed blade and its proud stance, now in slate and corpse pale, with cyan light running along the gear that holds its magic. Its rank aura dominates the rest. It still parries with the same visible windup, and from a golden slot it gives the player Parry: an attack sent back at 2x damage.",
   "example_name": "Matthias"
  },
  {
   "id": "berserker",
   "type": "Berserker",
   "people": "Bull warrior",
   "enemy": "A frenzied bull warrior in warm steel and burnt-orange cloth. Like all its race it resists magic and cannot be stunned. It leaps onto its target and tears into anything nearby with Whirlwind, a quick spin that strikes everything around it.",
   "raised": "Raised, the Berserker keeps its hulking, frenzied silhouette in ashen blue-grey and slate, with cyan glowing at the weapon edges. Its rank aura dominates the rest. It still leaps into the enemy ranks and spins its quick Whirlwind, and it still cannot be stunned.",
   "example_name": "Tomasz"
  }
 ]
}
```

