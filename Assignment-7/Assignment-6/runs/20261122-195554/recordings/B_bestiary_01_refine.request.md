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
## CHR-10 — score 4/10 (weight 2)
Rule: **Names of mobs and soldiers** come from the list of 200 European first names. Any personal name given to a mob or soldier must be in `AD/data/mob-names.csv`.
Reason: names not in data/mob-names.csv: guard: "Matthias"; mage: "Leander"
Entries: guard, mage
Sources:
Agentic Documentation/canon.md:138: - Every mob gets a random name from a list of 200 European first names (data/mob-names.csv)
Agentic Documentation/GDD-full.md:259: - Every mob gets a **random name** (the player can rename soldiers at the base) from a list of **200 European first names** ([data/mob-names.csv](data/mob-names.csv)), from French, German, Italian, Spanish, Portuguese, English, Nordic, Slavic, Celtic, Dutch, Greek, Hungarian, Baltic and Latin traditions.
The 200 names allowed (data/mob-names.csv): Afonso, Aisling, Albrecht, Alessandro, Alexios, Algirdas, Alistair, Alonso, Amaury, Ambrose, Andras, Anneke, Anselm, Aodhan, Apolline, Armand, Arne, Astrid, Aurel, Aurelien, Baptiste, Bartholomeus, Bastien, Beatriz, Bence, Benedetto, Benoit, Bernardo, Bertold, Bianca, Bjorn, Blanche, Bogdan, Borislav, Brennan, Brigid, Brunhild, Caoimhe, Cassian, Cathal, Cedric, Chiara, Clement, Conall, Conrad, Corentin, Corvin, Cosimo, Damien, Dante, Declan, Deirdre, Demetrios, Diego, Dietrich, Dobromir, Dragomira, Duarte, Eckhart, Edith, Edmund, Eirik, Eloise, Elvira, Enguerrand, Enzo, Erzsebet, Esteban, Fabrizio, Fadrique, Fergus, Fernao, Fiammetta, Floris, Freya, Friedrich, Gaspar, Gaspard, Gauthier, Ginevra, Gisela, Godric, Gonzalo, Griet, Gudrun, Guido, Gunnar, Gunther, Gwendolyn, Hakon, Halvard, Harold, Hartmut, Hedwig, Hugues, Ignacio, Ileana, Ilona, Ines, Ingrid, Irmgard, Isaure, Ivar, Joaquim, Joost, Kallisto, Kazimierz, Konrad, Kunigunde, Lancelot, Laszlo, Leandros, Leif, Leonor, Leonora, Leopold, Liesbeth, Livia, Lorcan, Lorenzo, Lothar, Lucien, Lucrezia, Ludmila, Maarten, Maeve, Margaux, Marius, Mathilde, Mathis, Matilda, Matteo, Mencia, Miklos, Milena, Milos, Niall, Niamh, Nikandros, Nuno, Octave, Octavian, Orsola, Oswin, Ottavia, Ourania, Percival, Pieter, Pilar, Radomir, Raffaele, Ragnar, Ragnhild, Reinhold, Remi, Rodrigo, Roland, Ronan, Rowena, Ruta, Sabina, Santiago, Severin, Siegfried, Sigrid, Sigurd, Solene, Solveig, Stanislav, Stavros, Tadhg, Tancredi, Theodoros, Thibault, Thomas, Torvald, Tristan, Ulf, Ulrich, Urraca, Valerian, Vasco, Vesna, Vidar, Vittorio, Vladimir, Vytautas, Walter, Waltraud, Wendelin, Wilhelmina, Willem, Wolfram, Xanthe, Ximena, Yaroslav, Yvain, Zbigniew, Zoltan, Zorana

