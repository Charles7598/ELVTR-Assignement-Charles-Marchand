# Dark Touch — Style Guide (Assignment 6)

Every rule below is copied or condensed from the game's own documents. Nothing is new: no rule exists here
that the GDD, the canon, the art direction, the lore or the validated UI spec does not already state.
Each rule cites its source as `file:line`. Paths are relative to the game's repository root; `AD/` = `Agentic Documentation/`.
Every cited document is copied in this folder under `sources/` (for example `sources/Agentic Documentation/canon.md`), except
the two tool scripts named in the last table.

**Precedence.** `AD/canon.md` holds the facts the designer validated (`AD/canon.md:3-6`). When `AD/GDD-full.md`
disagrees with it, the canon wins (the conflicts found while writing this guide are listed at the end).

**How the Evaluator uses it.** Every rule gets a score from 0 to 10 and a reason, or `N/A` when the text does
not touch it. Rules marked **[auto]** are scored by Python (regex, lists, numbers), the others by the Evaluator model.
Weight: **3** = a stranger would see the game is wrong (lore, names, the arm), **2** = a visible look rule, **1** = detail.

---

## 1. Palette (PAL)

| ID | Rule | W | Source |
| --- | --- | --- | --- |
| PAL-01 | **The arm and all of the player's magic are cyan-turquoise, `#3FE0D0`.** When the designer says "verdâtre" he means this cyan. It must never read as green, so it never reads as the pale-green Shadow aura. | 3 | `AD/canon.md:72`, `AD/canon.md:185`, `AD/GDD-full.md:396`, `AD/art-direction.md:32`, `AD/ui/ui_spec.md:16` |
| PAL-02 | **Living enemies are warm:** tabards and cloth burnt orange `#C8641E`, secondary cloth ivory `#E8DCC0`, armour warm steel `#9A9590`, leather tan `#8A5A34`, skin warm flesh `#C99A7A`. Orange goes on **cloth**, not on armour. **The palette wins on cloth for every type** over its reference colours: the Mage's robe is burnt orange and ivory, the Tank's cape and tabard burnt orange; the references keep the shapes. | 2 | `AD/art-direction.md:66-72`, `AD/canon.md:188`, `AD/canon.md:192`, `AD/art-direction.md:76` |
| PAL-03 | **Raised soldiers (summons) are cold and spectral:** body and armour slate `#5E6670`, cloth ashen blue-grey `#3E4650`, skin corpse pale `#A9B0B0`, eyes, veins and cracks emissive in the arm's cyan `#3FE0D0`. Summons share the player's cyan so they read as his. | 2 | `AD/art-direction.md:66-74`, `AD/canon.md:189` |
| PAL-04 | **Same unit, two palettes:** one mesh and one material per type; a "Raised" parameter switches the enemy palette to the summon palette and lights the cyan glow. A raised soldier is the same creature, not a new design. | 1 | `AD/art-direction.md:64`, `AD/canon.md:190`, `AD/GDD-full.md:240` |
| PAL-05 | **The hero reads as neither side:** dark brown, olive and gold, never the warm enemy or cold summon palettes. | 2 | `AD/art-direction.md:74` |
| PAL-06 | **Rank colours:** Shadow pale green; Asset purple; Ace black with a thin silver edge; General deep red with a black outline, kept distinct from the enemies' orange. | 3 | `AD/canon.md:186`, `AD/art-direction.md:81-88`, `AD/GDD-full.md:290-295` |
| PAL-07 | **Where the rank shows:** on a living enemy only on its health bar (modern WoW retail nameplate), **no effect on the body**; on a corpse a faint aura (a glowing rim hugging the silhouette, thin tongues of mist curling up in the rank colour); on a summon a strong aura that dominates its palette. | 2 | `AD/canon.md:152`, `AD/canon.md:155-156`, `AD/art-direction.md:90-92` |
| PAL-08 | **Rank symbols** left of the health bar: circle = Shadow, rhombus = Asset, rounded square = Ace, faceted diamond (gem) = General. | 1 | `AD/canon.md:153` |
| PAL-09 | **Elites:** the enemy palette made richer (darker, more saturated orange, dark-bronze armour, bigger trims) and a **gold outline/frame on the health bar** and corpse widget. | 2 | `AD/canon.md:153-154`, `AD/canon.md:157`, `AD/canon.md:191`, `AD/art-direction.md:75`, `AD/art-direction.md:90` |
| PAL-10 | **Gold is the mask, the trims and the frames; it means "armed".** UI gold `#C9A24A`, dim frames `#6E5728`. Cyan = the player's own magic, gold = frames and "armed / fires next", warm (amber, red-orange) = something hostile happened. S grades are shown in gold. | 1 | `AD/ui/ui_spec.md:20-21`, `AD/ui/ui_spec.md:35-36`, `AD/canon.md:34`, `AD/canon.md:157` |
| PAL-11 | **Readability:** levels and props are stylised and slightly desaturated so characters and the cyan arm pop; an enemy and a summon side by side stay distinct in black and white. | 1 | `AD/art-direction.md:60`, `AD/art-direction.md:77` |
| PAL-12 [auto] | **Only documented hex codes.** A hex colour in the text must be one of the documented tables (art direction, rank, UI spec). | 2 | `AD/art-direction.md:66-72`, `AD/ui/ui_spec.md:14-33` |

