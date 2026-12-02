# Tooltips for the 12 spells

Status: **ACCEPTED**, 92.5/100 (round 1).

### Deathbolt  (`deathbolt`)
- **cast**: 1.5 s cast
- **text**: Your translucent spectral arm fires a cyan-turquoise bolt of dark magic toward the point you aim at. It hits a single enemy and grants 1 Soul. A cast is a commitment: you cannot move while casting, and taking a hit pushes the cast back by 1.5 s.

### Unholy Impale  (`unholy_impale`)
- **cast**: 2 s cast
- **text**: While you cast, a cyan-turquoise spear forms in the air to the right of the crosshair, above your spectral arm (not in your hand), then flies toward your aim with Deathbolt's trail. It sinks half its length into what it hits, stays there for 10 s, then shrinks away. It is your single-target spender and consumes 3 Souls. Taking a hit while casting pushes the cast back by 1.5 s.

### Splinters  (`splinters`)
- **cast**: Instant, 2 charges (5 s recharge each)
- **text**: Your arm hurls shards of cut stone, tombstone fragments wrapped in its cyan-turquoise effect, that burst from almost one point at your torso and fan out over a 30° cone, 40 m long, starting from a flat base about twice your width and hitting every enemy inside it. It deals weak damage and grants 1 Soul. Can be cast while moving. Each hit you deal has a 10% chance (1% on later Rot ticks) to grant a free charge and double the next Splinters, up to 2 empowered charges. An empowered Splinters grants 2 Souls.

### Raw Nova  (`raw_nova`)
- **cast**: 2 s cast
- **text**: During the cast your arm draws a circle on the ground that follows your aim, with a thick cyan-turquoise outline and dark-magic runes inside, then detonates it, hitting every enemy inside. It is your area spender and consumes 3 Souls. Taking a hit while casting pushes the cast back by 1.5 s.

### Grasp  (`grasp`)
- **cast**: Castable while moving
- **text**: Press the key to show a circle on the ground like Raw Nova's, then left click to launch it from your cyan arm: ghostly hands with dark, glowing-outlined bodies rise in 3 pairs of arms around each target, scaled to the size of the mob. Every target takes low damage and is rooted for 4 s, unable to walk but still turning and hitting what is in reach. Can be cast while moving.

### Swap  (`swap`)
- **cast**: Aimed
- **text**: Aim at one of your soldiers, of any rank, within 30 m: a thread runs from your cyan arm to it, you both sink into dark smoke and trade places in a flash 0.4 s later, leaving a shadow afterimage where each stood. Use it to get out of danger or to reposition. Instant, 15 s cooldown.

### Frenzy  (`frenzy`)
- **cast**: Castable while moving
- **text**: Cast with your cyan arm, a cyan wave leaves your feet and lights up every standing soldier of your army, wherever it is, with a red rune circle beneath it. For 10 s its swings deal +30% damage and come 30% faster; a recast restarts the 10 s, and a soldier that falls loses it. It costs no Spirit or Souls and has a 60 s cooldown.

### Hunger  (`hunger`)
- **cast**: Instant, 10 s cooldown
- **text**: Aim at one of your own soldiers: a detailed cyan jaw of fangs, cast from your arm, snaps shut on it, and its smoke, in its rank's aura colours, flies in 3 wisps to your chest and is absorbed like healing orbs. You regain HP equal to its remaining HP, up to 30% of your max HP for a Shadow, 40% for an Asset, 50% for an Ace and 60% for a General. The soldier becomes a corpse again and can be revived for 60% of its raise cost. Chosen cannot be eaten. Can be cast while moving.

### Rot  (`rot`)
- **cast**: Instant
- **text**: A thread from your cyan arm curses the enemy you aim at, up to 40 m away, with no projectile: branching cyan veins spread over its body and flash as it takes 12 damage every 1 s for 10 s (120 in all). Rot can be on several enemies at once, and recasting it on a cursed target refreshes it to 10 s without stacking. It grants no Souls. Can be cast while moving.

### Power of Below  (`power_of_below`)
- **cast**: 120 s cooldown
- **text**: Empower your arm for 15 s. The global cooldown drops to 0.75 s, cast times are halved (Deathbolt takes 0.75 s) and Splinters charges recharge in 3 s instead of 5 s. Unholy Impale and Raw Nova become instant, so you can cast them while moving.