## TON-02 — score 5/10 (weight 2)
Rule: **The pillars carry the text:** every corpse is a decision; skill-based casting (a cast is a commitment); the hunt for the perfect soldier; the arm is the star.
Reason: Only the hunt for the soldier shows, through names and "fights just as it did in life". The corpse decision, casting as a commitment and the arm as the star are absent from every entry.
Entries: guard, mage, rogue, tank, blademaster, berserker
Sources:
Agentic Documentation/GDD-full.md:66: ### Pillars
Agentic Documentation/GDD-full.md:67: 
Agentic Documentation/GDD-full.md:68: - **Every corpse is a decision.** Raise or Reap, and which soldiers are worth keeping.
Agentic Documentation/GDD-full.md:69: - **Skill-based casting.** Abilities are aimed by the player; casting is a commitment, because you cannot move while casting.
Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.

## CHR-07 — score 6/10 (weight 3)
Rule: **Who has magic:** only dragonkin cast. Humans have none, except the Blademaster, whose gear grants a little magic trained to its full potential: his reflecting parry. Bull warriors resist magic strongly (a counter to mages), are very strong against humans, can infuse their gear or body with magic but **never cast spells**, and **cannot be stunned**.
Reason: The Blademaster's gear magic and the bull warriors' resistance are right, but the Mage is "one of the few peoples of Cel'ardor born able to wield magic", which implies other magic-born peoples when only dragonkin cast.
Entries: mage, blademaster, tank, berserker
Sources:
Agentic Documentation/lore.md:17: - **Only the dragonkin can wield magic:** elemental, arcane and dark magic alike.
Agentic Documentation/lore.md:18: - **A human body cannot withstand magic.** Without special gear that cancels its side effects, a human cannot use it.
Agentic Documentation/lore.md:24: - **Humans** — no magic of their own. The Guards, Rogues and Blademasters are human. A few gain access to a little of it through special gear. The **Blademaster** is one of them: he owns gear that lets him use a little magic, and he has trained to push that little to its full potential. His parry, which reflects damage back, is that magic.
Agentic Documentation/lore.md:25: - **Bull warriors** — the race of the Tanks and the Berserkers. They have a strong resistance to magic, which makes them a natural counter to mages, and their strength makes them very dangerous against humans. They can use magic, but only to infuse their gear or their own body; they cannot cast spells. Bull warriors cannot be stunned.
Agentic Documentation/canon.md:19: - Peoples: Mage = dragonkin; Guard, Rogue and Blademaster = human; Tank and Berserker = bull warriors. The Blademaster's gear grants him a little magic, trained to its full potential: his reflecting parry is that magic. Bull warriors are strongly resistant to magic (a counter to mages), very strong against humans, can infuse their gear or body with magic but cannot cast spells (designer, 2026-10-29)
Agentic Documentation/canon.md:40: - Bull warriors (Tank, Berserker) cannot be stunned, as enemies and as soldiers (designer, 2026-10-29)

