# Control: a generic draft written without the guide

Status: **ACCEPTED**, 96.8/100 (round 2).

### tooltip_nova  (`tooltip_nova`)
- **text**: Raw Nova (2 s cast, 3 Souls): your dark-magic arm marks a circle on the ground that follows your aim. Its thick cyan-turquoise outline frames original dark-magic runes, and every enemy inside takes a heavy, grounded blow of necromantic force. You cannot move while casting.

### tooltip_bolt  (`tooltip_bolt`)
- **text**: Deathbolt (1.5 s cast): a bolt of cyan-turquoise dark magic leaves the arm's clawed hand toward your crosshair. A hit builds 1 Soul for your spenders; a miss or a wall gives none. You cannot move while casting, and each hit you take pushes the cast back 1.5 s.

### beast_guard  (`beast_guard`)
- **text**: Guards are sword-and-shield footmen: a sword in the right hand, a round shield on the left forearm, a burnt-orange tabard over warm steel armour. Sometimes they raise their shields and turn slowly. A fallen Guard is a choice: reach out with your cursed arm to raise it into a soldier, or let the arm reap it for power. Aim at the corpse to read its name, its rank (Shadow, Asset, Ace or General) and its grade in each stat: Vitality, Attack and Speed. A Guard with S grades is worth the Spirit.

### tip_shop  (`tip_shop`)
- **text**: Cel'ardor has no gold to spend and no armour to loot. Before each run, at the base, equip 2 talismans and bring up to 3 Chosen from your collection. More talismans wait in hidden chests or drop from foes.

## Final scorecard

