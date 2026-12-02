# Request: B_bestiary_05_evaluate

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

- PAL-02 (weight 2): **Living enemies are warm:** tabards and cloth burnt orange `#C8641E`, secondary cloth ivory `#E8DCC0`, armour warm steel `#9A9590`, leather tan `#8A5A34`, skin warm flesh `#C99A7A`. Orange goes on **cloth**, not on armour.
  Source lines:
    Agentic Documentation/art-direction.md:66: | Enemies (living) | Hex | Summons (raised) | Hex |
    Agentic Documentation/art-direction.md:67: | --- | --- | --- | --- |
    Agentic Documentation/art-direction.md:68: | Tabards and cloth: burnt orange | `#C8641E` | Body and armour: slate grey | `#5E6670` |
    Agentic Documentation/art-direction.md:69: | Secondary cloth: ivory | `#E8DCC0` | Cloth: ashen blue-grey | `#3E4650` |
    Agentic Documentation/art-direction.md:70: | Armour: warm steel | `#9A9590` | Skin: corpse pale | `#A9B0B0` |
    Agentic Documentation/art-direction.md:71: | Leather: tan | `#8A5A34` | Eyes, veins, cracks (emissive): the arm's cyan | `#3FE0D0` |
    Agentic Documentation/art-direction.md:72: | Skin: warm flesh | `#C99A7A` | | |
    Agentic Documentation/canon.md:188: - Enemy palette (warm): burnt orange #C8641E, ivory #E8DCC0, warm steel #9A9590, tan leather #8A5A34, warm skin #C99A7A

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
    Agentic Documentation/art-direction.md:80: Each rank has a colour:
    Agentic Documentation/art-direction.md:81: 
    Agentic Documentation/art-direction.md:82: | Rank | Colour |
    Agentic Documentation/art-direction.md:83: | --- | --- |
    Agentic Documentation/art-direction.md:84: | Shadow | Pale green |
    Agentic Documentation/art-direction.md:85: | Asset | Purple |
    Agentic Documentation/art-direction.md:86: | Ace | Black, with a thin silver edge so it reads on dark shapes |
    Agentic Documentation/art-direction.md:87: | General | Deep red with a black outline, kept distinct from the enemies' orange |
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
    Agentic Documentation/art-direction.md:89: - **On enemies:** no effect on the body. The rank shows on the **health bar**, styled like the default modern WoW (retail) nameplate health bar, with no add-ons. **Elites** get a **gold outline** on their health bar.
    Agentic Documentation/art-direction.md:90: - **On corpses:** a **faint aura**, weaker than on summons but still visible, so the player can scan the battlefield for good ranks. Aiming at a corpse opens a world widget above it with its name, rank and stat grades (gold outline for elites); holding **Alt** shows every health bar and corpse widget at once.
    Agentic Documentation/art-direction.md:91: - **On summons:** the rank is an **aura**, an overlay on the skeletal mesh material plus a little smoke. It **dominates the summon palette** and is more visible than the base material.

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
    Agentic Documentation/art-direction.md:89: - **On enemies:** no effect on the body. The rank shows on the **health bar**, styled like the default modern WoW (retail) nameplate health bar, with no add-ons. **Elites** get a **gold outline** on their health bar.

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
    Agentic Documentation/art-direction.md:76: - Check: an enemy and a summon side by side must stay distinct in black and white.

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

