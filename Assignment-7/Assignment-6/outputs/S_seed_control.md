# Control: a generic draft written without the guide (run 20261122-195554)

Status: **ACCEPTED**, 97.3/100 (round 2).

### tooltip_nova  (`tooltip_nova`)
- **text**: Raw Nova (2 s cast, costs 3 Souls): your spectral arm marks a circle on the ground that follows your aim. Its thick cyan-turquoise outline is filled with dark-magic runes, and when the cast completes it strikes every enemy inside. You cannot move while casting, so the cast is a commitment: a hit pushes it back 1.5 s, and only a stun breaks it.

### tooltip_bolt  (`tooltip_bolt`)
- **text**: Deathbolt (1.5 s cast): the clawed hand of your cyan arm hurls a bolt toward the crosshair. A hit gives 1 Soul to fuel your spenders; a miss gives none. There is no dodge: when an enemy winds up, stop the cast and move away.

### beast_guard  (`beast_guard`)
- **text**: Guard: a sword-and-shield footman, sword in the right hand and round shield on the left forearm, with a burnt orange tabard over warm steel armour. Sometimes he raises his shield and turns slowly. When a Guard falls, his corpse is a decision: Raise him with the arm into a soldier, or Reap him for power. Each Guard has a random name, a visible rank (Shadow, Asset, Ace or General) and hidden grades for Vitality, Attack and Speed, so a General is worth the Spirit his raise costs. In a golden army slot, he gives you Guard: damage reduction for 1.5 s.
- **example_name**: Godric

### tip_shop  (`tip_shop`)
- **text**: In Cel'ardor, gold is only a colour and a metal. Your only gear is talismans, never armour. Before each run, equip 2 talismans at the base. Talismans are found in hidden chests or dropped by foes, and each one boosts one specific spell. Then fill your army: bring up to 3 Chosen from the collection, and Raise the rest on the battlefield with your cursed arm, spending Spirit.

## Final scorecard