## 2. Characters (CHR)

| ID | Rule | W | Source |
| --- | --- | --- | --- |
| CHR-01 | **The hero's look:** hood with two small golden horns; ornate golden mask with glowing cyan eyes, the face lost in shadow; tattered olive-green mantle over the shoulders, down to the waist; dark brown leather armour with thin gold trims; golden chains across the chest; **no long coat** (fitted trousers, buckled straps, wrapped boots); athletic build. | 3 | `AD/art-direction.md:27-31`, `AD/canon.md:184`, `AD/GDD-full.md:398` |
| CHR-02 | **Two different arms:** the left arm is normal, in a dark leather glove; the right arm is the dark-magic arm. | 3 | `AD/art-direction.md:32` |
| CHR-03 | **The arm is the weapon. No blade.** It is not physical: translucent, glowing dark magic, swirling spectral energy drifting off as wisps and particles, long clawed fingers. It still strikes, grabs and holds: that is how it casts, raises and reaps. | 3 | `AD/art-direction.md:50`, `AD/canon.md:98`, `AD/GDD-full.md:393-394` |
| CHR-04 | **The arm is the star.** It must stand out in every animation (casting, raising, reaping, idle): every scene and description puts it in focus. | 2 | `AD/art-direction.md:56`, `AD/GDD-full.md:71`, `AD/GDD-full.md:395` |
| CHR-05 | **Who the hero is:** a one-armed half-breed, part dragonkin and part human, who had never wielded magic; the arm, from a pact, is his first magic and casts on its own; he wields magic only through it. | 3 | `AD/lore.md:11`, `AD/lore.md:19`, `AD/lore.md:26`, `AD/canon.md:18`, `AD/canon.md:20` |
| CHR-06 | **The peoples of the roster:** Mage = dragonkin; Guard, Rogue, Blademaster = human; Tank and Berserker = bull warriors. | 3 | `AD/canon.md:19`, `AD/lore.md:23-25` |
| CHR-07 | **Who has magic:** only dragonkin cast. Humans have none, except the Blademaster, whose gear grants a little magic trained to its full potential: his reflecting parry. Bull warriors resist magic strongly (a counter to mages), are very strong against humans, can infuse their gear or body with magic but **never cast spells**, and **cannot be stunned**. | 3 | `AD/lore.md:17-18`, `AD/lore.md:24-25`, `AD/canon.md:19`, `AD/canon.md:40` |
| CHR-08 | **Roster looks:** Guard: sword in the right hand, round shield on the left forearm. Tank: bull head and horns, heavy spiked grey plate, torn cape and tabard (burnt orange, PAL-02), curved tower shield with a red dragon emblem, sword with glowing red veins, hooves. Blademaster: dark ornate plate, closed helm, white fur collar, tattered cloak, two-handed greatsword. Rogue: dual blades (sabres). Berserker: massive black bull-headed brute, huge horns, double-bladed axe, glowing red runes, bull skull at the belt, torn loincloth (burnt orange, PAL-02), hooves. Mage: blue-and-white scaled dragon head and hands, robe with geometric trims (burnt orange and ivory, PAL-02), staff with a blue crystal. | 2 | `AD/art-direction.md:39-46`, `AD/canon.md:122-126`, `AD/canon.md:192` |
| CHR-09 | **Roster behaviour:** Guard sometimes raises its shield; Mage casts arcane bolts and a long charged spell that stuns; Rogue 1 s windup then dashes through normal mobs; Tank slow, armoured, very tough; Blademaster parries with a visible windup, sends damage back and stuns; Berserker leaps onto its target and spins a quick Whirlwind. Enemies and soldiers share the roster: a creature fights the same way once raised. | 2 | `AD/GDD-full.md:240-249`, `AD/canon.md:122-128` |
| CHR-10 [auto] | **Names of mobs and soldiers** come from the list of 200 European first names. Any personal name given to a mob or soldier must be in `AD/data/mob-names.csv`. | 2 | `AD/canon.md:138`, `AD/GDD-full.md:259` |