- CHR-08 (weight 2): **Roster looks:** Guard: sword in the right hand, round shield on the left forearm. Tank: bull head and horns, heavy spiked grey plate, torn red cape and tabard, curved tower shield with a red dragon emblem, sword with glowing red veins, hooves. Blademaster: dark ornate plate, closed helm, white fur collar, tattered cloak, two-handed greatsword. Rogue: dual blades (sabres). Berserker: massive black bull-headed brute, huge horns, double-bladed axe, glowing red runes, bull skull at the belt, torn red loincloth, hooves. Mage: blue-and-white scaled dragon head and hands, navy and cream robe, staff with a blue crystal.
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
    Agentic Documentation/canon.md:194: - Dark neoclassical; the cello always leads the melody
    Agentic Documentation/canon.md:199: - Sound tone: dark, grounded, weighty; nothing too fantasy or cheap-sounding (designer, 2026-11-07, W1-SND-02)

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
   "enemy": "The Guard is the human footman of the enemy army, with a sword in his right hand and a round shield on his left forearm, in warm steel and burnt-orange cloth over tan leather. He trades blows steadily and sometimes raises his shield, standing still and turning only slowly behind it, which makes him easy to flank for a player who plants his feet and aims the arm's glowing cyan spells past the shield, each cast a commitment.",
   "raised": "Every fallen Guard is a decision: Raise him to add a steady shield to the line, or Reap him to fuel your spells. If you Raise him, the arm's translucent clawed fingers, trailing cyan wisps, grab his corpse, and to the arm's own cello motif the body rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes to slate armour, ashen blue-grey cloth, corpse-pale skin and cyan eyes and veins, and the summon aura appears, all dominated by the strong colour of his rank aura; then he drops and stands as a soldier, keeping a light mist, while his hidden stat grades decide if he is worth keeping. He fights exactly as he did in life, shield raised at times, slow to turn, and in a golden slot he lends the arm his Guard, damage reduction for 1.5 s, drawn from the arm in its cyan-turquoise.",
   "example_name": "Friedrich"
  },
  {
   "id": "mage",
   "type": "Mage",
   "people": "Dragonkin",
   "enemy": "Mages are dragonkin, the only people who can wield magic, with blue-and-white scaled dragon heads and hands, navy and cream robes, and a staff topped with a blue crystal. They keep their distance, fire arcane bolts at whoever threatens them most, and sometimes charge a long spell that deals massive damage and stuns, so when the charge begins the player must stop his own cast and move out of its reach before it lands, then plant his feet again and aim the arm's glowing cyan spells through the crosshair.",
   "raised": "Every fallen Mage is a decision: Raise it to keep a dragonkin caster at your back, or Reap it to fuel your spells. If you Raise it, the arm's translucent clawed fingers, trailing cyan wisps, grab its corpse, and to the arm's own cello motif the body rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes to slate and ashen blue-grey with corpse-pale scales and cyan eyes and veins, and the summon aura appears, all dominated by the strong colour of its rank aura; then it drops and stands as a soldier, keeping a light mist, while its hidden stat grades decide if it is worth keeping. Death has not changed how it fights: it still picks out the biggest threat, rains arcane bolts on it, and charges its stunning spell, now aimed at the player's foes.",
   "example_name": "Matteo"
  },
  {
   "id": "rogue",
   "type": "Rogue",
   "people": "Human",
   "enemy": "Rogues are humans who fight with two sabres, lighter and squishier than Guards but faster and far more dangerous, in tan leather and burnt-orange wraps. After a one-second windup they dash straight through the normal mobs in their way, going for the player and elites first, often before the player can finish a cast with the arm.",
   "raised": "Every fallen Rogue is a decision: Raise it to turn its sabres on the enemy's elites, or Reap it to fuel your spells. If you Raise it, the arm's translucent clawed fingers, trailing cyan wisps, grab its corpse, and to the arm's own cello motif the body rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes to slate body and armour, ashen blue-grey cloth, corpse-pale skin and cyan eyes and veins, and the summon aura appears, all dominated by the strong colour of its rank aura; then it drops and stands as a soldier, keeping a light mist, while its hidden stat grades decide if it is worth keeping. It keeps its speed, its one-second windup and its dash through the ranks, and still hunts the most valuable targets first.",
   "example_name": "Lorenzo"
  },
  {
   "id": "tank",
   "type": "Tank",
   "people": "Bull warrior",
   "enemy": "Tanks are bull warriors, a race strongly resistant to magic, whose sheer strength is deadly to humans. Bull-headed and horned, on cloven hooves, they wear heavy spiked grey plate with a torn red cape and tabard, carry a curved tower shield with a red dragon emblem and a sword with glowing red veins, and move slow and very tough, hitting hard while holding the line. They can never be stunned, so when one winds up a heavy blow the player must stop his cast and step out of reach, then plant his feet again and keep the arm's glowing cyan spells aimed at it, cast after committed cast.",
   "raised": "Every fallen Tank is a decision: Raise it to anchor your front line with bull-warrior strength, or Reap it to fuel your spells. If you Raise it, the arm's translucent clawed fingers, trailing cyan wisps, grab its corpse, and to the arm's own cello motif the body rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes to slate plate, ashen blue-grey cloth, corpse-pale hide and cyan eyes and veins, and the summon aura appears, all dominated by the strong colour of its rank aura; then it drops and stands as a soldier, keeping a light mist, while its hidden stat grades decide if it is worth keeping. It holds the line for the player just as it held it against him, slow, tough and unstunnable, and in a golden slot it lends the arm its Taunt, cast from the arm in its cyan-turquoise: every nearby enemy, Rogues included, turns on it.",
   "example_name": "Gunnar"
  },
  {
   "id": "blademaster",
   "type": "Blademaster",
   "people": "Human",
   "enemy": "The Blademaster is an elite human swordsman in dark, ornate dark-bronze plate with bigger trims and a closed helm, a white fur collar, a tattered cloak of darker, more saturated orange and a long two-handed greatsword, sturdy, hard-hitting and fairly fast, and a gold frame marks his health bar and, once he falls, his corpse widget. His gear grants him a little magic, and he has trained it to its full potential. With a visible windup he sometimes parries, sending the damage back and stunning his attacker, a trap for any cast the player commits the arm to at the wrong moment.",
   "raised": "Every fallen Blademaster is a decision: Raise him to keep an elite blade and his parry, or Reap him to fuel your spells. If you Raise him, the arm's translucent clawed fingers, trailing cyan wisps, grab his corpse, and to the arm's own cello motif the body rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes to slate armour, ashen blue-grey cloth and cyan eyes and veins, and the summon aura appears, all dominated by the strong colour of his rank aura; then he drops and stands as a soldier, keeping a light mist, while his hidden stat grades decide if he is worth keeping. His fighting is unchanged, heavy quick strikes and the same telegraphed parry, and in a golden slot he lends the arm his Parry, drawn from the arm in its cyan-turquoise, which sends an attack back at 2x damage.",
   "example_name": "Aldric"
  },
  {
   "id": "berserker",
   "type": "Berserker",
   "people": "Bull warrior",
   "enemy": "Berserkers are bull warriors gone into frenzy: massive black bull-headed brutes with huge horns, glowing red runes, a bull skull on a tan leather belt, a torn red loincloth, cloven hooves and a warm-steel double-bladed axe. Resistant to magic, impossible to stun and brutally strong against humans, they can infuse their gear or bodies with magic but never cast spells. They leap onto their target and tear into the crowd with Whirlwind, a quick spin that strikes everything around them, often before the player can finish a cast with the arm.",
   "raised": "Every fallen Berserker is a decision: Raise it to unleash its Whirlwind on the enemy, or Reap it to fuel your spells. If you Raise it, the arm's translucent clawed fingers, trailing cyan wisps, grab its corpse, and to the arm's own cello motif the body rises slowly in smoke swirling toward the sky and levitates for 2 s while its material changes to corpse-pale hide, slate gear, ashen blue-grey cloth and cyan eyes and veins, and the summon aura appears, all dominated by the strong colour of its rank aura; then it drops and stands as a soldier, keeping a light mist, while its hidden stat grades decide if it is worth keeping. It fights for the player with the same frenzy, leaping into enemy ranks and spinning through them, and still cannot be stunned.",
   "example_name": "Brann"
  }
 ]
}
```