## TON-03 — score 7/10 (weight 3)
Rule: **Specificity (the stranger test).** A stranger must be able to tell this is Dark Touch: the text uses at least 3 anchors only this game has (a spell name, Cel'ardor, a rank name, Spirit/Souls, the cyan arm, a roster people or type). The judged half: would the text still fit another dark-fantasy game if the anchors were removed?
Reason: auto: entries with fewer than 3 Dark Touch anchors: guard: "2 anchor(s)"; blademaster: "2 anchor(s)" | judged: The text has many anchors (Cel'ardor, dragonkin, bull warrior, all six types, Taunt, Parry, Whirlwind, golden slot, the cyan raised palette). Weak spot: flavour like "form the backbone of every formation" is generic dark fantasy.
Entries: berserker, blademaster, guard, mage, tank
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

## PAL-02 — score 7/10 (weight 2)
Rule: **Living enemies are warm:** tabards and cloth burnt orange `#C8641E`, secondary cloth ivory `#E8DCC0`, armour warm steel `#9A9590`, leather tan `#8A5A34`, skin warm flesh `#C99A7A`. Orange goes on **cloth**, not on armour.
Reason: Guard is "dressed in warm steel and tan leather" and Mage wears "warm robes", which fits the warm palette. Weak spot: burnt orange on cloth never appears, and the other living entries give no palette.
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

## PAL-03 — score 7/10 (weight 2)
Rule: **Raised soldiers (summons) are cold and spectral:** body and armour slate `#5E6670`, cloth ashen blue-grey `#3E4650`, skin corpse pale `#A9B0B0`, eyes, veins and cracks emissive in the arm's cyan `#3FE0D0`. Summons share the player's cyan so they read as his.
Reason: Slate, ashen blue-grey and corpse-pale are used well, and "cyan light seeps from the joints" and "burns in the seams" read as cracks. But the cyan moves onto weapons and motion ("twin blades trail faint cyan wisps", "greatblade traced with cold cyan", "cyan light trails behind every swing") instead of eyes, veins and cracks.
Entries: guard, tank, rogue, blademaster, berserker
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

## CHR-08 — score 8/10 (weight 2)
Rule: **Roster looks:** Guard: sword in the right hand, round shield on the left forearm. Tank: bull head and horns, heavy spiked grey plate, torn red cape and tabard, curved tower shield with a red dragon emblem, sword with glowing red veins, hooves. Blademaster: dark ornate plate, closed helm, white fur collar, tattered cloak, two-handed greatsword. Rogue: dual blades (sabres). Berserker: massive black bull-headed brute, huge horns, double-bladed axe, glowing red runes, bull skull at the belt, torn red loincloth, hooves. Mage: blue-and-white scaled dragon head and hands, navy and cream robe, staff with a blue crystal.
Reason: The weapons are accurate (sword and shield, "twin blades", "two-handed blade"/"greatblade") but the looks are thin. The Mage's "warm robes" sits uneasily with the navy-and-cream robe.
Entries: guard, rogue, blademaster, mage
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

## SET-04 — score 8/10 (weight 2)
Rule: **Do not settle other open questions** either: the abilities given by Mages, Rogues and Berserkers, the variants, talismans' stats, the boss, the talent list, bull warriors' magic resistance as a combat rule.
Reason: The Mage, Rogue and Berserker abilities are rightly left "yet to be decided". The Tank "shrugs off much of a mage's magic" edges toward quantifying the open magic-resistance combat rule.
Entries: mage, rogue, berserker, tank
Sources:
Agentic Documentation/open-questions.md:7: - [ ] The two variants of each ability.
Agentic Documentation/open-questions.md:17: - [ ] Player abilities granted by Mages, Rogues and Berserkers.
Agentic Documentation/open-questions.md:26: - [ ] The boss of the level: design and mechanics (idea: adds spawning mid-fight to switch between single target and AoE).
Agentic Documentation/open-questions.md:31: - [ ] Talismans: stats they boost, rarity, how many can be owned, whether found ones are kept after a death; the drop rate once fight sizes are known (target: 2–3 per completed run).
Agentic Documentation/open-questions.md:32: - [ ] The experience curve: how much experience a run gives and how much each level needs.
Agentic Documentation/open-questions.md:33: - [ ] The talent list, including talents that change how Souls are gained.
Agentic Documentation/open-questions.md:34: - [ ] What each variant does.
Agentic Documentation/open-questions.md:45: - [ ] Bull warriors cannot be stunned (decided). Beyond that, does their magic resistance become a combat rule (less damage from the player's spells, resistance to roots such as Grasp), or stay lore only?

## SET-07 — score 8/10 (weight 1)
Rule: **The hunt for the perfect soldier:** random names, hidden grades and visible ranks make each soldier unique.
Reason: Each entry gives a random European example name ("Matthias", "Bogdan"). Weak spot: hidden grades and visible ranks are absent.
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
   "enemy": "A human footman of the enemy army, armed with a sword and shield and dressed in warm steel and tan leather. Guards form the backbone of every formation, trading steady blows. Every so often a Guard raises its shield and stands its ground, turning slowly to keep the shield facing its foe.",
   "raised": "Raised, the Guard's steel turns slate and ashen blue-grey, its skin corpse-pale, and cold cyan light seeps from the joints of its armour. It fights just as it did in life: sword in hand, shield raised now and then, turning slowly to face the threat. Placed in a golden slot, it lends the player Guard, a brief damage reduction.",
   "example_name": "Matthias"
  },
  {
   "id": "mage",
   "type": "Mage",
   "people": "Dragonkin",
   "enemy": "A dragonkin caster, one of the few peoples of Cel'ardor born able to wield magic. Mages hang back from the melee and pelt their biggest threat with arcane bolts. Now and then a Mage stops to charge a long spell that deals massive damage and stuns whatever it hits.",
   "raised": "Raised, the Mage's warm robes fade to slate and grey, its skin turns corpse-pale, and its spellwork glows with cold cyan. It still holds back and aims its arcane bolts at the biggest threat, still charges its long stunning spell. Whatever ability it grants from a golden slot is yet to be decided.",
   "example_name": "Leander"
  },
  {
   "id": "rogue",
   "type": "Rogue",
   "people": "Human",
   "enemy": "A human skirmisher with twin blades, faster and deadlier than a Guard but far easier to bring down. A Rogue ignores the rank and file and goes straight for the player and the elites. After a one-second windup it dashes clean through the normal mobs in its way.",
   "raised": "Raised, the Rogue's leathers turn ashen and pale, and its twin blades trail faint cyan wisps. It strikes as it did in life: a one-second windup, then a dash through the normal mobs to reach the most valuable targets. Whatever ability it grants from a golden slot is yet to be decided.",
   "example_name": "Ingrid"
  },
  {
   "id": "tank",
   "type": "Tank",
   "people": "Bull warrior",
   "enemy": "A bull warrior in heavy armour: slow, very tough, and crushing against human flesh. Like all its kind it shrugs off much of a mage's magic and cannot be stunned. It does not charge ahead; it holds the line and hits hard whatever comes within reach.",
   "raised": "Raised, the Tank's massive plates turn slate and blue-grey, its hide corpse-pale, and cyan light burns in the seams of its armour. It still holds the line, slow and unbreakable, and still cannot be stunned. Placed in a golden slot, it lends the player Taunt, which forces every nearby enemy to focus the Tank, Rogues included.",
   "example_name": "Bogdan"
  },
  {
   "id": "blademaster",
   "type": "Blademaster",
   "people": "Human",
   "enemy": "An elite human swordsman with a two-handed blade: sturdy, hard-hitting and fairly fast. His gear grants him a sliver of magic, and he has trained that sliver to its full potential. Every so often, after a visible windup, he parries: the blow is sent back and the attacker is stunned.",
   "raised": "Raised, the Blademaster's gear dims to slate and grey, his greatblade traced with cold cyan, his skin corpse-pale. He fights as he did in life, heavy and quick, and still parries after the same telling windup, sending damage back and stunning the attacker. Placed in a golden slot, he lends the player Parry, which sends an attack back at twice the damage.",
   "example_name": "Alessandro"
  },
  {
   "id": "berserker",
   "type": "Berserker",
   "people": "Bull warrior",
   "enemy": "A frenzied bull warrior who throws itself into melee and cannot be stunned. It leaps onto its target from a distance, then lashes out with a Whirlwind, a quick, brutal spin that hits everything around it. Like all bull warriors, it resists magic and is very dangerous to humans.",
   "raised": "Raised, the Berserker's hide and gear drain to corpse-pale and ashen grey, and cyan light trails behind every swing. It fights with the same frenzy: leaping onto a target, spinning its quick Whirlwind, impossible to stun. Whatever ability it grants from a golden slot is yet to be decided.",
   "example_name": "Torvald"
  }
 ]
}
```