### Raise  (`raise`)
- **cast**: Cast time, you must stand close to the corpse
- **text**: Every corpse is a choice: raise it with your arm into a soldier that takes one army slot, or Reap it for power. Each corpse has a random name, a rank and hidden grades in Vitality, Attack and Speed (S = 1.25x, A = 1x, B = 0.75x), so you hunt for the perfect soldier. It costs Spirit by rank: Shadow 50, Asset 75, Ace 110, General 150, plus 10 per S grade and minus 10 per B grade, and you must stay close to the corpse while casting.

### Reap  (`reap`)
- **cast**: Instant (Spirit) or 2 s cast (HP), no global cooldown
- **text**: Every corpse is a choice: Raise it, or let your arm consume it for a 10 s buff (no Souls). After pressing Reap, left click reaps for 5 Spirit instantly, a mini explosion of Spirit on the corpse that is sucked into you. Right click reaps for 20% of your max HP with a 2 s cast, standing close and still: a bite eats the corpse, bleeding at each bite, and ends in a gentle burst of blood and cyan-turquoise magic.

## Final scorecard

| Rule | Kind | W | Score | Reason |
| --- | --- | --- | --- | --- |
| FMT-00 | auto | 3 | 10 | all 12 entries present |
| PAL-01 | judged | 3 | 10 | The arm and every spell are called "cyan-turquoise" or "cyan" throughout, and nothing reads as green. |
| PAL-02 | judged | 2 | N/A | No living enemy's look is described. |
| PAL-03 | judged | 2 | N/A | No summon palette is described; Hunger's smoke is the rank aura, not the base summon palette. |
| PAL-04 | judged | 1 | N/A | The text never covers the shared mesh or material, or the switch to the Raised palette. |
| PAL-05 | judged | 2 | N/A | The hero's colours are never described. |
| PAL-06 | judged | 3 | N/A | Rank names appear in Raise and Hunger, but no rank colour is given. |
| PAL-07 | judged | 2 | 10 | Hunger gives the soldier's smoke "in its rank's aura colours", which fits the summon rank aura, and no rank effect is put on a living body. |
| PAL-08 | judged | 1 | N/A | Rank symbols are never mentioned. |
| PAL-09 | judged | 2 | N/A | Elites are never mentioned. |
| PAL-10 | judged | 1 | N/A | Gold, frames and UI states are never described. |
| PAL-11 | judged | 1 | N/A | Level readability is never addressed. |
| PAL-12 | auto | 2 | N/A | no hex colour in the text |
| CHR-01 | judged | 3 | N/A | The hero's outfit is never described. |
| CHR-02 | judged | 3 | N/A | The text never says which arm is magic or describes the gloved arm. |
| CHR-03 | judged | 3 | 8 | "Your translucent spectral arm" is right and there is no blade, but the arm's nature appears only once, in Deathbolt (no wisps or claws), so the description stays thin. |
| CHR-04 | judged | 2 | 7 | Most spells name the cyan arm, but Raise, the signature moment, says only "raise it with your arm", and Power of Below says only "Empower your arm"; neither gives the arm any effect. |
| CHR-05 | judged | 3 | N/A | The hero's identity and origin are never addressed. |
| CHR-06 | judged | 3 | N/A | No roster people or type is mentioned. |
| CHR-07 | judged | 3 | N/A | Who can wield magic is never addressed. |
| CHR-08 | judged | 2 | N/A | No roster look is described. |
| CHR-09 | judged | 2 | N/A | No roster behaviour is described. |
| CHR-10 | auto | 2 | 7 | proper nouns found in no game document (possible inventions): grasp: "Nova's" |
| SET-01 | auto | 3 | N/A | the world is not named |
| SET-02 | judged | 2 | N/A | The opening story is never addressed. |
| SET-03 | judged | 3 | 10 | The text does not name or explain the entity, the war or its factions. |
| SET-04 | judged | 2 | 10 | None of the listed open questions is settled: no Mage, Rogue or Berserker abilities, variants, talisman stats, boss, talents or bull-warrior resistance rule. |
| SET-05 | auto | 2 | 10 | no shop, coin, buying or armour gear |
| SET-06 | judged | 2 | 10 | Raise and Reap both frame the corpse as a choice: "raise it ... into a soldier ... or Reap it for power". |
| SET-07 | judged | 1 | 10 | "a random name, a rank and hidden grades ... so you hunt for the perfect soldier". |
| SET-08 | judged | 1 | N/A | Art style and pipeline are never mentioned. |
| SPL-01 | auto | 3 | 10 | every spell name is final and spelled exactly |
| SPL-02 | judged | 3 | 8 | Aimed spells leave the arm toward the aim, in cyan; weak spots: Power of Below ("Empower your arm") and Raise have no cyan or arm effect. |
| SPL-03 | judged | 2 | 10 | "forms in the air to the right of the crosshair, above your spectral arm (not in your hand) ... Deathbolt's trail ... sinks half its length ... stays there for 10 s, then shrinks away" matches canon. |
| SPL-04 | judged | 2 | 9 | Cut stone tombstone fragments wrapped in cyan, bursting from one point at the torso over a 30° cone with a flat base, all match; it does not say the shards cover exactly the cone or that none crosses to the other side. |
| SPL-05 | judged | 2 | 7 | "A thread from your cyan arm ... branching cyan veins spread over its body and flash" is right but vague: it leaves out the bright-core/deep-shadow cracks, the 1 s growth, the first-strike smoke spike and the peeling dark smoke. |
| SPL-06 | judged | 3 | N/A | Raise gives no look: no smoke, levitation, material change or mist is described. |
| SPL-07 | judged | 2 | 10 | Hunger targets "your own soldiers"; a "detailed cyan jaw of fangs" snaps shut, and its smoke in rank aura colours flies "in 3 wisps to your chest" to be absorbed "like healing orbs". |
| SPL-08 | judged | 2 | 10 | Left click is "a mini explosion of Spirit on the corpse that is sucked into you"; right click is a 2 s bite, "bleeding at each bite", ending "in a gentle burst of blood and cyan-turquoise magic". |
| SPL-09 | judged | 2 | 10 | Raw Nova has a ground circle following the aim, a thick cyan-turquoise outline and dark-magic runes; Grasp has ghostly hands in 3 pairs of arms around each target, with dark glowing-outlined bodies, scaled to the mob. |
| SPL-10 | judged | 2 | 7 | The thread, dark smoke, flash and "shadow afterimage" are right, but the rune, the smoke's cyan edges and the ring of sparks at each arrival are missing. |
| SPL-11 | judged | 2 | 7 | Frenzy has the "cyan wave leaves your feet" and the "red rune circle" but no shout and no doubled aura; Power of Below describes no look at all. |
| SPL-12 | auto | 3 | 10 | 48 number(s), all match canon.md |
| SPL-13 | judged | 2 | 10 | "you cannot move while casting, and taking a hit pushes the cast back by 1.5 s"; fillers grant Souls and spenders consume 3, and Spirit is spent only on Raise and revives (Frenzy "costs no Spirit or Souls"). |
| NAM-01 | auto | 3 | 10 | ranks are Shadow, Asset, Ace, General; 'level' is only the player's |
| NAM-02 | judged | 2 | 10 | "hidden grades in Vitality, Attack and Speed (S = 1.25x, A = 1x, B = 0.75x)" matches canon. |
| NAM-03 | auto | 2 | 10 | only Spirit, Souls and HP as resources |
| NAM-04 | judged | 1 | 10 | "soldiers", "army slot", "your army" and "Chosen cannot be eaten" are all used correctly. |
| TON-01 | judged | 2 | N/A | No sound or music is described. |
| TON-02 | judged | 2 | 9 | All four pillars are present: corpse choice (Raise, Reap), cast commitment (Deathbolt), the hunt for the perfect soldier (Raise) and the arm; the arm drops out of Power of Below. |
| TON-03 | both | 3 | 9 | auto: entries with fewer than 3 Dark Touch anchors: swap: "2 anchor(s)" / judged: Many anchors appear (Souls, Spirit, Shadow/Asset/Ace/General, Chosen, the cyan arm, spell names), and tombstone shards and Raise/Reap stay specific; Power of Below reads like generic haste text. |
| UI-01 | judged | 1 | N/A | Fonts and UI text colours are never addressed. |