## 3. Setting and story (SET)

| ID | Rule | W | Source |
| --- | --- | --- | --- |
| SET-01 [auto] | **The world is Cel'ardor**, a continent entirely at war (working name: spelled exactly `Cel'ardor`). | 3 | `AD/canon.md:16`, `AD/lore.md:7`, `AD/GDD-full.md:75` |
| SET-02 | **The opening:** he wakes in a small town; to protect the village, he raids the enemy army before it can attack. He must learn magic from scratch, starts by protecting a small village, and brings destruction to his enemies once he masters it. | 2 | `AD/lore.md:13`, `AD/GDD-full.md:81`, `AD/canon.md:21` |
| SET-03 | **Never invent what is open.** The dark entity stays unknown (he "knows little about" it, no name, no face, no motive); the war and its factions have no names, sides or history yet. A text that names or explains any of them scores 0. | 3 | `AD/lore.md:11`, `AD/lore.md:28-30`, `AD/GDD-full.md:83`, `AD/open-questions.md:44` |
| SET-04 | **Do not settle other open questions** either: the abilities given by Mages, Rogues and Berserkers, the variants, talismans' stats, the boss, the talent list, bull warriors' magic resistance as a combat rule. | 2 | `AD/open-questions.md:7`, `AD/open-questions.md:17`, `AD/open-questions.md:26`, `AD/open-questions.md:31-34`, `AD/open-questions.md:45` |
| SET-05 [auto] | **No currency, no shop, no armour drops.** Gold exists as a colour and a metal, never as money. The only gear is talismans (found in hidden chests or dropped by foes; 2 equipped; each boosts one spell). | 2 | `AD/canon.md:59`, `AD/canon.md:162-164`, `AD/GDD-full.md:360-362` |
| SET-06 | **Every corpse is a decision:** raise it into a soldier or reap it for power. | 2 | `AD/GDD-full.md:41`, `AD/GDD-full.md:68`, `AD/GDD-full.md:184` |
| SET-07 | **The hunt for the perfect soldier:** random names, hidden grades and visible ranks make each soldier unique. | 1 | `AD/GDD-full.md:70`, `AD/GDD-full.md:255` |
| SET-08 | **Style:** stylised, in the spirit of Fellowship; concept images by GPT image generation, then 3D with Meshy AI. | 1 | `AD/canon.md:17`, `AD/canon.md:173`, `AD/art-direction.md:7-12` |

## 4. Spells (SPL)

| ID | Rule | W | Source |
| --- | --- | --- | --- |
| SPL-01 [auto] | **Final names, exact spelling:** Deathbolt, Unholy Impale, Splinters, Raw Nova, Grasp, Swap, Frenzy, Hunger, Rot, Power of Below, Raise, Reap. Never the retired names Death Nova, Death Trap, Flying Filthy Dagger. | 3 | `AD/canon.md:62`, `AD/canon.md:89-90`, `AD/GDD-full.md:146` |
| SPL-02 | **Every spell comes from the arm** and is drawn in its cyan-turquoise; aimed spells leave the hand toward the crosshair's impact point. | 3 | `AD/canon.md:38`, `AD/canon.md:72`, `AD/GDD-full.md:394` |
| SPL-03 | **Unholy Impale:** a spear that forms in the air to the right of the crosshair, above the casting arm (not in the hand, not from the ground), flies with Deathbolt's trail, sinks half its length into what it hits, stays 10 s, then shrinks away. | 2 | `AD/canon.md:69` |
| SPL-04 | **Splinters:** shards of cut stone, tombstone fragments (not bone), always wrapped in the arm's effect; they burst from almost one point at the torso and fan out exactly over the 30° cone with its flat base about twice the player's width; no shard crosses to the other side. | 2 | `AD/canon.md:70`, `AD/canon.md:80`, `AD/GDD-full.md:172` |
| SPL-05 | **Rot:** a thin thread from the arm to the target; no burst at the strike or ticks, only a strong spike of smoke at the first strike; cyan-turquoise veins drawn as branching cracks (bright cyan core, deep-shadow outline) grow over the whole body in 1 s and flash at each tick; dark smoke peels off. | 2 | `AD/canon.md:71`, `AD/canon.md:90` |
| SPL-06 | **Raise:** the body rises slowly in smoke swirling toward the sky, levitates for 2 s while its material changes and the summon aura appears, then drops and stands as a soldier, keeping a light mist. Raising is the signature moment: its own cello motif and the strongest arm effect. | 3 | `AD/canon.md:73`, `AD/canon.md:104`, `AD/GDD-full.md:192` |
| SPL-07 | **Hunger:** targets only the player's own soldiers; a detailed cyan 3D jaw bites; the soldier's smoke, in its rank aura colours, flies in 3 wisps to the hero and is absorbed in his chest like healing orbs. | 2 | `AD/canon.md:74`, `AD/canon.md:89` |
| SPL-08 | **Reap:** after the key, left click = a mini explosion of Spirit on the corpse, sucked to the player; right click = a bite eating the corpse for the 2 s cast, bleeding at each bite, a gentle final burst of blood and cyan-turquoise magic. | 2 | `AD/canon.md:75`, `AD/canon.md:93` |
| SPL-09 | **Raw Nova:** a ground circle following the aim, thick cyan-turquoise outline, the inside drawn with original dark-magic runes. **Grasp:** ghostly hands from the ground, 3 pairs of arms around each target, dark bodies with glowing outlines, scaled to the mob. | 2 | `AD/canon.md:77`, `AD/canon.md:85-86` |
| SPL-10 | **Swap:** a thread from the arm to the soldier over a rune; both sink into dark smoke with cyan edges; the exchange in a flash; a ring of sparks at each arrival; a shadow afterimage where each stood. | 2 | `AD/canon.md:87` |
| SPL-11 | **Frenzy:** a shout; a cyan wave leaves the hero's feet and lights each soldier; the soldiers' aura doubles and a transparent red rune circle sits under each. **Power of Below:** a shout, head thrown back, cyan flames of smoke over the whole body, a thin cyan ring on the ground, stones lifted from below. | 2 | `AD/canon.md:78-79`, `AD/canon.md:88` |
| SPL-12 [auto] | **Numbers match the canon** when the text states one: Deathbolt 1.5 s cast, 1 Soul; Unholy Impale and Raw Nova 2 s, 3 Souls; Souls max 6; Splinters 30°, 2 charges, 5 s; Rot 12 per tick, 10 s, 40 m; Swap 30 m, 15 s; Frenzy +30 %, 10 s, 60 s; Hunger 10 s, caps 30/40/50/60 %; Power of Below 15 s every 120 s; Raise 2 s, 8 m, costs 50/75/110/150; revive 60 %; Reap 5 Spirit or 20 % HP. | 3 | `AD/canon.md:27`, `AD/canon.md:53`, `AD/canon.md:58`, `AD/canon.md:80`, `AD/canon.md:87-91`, `AD/canon.md:93`, `AD/canon.md:100` |
| SPL-13 | **Combat truths:** no dodge (answer a windup by stopping the cast and moving away); only stuns interrupt a cast, a hit pushes it back 1.5 s; fillers build Souls, spenders consume them; Spirit is spent only on Raise and revives. | 2 | `AD/canon.md:29`, `AD/canon.md:31`, `AD/canon.md:41`, `AD/canon.md:52-53` |

## 5. Names and terms (NAM)

| ID | Rule | W | Source |
| --- | --- | --- | --- |
| NAM-01 [auto] | **Ranks** are Shadow, Asset, Ace, General (rank 1-4). "Level" means only the player's level (1-15), never a rank or a soldier's power. | 3 | `AD/canon.md:142`, `AD/canon.md:150`, `AD/GDD-full.md:59` |
| NAM-02 | **Grades** are hidden, one per stat: Vitality, Attack, Speed; S = 1.25x, A = 1x, B = 0.75x. In the French widget: Vitalité / Attaque / Vitesse. | 2 | `AD/canon.md:140-141`, `AD/canon.md:157` |
| NAM-03 [auto] | **Resources:** Spirit (raise and revive), Souls (the short-loop shards, max 6), HP. No mana, no energy, no rage bar, no experience points shown as currency. | 2 | `AD/canon.md:51-58` |
| NAM-04 | **Army terms:** soldiers / summons, the army (10 slots, 3 golden), Chosen (brought from the collection), the collection, the base (the menu between runs), elites are captured, difficulty tiers. Screens: the army screen « Le Cortège », the group seals « Les Sceaux », the order bar « La Bascule »; orders Attack, Protect, Move. | 1 | `AD/canon.md:105-117`, `AD/canon.md:130-133`, `HANDOFF.md:29`, `AD/canon.md:109-110` |

## 6. Tone and specificity (TON)

The documents give no rule for the tone of written text beyond the pillars and the story, and none is invented here.

| ID | Rule | W | Source |
| --- | --- | --- | --- |
| TON-01 | **Sound words:** dark, grounded, weighty, necromantic and physical; nothing "too fantasy" or cheap: no sparkles, chimes or cartoon whooshes. Music: dark neoclassical, the cello always leads. | 2 | `AD/audio-and-music.md:7`, `AD/audio-and-music.md:16`, `AD/canon.md:195`, `AD/canon.md:200` |
| TON-02 | **The pillars carry the text:** every corpse is a decision; skill-based casting (a cast is a commitment); the hunt for the perfect soldier; the arm is the star. | 2 | `AD/GDD-full.md:66-71` |
| TON-03 [auto + judged] | **Specificity (the stranger test).** A stranger must be able to tell this is Dark Touch: the text uses at least 3 anchors only this game has (a spell name, Cel'ardor, a rank name, Spirit/Souls, the cyan arm, a roster people or type). The judged half: would the text still fit another dark-fantasy game if the anchors were removed? | 3 | `AD/GDD-full.md:39-41`, `AD/GDD-full.md:66-71` |
| UI-01 | **UI text style:** spell names in Marcellus SC, numbers in Barlow Semi Condensed, body and tooltips in Alegreya Sans, ivory text `#E8E2D2`, secondary text `#8E979C`. | 1 | `AD/ui/ui_spec.md:32-33`, `AD/ui/ui_spec.md:40-45` |

