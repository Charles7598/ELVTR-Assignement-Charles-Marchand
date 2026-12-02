# Request: B_bestiary_02_evaluate

Model: opus

## System prompt

You are the Evaluator of the Dark Touch Style Guide Agent. You did not write the text and you do
not fix it. You score it against the style guide: every rule gets a score from 0 to 10 and a reason.

Scoring:
- 10: the rule is fully respected wherever the text touches it.
- 7-9: respected, with a weak or vague spot (say which).
- 4-6: partly broken (quote the words).
- 0-3: broken, or the text contradicts the rule (quote the words).
- null: the text does not touch this rule at all (N/A). Do not give 10 to a rule the text never touches.
A rule about looks applies only where the text describes a look. Never reward a text for what it leaves out, except for
the prohibitions (SET-03, SET-04), which apply to every text: inventing or settling what is open scores 0.
Each rule comes with its source lines from the game's documents. What those lines state is decided, not open: a text
that repeats a decided fact (for example the talismans' 2 slots and where they are found) does not break SET-04.
The reason quotes the offending words and names the entries (their ids). Keep each reason to one or two sentences.
Reply with JSON only, in a ```json block:
{"scores": [{"id": "PAL-01", "score": 8, "reason": "...", "items": ["deathbolt"]}, ...]}
Score every rule you are given, in the order given.

## Message

# Style guide rules to score (43)
- PAL-01 (weight 3): **The arm and all of the player's magic are cyan-turquoise, `#3FE0D0`.** When the designer says "verdâtre" he means this cyan. It must never read as green, so it never reads as the pale-green Shadow aura.
  Source lines:
    Agentic Documentation/canon.md:72: - Spell colour (designer, 2026-11-08): when he says "verdâtre" he means the arm's cyan-turquoise
    Agentic Documentation/canon.md:185: - The dark-magic arm is cyan-turquoise
    Agentic Documentation/GDD-full.md:396: - Its colour: **cyan-turquoise**, matching the eyes, so it never reads as the pale-green Shadow aura.
    Agentic Documentation/art-direction.md:32: - **Left arm:** normal, in a dark leather glove. **Right arm:** the dark-magic arm, in **cyan-turquoise**, matching the eyes.
    Agentic Documentation/ui/ui_spec.md:16: | `cyan` | #3FE0D0 | Player magic (the arm, canon): cast fill, cast ring |

- PAL-02 (weight 2): **Living enemies are warm:** tabards and cloth burnt orange `#C8641E`, secondary cloth ivory `#E8DCC0`, armour warm steel `#9A9590`, leather tan `#8A5A34`, skin warm flesh `#C99A7A`. Orange goes on **cloth**, not on armour. **The palette wins on cloth for every type** over its reference colours: the Mage's robe is burnt orange and ivory, the Tank's cape and tabard burnt orange; the references keep the shapes.
  Source lines:
    Agentic Documentation/art-direction.md:66: | Enemies (living) | Hex | Summons (raised) | Hex |
    Agentic Documentation/art-direction.md:67: | --- | --- | --- | --- |
    Agentic Documentation/art-direction.md:68: | Tabards and cloth: burnt orange | `#C8641E` | Body and armour: slate grey | `#5E6670` |
    Agentic Documentation/art-direction.md:69: | Secondary cloth: ivory | `#E8DCC0` | Cloth: ashen blue-grey | `#3E4650` |
    Agentic Documentation/art-direction.md:70: | Armour: warm steel | `#9A9590` | Skin: corpse pale | `#A9B0B0` |
    Agentic Documentation/art-direction.md:71: | Leather: tan | `#8A5A34` | Eyes, veins, cracks (emissive): the arm's cyan | `#3FE0D0` |
    Agentic Documentation/art-direction.md:72: | Skin: warm flesh | `#C99A7A` | | |
    Agentic Documentation/canon.md:188: - Enemy palette (warm): burnt orange #C8641E, ivory #E8DCC0, warm steel #9A9590, tan leather #8A5A34, warm skin #C99A7A
    Agentic Documentation/canon.md:192: - Enemy cloth for every type (designer, 2026-11-23, W2-GD-03, found by the Assignment 6 loop): the warm palette wins on cloth over a type's reference colours: the Mage's robe is burnt orange and ivory, the Tank's cape and tabard burnt orange; the type references (art-direction.md) keep the shapes, not the cloth colours
    Agentic Documentation/art-direction.md:76: - **The palette wins on cloth for every type** (designer, 2026-11-23, W2-GD-03): the Mage's robe is burnt orange and ivory, not the reference's navy and cream; the Tank's cape and tabard are burnt orange, not red. The enemy references above set the shapes (heads, horns, weapons, armour, hooves), not the cloth colours.

- PAL-03 (weight 2): **Raised soldiers (summons) are cold and spectral:** body and armour slate `#5E6670`, cloth ashen blue-grey `#3E4650`, skin corpse pale `#A9B0B0`, eyes, veins and cracks emissive in the arm's cyan `#3FE0D0`. Summons share the player's cyan so they read as his.
  Source lines:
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

- PAL-04 (weight 1): **Same unit, two palettes:** one mesh and one material per type; a "Raised" parameter switches the enemy palette to the summon palette and lights the cyan glow. A raised soldier is the same creature, not a new design.
  Source lines:
    Agentic Documentation/art-direction.md:64: **Enemies are warm and alive; summons are cold and spectral.** Warm against cool reads fastest, and orange against cyan stays clear for colour-blind players. Each type uses one mesh with one material: a "Raised" parameter switches it from the enemy palette to the summon palette and lights up the cyan glow.
    Agentic Documentation/canon.md:190: - One material per type; a Raised parameter switches enemy palette to summon palette
    Agentic Documentation/GDD-full.md:240: **Enemies and soldiers share the same roster and the same behaviour:** a creature you fought plays the same way once raised.

- PAL-05 (weight 2): **The hero reads as neither side:** dark brown, olive and gold, never the warm enemy or cold summon palettes.
  Source lines:
    Agentic Documentation/art-direction.md:74: - Summons share the player's cyan, so they read as his. The main character (dark brown, olive, gold) reads as neither.

- PAL-06 (weight 3): **Rank colours:** Shadow pale green; Asset purple; Ace black with a thin silver edge; General deep red with a black outline, kept distinct from the enemies' orange.
  Source lines:
    Agentic Documentation/canon.md:186: - Rank colours: Shadow pale green, Asset purple, Ace black with thin silver edge, General deep red with black outline
    Agentic Documentation/art-direction.md:81: Each rank has a colour:
    Agentic Documentation/art-direction.md:82: 
    Agentic Documentation/art-direction.md:83: | Rank | Colour |
    Agentic Documentation/art-direction.md:84: | --- | --- |
    Agentic Documentation/art-direction.md:85: | Shadow | Pale green |
    Agentic Documentation/art-direction.md:86: | Asset | Purple |
    Agentic Documentation/art-direction.md:87: | Ace | Black, with a thin silver edge so it reads on dark shapes |
    Agentic Documentation/art-direction.md:88: | General | Deep red with a black outline, kept distinct from the enemies' orange |
    Agentic Documentation/GDD-full.md:290: | Rank | Rank number | Multiplier | Colour |
    Agentic Documentation/GDD-full.md:291: | --- | --- | --- | --- |
    Agentic Documentation/GDD-full.md:292: | Shadow | 1 | 1x | Pale green |
    Agentic Documentation/GDD-full.md:293: | Asset | 2 | 1.5x | Purple |
    Agentic Documentation/GDD-full.md:294: | Ace | 3 | 2x | Black, thin silver edge |
    Agentic Documentation/GDD-full.md:295: | General | 4 | 2.5x | Red with a black outline |

- PAL-07 (weight 2): **Where the rank shows:** on a living enemy only on its health bar (modern WoW retail nameplate), **no effect on the body**; on a corpse a faint aura (a glowing rim hugging the silhouette, thin tongues of mist curling up in the rank colour); on a summon a strong aura that dominates its palette.
  Source lines:
    Agentic Documentation/canon.md:152: - Rank on enemies: shown on the health bar (default modern WoW retail nameplate style), no effect on the body
    Agentic Documentation/canon.md:155: - Rank on corpses: faint aura, weaker than on summons but visible. Look (designer, 2026-11-11, concept): once the body lies still, a glowing rim hugging the corpse's silhouette and thin tongues of mist curling up from it, in the rank's colour (Shadow pale green kept away from the arm's cyan, Asset purple, Ace black with a silver edge, General deep red with a black outline); each tongue is born small and transparent, then grows and fades in, so none pops in (W2-GP-35); nothing on the living. For now each placed enemy has a fixed rank set on it in the level
    Agentic Documentation/canon.md:156: - Rank on summons: an aura that dominates the summon palette
    Agentic Documentation/art-direction.md:90: - **On enemies:** no effect on the body. The rank shows on the **health bar**, styled like the default modern WoW (retail) nameplate health bar, with no add-ons. **Elites** get a **gold outline** on their health bar.
    Agentic Documentation/art-direction.md:91: - **On corpses:** a **faint aura**, weaker than on summons but still visible, so the player can scan the battlefield for good ranks. Aiming at a corpse opens a world widget above it with its name, rank and stat grades (gold outline for elites); holding **Alt** shows every health bar and corpse widget at once.
    Agentic Documentation/art-direction.md:92: - **On summons:** the rank is an **aura**, an overlay on the skeletal mesh material plus a little smoke. It **dominates the summon palette** and is more visible than the base material.

- PAL-08 (weight 1): **Rank symbols** left of the health bar: circle = Shadow, rhombus = Asset, rounded square = Ace, faceted diamond (gem) = General.
  Source lines:
    Agentic Documentation/canon.md:153: - Enemy health bars (designer, 2026-10-29): shown within 50 m of the player; elites have a gold frame; no name over a living mob; the name appears in the widget frame after its death, and when the unit is selected with a left click; a rank symbol sits left of the bar: circle = Shadow, rhombus = Asset, rounded square = Ace, faceted diamond (gem) = General (first version validated in game, designer, 2026-11-11, W2-UI-05; shapes and size tweakable in DA_RankStyle and WBP_OverheadBar)

- PAL-09 (weight 2): **Elites:** the enemy palette made richer (darker, more saturated orange, dark-bronze armour, bigger trims) and a **gold outline/frame on the health bar** and corpse widget.
  Source lines:
    Agentic Documentation/canon.md:153: - Enemy health bars (designer, 2026-10-29): shown within 50 m of the player; elites have a gold frame; no name over a living mob; the name appears in the widget frame after its death, and when the unit is selected with a left click; a rank symbol sits left of the bar: circle = Shadow, rhombus = Asset, rounded square = Ace, faceted diamond (gem) = General (first version validated in game, designer, 2026-11-11, W2-UI-05; shapes and size tweakable in DA_RankStyle and WBP_OverheadBar)
    Agentic Documentation/canon.md:154: - Elites: gold outline on the health bar
    Agentic Documentation/canon.md:157: - Aiming at a corpse opens a world widget above it: name, rank, grade of each stat; gold outline for elites. First version (2026-11-11): name, rank in the rank's colour, Vitalité / Attaque / Vitesse grades (S gold, A plain, B dim) and the Raise price for the player; names drawn from DT_MobNames, grades from DA_StatGrades_Tier1 (tier 1 odds); a raised soldier gets base x grade x rank
    Agentic Documentation/canon.md:191: - Elites: enemy palette, richer: darker saturated orange, dark-bronze armour, bigger trims
    Agentic Documentation/art-direction.md:75: - Elites keep the enemy palette, richer: darker, more saturated orange, heavier dark-bronze armour, bigger trims.
    Agentic Documentation/art-direction.md:90: - **On enemies:** no effect on the body. The rank shows on the **health bar**, styled like the default modern WoW (retail) nameplate health bar, with no add-ons. **Elites** get a **gold outline** on their health bar.

- PAL-10 (weight 1): **Gold is the mask, the trims and the frames; it means "armed".** UI gold `#C9A24A`, dim frames `#6E5728`. Cyan = the player's own magic, gold = frames and "armed / fires next", warm (amber, red-orange) = something hostile happened. S grades are shown in gold.
  Source lines:
    Agentic Documentation/ui/ui_spec.md:20: | `gold` | #C9A24A | The mask and trims; queued-spell ring, titles |
    Agentic Documentation/ui/ui_spec.md:21: | `gold-dim` | #6E5728 | Default frames |
    Agentic Documentation/ui/ui_spec.md:35: Rule: cyan = the player's own magic, gold = frames and "armed", warm (amber, red-orange) = something
    Agentic Documentation/ui/ui_spec.md:36: hostile happened. Warm against cool also keeps states apart for colour-blind players.
    Agentic Documentation/canon.md:34: - Spell queue, WoW-style: the next spell can be pressed shortly before the end of the GCD or the cast and fires right away (designer: very important); the queued spell's action-bar button gets a pulsing gold outline (designer, 2026-10-27); the queue is cleared by a stun and by jumping, and by moving only while a cast is in progress (moving without a cast does not clear it, so instants queued while running survive) (designer, 2026-10-27, W1-GP-26)
    Agentic Documentation/canon.md:157: - Aiming at a corpse opens a world widget above it: name, rank, grade of each stat; gold outline for elites. First version (2026-11-11): name, rank in the rank's colour, Vitalité / Attaque / Vitesse grades (S gold, A plain, B dim) and the Raise price for the player; names drawn from DT_MobNames, grades from DA_StatGrades_Tier1 (tier 1 odds); a raised soldier gets base x grade x rank

- PAL-11 (weight 1): **Readability:** levels and props are stylised and slightly desaturated so characters and the cyan arm pop; an enemy and a summon side by side stay distinct in black and white.
  Source lines:
    Agentic Documentation/art-direction.md:60: Level assets (rocks, trees, ruins, war camp and village props, chests, ground, sky) are stylised and slightly desaturated so characters and the cyan arm pop. They are found by the [Environment Scraper](agents/environment-scraper.md) and reviewed on the [Environment Board](https://claude.ai/artifact/5TxnhfWgdumWg5oXVUhABd).
    Agentic Documentation/art-direction.md:77: - Check: an enemy and a summon side by side must stay distinct in black and white.

- CHR-01 (weight 3): **The hero's look:** hood with two small golden horns; ornate golden mask with glowing cyan eyes, the face lost in shadow; tattered olive-green mantle over the shoulders, down to the waist; dark brown leather armour with thin gold trims; golden chains across the chest; **no long coat** (fitted trousers, buckled straps, wrapped boots); athletic build.
  Source lines:
    Agentic Documentation/art-direction.md:27: - **Hood** with two small golden horns; **ornate golden mask** with glowing cyan eyes, the face lost in shadow.
    Agentic Documentation/art-direction.md:28: - **Tattered olive-green mantle** over the shoulders, longer at the back, down to the waist.
    Agentic Documentation/art-direction.md:29: - **Dark brown leather armour** with thin gold trims; **golden chains** across the chest and kept short and tight at the belt.
    Agentic Documentation/art-direction.md:30: - **No long coat:** the outfit stops at the belt. Below it, only fitted leather trousers with buckled straps and wrapped leather boots, so the legs need no cloth animation.
    Agentic Documentation/art-direction.md:31: - **Athletic build**, close to the UE5 Manny proportions, so the rig and shared animations fit with little clipping.
    Agentic Documentation/canon.md:184: - Main character look: horned hood, ornate golden mask with glowing cyan eyes, tattered olive-green mantle, dark leather armour with gold trims and chains, no long coat (trousers, straps, wrapped boots), athletic build close to Manny; reference images/main-character.png
    Agentic Documentation/GDD-full.md:398: **The main character:** hood with small golden horns, ornate golden mask with glowing cyan eyes, tattered olive-green mantle, dark leather armour with gold trims and chains, no long coat (only fitted trousers, straps and wrapped boots below the belt, so the legs need no cloth animation), athletic build close to Manny's proportions. Only the mantle may need light physics.

- CHR-02 (weight 3): **Two different arms:** the left arm is normal, in a dark leather glove; the right arm is the dark-magic arm.
  Source lines:
    Agentic Documentation/art-direction.md:32: - **Left arm:** normal, in a dark leather glove. **Right arm:** the dark-magic arm, in **cyan-turquoise**, matching the eyes.

- CHR-03 (weight 3): **The arm is the weapon. No blade.** It is not physical: translucent, glowing dark magic, swirling spectral energy drifting off as wisps and particles, long clawed fingers. It still strikes, grabs and holds: that is how it casts, raises and reaps.
  Source lines:
    Agentic Documentation/art-direction.md:50: The player fights without a blade. The right arm is not physical: it is pure dark magic, translucent and glowing **cyan-turquoise**, made of swirling spectral energy that drifts off as wisps and particles, with long clawed fingers. Although it is not flesh, it acts like a real arm: it can **strike, grab and hold things**, which is how it casts, raises and reaps.
    Agentic Documentation/canon.md:98: - Weapon: a spectral dark-magic arm (no blade): non-physical, translucent, glowing, with wisps and clawed fingers, yet able to strike, grab and hold things; it must stand out in every animation
    Agentic Documentation/GDD-full.md:393: - The player fights with no blade. The right arm is **not physical**: translucent, glowing dark magic, swirling spectral energy that drifts off as wisps and particles, with long clawed fingers.
    Agentic Documentation/GDD-full.md:394: - It still acts like a real arm: it can **strike, grab and hold things**. That is how it casts, raises and reaps.

- CHR-04 (weight 2): **The arm is the star.** It must stand out in every animation (casting, raising, reaping, idle): every scene and description puts it in focus.
  Source lines:
    Agentic Documentation/art-direction.md:56: It is the game's visual signature and **must stand out in every animation**: casting, raising, reaping and idle all need a distinctive effect on the arm.
    Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.
    Agentic Documentation/GDD-full.md:395: - It **must stand out in every animation**: casting, raising, reaping and idle.

- CHR-05 (weight 3): **Who the hero is:** a one-armed half-breed, part dragonkin and part human, who had never wielded magic; the arm, from a pact, is his first magic and casts on its own; he wields magic only through it.
  Source lines:
    Agentic Documentation/lore.md:11: You are a half-breed, part dragonkin and part human, who lost an arm and had never wielded magic. You accepted a pact with a dark entity you know little about. It gave you a magic arm that casts spells on its own, granting you the powers of a necromancer. The arm is your first magic.
    Agentic Documentation/lore.md:19: - **The player wields magic only through the arm** the dark entity gave him in the pact.
    Agentic Documentation/lore.md:26: - **The player** — a half-breed, part dragonkin and part human. He had never wielded magic before the pact.
    Agentic Documentation/canon.md:18: - Magic: only dragonkin can wield magic (elemental, arcane, dark); a human body cannot withstand magic without special gear that cancels its side effects; the player wields magic only through the arm from the pact (designer, 2026-10-29)
    Agentic Documentation/canon.md:20: - Player: a half-breed, part dragonkin and part human; had never wielded magic before the pact; the arm is his first magic (designer, 2026-10-29)

- CHR-06 (weight 3): **The peoples of the roster:** Mage = dragonkin; Guard, Rogue, Blademaster = human; Tank and Berserker = bull warriors.
  Source lines:
    Agentic Documentation/canon.md:19: - Peoples: Mage = dragonkin; Guard, Rogue and Blademaster = human; Tank and Berserker = bull warriors. The Blademaster's gear grants him a little magic, trained to its full potential: his reflecting parry is that magic. Bull warriors are strongly resistant to magic (a counter to mages), very strong against humans, can infuse their gear or body with magic but cannot cast spells (designer, 2026-10-29)
    Agentic Documentation/lore.md:23: - **Dragonkin** — the born wielders of magic. The Mages are dragonkin.
    Agentic Documentation/lore.md:24: - **Humans** — no magic of their own. The Guards, Rogues and Blademasters are human. A few gain access to a little of it through special gear. The **Blademaster** is one of them: he owns gear that lets him use a little magic, and he has trained to push that little to its full potential. His parry, which reflects damage back, is that magic.
    Agentic Documentation/lore.md:25: - **Bull warriors** — the race of the Tanks and the Berserkers. They have a strong resistance to magic, which makes them a natural counter to mages, and their strength makes them very dangerous against humans. They can use magic, but only to infuse their gear or their own body; they cannot cast spells. Bull warriors cannot be stunned.

- CHR-07 (weight 3): **Who has magic:** only dragonkin cast. Humans have none, except the Blademaster, whose gear grants a little magic trained to its full potential: his reflecting parry. Bull warriors resist magic strongly (a counter to mages), are very strong against humans, can infuse their gear or body with magic but **never cast spells**, and **cannot be stunned**.
  Source lines:
    Agentic Documentation/lore.md:17: - **Only the dragonkin can wield magic:** elemental, arcane and dark magic alike.
    Agentic Documentation/lore.md:18: - **A human body cannot withstand magic.** Without special gear that cancels its side effects, a human cannot use it.
    Agentic Documentation/lore.md:24: - **Humans** — no magic of their own. The Guards, Rogues and Blademasters are human. A few gain access to a little of it through special gear. The **Blademaster** is one of them: he owns gear that lets him use a little magic, and he has trained to push that little to its full potential. His parry, which reflects damage back, is that magic.
    Agentic Documentation/lore.md:25: - **Bull warriors** — the race of the Tanks and the Berserkers. They have a strong resistance to magic, which makes them a natural counter to mages, and their strength makes them very dangerous against humans. They can use magic, but only to infuse their gear or their own body; they cannot cast spells. Bull warriors cannot be stunned.
    Agentic Documentation/canon.md:19: - Peoples: Mage = dragonkin; Guard, Rogue and Blademaster = human; Tank and Berserker = bull warriors. The Blademaster's gear grants him a little magic, trained to its full potential: his reflecting parry is that magic. Bull warriors are strongly resistant to magic (a counter to mages), very strong against humans, can infuse their gear or body with magic but cannot cast spells (designer, 2026-10-29)
    Agentic Documentation/canon.md:40: - Bull warriors (Tank, Berserker) cannot be stunned, as enemies and as soldiers (designer, 2026-10-29)

- CHR-08 (weight 2): **Roster looks:** Guard: sword in the right hand, round shield on the left forearm. Tank: bull head and horns, heavy spiked grey plate, torn cape and tabard (burnt orange, PAL-02), curved tower shield with a red dragon emblem, sword with glowing red veins, hooves. Blademaster: dark ornate plate, closed helm, white fur collar, tattered cloak, two-handed greatsword. Rogue: dual blades (sabres). Berserker: massive black bull-headed brute, huge horns, double-bladed axe, glowing red runes, bull skull at the belt, torn loincloth (burnt orange, PAL-02), hooves. Mage: blue-and-white scaled dragon head and hands, robe with geometric trims (burnt orange and ivory, PAL-02), staff with a blue crystal.
  Source lines:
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

- CHR-09 (weight 2): **Roster behaviour:** Guard sometimes raises its shield; Mage casts arcane bolts and a long charged spell that stuns; Rogue 1 s windup then dashes through normal mobs; Tank slow, armoured, very tough; Blademaster parries with a visible windup, sends damage back and stuns; Berserker leaps onto its target and spins a quick Whirlwind. Enemies and soldiers share the roster: a creature fights the same way once raised.
  Source lines:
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

- SET-02 (weight 2): **The opening:** he wakes in a small town; to protect the village, he raids the enemy army before it can attack. He must learn magic from scratch, starts by protecting a small village, and brings destruction to his enemies once he masters it.
  Source lines:
    Agentic Documentation/lore.md:13: You wake up in a small town. To protect the village, you raid the enemy army before it can attack. You know you must learn magic from scratch with this new power, so you are glad to start by protecting a small village, and later bring destruction to your enemies once you have mastered it.
    Agentic Documentation/GDD-full.md:81: He wakes up in a small town. To protect the village, he raids the enemy army before it can attack. He knows he must learn magic from scratch with this new power, so he is glad to start by protecting a small village, and later bring destruction to his enemies once he has mastered it.
    Agentic Documentation/canon.md:21: - Story: a one-armed half-dragonkin made a pact with an unknown dark entity for a magic arm that casts on its own; wakes in a village during a continent-wide war and raids the enemy army to protect it

- SET-03 (weight 3): **Never invent what is open.** The dark entity stays unknown (he "knows little about" it, no name, no face, no motive); the war and its factions have no names, sides or history yet. A text that names or explains any of them scores 0.
  Source lines:
    Agentic Documentation/lore.md:11: You are a half-breed, part dragonkin and part human, who lost an arm and had never wielded magic. You accepted a pact with a dark entity you know little about. It gave you a magic arm that casts spells on its own, granting you the powers of a necromancer. The arm is your first magic.
    Agentic Documentation/lore.md:28: ## Still to write
    Agentic Documentation/lore.md:29: 
    Agentic Documentation/lore.md:30: The entity, the war and its factions. See [Open questions](open-questions.md).
    Agentic Documentation/GDD-full.md:83: **To define:** the entity, the war and its factions.
    Agentic Documentation/open-questions.md:44: - [ ] Lore beyond the opening story: the entity, the war, the factions.

- SET-04 (weight 2): **Do not settle other open questions** either: the abilities given by Mages, Rogues and Berserkers, the variants, talismans' stats, the boss, the talent list, bull warriors' magic resistance as a combat rule.
  Source lines:
    Agentic Documentation/open-questions.md:7: - [ ] The two variants of each ability.
    Agentic Documentation/open-questions.md:17: - [ ] Player abilities granted by Mages, Rogues and Berserkers.
    Agentic Documentation/open-questions.md:26: - [ ] The boss of the level: design and mechanics (idea: adds spawning mid-fight to switch between single target and AoE).
    Agentic Documentation/open-questions.md:31: - [ ] Talismans: stats they boost, rarity, how many can be owned, whether found ones are kept after a death; the drop rate once fight sizes are known (target: 2–3 per completed run).
    Agentic Documentation/open-questions.md:32: - [ ] The experience curve: how much experience a run gives and how much each level needs.
    Agentic Documentation/open-questions.md:33: - [ ] The talent list, including talents that change how Souls are gained.
    Agentic Documentation/open-questions.md:34: - [ ] What each variant does.
    Agentic Documentation/open-questions.md:45: - [ ] Bull warriors cannot be stunned (decided). Beyond that, does their magic resistance become a combat rule (less damage from the player's spells, resistance to roots such as Grasp), or stay lore only?

- SET-06 (weight 2): **Every corpse is a decision:** raise it into a soldier or reap it for power.
  Source lines:
    Agentic Documentation/GDD-full.md:41: A one-armed half-dragonkin who had never cast a spell made a pact with a dark entity. The cursed arm it gave him casts on its own and turns every kill into a potential soldier. Every corpse is a choice: raise it to grow the army, or reap it to fuel your spells. Hidden stat grades and ranks turn army building into a hunt for the perfect soldier.
    Agentic Documentation/GDD-full.md:68: - **Every corpse is a decision.** Raise or Reap, and which soldiers are worth keeping.
    Agentic Documentation/GDD-full.md:184: **Every corpse is a choice: Raise it into a soldier, or Reap it for power.** Both are performed with the dark-magic arm.

- SET-07 (weight 1): **The hunt for the perfect soldier:** random names, hidden grades and visible ranks make each soldier unique.
  Source lines:
    Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
    Agentic Documentation/GDD-full.md:255: **Hunting for the right soldier is a core part of the game.**

- SET-08 (weight 1): **Style:** stylised, in the spirit of Fellowship; concept images by GPT image generation, then 3D with Meshy AI.
  Source lines:
    Agentic Documentation/canon.md:17: - Art style: stylised, in the spirit of Fellowship
    Agentic Documentation/canon.md:173: - Concepts: GPT images → 3D with Meshy AI
    Agentic Documentation/art-direction.md:7: Stylised, in the spirit of **Fellowship**. The world is Cel'ardor, a continent at war (see [Lore](lore.md)).
    Agentic Documentation/art-direction.md:8: 
    Agentic Documentation/art-direction.md:9: ## Pipeline
    Agentic Documentation/art-direction.md:10: 
    Agentic Documentation/art-direction.md:11: 1. Concept images created with GPT image generation.
    Agentic Documentation/art-direction.md:12: 2. 3D characters generated from those images with **Meshy AI**.

- SPL-02 (weight 3): **Every spell comes from the arm** and is drawn in its cyan-turquoise; aimed spells leave the hand toward the crosshair's impact point.
  Source lines:
    Agentic Documentation/canon.md:38: - Aim: fixed crosshair at the exact screen centre (0.5, 0.5) (designer, 2026-10-27, W1-GP-30); the aim trace goes from the camera through the crosshair and its impact point is the target; the spell leaves the character's hand toward that impact point (the offset between camera ray and hand is accepted); the character turns toward the aim when casting and keeps aiming during the cast (designer, 2026-10-27); a switch between raw aim and soft-target assist exists from week 1 for comparison (the final choice is still made in prototyping)
    Agentic Documentation/canon.md:72: - Spell colour (designer, 2026-11-08): when he says "verdâtre" he means the arm's cyan-turquoise
    Agentic Documentation/GDD-full.md:394: - It still acts like a real arm: it can **strike, grab and hold things**. That is how it casts, raises and reaps.

- SPL-03 (weight 2): **Unholy Impale:** a spear that forms in the air to the right of the crosshair, above the casting arm (not in the hand, not from the ground), flies with Deathbolt's trail, sinks half its length into what it hits, stays 10 s, then shrinks away.
  Source lines:
    Agentic Documentation/canon.md:69: - Unholy Impale look (designer, 2026-11-08): a spear that forms to the right of the crosshair, above the casting arm, during the cast (not in the hand; designer, 2026-11-08: FormOffset 35, 85, 75 from the caster), flies with the Deathbolt's trail, goes half its length into what it hits (wall or enemy), stays 10 s, then shrinks and is destroyed

- SPL-04 (weight 2): **Splinters:** shards of cut stone, tombstone fragments (not bone), always wrapped in the arm's effect; they burst from almost one point at the torso and fan out exactly over the 30° cone with its flat base about twice the player's width; no shard crosses to the other side.
  Source lines:
    Agentic Documentation/canon.md:70: - Splinters look (designer, 2026-11-08): shards of cut stone, tombstone fragments, always wrapped in the arm's spell effect; the shards cover exactly the cone that deals the damage, its length, angle and base (designer, 2026-11-10); they fan out from the tip of the cone: the leftmost shard flies along the left edge, the rightmost along the right edge, none crosses to the other side (designer, 2026-11-10, W2-GP-30); the shards burst from almost one point at the torso and open at the cone's angle, while the area that hits keeps its wide base (designer, 2026-11-10, W2-GP-31)
    Agentic Documentation/canon.md:80: - Splinters: instant AoE cone toward the aim, 30° wide, starting from a flat base about twice the player's width (hits enemies right next to him), rounded far edge; weak, builds Souls; 2 charges, 5 s recharge per charge (3 s during Power of Below); cone length 40 m (provisional, to check in play, designer 2026-10-29)
    Agentic Documentation/GDD-full.md:172: - **Splinters is a cone:** it hits every enemy inside a **30° cone** toward the aim. The cone does not start from a point: it starts from a **flat base about twice the player's width**, so enemies right next to him are hit too, and its far edge is rounded. It is the kit's AoE filler.

- SPL-05 (weight 2): **Rot:** a thin thread from the arm to the target; no burst at the strike or ticks, only a strong spike of smoke at the first strike; cyan-turquoise veins drawn as branching cracks (bright cyan core, deep-shadow outline) grow over the whole body in 1 s and flash at each tick; dark smoke peels off.
  Source lines:
    Agentic Documentation/canon.md:71: - Rot look (designer, 2026-11-08, W2-GP-14): cyan-turquoise veins crawl over the cursed enemy from where the curse landed and pulse brighter with each damage tick; a thin thread links the arm to the target at the cast
    Agentic Documentation/canon.md:90: - Rot (replaces Flying Filthy Dagger): instant, generates no Souls; hitscan curse on the aimed target, damage every 1 s for 10 s; can be on several enemies at once; recast on a cursed target refreshes the duration to 10 s (no stacking); look v1 from the designer's concept (2026-11-13, images/rot-concept.webp): the thread from the arm, no burst at the strike or at the ticks (designer, 2026-11-13: only the veins show the curse), but a strong spike of smoke off the body at the first strike (not on a refresh), veins growing over the whole body in 1 s and flashing at each tick, drawn as branching cracks with a bright cyan core and a deep-shadow outline (designer, 2026-11-13), dark smoke peeling off the body. Validated by the designer with thinner veins (2026-11-13, W2-GP-46): 12 damage per tick (120 over the curse), range 40 m, no cooldown; the first tick is the first hit (no damage at the cast); with nothing right under the crosshair, the enemy within 6 degrees or 1 m of it is taken

- SPL-06 (weight 3): **Raise:** the body rises slowly in smoke swirling toward the sky, levitates for 2 s while its material changes and the summon aura appears, then drops and stands as a soldier, keeping a light mist. Raising is the signature moment: its own cello motif and the strongest arm effect.
  Source lines:
    Agentic Documentation/canon.md:73: - Raise look (designer, 2026-11-08): the mob rises slowly in smoke swirling toward the sky, levitates for 2 s while its material gradually changes and the summon aura appears, then drops to the ground and is functional
    Agentic Documentation/canon.md:104: - A raised soldier rises in the full corpse mist; once standing it keeps a light mist, the rank style's soldier mist (`SummonMistSystem`): ten times fewer and smaller tongues; its outline overlay stays (designer, 2026-11-11; written here on 2026-11-16 when the Assignment 5 agent found it only in the code)
    Agentic Documentation/GDD-full.md:192: - Raising is the signature moment of the game: it has its own iconic cello motif and the strongest visual effect on the arm.

- SPL-07 (weight 2): **Hunger:** targets only the player's own soldiers; a detailed cyan 3D jaw bites; the soldier's smoke, in its rank aura colours, flies in 3 wisps to the hero and is absorbed in his chest like healing orbs.
  Source lines:
    Agentic Documentation/canon.md:74: - Hunger look (designer, 2026-11-08): a cyan-turquoise bite effect on the chosen soldier, arcs of fangs snapping shut; v1 from the designer's concept (2026-11-14, images/hunger-concept.webp): two jaws of fangs open around the soldier and snap shut in a star flash, the soldier falls, its life flies back to the hero's arm and the hero glows as he is healed. v2 (designer, 2026-11-14, W2-GP-48): a detailed 3D jaw (wrapping arc, crest of hooked spikes, curved fangs with two canines, a second row of teeth), a fast impactful bite (windup, slam past shut, recoil and swell), the soldier's own smoke (its rank aura colours) flying from its body to the hero's hand in 3 wisps along gentle arcs, their smoke few, turned and stretched along the flight (designer, 2026-11-14), absorbed in the hero's chest like healing orbs: each wisp ends there and vanishes with all its smoke at once, the smoke brakes hard and is pulled in, never going through the hero (designer, 2026-11-15), healed when the last one arrives (0.57 s after the bite). Provisional: range 30 m, bite 0.16 s after the cast; Chosen are not in the game yet
    Agentic Documentation/canon.md:89: - Hunger (replaces Death Trap): instant, aimed; targets only the player's own soldiers; hitting one of your summons consumes it, healing the player by its remaining HP; castable while moving; 10 s cooldown; the eaten soldier becomes a corpse again, revivable for 60% of its raise cost (intended loop); Chosen cannot be eaten; heal capped by the eaten soldier's rank: max 30% of player max HP (Shadow), 40% (Asset), 50% (Ace), 60% (General)

- SPL-08 (weight 2): **Reap:** after the key, left click = a mini explosion of Spirit on the corpse, sucked to the player; right click = a bite eating the corpse for the 2 s cast, bleeding at each bite, a gentle final burst of blood and cyan-turquoise magic.
  Source lines:
    Agentic Documentation/canon.md:75: - Reap look (designer, 2026-11-08; 2026-11-09, W2-GP-17): right click: the bite appears to eat the corpse for the duration of the cast; the corpse bleeds at each bite and gently explodes at the end in a mix of blood and cyan-turquoise magic. Left click (instant): a mini explosion of Spirit on the corpse, and the Spirit then flows to the player as if sucked in
    Agentic Documentation/canon.md:93: - Reap: consume a corpse for a 10 s buff (no Souls) (variants: HP regen, damage, speed), plus a mouse choice after pressing Reap: left click = 5 Spirit (instant), right click = 20% of max HP (2 s cast, stand still, pushback applies); a corpse left by Hunger can be reaped too

- SPL-09 (weight 2): **Raw Nova:** a ground circle following the aim, thick cyan-turquoise outline, the inside drawn with original dark-magic runes. **Grasp:** ghostly hands from the ground, 3 pairs of arms around each target, dark bodies with glowing outlines, scaled to the mob.
  Source lines:
    Agentic Documentation/canon.md:77: - Raw Nova zone look (designer, 2026-11-09, W2-GP-06): a thick cyan-turquoise outline, the inside drawn with original dark-magic runes
    Agentic Documentation/canon.md:85: - Raw Nova: AoE spender; a circle on the ground shows the zone during the cast and follows the aim (designer, 2026-11-08)
    Agentic Documentation/canon.md:86: - Grasp: root (designer, 2026-11-08: ground circle like Raw Nova; every target hit takes low damage and is rooted for 4 s; ghostly hands come out of the ground and grab the legs, 3 pairs of arms around each target (W2-GP-27), dark bodies with the glow on their outline, scaled to the size of the mob so it reads on every mob; no cast (W2-GP-25): pressing the key shows the zone on the ground, a left click launches it; a rooted enemy cannot walk but still turns and hits what is in reach; damage, radius, range and cooldown are provisional)

- SPL-10 (weight 2): **Swap:** a thread from the arm to the soldier over a rune; both sink into dark smoke with cyan edges; the exchange in a flash; a ring of sparks at each arrival; a shadow afterimage where each stood.
  Source lines:
    Agentic Documentation/canon.md:87: - Swap: swap places with a soldier (designer, 2026-11-08: the camera travels to the swap target first; meanwhile smoke appears on the player and the targeted summon, hiding the swap for a clean transition); look v1 from the designer's concept (2026-11-13, images/swap-concept.webp): a thread from the arm to the soldier over a rune, both sink into dark smoke with cyan edges, the exchange in a flash halfway, a ring of sparks at each arrival point, a shadow afterimage where each one stood. Validated by the designer (2026-11-13, W2-GP-45): instant, range 30 m, cooldown 15 s, 0.4 s from the cast to the exchange

- SPL-11 (weight 2): **Frenzy:** a shout; a cyan wave leaves the hero's feet and lights each soldier; the soldiers' aura doubles and a transparent red rune circle sits under each. **Power of Below:** a shout, head thrown back, cyan flames of smoke over the whole body, a thin cyan ring on the ground, stones lifted from below.
  Source lines:
    Agentic Documentation/canon.md:78: - Frenzy look (designer, 2026-11-08): a shout animation on the player; the soldiers' aura doubles in volume and a transparent red circle at their feet shows the buff
    Agentic Documentation/canon.md:79: - Power of Below look (designer, 2026-11-08): a shout animation; the arm's aura spreads over the whole body and a transparent cyan-turquoise circle sits under the character for the duration of the buff. Concept validated (designer, 2026-11-15, images/power-of-below-concept.webp): head thrown back, arms open, cyan flames of smoke over the body, a thin cyan ring on the ground, stones lifted from below. First version (2026-11-15, W2-GP-57): on Shift+R; a cyan burst at the feet, Frenzy's flames of smoke on the whole body in the arm's cyan, the cyan circle under the hero; shout animation and stones still to come
    Agentic Documentation/canon.md:88: - Frenzy: timed buff on soldiers (designer, 2026-11-15, W2-GP-54): instant, castable while moving, no cost, cooldown 60 s; every standing soldier, wherever it is; for 10 s its swings deal +30 % damage and come 30 % faster (wind-up, recovery and interval); a recast restarts the 10 s (no stacking); a soldier that falls loses it. Look v1 from the designer's concept (2026-11-15): a cyan wave leaves the hero's feet, each soldier lights up when it reaches him; the red rune circle under each soldier is validated (W2-GP-55)

- SPL-13 (weight 2): **Combat truths:** no dodge (answer a windup by stopping the cast and moving away); only stuns interrupt a cast, a hit pushes it back 1.5 s; fillers build Souls, spenders consume them; Spirit is spent only on Raise and revives.
  Source lines:
    Agentic Documentation/canon.md:29: - No dodge: enemy windups are answered by stopping a cast and moving away
    Agentic Documentation/canon.md:31: - Taking a hit pushes the current cast back by 1.5 s; each hit pushes back again (no cap on pushbacks per cast); a cast can be pushed back down to 0 s remaining and no further; only stuns interrupt a cast; after a pushback the cast cannot be pushed back again for 0.5 s (hits taken meanwhile cost nothing), a new cast starts unlocked (designer, 2026-11-07)
    Agentic Documentation/canon.md:41: - Fillers build Souls, spenders consume them
    Agentic Documentation/canon.md:52: - Spirit: spent only on Raise and revives; revive cost = 60% of that soldier's raise cost, rounded down (revivePercent on the economy/spirit doc)
    Agentic Documentation/canon.md:53: - Raise cost: Shadow 50, Asset 75, Ace 110, General 150; +10 per S grade, -10 per B grade (so 20 to 180); numbers on the Rank Odds board, economy/spirit doc; no other spell costs Spirit

- NAM-02 (weight 2): **Grades** are hidden, one per stat: Vitality, Attack, Speed; S = 1.25x, A = 1x, B = 0.75x. In the French widget: Vitalité / Attaque / Vitesse.
  Source lines:
    Agentic Documentation/canon.md:140: - Hidden grades rolled at random, one per stat: Vitality (max HP), Attack (damage), Speed (cast speed for ranged, movement speed for melee)
    Agentic Documentation/canon.md:141: - Grades: S = 1.25x, A = 1x, B = 0.75x
    Agentic Documentation/canon.md:157: - Aiming at a corpse opens a world widget above it: name, rank, grade of each stat; gold outline for elites. First version (2026-11-11): name, rank in the rank's colour, Vitalité / Attaque / Vitesse grades (S gold, A plain, B dim) and the Raise price for the player; names drawn from DT_MobNames, grades from DA_StatGrades_Tier1 (tier 1 odds); a raised soldier gets base x grade x rank

- NAM-04 (weight 1): **Army terms:** soldiers / summons, the army (10 slots, 3 golden), Chosen (brought from the collection), the collection, the base (the menu between runs), elites are captured, difficulty tiers. Screens: the army screen « Le Cortège », the group seals « Les Sceaux », the order bar « La Bascule »; orders Attack, Protect, Move.
  Source lines:
    Agentic Documentation/canon.md:105: - 10 army slots max at endgame
    Agentic Documentation/canon.md:106: - No orders: soldiers attack the first enemy they see
    Agentic Documentation/canon.md:107: - Soldier behaviour v1 (designer, 2026-11-11, W2-AI-01; provisional values): soldiers follow the player at about 4 m; they attack the nearest enemy within 20 m of them; when more than 30 m from the player they drop the fight and come back. Enemies hit the nearest of the player and the player's soldiers
    Agentic Documentation/canon.md:108: - 3 command groups, set by drag and drop in the army tab; each group's hotkey selects it and swaps the action bar to the order bar (Attack, Protect, Move), like a WoW Rogue's stealth bar; giving an order swaps back to the spells instantly; pressing the group key again swaps back without an order
    Agentic Documentation/canon.md:109: - Command groups (designer, 2026-11-17, W2-UI-09): set on the army screen (T) with the group seals (option C "Les Sceaux"); a soldier can be in several groups at once, or in none; no size limit per group; group keys Ctrl+1, Ctrl+2, Ctrl+3
    Agentic Documentation/canon.md:110: - Order bar (designer, 2026-11-17, W2-UI-11): option A "La Bascule": selecting a group flips the whole action bar; the three orders take three slots, the other slots go empty, the bar frame and a seal above it take the group colour
    Agentic Documentation/canon.md:111: - All 10 army slots are open from the start
    Agentic Documentation/canon.md:112: - Dismissing a soldier frees its slot
    Agentic Documentation/canon.md:113: - 3 golden army slots: a soldier there gives its type ability to the player as a spell
    Agentic Documentation/canon.md:114: - Orders: Attack, Protect (attack the biggest threat to the player), Move
    Agentic Documentation/canon.md:115: - Collection: winning a run adds the soldiers raised and won with; Chosen (soldiers brought from it, 0-3 by player level) stay in it whatever happens
    Agentic Documentation/canon.md:116: - Each run: bring up to 3 Chosen from the collection (none at level 1), raise the rest on the battlefield
    Agentic Documentation/canon.md:117: - Raised soldiers: join the collection on a win; lost on a defeat
    Agentic Documentation/canon.md:130: - A raised elite is captured (Pokémon-style) and sent to the collection at the base, not to the run's army; every fallen elite can be captured, with no limit per run
    Agentic Documentation/canon.md:131: - A captured elite keeps its elite status and stats, but is lost if the player loses the run (no death farming)
    Agentic Documentation/canon.md:132: - Capture works like a normal raise for now; a special capture (rhythm mini-game?) is planned for later
    Agentic Documentation/canon.md:133: - The base = the menu between runs, holding the collection: choose Chosen to bring (up to 3), talismans, difficulty
    HANDOFF.md:29: - **Écran d'armée sur T** (« Le Cortège ») + panneau sur Tab ; un soldat tombé montre son prix de résurrection (60 % du coût de Raise).
    Agentic Documentation/canon.md:109: - Command groups (designer, 2026-11-17, W2-UI-09): set on the army screen (T) with the group seals (option C "Les Sceaux"); a soldier can be in several groups at once, or in none; no size limit per group; group keys Ctrl+1, Ctrl+2, Ctrl+3
    Agentic Documentation/canon.md:110: - Order bar (designer, 2026-11-17, W2-UI-11): option A "La Bascule": selecting a group flips the whole action bar; the three orders take three slots, the other slots go empty, the bar frame and a seal above it take the group colour

- TON-01 (weight 2): **Sound words:** dark, grounded, weighty, necromantic and physical; nothing "too fantasy" or cheap: no sparkles, chimes or cartoon whooshes. Music: dark neoclassical, the cello always leads.
  Source lines:
    Agentic Documentation/audio-and-music.md:7: - **Style:** dark neoclassical. **The cello is always the lead melody.** Mood reference: [Requiem for Wonderland by Nox Cantabile](https://www.youtube.com/watch?v=rF7QvXAZkVo).
    Agentic Documentation/audio-and-music.md:16: - **Tone:** dark, grounded and weighty, necromantic and physical; nothing "too fantasy" or cheap (no sparkles, chimes, cartoon whooshes) (designer, 2026-11-07).
    Agentic Documentation/canon.md:195: - Dark neoclassical; the cello always leads the melody
    Agentic Documentation/canon.md:200: - Sound tone: dark, grounded, weighty; nothing too fantasy or cheap-sounding (designer, 2026-11-07, W1-SND-02)

- TON-02 (weight 2): **The pillars carry the text:** every corpse is a decision; skill-based casting (a cast is a commitment); the hunt for the perfect soldier; the arm is the star.
  Source lines:
    Agentic Documentation/GDD-full.md:66: ### Pillars
    Agentic Documentation/GDD-full.md:67: 
    Agentic Documentation/GDD-full.md:68: - **Every corpse is a decision.** Raise or Reap, and which soldiers are worth keeping.
    Agentic Documentation/GDD-full.md:69: - **Skill-based casting.** Abilities are aimed by the player; casting is a commitment, because you cannot move while casting.
    Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
    Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.

- TON-03 (weight 3): **Specificity (the stranger test).** A stranger must be able to tell this is Dark Touch: the text uses at least 3 anchors only this game has (a spell name, Cel'ardor, a rank name, Spirit/Souls, the cyan arm, a roster people or type). The judged half: would the text still fit another dark-fantasy game if the anchors were removed?
  Source lines:
    Agentic Documentation/GDD-full.md:39: **Dark Touch is a roguelike where a spectral dark-magic arm raises fallen enemies into your army, played with WoW-style GCD and rotation combat using aimed abilities.**
    Agentic Documentation/GDD-full.md:40: 
    Agentic Documentation/GDD-full.md:41: A one-armed half-dragonkin who had never cast a spell made a pact with a dark entity. The cursed arm it gave him casts on its own and turns every kill into a potential soldier. Every corpse is a choice: raise it to grow the army, or reap it to fuel your spells. Hidden stat grades and ranks turn army building into a hunt for the perfect soldier.
    Agentic Documentation/GDD-full.md:66: ### Pillars
    Agentic Documentation/GDD-full.md:67: 
    Agentic Documentation/GDD-full.md:68: - **Every corpse is a decision.** Raise or Reap, and which soldiers are worth keeping.
    Agentic Documentation/GDD-full.md:69: - **Skill-based casting.** Abilities are aimed by the player; casting is a commitment, because you cannot move while casting.
    Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
    Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.

- UI-01 (weight 1): **UI text style:** spell names in Marcellus SC, numbers in Barlow Semi Condensed, body and tooltips in Alegreya Sans, ivory text `#E8E2D2`, secondary text `#8E979C`.
  Source lines:
    Agentic Documentation/ui/ui_spec.md:32: | `text` | #E8E2D2 | Ivory text |
    Agentic Documentation/ui/ui_spec.md:33: | `muted` | #8E979C | Secondary text, Cancelled |
    Agentic Documentation/ui/ui_spec.md:40: | Token | Font | Use |
    Agentic Documentation/ui/ui_spec.md:41: | --- | --- | --- |
    Agentic Documentation/ui/ui_spec.md:42: | `f-display` | Marcellus SC 400 | Spell names, titles |
    Agentic Documentation/ui/ui_spec.md:43: | `f-bold` | Cinzel 600/800 | Big stylised headings (reserved) |
    Agentic Documentation/ui/ui_spec.md:44: | `f-num` | Barlow Semi Condensed 500/600 | Numbers, timers, key labels |
    Agentic Documentation/ui/ui_spec.md:45: | `f-body` | Alegreya Sans 400/500/700 | Body text, tooltips |

# The text to score
```json
{
 "items": [
  {
   "id": "guard",
   "type": "Guard",
   "people": "Human",
   "enemy": "A human footman with a sword in the right hand and a round shield on the left forearm, the steady backbone of the line. Living Guards wear warm steel plates over tan leather, with burnt-orange and ivory cloth. From time to time a Guard plants its feet and raises its shield, standing still and turning slowly to keep the blow in front of it. Every sword blow that lands on you pushes your cast back 1.5 s, because a cast is a commitment and you cannot move while casting.",
   "raised": "Its corpse is a choice: spend Spirit to raise it, or reap it to fuel your spells. To raise it, the cyan arm flares with its strongest light as its own cello motif swells, and its translucent clawed fingers hold the body while spectral wisps stream off them. The Guard rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes and the summon aura appears, then drops to the ground and stands as a soldier, wrapped in a light mist. Raised, the Guard keeps its sword, shield and footman's silhouette, but its colours drain to slate, ashen blue-grey and corpse pale, lit with cyan like the arm. Its rank shows in its aura, but its grades stay hidden: part of the hunt for the perfect soldier. It fights as it did in life, raising its shield to hold its ground, and from a golden slot it lends the player Guard: damage reduction for 1.5 s.",
   "example_name": "Konrad"
  },
  {
   "id": "mage",
   "type": "Mage",
   "people": "Dragonkin",
   "enemy": "A dragonkin, one of the born wielders of magic, with a blue-and-white scaled dragon head and hands, casting from the back of the line in a robe of burnt orange and ivory with geometric trims, a staff topped with a blue crystal in hand. It fires arcane bolts at whatever it judges its biggest threat. Now and then it holds a long charged spell that deals massive damage and stuns, and since you cannot move while casting, each bolt that hits you pushes your own cast back 1.5 s.",
   "raised": "You spend Spirit on a corpse you could have reaped instead, and the cyan arm takes the moment: under its own cello motif it blazes at its brightest, a translucent limb of swirling spectral energy whose long clawed fingers grab the Mage while wisps and particles drift off them. The body rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes and the summon aura appears, then drops to the ground and stands, keeping a light mist. Raised, the robe, staff and caster's shape stay, but the scales turn corpse pale and the robe ashen blue-grey, with the arm's cyan glowing in its eyes, veins and cracks. Its rank shows in its aura, but its grades stay hidden: part of the hunt for the perfect soldier. It still picks the biggest threat, fires arcane bolts at it, and now and then holds its long charged spell that stuns.",
   "example_name": "Lucien"
  },
  {
   "id": "rogue",
   "type": "Rogue",
   "people": "Human",
   "enemy": "A human with two blades, fast and deadly but squishier than a Guard, in light tan leather and burnt-orange cloth. A Rogue goes after the player and elites first. It telegraphs its attack with a 1 s windup, then dashes straight through normal mobs to reach its mark, so stop your cast and move away when the windup starts.",
   "raised": "Raise or Reap: if you pay the Spirit, the cyan arm becomes the focus of the scene, its translucent, glowing claws closing on the Rogue's corpse as spectral wisps peel away and the raise's cello motif plays. The Rogue rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes and the summon aura appears, then drops to the ground and stands, keeping a light mist. Raised, the Rogue keeps its lean, dual-sabre silhouette, its body slate and its cloth ashen blue-grey, with the arm's cyan glowing in its eyes, veins and cracks. Its rank shows in its aura, but its grades stay hidden: part of the hunt for the perfect soldier. It still winds up for 1 s and dashes through the crowd, now hunting the enemy's elites first.",
   "example_name": "Dante"
  },
  {
   "id": "tank",
   "type": "Tank",
   "people": "Bull warrior",
   "enemy": "A bull warrior with bull head and horns through the helm, in heavy spiked grey plate under a torn burnt-orange cape and tabard, standing on hooves behind a curved tower shield with a red dragon emblem, a sword with glowing red veins in hand. It is slow, very tough and hits hard. It cannot be stunned, and its strength crushes the humans in front of it, every blow pushing back the cast you committed to.",
   "raised": "You spend Spirit to raise its corpse rather than reap it for your spells, and the cyan arm surges to its strongest glow over its own cello motif, translucent clawed fingers holding the massive body while wisps drift off them. The Tank rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes and the summon aura appears, then drops to the ground and stands, keeping a light mist. Raised, the Tank keeps its massive horned bull frame and tower shield, but its plate goes slate and its cape and tabard ashen blue-grey, with the arm's cyan glowing in its eyes, veins and cracks. Its rank shows in its aura, but its grades stay hidden: part of the hunt for the perfect soldier. It still holds the line, unstunnable, and from a golden slot it gives the player Taunt: all nearby enemies focus the Tank, Rogues included.",
   "example_name": "Bjorn"
  },
  {
   "id": "blademaster",
   "type": "Blademaster",
   "people": "Human",
   "enemy": "An elite human class in dark ornate plate, closed helm, white fur collar and tattered cloak, wielding a two-handed greatsword: sturdy, hard-hitting and fairly fast. Its gear grants it a little magic, trained to its full potential. With a visible windup it readies a parry that sends the damage back and stuns the attacker, so watch for the stance before you strike.",
   "raised": "Its corpse is worth a hard look: spend Spirit to raise it, or reap it to fuel your spells. To raise it, the cyan arm flares with its strongest light as its own cello motif swells, its translucent clawed fingers holding the body while spectral wisps stream off them. The Blademaster rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes and the summon aura appears, then drops to the ground and stands, keeping a light mist. Raised, the Blademaster keeps its greatsword, closed helm and proud stance, its plate now slate and its cloak ashen blue-grey, with the arm's cyan glowing in its eyes, veins and cracks. Its rank shows in its aura, but its grades stay hidden: part of the hunt for the perfect soldier. It still parries with the same visible windup, and from a golden slot it gives the player Parry: an attack sent back at 2x damage.",
   "example_name": "Siegfried"
  },
  {
   "id": "berserker",
   "type": "Berserker",
   "people": "Bull warrior",
   "enemy": "A frenzied bull warrior, a massive black bull-headed brute with huge horns, glowing red runes, a bull skull at the belt, a torn burnt-orange loincloth and hooves, swinging a double-bladed axe. Like all its race it resists magic and cannot be stunned. It leaps onto its target and tears into anything nearby with Whirlwind, a quick spin that strikes everything around it.",
   "raised": "When you choose to raise rather than reap, you spend Spirit and the cyan arm takes centre stage: not flesh but swirling, translucent dark magic, it blazes at its brightest under its own cello motif, its long clawed fingers grabbing the Berserker while wisps and particles drift away. The brute rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes and the summon aura appears, then drops to the ground and stands, keeping a light mist. Raised, it keeps its hulking horned silhouette and double-bladed axe, its body slate and its loincloth ashen blue-grey, with the arm's cyan glowing in its eyes, veins and cracks. Its rank shows in its aura, but its grades stay hidden: part of the hunt for the perfect soldier. It still leaps into the enemy ranks and spins its quick Whirlwind, and it still cannot be stunned.",
   "example_name": "Ragnar"
  }
 ]
}
```

# Decided facts: canon.md, the designer's validated facts. Anything stated here is decided, not open (SET-04), and is not an invention.
# Dark Touch — Canon

Validated facts only. The Game Director reads this file first on every review.
Only the game designer validates a fact; agents may propose additions, never write them unapproved.
This is the AI-agent version of the GDD. Human versions: GDD.md (6 pages) and GDD-full.md (full reference).
Source of truth for anything not listed here: GDD-full.md and its companion documents.
When a fact changes, GDD.md, GDD-full.md and canon.md are updated together.
Last validated: 2026-10-27

## Identity
- Title: Dark Touch
- Genre: roguelike, army building, aimed WoW-style ability combat
- Engine: UE 5.8; all gameplay code in C++ written by the agents; Blueprints are thin subclasses that only assign assets; the designer builds nothing by hand
- Platform: PC, mouse and keyboard; controller may come later, so never block it
- Camera: behind and above the player, over the shoulder, zoom in and out with the mouse wheel; fixed crosshair at the exact screen centre (0.5, 0.5) (designer, 2026-10-27, W1-GP-30; supersedes the (0.5, 0.35) interpretation of W1-GP-25); spring arm socket offset (X=20, Y=50, Z=70) (Y=50 since 2026-10-27), arm length 200 by default, wheel zoom 50-600, default 200 (designer, 2026-10-27, W1-GP-29: no zoom down to 0, min 50); the mouse always controls the camera, TPS-style, no button to hold (2026-10-27)
- World: Cel'ardor (working name)
- Art style: stylised, in the spirit of Fellowship
- Magic: only dragonkin can wield magic (elemental, arcane, dark); a human body cannot withstand magic without special gear that cancels its side effects; the player wields magic only through the arm from the pact (designer, 2026-10-29)
- Peoples: Mage = dragonkin; Guard, Rogue and Blademaster = human; Tank and Berserker = bull warriors. The Blademaster's gear grants him a little magic, trained to its full potential: his reflecting parry is that magic. Bull warriors are strongly resistant to magic (a counter to mages), very strong against humans, can infuse their gear or body with magic but cannot cast spells (designer, 2026-10-29)
- Player: a half-breed, part dragonkin and part human; had never wielded magic before the pact; the arm is his first magic (designer, 2026-10-29)
- Story: a one-armed half-dragonkin made a pact with an unknown dark entity for a magic arm that casts on its own; wakes in a village during a continent-wide war and raids the enemy army to protect it

## Combat rules
- Abilities are instant or have a cast time
- All instant spells can be cast while moving (designer, 2026-10-27). "No casting while moving" applies only to spells with a cast time, except Grasp, Frenzy, Hunger and Rot (Splinters and Hunger are instant anyway)
- Global cooldown: 1 s by default, set per spell (data): Reap has its own 0.5 s GCD (designer, 2026-10-27, W1-GP-21); Power of Below 0.75 s
- Cast times: Deathbolt 1.5 s (designer, 2026-11-03; was 1.75 s); Unholy Impale and Raw Nova 2 s
- Damage and HP loss are always rounded down to whole numbers
- No dodge: enemy windups are answered by stopping a cast and moving away
- Controls: fully rebindable, bar organised freely like WoW; QWERTY and AZERTY both supported: the game adapts automatically to the connected keyboard layout, number row included (movement ZQSD on AZERTY / WASD on QWERTY, Q and D strafe, the mouse turns the character, jump kept; Deathbolt on the key labelled 3 on either layout; AZERTY/QWERTY fix validated in play by the designer, 2026-10-27, W1-GP-27); spell defaults (to be fitted around the above):  A, E, R, F, 1-5 and Shift + the same (18 slots: 12 spells, 3 golden-slot abilities, 3 command-group keys). Default bar (designer, 2026-11-15): A Rot, E Splinters, R Swap, F Reap, 1 Power of Below, 2 Raw Nova, 3 Deathbolt, 4 Unholy Impale, 5 Grasp, Shift+A Raise, Shift+E Hunger, Shift+R Frenzy
- Taking a hit pushes the current cast back by 1.5 s; each hit pushes back again (no cap on pushbacks per cast); a cast can be pushed back down to 0 s remaining and no further; only stuns interrupt a cast; after a pushback the cast cannot be pushed back again for 0.5 s (hits taken meanwhile cost nothing), a new cast starts unlocked (designer, 2026-11-07)
- A stun cancels the cast in progress, with no other penalty than the stun's duration
- The global cooldown starts at the beginning of the cast
- Spell queue, WoW-style: the next spell can be pressed shortly before the end of the GCD or the cast and fires right away (designer: very important); the queued spell's action-bar button gets a pulsing gold outline (designer, 2026-10-27); the queue is cleared by a stun and by jumping, and by moving only while a cast is in progress (moving without a cast does not clear it, so instants queued while running survive) (designer, 2026-10-27, W1-GP-26)
- Reap is no longer off the GCD: it triggers a GCD of its own, 0.5 s (designer, 2026-10-27, W1-GP-21; supersedes the earlier "Reap off GCD, castable during a cast" answer of W1-GP-09). Reap cannot be cast during another cast or during a GCD: it waits like every other spell (can be queued) (designer, 2026-10-27, W1-GP-24)
- Moving or jumping cancels a cast (shown as a discreet grey Cancelled state, distinct from a stun interruption)
- Cast-time spells are cast on the ground only and standing still: not while jumping or falling, even with no movement key held; leaving the ground cancels a cast in progress (designer, 2026-11-03)
- Aim: fixed crosshair at the exact screen centre (0.5, 0.5) (designer, 2026-10-27, W1-GP-30); the aim trace goes from the camera through the crosshair and its impact point is the target; the spell leaves the character's hand toward that impact point (the offset between camera ray and hand is accepted); the character turns toward the aim when casting and keeps aiming during the cast (designer, 2026-10-27); a switch between raw aim and soft-target assist exists from week 1 for comparison (the final choice is still made in prototyping)
- Stun sources: the Mage's long charged spell, the Blademaster's parry
- Bull warriors (Tank, Berserker) cannot be stunned, as enemies and as soldiers (designer, 2026-10-29)
- Fillers build Souls, spenders consume them

## Resources
- Week 1 provisional numbers (designer, 2026-10-27): player HP 1000, training dummy HP 400 (it dies and respawns), player movement = WoW values (see the movement line, W1-GP-31), Deathbolt 60 base damage, infinite range, fast projectile speed (placeholder, designer will tune)
- Week 1 provisional values, confirmed as provisional (designer, 2026-10-27, W1-GP-20; to adjust after playing): spell queue window 0.4 s; soft-target assist angle 6 degrees, 150 cm around the ray, range 5000 cm; projectile 5000 cm/s, lifetime 10 s, radius 10 cm; dummy respawn 3 s; mouse wheel 50 cm per notch; debug hit 10 damage, debug stun 2 s; enemy overhead HP bar (designer, 2026-10-27, W1-UI-28): 120 x 12 px, 125 cm above the base, visible up to 5000 cm (50 m, designer 2026-10-29), hidden on death, full on revive, no value text
- Movement copies WoW (designer, 2026-10-27, W1-GP-31; 1 yd = 91.44 cm; WoW values, to confirm in game; the Gameplay Programmer may adjust a value after checking sources): run forward, strafe and backward all 640 cm/s (7 yd/s; no backpedal speed, W1-GP-32), gravity 1764 cm/s² (GravityScale 1.80, 19.29 yd/s²), jump take-off 727 cm/s (7.96 yd/s, about a 1.5 m jump), terminal fall speed 5500 cm/s (60.15 yd/s), no air control (trajectory locked at take-off; turning in the air does not change velocity), instant start and stop on the ground
- Facing while moving (designer, 2026-10-27, W1-GP-32): moving backward is as fast as forward (640 cm/s) and the character turns around to face its movement direction and runs toward the camera (no backpedal walk); forward and strafe (Q/D) still face the camera. When casting, the character turns toward the aim; an instant cast while running backward turns to the crosshair to fire, then resumes (main-session default, to confirm in play). Transition animations (180° pivot, turn in place) are being searched by the Animation Scraper.
- HUD layout (designer, 2026-10-27): player HP bar below the action bar; enemy HP bars above their heads (world widget); the week-1 HP bar and 12-slot action bar are provisional, the full HUD frame comes later
- Mouse and action bar (designer, 2026-11-08, for now): right click shows the cursor and the camera stops following the mouse; right click again hides it. With the cursor shown, spells are dragged between action bar slots (swap); the keys stay on the slots
- Pause menu (designer, 2026-11-08): Escape freezes the game and opens Continue, Settings (mouse sensitivity, volume, graphics quality, display), Quit
- Spirit: max 100 at level 1, +20 per player level (380 at level 15)
- Spirit: spent only on Raise and revives; revive cost = 60% of that soldier's raise cost, rounded down (revivePercent on the economy/spirit doc)
- Raise cost: Shadow 50, Asset 75, Ace 110, General 150; +10 per S grade, -10 per B grade (so 20 to 180); numbers on the Rank Odds board, economy/spirit doc; no other spell costs Spirit
- Spirit gains: 50 on entering each section (up to the cap), 5 per Reap, some variant passives; this exchange rate is intended; target: about 2-3 raises per section at tier 1; at tier 20 about 2-3 Generals per section
- HP: no regeneration over time; healed by Hunger and by Reap for HP (2 s cast, 20% of max HP)
- Spirit never regenerates over time; regained a little at each new section, by Reap, and by some variant passives
- Souls: short-loop resource, Soul Shard-style; kills and Reap give no Souls
- Souls: max 6; each spender costs 3; Deathbolt gives 1; Splinters gives 1 (2 with a proc); Rot gives 0; Souls are given only when the spell hits a target, once per cast, a miss or a wall gives none (designer, 2026-11-08)
- No currency: no gold, no shop

## Abilities
- Names are final; Death Nova was renamed Raw Nova and Deathbolt keeps its name (designer, 2026-10-29)
- Aimed: Deathbolt, Unholy Impale, Rot (hitscan), Swap, Raise, Reap (soft targeting decided in prototyping)
- Cone toward the aim: Splinters. Ground circle: Raw Nova, Grasp. Aimed: Hunger
- 7 spells at the start (Deathbolt, Unholy Impale, Splinters, Raw Nova, Raise, Reap, Hunger); 5 unlocked by player level (Grasp, Swap, Frenzy, Rot, Power of Below)
- Variants are equipped in variant slots unlocked by player level (6 by level 15); one variant per spell at most
- Deathbolt: single-target cast-time filler, last in priority
- Unholy Impale: single-target spender
- Unholy Impale look (designer, 2026-11-08): a spear that forms to the right of the crosshair, above the casting arm, during the cast (not in the hand; designer, 2026-11-08: FormOffset 35, 85, 75 from the caster), flies with the Deathbolt's trail, goes half its length into what it hits (wall or enemy), stays 10 s, then shrinks and is destroyed
- Splinters look (designer, 2026-11-08): shards of cut stone, tombstone fragments, always wrapped in the arm's spell effect; the shards cover exactly the cone that deals the damage, its length, angle and base (designer, 2026-11-10); they fan out from the tip of the cone: the leftmost shard flies along the left edge, the rightmost along the right edge, none crosses to the other side (designer, 2026-11-10, W2-GP-30); the shards burst from almost one point at the torso and open at the cone's angle, while the area that hits keeps its wide base (designer, 2026-11-10, W2-GP-31)
- Rot look (designer, 2026-11-08, W2-GP-14): cyan-turquoise veins crawl over the cursed enemy from where the curse landed and pulse brighter with each damage tick; a thin thread links the arm to the target at the cast
- Spell colour (designer, 2026-11-08): when he says "verdâtre" he means the arm's cyan-turquoise
- Raise look (designer, 2026-11-08): the mob rises slowly in smoke swirling toward the sky, levitates for 2 s while its material gradually changes and the summon aura appears, then drops to the ground and is functional
- Hunger look (designer, 2026-11-08): a cyan-turquoise bite effect on the chosen soldier, arcs of fangs snapping shut; v1 from the designer's concept (2026-11-14, images/hunger-concept.webp): two jaws of fangs open around the soldier and snap shut in a star flash, the soldier falls, its life flies back to the hero's arm and the hero glows as he is healed. v2 (designer, 2026-11-14, W2-GP-48): a detailed 3D jaw (wrapping arc, crest of hooked spikes, curved fangs with two canines, a second row of teeth), a fast impactful bite (windup, slam past shut, recoil and swell), the soldier's own smoke (its rank aura colours) flying from its body to the hero's hand in 3 wisps along gentle arcs, their smoke few, turned and stretched along the flight (designer, 2026-11-14), absorbed in the hero's chest like healing orbs: each wisp ends there and vanishes with all its smoke at once, the smoke brakes hard and is pulled in, never going through the hero (designer, 2026-11-15), healed when the last one arrives (0.57 s after the bite). Provisional: range 30 m, bite 0.16 s after the cast; Chosen are not in the game yet
- Reap look (designer, 2026-11-08; 2026-11-09, W2-GP-17): right click: the bite appears to eat the corpse for the duration of the cast; the corpse bleeds at each bite and gently explodes at the end in a mix of blood and cyan-turquoise magic. Left click (instant): a mini explosion of Spirit on the corpse, and the Spirit then flows to the player as if sucked in
- Souls gauge (designer, 2026-11-09): during a spender's cast, the shards it will use pulse between low opacities to read as about to be spent, including when spells are chained (W2-GP-22, validated); a gained shard has a clearly visible flash (validated)
- Raw Nova zone look (designer, 2026-11-09, W2-GP-06): a thick cyan-turquoise outline, the inside drawn with original dark-magic runes
- Frenzy look (designer, 2026-11-08): a shout animation on the player; the soldiers' aura doubles in volume and a transparent red circle at their feet shows the buff
- Power of Below look (designer, 2026-11-08): a shout animation; the arm's aura spreads over the whole body and a transparent cyan-turquoise circle sits under the character for the duration of the buff. Concept validated (designer, 2026-11-15, images/power-of-below-concept.webp): head thrown back, arms open, cyan flames of smoke over the body, a thin cyan ring on the ground, stones lifted from below. First version (2026-11-15, W2-GP-57): on Shift+R; a cyan burst at the feet, Frenzy's flames of smoke on the whole body in the arm's cyan, the cyan circle under the hero; shout animation and stones still to come
- Splinters: instant AoE cone toward the aim, 30° wide, starting from a flat base about twice the player's width (hits enemies right next to him), rounded far edge; weak, builds Souls; 2 charges, 5 s recharge per charge (3 s during Power of Below); cone length 40 m (provisional, to check in play, designer 2026-10-29)
- Splinters proc: any player hit except Splinters' own has 10% chance to grant a free Splinters charge and double its next hit; Rot's first hit 10%, later Rot ticks 1%; soldiers' hits never proc
- Splinters: up to 2 procs held, so at most both charges are empowered; never more than 2 charges, never more than double damage per charge
- Free spender proc: each enemy hit by Splinters has 5% chance to make the next spender cost no Souls; only one stored; AoE dominating the rotation is intended
- Splinters proc empowers the charge it grants; with 2 charges already, it empowers an existing charge; with 2 procs active, a third proc is lost
- Raw Nova: AoE spender; a circle on the ground shows the zone during the cast and follows the aim (designer, 2026-11-08)
- Grasp: root (designer, 2026-11-08: ground circle like Raw Nova; every target hit takes low damage and is rooted for 4 s; ghostly hands come out of the ground and grab the legs, 3 pairs of arms around each target (W2-GP-27), dark bodies with the glow on their outline, scaled to the size of the mob so it reads on every mob; no cast (W2-GP-25): pressing the key shows the zone on the ground, a left click launches it; a rooted enemy cannot walk but still turns and hits what is in reach; damage, radius, range and cooldown are provisional)
- Swap: swap places with a soldier (designer, 2026-11-08: the camera travels to the swap target first; meanwhile smoke appears on the player and the targeted summon, hiding the swap for a clean transition); look v1 from the designer's concept (2026-11-13, images/swap-concept.webp): a thread from the arm to the soldier over a rune, both sink into dark smoke with cyan edges, the exchange in a flash halfway, a ring of sparks at each arrival point, a shadow afterimage where each one stood. Validated by the designer (2026-11-13, W2-GP-45): instant, range 30 m, cooldown 15 s, 0.4 s from the cast to the exchange
- Frenzy: timed buff on soldiers (designer, 2026-11-15, W2-GP-54): instant, castable while moving, no cost, cooldown 60 s; every standing soldier, wherever it is; for 10 s its swings deal +30 % damage and come 30 % faster (wind-up, recovery and interval); a recast restarts the 10 s (no stacking); a soldier that falls loses it. Look v1 from the designer's concept (2026-11-15): a cyan wave leaves the hero's feet, each soldier lights up when it reaches him; the red rune circle under each soldier is validated (W2-GP-55)
- Hunger (replaces Death Trap): instant, aimed; targets only the player's own soldiers; hitting one of your summons consumes it, healing the player by its remaining HP; castable while moving; 10 s cooldown; the eaten soldier becomes a corpse again, revivable for 60% of its raise cost (intended loop); Chosen cannot be eaten; heal capped by the eaten soldier's rank: max 30% of player max HP (Shadow), 40% (Asset), 50% (Ace), 60% (General)
- Rot (replaces Flying Filthy Dagger): instant, generates no Souls; hitscan curse on the aimed target, damage every 1 s for 10 s; can be on several enemies at once; recast on a cursed target refreshes the duration to 10 s (no stacking); look v1 from the designer's concept (2026-11-13, images/rot-concept.webp): the thread from the arm, no burst at the strike or at the ticks (designer, 2026-11-13: only the veins show the curse), but a strong spike of smoke off the body at the first strike (not on a refresh), veins growing over the whole body in 1 s and flashing at each tick, drawn as branching cracks with a bright cyan core and a deep-shadow outline (designer, 2026-11-13), dark smoke peeling off the body. Validated by the designer with thinner veins (2026-11-13, W2-GP-46): 12 damage per tick (120 over the curse), range 40 m, no cooldown; the first tick is the first hit (no damage at the cast); with nothing right under the crosshair, the enemy within 6 degrees or 1 m of it is taken
- Power of Below: personal offensive cooldown; GCD 0.75 s, cast times halved, spenders instant, Splinters recharge 3 s; lasts 15 s, cooldown 120 s (provisional, designer 2026-10-29); unlocked by player level (Level Unlocks board)
- Base rotation (no talismans): spender (Unholy Impale ST / Raw Nova AoE) if Souls capped (never overcap) > Splinters with proc > spender > Rot on main target if not cursed > Splinters > Deathbolt
- Reap: consume a corpse for a 10 s buff (no Souls) (variants: HP regen, damage, speed), plus a mouse choice after pressing Reap: left click = 5 Spirit (instant), right click = 20% of max HP (2 s cast, stand still, pushback applies); a corpse left by Hunger can be reaped too
- Reap base buff (no Reap variant equipped): every army soldier heals 1% of its HP per second for 10 s
- Each ability has 2 unlockable variants (Reap has 3); variants not yet defined

## Army
- Weapon: a spectral dark-magic arm (no blade): non-physical, translucent, glowing, with wisps and clawed fingers, yet able to strike, grab and hold things; it must stand out in every animation
- Raise: performed with the dark-magic arm, cost by rank and grades, cast time, must be close; any rank the player meets can be raised, once the player can afford it: early on a General (150) costs more than the Spirit cap (100 at level 1), so Generals cannot be raised at first, and the game shows it clearly (intended; designer, 2026-11-11, W2-GP-38). The same holds for the Ace (110): at level 1 only Shadow (50) and Asset (75) can be raised; Ace from level 2 (max 120), General from level 4 (max 160) (intended; designer, 2026-11-11, W2-GP-40)
- Raise and Reap, provisional (designer, 2026-11-11, W2-GP-37): Raise 2 s cast, range 8 m; Reap range 8 m
- Corpse spells target the corpse under the crosshair within their range (the visible body, which a death throw can carry away from where the unit died); that corpse's aura glows brighter while aimed. A raised soldier stands where its body lay (first version, 2026-11-11, W2-GP-36)
- Right click: shows the cursor (2026-11-08), except while the Reap key waits for its mouse choice: then it is Reap's right click (validated, designer, 2026-11-11, W2-GP-41)
- A raised soldier keeps its rank aura, stronger, with the cold summon palette washed over its body; the player's spells pass through and never hurt its own soldiers (first version, 2026-11-11)
- A raised soldier rises in the full corpse mist; once standing it keeps a light mist, the rank style's soldier mist (`SummonMistSystem`): ten times fewer and smaller tongues; its outline overlay stays (designer, 2026-11-11; written here on 2026-11-16 when the Assignment 5 agent found it only in the code)
- 10 army slots max at endgame
- No orders: soldiers attack the first enemy they see
- Soldier behaviour v1 (designer, 2026-11-11, W2-AI-01; provisional values): soldiers follow the player at about 4 m; they attack the nearest enemy within 20 m of them; when more than 30 m from the player they drop the fight and come back. Enemies hit the nearest of the player and the player's soldiers
- 3 command groups, set by drag and drop in the army tab; each group's hotkey selects it and swaps the action bar to the order bar (Attack, Protect, Move), like a WoW Rogue's stealth bar; giving an order swaps back to the spells instantly; pressing the group key again swaps back without an order
- Command groups (designer, 2026-11-17, W2-UI-09): set on the army screen (T) with the group seals (option C "Les Sceaux"); a soldier can be in several groups at once, or in none; no size limit per group; group keys Ctrl+1, Ctrl+2, Ctrl+3
- Order bar (designer, 2026-11-17, W2-UI-11): option A "La Bascule": selecting a group flips the whole action bar; the three orders take three slots, the other slots go empty, the bar frame and a seal above it take the group colour
- All 10 army slots are open from the start
- Dismissing a soldier frees its slot
- 3 golden army slots: a soldier there gives its type ability to the player as a spell
- Orders: Attack, Protect (attack the biggest threat to the player), Move
- Collection: winning a run adds the soldiers raised and won with; Chosen (soldiers brought from it, 0-3 by player level) stay in it whatever happens
- Each run: bring up to 3 Chosen from the collection (none at level 1), raise the rest on the battlefield
- Raised soldiers: join the collection on a win; lost on a defeat
- Any fallen soldier can be revived for 60% of its raise cost, during combat too: casting Raise on a dead summon revives it (designer, 2026-10-29); a raised soldier not revived before leaving the current section is lost for the run
- All kept soldiers revive automatically when a run ends

## Soldier roster (enemies and soldiers share it)
- Guard: sword and shield footman; sometimes shields up (stands, turns slowly). Combat block v1 (provisional, designer 2026-11-07): 500 HP, sword 40 damage every 2.5 s (was 2 s), reach 2 m, notices the player at 20 m, the player's walking speed; the corpse stays after death. Player ability: Guard, damage reduction for 1.5 s Look (designer, 2026-11-11, W2-ANIM-01/02): Meshy model rigged by AccuRIG, sword in the right hand, round shield on the left forearm (boss out), Mixamo sword-and-shield idle and two slashes timed so the blade lands with the damage. Spacing (designer, 2026-11-11, W2-GP-33): mobs attacking the same target take free places in a circle around it, with a light push between mobs too close; beyond the free places the extra mobs press in and may overlap a little. Deaths (designer, 2026-11-11, W2-ANIM-03): seven Mixamo deaths, one at random; the body ends where the animation lays it
- Mage: ranged arcane bolts; occasional long charged spell for massive damage that stuns; focuses its biggest threat. Player ability: TBD
- Rogue: dual blades, fast, high damage, squishier than Guards; focuses player and elites; 1 s windup then dash through normal mobs. Player ability: TBD. Look (designer, 2026-11-12, W2-ANIM-04): Meshy model with clean fingers ("Shadowbound Ranger") rigged by AccuRIG, on its own skeleton, posed from Manny; not an enemy in the level yet
- Tank (bull warrior, cannot be stunned): armoured, slow, hits hard, very tough. Player ability: Taunt (all nearby enemies focus the Tank, Rogues included). Look (designer, 2026-11-12, W2-ANIM-05/06): Meshy model rigged by AccuRIG (2.50 m), neck and head kept in its own forward-leaning pose (not aligned to Manny's upright neck); sword in the right hand, curved tower shield on the left forearm; own Mixamo sword-and-shield idle, run and slash re-exported with Character Arm-Space 90 for its build. Numbers: a copy of the Guard's for now (DA_Enemy_Tank, placeholder)
- Blademaster: two-handed, sturdy, hits hard, fairly fast; occasional parry with a visible windup, sends damage back and stuns. Player ability: Parry (sends an attack back at 2x damage). Look (designer, 2026-11-12, W2-ANIM-07): Meshy model rigged by AccuRIG (2.00 m), on its own skeleton, posed from Manny; greatsword held two-handed (blade up), Mixamo great-sword idle, run and slash. Charge attack (designer, 2026-11-12): running in, he launches the Mixamo "High Spin Attack" when the gap left (capsule edge to edge) is between the distance the clip carries him by its hit (2.26 m) and that distance plus his reach, so the blade lands in reach; the clip plays in place and the game moves him along its measured travel. Numbers: a copy of the Guard's for now (DA_Enemy_Blademaster, placeholder)
- Idle break (designer, 2026-11-12): a unit with an idle-break clip (the Blademaster first) plays it after a random 10 to 20 s with nothing happening to it, enemy or soldier (no target, standing still, no swing); anything happening restarts the count and stops the clip
- Berserker (bull warrior, cannot be stunned): leaps onto its target; Whirlwind, a quick simple AoE around itself (not a long channel). Targeting: fights melee soldiers first, the strongest first (designer, 2026-10-29); leap range and Whirlwind details TBD. Player ability: TBD
- Elites: any mob can be one; aura, slightly different palette, stat boost
- A raised elite is captured (Pokémon-style) and sent to the collection at the base, not to the run's army; every fallen elite can be captured, with no limit per run
- A captured elite keeps its elite status and stats, but is lost if the player loses the run (no death farming)
- Capture works like a normal raise for now; a special capture (rhythm mini-game?) is planned for later
- The base = the menu between runs, holding the collection: choose Chosen to bring (up to 3), talismans, difficulty
- Player level: max 15; levels 2-15 unlock 5 spells, 6 variant slots, 3 Chosen slots (first at level 2) (order on the Level Unlocks board); levels are gained at the end of a run; experience is kept even on a lost run
- At the base, a Rename button lets the player rename any soldier (optional)

## Names and grades
- Every mob gets a random name from a list of 200 European first names (data/mob-names.csv)
- Alive, all mobs of a type share the same stats
- Hidden grades rolled at random, one per stat: Vitality (max HP), Attack (damage), Speed (cast speed for ranged, movement speed for melee)
- Grades: S = 1.25x, A = 1x, B = 0.75x
- Rank (Solo Leveling-inspired): Shadow = 1, Asset = 2, Ace = 3, General = 4; boosts all stats, never changes grades
- A better rank almost always means a better soldier (intended); grades decide within a rank
- Difficulty tiers are endless; tier 20 = top end game; beating a tier unlocks the next
- Up to tier 20, enemies get stronger through their number and ranks
- Above tier 20: odds and enemy numbers stay as at tier 20; each tier adds +20% damage and HP to every enemy (21: +20%, 22: +40%...); enemies only, not kept when raised or captured
- Enemies per fight: a random number in a range per tier (2-3 at tier 1, 12-15 at tier 20), on the Rank Odds board
- Ranks by tier: Asset from tier 3, Ace from tier 8, General from tier 14; exact rank and grade odds live on the Rank Odds board (source of truth)
- A Chosen above the tier's highest rank fights at that rank
- "Level" means only the player's level (1-15); ranks use a rank number (1-4)
- Effective stat = (Base x Grade) x (1 + (Rank number − 1) x 0.5): Shadow 1x, Asset 1.5x, Ace 2x, General 2.5x
- Rank on enemies: shown on the health bar (default modern WoW retail nameplate style), no effect on the body
- Enemy health bars (designer, 2026-10-29): shown within 50 m of the player; elites have a gold frame; no name over a living mob; the name appears in the widget frame after its death, and when the unit is selected with a left click; a rank symbol sits left of the bar: circle = Shadow, rhombus = Asset, rounded square = Ace, faceted diamond (gem) = General (first version validated in game, designer, 2026-11-11, W2-UI-05; shapes and size tweakable in DA_RankStyle and WBP_OverheadBar)
- Elites: gold outline on the health bar
- Rank on corpses: faint aura, weaker than on summons but visible. Look (designer, 2026-11-11, concept): once the body lies still, a glowing rim hugging the corpse's silhouette and thin tongues of mist curling up from it, in the rank's colour (Shadow pale green kept away from the arm's cyan, Asset purple, Ace black with a silver edge, General deep red with a black outline); each tongue is born small and transparent, then grows and fades in, so none pops in (W2-GP-35); nothing on the living. For now each placed enemy has a fixed rank set on it in the level
- Rank on summons: an aura that dominates the summon palette
- Aiming at a corpse opens a world widget above it: name, rank, grade of each stat; gold outline for elites. First version (2026-11-11): name, rank in the rank's colour, Vitalité / Attaque / Vitesse grades (S gold, A plain, B dim) and the Raise price for the player; names drawn from DT_MobNames, grades from DA_StatGrades_Tier1 (tier 1 odds); a raised soldier gets base x grade x rank
- Holding Alt shows all health bars and all corpse widgets at once
- Higher difficulty tiers: better odds of high grades

## Gear
- Talismans only, no armour: found in hidden chests or dropped by foes
- Talisman target: 2–3 new talismans unlocked per completed run (drop rate set once fight sizes are known)
- Equip 2 before a run; each boosts the stats of one specific spell

## Run
- Current scope: one level with a boss at the end
- The level is outdoors, 5 sections per run, each of about 5 fights, cleared one after another; no going back to a previous section
- Win: kill the boss. Lose: player HP reaches 0
- Difficulty tiers like Mythic+: stronger mobs, better grade odds, more experience

## Art
- Concepts: GPT images → 3D with Meshy AI
- Animations are authored on the UE5 Mannequin skeleton (SK_Mannequin); a character on another skeleton (the Hero) plays them through an IK Retargeter at runtime
- Python Editor Script Plugin enabled (designer 2026-10-28, W1-TD-42) for editor tooling only: import, naming, cutting and retargeting of animations (Mixamo/GASP → Manny); no gameplay logic in Python, gameplay stays C++
- Hit reactions (designer 2026-10-28, W1-ANIM-44): only the Mixamo "Small" reacts are used, never the "Large" ones; damage feedback must never make the character or mobs step back (in-place, upper body)
- GASP clips: the agent selects the ~40 needed M_Neutral_* clips by script (exact names from the inventory) and migrates them itself, headless (W1-ANIM-43)
- Mixamo clips are converted to the UE5 Mannequin skeleton with Mixamo Converter before import (designer's pipeline, 2026-10-28, W1-ANIM-45): imported directly onto SKM_Manny_Simple / SK_Mannequin, no skinned FBX and no IK retarget; source folder %USERPROFILE%\Desktop\Mixamo's DarkTouch Assets
- Animation sources, week 1 (2026-10-28): GASP (Epic, Unreal-only licence) for locomotion, pivots, turns, jumps; Rokoko free magic pack + Mixamo for one-hand casts; Mixamo in-place "React" clips for hit reactions, played on the upper body through a per-bone layered blend so the character keeps running; free sources first, no paid packs for now; raw source art (FBX) in UE5 Project/SourceArt/ is never committed (ignored in git, designer 2026-10-28, W1-ANIM-41), only imported .uasset files are
- Player = 1 skeletal mesh (body and cursed arm together, 1 material) shown by the player; designer 2026-11-02: the 2-mesh split caused more problems than it solved
- Hero rigged by AccuRIG (designer 2026-11-02, W1-ANIM-59 option C): Meshy v4 model (Art/Characters/Hero_Meshy_v4: short mantle on the shoulders, no strips down to the hips; cloth simulation later only on the mantle fringes, designer 2026-11-02), AccuRIG rig with Unreal bone names on its OWN skeleton (SK_Hero_AR, SKM_Hero_AR, MI_Hero_v4); the player runs the animation on a hidden SKM_Manny_Simple and the visible Hero copies the pose at runtime through RTG_Manny_to_Hero (C++ URetargetFromParentAnimInstance); all Manny/Mixamo/GASP clips stay on SK_Mannequin. No cloth simulation for now. Before any rig hand-over: the test bench (9 clips, close-ups of hands, elbows, neck, shoulders, cloak) is rendered and checked. The previous Hero (SKM_Hero, hero_v2) stays in the project, unused
- The Hero AccuRIG v4 setup is validated (designer 2026-11-02, W1-ANIM-60). Next: Chaos Cloth on the mantle fringes only (SKM_Hero_AR), done by the main animation session.
- Player locomotion for now: the UE5 template clips (MM_Idle, MF_Unarmed_Jog_*, MM_Jump / Fall_Loop / Land), turn in place off; the GASP clips stay in the project, unused (designer 2026-11-02)
- Main character look: horned hood, ornate golden mask with glowing cyan eyes, tattered olive-green mantle, dark leather armour with gold trims and chains, no long coat (trousers, straps, wrapped boots), athletic build close to Manny; reference images/main-character.png
- The dark-magic arm is cyan-turquoise
- Rank colours: Shadow pale green, Asset purple, Ace black with thin silver edge, General deep red with black outline
- Summon aura: overlay on the skeletal mesh material + small smoke, dominates the base material
- Enemy palette (warm): burnt orange #C8641E, ivory #E8DCC0, warm steel #9A9590, tan leather #8A5A34, warm skin #C99A7A
- Summon palette (cold): slate #5E6670, ashen blue-grey #3E4650, corpse pale #A9B0B0, emissive cyan #3FE0D0
- One material per type; a Raised parameter switches enemy palette to summon palette
- Elites: enemy palette, richer: darker saturated orange, dark-bronze armour, bigger trims
- Enemy cloth for every type (designer, 2026-11-23, W2-GD-03, found by the Assignment 6 loop): the warm palette wins on cloth over a type's reference colours: the Mage's robe is burnt orange and ivory, the Tank's cape and tabard burnt orange; the type references (art-direction.md) keep the shapes, not the cloth colours

## Audio
- Dark neoclassical; the cello always leads the melody
- No phonk for now; tested only if the music lacks impact (designer, 2026-10-29)
- Adaptive layers: exploration, combat, boss
- Raising a soldier has an iconic cello motif
- Sound effects: generated by the designer on ElevenLabs from the Sound Designer's prompts, on a plan that allows commercial use; tracked in review/sons.csv (designer, 2026-11-07; was: free sound banks CC0, Pixabay, CC-BY)
- Sound tone: dark, grounded, weighty; nothing too fantasy or cheap-sounding (designer, 2026-11-07, W1-SND-02)

## Production rules
- Course end date: 24 November 2026 (designer, 2026-11-07); the demo must be playable by then (the plan assumed 13 December)
- Whole first, then polish: a feature is added complete in a first version on every layer (code, UI, feel and VFX, animation, audio, level); polish comes after
- Everything must be reusable in a future project: generic systems as C++ Actor Components driven by data tables or data assets, UInterfaces, delegates and Gameplay Tags; an automation test for every rule with a number
- Generic systems in the C++ plugin Plugins/GameSystems/ (one module per system); Dark Touch code in Source/DarkTouch/, content in /Game/DarkTouch/; the plugin never references the game module
- Generic names; a README.md per system; systems.md marks each system reusable or game-specific
- Assets (animations, sounds, music) only under licences that allow reuse; source and licence recorded
- Verify before handing over: build the C++ and fix every error and warning, relaunch the editor, run the automation tests, compile and save any Blueprint touched, PIE smoke test when gameplay changed, read the log and crash reports; fix it yourself; never hide an error; after 3 failed tries report it to the designer (rules in the UE5 project's CLAUDE.md, enforced by a hook)

## Tuning boards (source of truth for data tables)
- Level Unlocks board: https://claude.ai/artifact/NqX8sL4fDcjPXyauHew4vz (ArtifactData collection "progression", doc "order": unlocks for levels 2-15 in order)
- Rank Odds board: https://claude.ai/artifact/DfuKmSVMsquH5RjLVcJHt3 (ArtifactData collection "tiers", one doc per tier, plus collection "economy", doc "spirit": raise costs by rank, grade adjustments, revive % of raise cost (revivePercent), section entry, reap, max Spirit base and per level; tiers docs: enemiesMin, enemiesMax, then shadow, asset, ace, general, gradeS, gradeA, gradeB as whole %)
- Tiers above the last row use the last row's odds

## Validated assets
(Add one line per validated asset: name, file, date.)
- Main character concept, front and back: images/main-character.png, 2026-10-22