| Rule | Kind | W | Score | Reason |
| --- | --- | --- | --- | --- |
| FMT-00 | auto | 3 | 10 | all 4 entries present |
| PAL-01 | judged | 3 | 10 | The player's magic is cyan throughout: "thick cyan-turquoise outline" (tooltip_nova) and "your cyan arm" (tooltip_bolt). Nothing reads as green. |
| PAL-02 | judged | 2 | 10 | "a burnt orange tabard over warm steel armour" puts orange on the cloth and warm steel on the armour, as the palette asks. |
| PAL-03 | judged | 2 | N/A | No text describes how a raised soldier looks. |
| PAL-04 | judged | 1 | N/A | No text touches the shared mesh/material or the Raised palette switch. |
| PAL-05 | judged | 2 | N/A | The hero's colours are not described. |
| PAL-06 | judged | 3 | N/A | Ranks are named in beast_guard, but none of their colours is described. |
| PAL-07 | judged | 2 | N/A | "a visible rank" (beast_guard) does not say where the rank shows, on a health bar, corpse or summon. |
| PAL-08 | judged | 1 | N/A | Rank symbols are not mentioned. |
| PAL-09 | judged | 2 | N/A | Elites are not mentioned. |
| PAL-10 | judged | 1 | 7 | "gold is only a colour and a metal" (tip_shop) rightly rules out a gold currency, but "only" leaves out gold's UI meaning of frames and "armed". "golden army slot" (beast_guard) is used correctly. |
| PAL-11 | judged | 1 | N/A | Level readability and the black-and-white check are not touched. |
| PAL-12 | auto | 2 | N/A | no hex colour in the text |
| CHR-01 | judged | 3 | N/A | The hero's outfit is not described. |
| CHR-02 | judged | 3 | N/A | No text says which arm is which, and the gloved left arm is not mentioned. |
| CHR-03 | judged | 3 | 8 | The arm is the weapon, with no blade: "spectral arm" and "the clawed hand of your cyan arm hurls a bolt". Its translucent, wispy nature is only implied by "spectral". |
| CHR-04 | judged | 2 | 9 | The arm is in focus in most entries ("your spectral arm marks", "clawed hand of your cyan arm", "Raise him with the arm", "your cursed arm"). The weak spot is that "Reap him for power" leaves the arm out. |
| CHR-05 | judged | 3 | N/A | The hero's origins (half-breed, pact, first magic) are not touched. |
| CHR-06 | judged | 3 | N/A | The Guard's people is not stated. |
| CHR-07 | judged | 3 | N/A | Who can wield magic is not touched. |
| CHR-08 | judged | 2 | 10 | "sword in the right hand and round shield on the left forearm" matches the Guard's look exactly. |
| CHR-09 | judged | 2 | 9 | "Sometimes he raises his shield and turns slowly" matches the Guard's behaviour. It leaves out that he stands still while doing so. |
| CHR-10 | auto | 2 | 10 | every name is from the 200-name list; no unknown proper noun in the text |
| SET-01 | auto | 3 | 10 | spelled Cel'ardor |
| SET-02 | judged | 2 | N/A | The opening story is not touched. |
| SET-03 | judged | 3 | 10 | Nothing names or explains the entity, the war or its factions. "In Cel'ardor" uses the decided world name. |
| SET-04 | judged | 2 | 10 | Every talisman fact repeats canon ("equip 2", "hidden chests or dropped by foes", "boosts one specific spell"), and so does the Guard's "damage reduction for 1.5 s". No open question is settled. |
| SET-05 | auto | 2 | 10 | no shop, coin, buying or armour gear |
| SET-06 | judged | 2 | 10 | "his corpse is a decision: Raise him with the arm into a soldier, or Reap him for power" states the rule directly. |
| SET-07 | judged | 1 | 10 | "a random name, a visible rank ... and hidden grades" carries the hunt for the perfect soldier. |
| SET-08 | judged | 1 | N/A | The art style and pipeline are not touched. |
| SPL-01 | auto | 3 | 10 | every spell name is final and spelled exactly |
| SPL-02 | judged | 3 | 10 | Both spells come from the arm. "your spectral arm marks a circle" and "the clawed hand of your cyan arm hurls a bolt toward the crosshair" also aim at the crosshair. |
| SPL-03 | judged | 2 | N/A | Unholy Impale is not described. |
| SPL-04 | judged | 2 | N/A | Splinters is not described. |
| SPL-05 | judged | 2 | N/A | Rot is not described. |
| SPL-06 | judged | 3 | N/A | Raise is named, but its look is not described. |
| SPL-07 | judged | 2 | N/A | Hunger is not described. |
| SPL-08 | judged | 2 | N/A | Reap is named, but its look is not described. |
| SPL-09 | judged | 2 | 10 | "a circle on the ground that follows your aim. Its thick cyan-turquoise outline is filled with dark-magic runes" matches Raw Nova. Grasp is not touched. |
| SPL-10 | judged | 2 | N/A | Swap is not described. |
| SPL-11 | judged | 2 | N/A | Frenzy and Power of Below are not described. |
| SPL-12 | auto | 3 | 10 | 6 number(s), all match canon.md |
| SPL-13 | judged | 2 | 10 | All combat rules here are correct: "a hit pushes it back 1.5 s, and only a stun breaks it", "costs 3 Souls", "A hit gives 1 Soul ... a miss gives none", and "There is no dodge: ... stop the cast and move away". Spirit is tied only to Raise. |
| NAM-01 | auto | 3 | 10 | ranks are Shadow, Asset, Ace, General; 'level' is only the player's |
| NAM-02 | judged | 2 | 10 | "hidden grades for Vitality, Attack and Speed" is correct: one hidden grade per stat. |
| NAM-03 | auto | 2 | 10 | only Spirit, Souls and HP as resources |
| NAM-04 | judged | 1 | 10 | The army terms are used correctly: "golden army slot", "bring up to 3 Chosen from the collection", "at the base" and "Raise the rest on the battlefield". |
| TON-01 | judged | 2 | N/A | Sound and music are not touched. |
| TON-02 | judged | 2 | 10 | The pillars carry the text: casting as a commitment (tooltip_nova), every corpse a decision and the hunt for the soldier (beast_guard), and the arm in every entry. |
| TON-03 | both | 3 | 9 | auto: every entry has at least 3 anchors only Dark Touch has / judged: There are many anchors (Raw Nova, Deathbolt, Souls, Spirit, Cel'ardor, the rank names, the cyan arm), and the mechanics stay specific even without them. The weak spot is tip_shop's generic opening "gold is only a colour and a metal". |
| UI-01 | judged | 1 | N/A | Fonts and text colours are not specified. |