---

## Conflicts found while extracting the guide (canon wins; for the designer to settle)

| Where | Says | Canon says |
| --- | --- | --- |
| `AD/GDD-full.md:150`, `:159` | Deathbolt 1.75 s cast (0.875 s under Power of Below) | 1.5 s since 2026-11-03 (`AD/canon.md:27`) |
| `AD/GDD-full.md:92` | the GCD follows every spell except Reap | Reap has its own 0.5 s GCD (`AD/canon.md:26`, `:35`) |
| `AD/GDD-full.md:93` | only Splinters, Grasp, Frenzy, Hunger and Rot cast on the move | every instant spell casts on the move (`AD/canon.md:25`) |
| `AD/GDD-full.md:420` | sound effects from free banks (CC0, Pixabay, CC-BY) | ElevenLabs from the Sound Designer's prompts (`AD/canon.md:199`, `AD/audio-and-music.md:15`) |
| `AD/canon.md:79` | Power of Below first version on Shift+R | default bar: Shift+R Frenzy, 1 Power of Below (`AD/canon.md:30`) |
| `AD/art-direction.md:41-44` (found by run 1 of the loop) | the Mage's navy and cream robe, the Tank's torn red cape and tabard, the black Berserker | living enemies wear burnt orange cloth and ivory (`AD/art-direction.md:66-68`, `AD/canon.md:188`): **settled by the designer on 2026-11-23 (W2-GD-03): the palette wins on cloth, the references keep the shapes** (`AD/canon.md:192`); PAL-02 and CHR-08 now say so |
| Gold `#E0B44A` | used in `UE5 Project/Tools/Python/make_spell_icons.ps1:4` and `make_order_marker_assets.py:19` | no document has it; the validated UI gold is `#C9A24A` (`AD/ui/ui_spec.md:20`) |