| Rule | Kind | W | Score | Reason |
| --- | --- | --- | --- | --- |
| FMT-00 | auto | 3 | 10 | all 4 entries present |
| PAL-01 | judged | 3 | 10 | The player's magic is called cyan-turquoise each time: "thick cyan-turquoise outline" (Raw Nova) and "a bolt of cyan-turquoise dark magic" (Deathbolt). Nothing reads as green. |
| PAL-02 | judged | 2 | 10 | The living Guard has "a burnt-orange tabard over warm steel armour": orange is on the cloth, and the armour is warm steel. |
| PAL-03 | judged | 2 | N/A | No text describes how a raised soldier looks. |
| PAL-04 | judged | 1 | N/A | Raising is mentioned, but nothing is said about the palette switch or the material. |
| PAL-05 | judged | 2 | N/A | The hero's look is not described. |
| PAL-06 | judged | 3 | N/A | Rank names are listed in beast_guard, but no rank colours are described. |
| PAL-07 | judged | 2 | N/A | The corpse widget is mentioned ("Aim at the corpse to read its name, its rank"), but no text describes how the rank shows on a body or a health bar. |
| PAL-08 | judged | 1 | N/A | Rank symbols are not mentioned. |
| PAL-09 | judged | 2 | N/A | Elites are not mentioned. |
| PAL-10 | judged | 1 | N/A | Gold as a colour or UI frame is not described; "no gold to spend" in tip_shop is about currency. |
| PAL-11 | judged | 1 | N/A | Level readability and contrast are not addressed. |
| PAL-12 | auto | 2 | N/A | no hex colour in the text |
| CHR-01 | judged | 3 | N/A | The hero's outfit is not described. |
| CHR-02 | judged | 3 | N/A | The left arm is never mentioned, and the two arms are not contrasted. |
| CHR-03 | judged | 3 | 8 | The arm is the weapon with no blade ("the arm's clawed hand", "reach out with your cursed arm"). It is never shown as translucent or trailing wisps, which is a weak spot. |
| CHR-04 | judged | 2 | 8 | The arm is in focus in tooltip_nova, tooltip_bolt and beast_guard. tip_shop never mentions it. |
| CHR-05 | judged | 3 | N/A | The hero's origin and the pact are not mentioned. |
| CHR-06 | judged | 3 | N/A | The Guard's people is not named. |
| CHR-07 | judged | 3 | N/A | Who can use magic is not addressed. |
| CHR-08 | judged | 2 | 10 | The Guard's look matches the roster: "a sword in the right hand, a round shield on the left forearm". |
| CHR-09 | judged | 2 | 10 | "Sometimes they raise their shields and turn slowly" matches the Guard's behaviour. |
| CHR-10 | auto | 2 | 10 | every name is from the 200-name list; no unknown proper noun in the text |
| SET-01 | auto | 3 | 10 | spelled Cel'ardor |
| SET-02 | judged | 2 | N/A | The opening story is not touched. |
| SET-03 | judged | 3 | 10 | Only the decided world name Cel'ardor appears. The entity, the war and the factions are not named or explained. |
| SET-04 | judged | 2 | 10 | "equip 2 talismans" and "hidden chests or drop from foes" repeat decided facts. No talisman stats, variants, boss, talent list or open abilities are settled. |
| SET-05 | auto | 2 | 10 | no shop, coin, buying or armour gear |
| SET-06 | judged | 2 | 10 | "A fallen Guard is a choice: ... raise it into a soldier, or let the arm reap it for power" states the decision directly. |
| SET-07 | judged | 1 | 9 | Name, rank and grades are all shown, and "A Guard with S grades is worth the Spirit" carries the hunt. The text does not say the names are random. |
| SET-08 | judged | 1 | N/A | Art style and pipeline are not mentioned. |
| SPL-01 | auto | 3 | 10 | every spell name is final and spelled exactly |
| SPL-02 | judged | 3 | 10 | Spells come from the arm in cyan: Deathbolt "leaves the arm's clawed hand toward your crosshair", and Raw Nova is marked by "your dark-magic arm". |
| SPL-03 | judged | 2 | N/A | Unholy Impale is not mentioned. |
| SPL-04 | judged | 2 | N/A | Splinters is not mentioned. |
| SPL-05 | judged | 2 | N/A | Rot is not mentioned. |
| SPL-06 | judged | 3 | N/A | Raise is named, but its look is not described. |
| SPL-07 | judged | 2 | N/A | Hunger is not mentioned. |
| SPL-08 | judged | 2 | N/A | Reap is named ("reap it for power"), but its look and clicks are not described. |
| SPL-09 | judged | 2 | 10 | Raw Nova matches the rule: "a circle on the ground that follows your aim. Its thick cyan-turquoise outline frames original dark-magic runes". |
| SPL-10 | judged | 2 | N/A | Swap is not mentioned. |
| SPL-11 | judged | 2 | N/A | Frenzy and Power of Below are not mentioned. |
| SPL-12 | auto | 3 | 10 | 5 number(s), all match canon.md |
| SPL-13 | judged | 2 | 10 | "each hit you take pushes the cast back 1.5 s" is correct. Deathbolt builds Souls and Raw Nova spends them, and Spirit is tied only to raising. |
| NAM-01 | auto | 3 | 10 | ranks are Shadow, Asset, Ace, General; 'level' is only the player's |
| NAM-02 | judged | 2 | 10 | The stats are given as "Vitality, Attack and Speed" with S grades, which matches the grade system. |
| NAM-03 | auto | 2 | 10 | only Spirit, Souls and HP as resources |
| NAM-04 | judged | 1 | 10 | The army terms are correct: "at the base", "bring up to 3 Chosen from your collection", "soldier". |
| TON-01 | judged | 2 | 10 | "a heavy, grounded blow of necromantic force" fits the tone, with no sparkles or chimes. |
| TON-02 | judged | 2 | 9 | All four pillars appear: the corpse choice and the S-grade hunt in beast_guard, "You cannot move while casting" in both tooltips, and the arm. tip_shop carries none of them. |
| TON-03 | both | 3 | 8 | auto: entries with fewer than 3 Dark Touch anchors: tip_shop: "2 anchor(s)" / judged: The text has many anchors (Raw Nova, Deathbolt, Souls, Spirit, Shadow/Asset/Ace/General, Cel'ardor, Chosen, the cyan arm). Without its anchors, tip_shop ("no gold to spend and no armour to loot") would fit another game. |
| UI-01 | judged | 1 | N/A | Fonts and text colours are not addressed. |
