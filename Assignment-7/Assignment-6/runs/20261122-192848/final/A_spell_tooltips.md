# Tooltips for the 12 spells

Status: **ACCEPTED**, 99.6/100 (round 5).

### Deathbolt  (`deathbolt`)
- **cast**: 1.5 s cast
- **text**: Hurl a cyan-turquoise bolt of dark magic from your translucent spectral arm, its long clawed fingers shedding glowing wisps, toward the point you aim at. Generates 1 Soul. Cannot be cast while moving.

### Unholy Impale  (`unholy_impale`)
- **cast**: 2 s cast
- **text**: Your arm forms a cyan-turquoise spear in the air to the right of the crosshair, above the casting arm, and hurls it at the target you aim at with Deathbolt's trail, sinking half its length in; it stays 10 s, then shrinks away. Spends 3 Souls. Cannot be cast while moving.

### Splinters  (`splinters`)
- **cast**: Instant, 2 charges (5 s recharge each)
- **text**: Your arm bursts tombstone shards of cut stone, wrapped in cyan-turquoise light, from almost one point at your torso. They fan out over a 30° cone 40 m long, the leftmost shard along the left edge and the rightmost along the right, none crossing to the other side. The cone starts from a flat base about twice your width, so every enemy inside is hit, even right next to you, for light damage. Generates 1 Soul. Castable while moving.

### Raw Nova  (`raw_nova`)
- **cast**: 2 s cast
- **text**: Your arm draws a circle on the ground that follows your aim, with a thick cyan-turquoise outline and original dark-magic runes inside, then detonates it, damaging every enemy inside. Spends 3 Souls. Cannot be cast while moving.

### Grasp  (`grasp`)
- **cast**: Castable while moving
- **text**: Your cursed arm calls ghostly hands out of a ground circle you choose: 3 pairs of dark arms with glowing cyan outlines, scaled to the size of the mob, grab each enemy inside, dealing low damage and rooting it for 4 s. Castable while moving.

### Swap  (`swap`)
- **cast**: Instant, 15 s cooldown
- **text**: Aim at one of your soldiers within 30 m: a thread runs from your cyan arm to it over a rune, then you both sink into dark smoke with cyan edges and trade places in a flash. A ring of sparks marks each arrival, and a shadow afterimage stays where each of you stood. Costs no Spirit.

### Frenzy  (`frenzy`)
- **cast**: Instant, 60 s cooldown
- **text**: You let out a shout, your cyan arm flares, and a cyan wave leaves your feet; every standing soldier lights up as it reaches him, his aura doubling in volume over a transparent red rune circle at his feet. For 10 s, each soldier deals +30% damage and swings 30% faster. Costs no Spirit; castable while moving.

### Hunger  (`hunger`)
- **cast**: Instant, 10 s cooldown
- **text**: Your arm snaps a detailed cyan jaw of fangs shut on one of your own soldiers. Its smoke, in its rank's aura colours, flies in 3 wisps into your chest and heals you for its remaining HP, up to 30% of your max HP for a Shadow, 40% for an Asset, 50% for an Ace and 60% for a General. In the hunt for the perfect soldier, choose which one, with its random name and hidden grades, is worth sacrificing. The soldier falls as a corpse with a faint rank-coloured aura again and can be revived for 60% of its raise cost. Castable while moving; Chosen cannot be eaten.

### Rot  (`rot`)
- **cast**: Instant
- **text**: Your arm sends a thin cyan thread to the enemy you point at; there is no burst at the strike, but a strong spike of dark smoke leaps off its body at the first strike (not on a refresh). Cyan-turquoise veins, branching cracks with a bright cyan core and a deep-shadow outline, grow over its whole body in 1 s and flash at each tick while dark smoke peels off: it takes 12 damage every 1 s for 10 s, up to 40 m away. Recasting on a cursed enemy refreshes the curse to 10 s without stacking, and several enemies can be cursed at once. Generates no Souls. Castable while moving.

### Power of Below  (`power_of_below`)
- **cast**: Self, lasts 15 s, 120 s cooldown
- **text**: You throw your head back and shout with arms open: cyan flames of smoke from your glowing arm spread over your whole body, a thin cyan ring marks the ground under you, and stones lift from below. For 15 s the global cooldown drops to 0.75 s and cast times are halved. Your spenders, Unholy Impale and Raw Nova, become instant, and Splinters charges recharge in 3 s.

### Raise  (`raise`)
- **cast**: Cast time; stand close to the corpse
- **text**: Your spectral arm, translucent cyan with long clawed fingers trailing wisps, grips a corpse, which already shows a faint aura in its rank's colour, and slowly lifts it in smoke swirling toward the sky; it levitates for 2 s as the same creature changes from burnt-orange cloth (#C8641E) and warm steel armour (#9A9590) to slate armour (#5E6670), ashen blue-grey cloth (#3E4650) and corpse-pale skin (#A9B0B0), its eyes, veins and cracks glowing cyan (#3FE0D0) as its strong rank aura appears, then drops and stands as a soldier in a light mist, taking one army slot. Raising is the signature moment of the game, with its own cello motif and the strongest effect on the arm. Costs 20 to 180 Spirit by visible rank and hidden grades (Vitality, Attack, Speed): Shadow 50, Asset 75, Ace 110, General 150, +10 per S grade and -10 per B grade. Every corpse, with its random name, is a decision: raise it only if the soldier is worth keeping in the hunt for the perfect one, or reap it for power.

### Reap  (`reap`)
- **cast**: Instant (Spirit) or 2 s cast (HP), no global cooldown
- **text**: Your spectral cyan arm consumes a corpse for a 10 s buff. Left click sets off a mini explosion of Spirit on the corpse that is sucked into you, restoring 5 Spirit instantly; right click makes the arm bite and eat the corpse over a 2 s cast, standing close and still, the corpse bleeding at each bite and ending in a gentle burst of blood and cyan-turquoise magic that heals you for 20% of your max HP. Generates no Souls. Every corpse is a decision: reap it for power, or Raise it into a soldier of your army.

## Final scorecard

| Rule | Kind | W | Score | Reason |
| --- | --- | --- | --- | --- |
| FMT-00 | auto | 3 | 10 | all 12 entries present |
| PAL-01 | judged | 3 | 10 | Every spell and the arm are cyan-turquoise, for example "cyan-turquoise bolt" and "cyan (#3FE0D0)". Nothing reads as green. |
| PAL-02 | judged | 2 | 10 | The living enemy is "burnt-orange cloth (#C8641E) and warm steel armour (#9A9590)", so the orange sits on cloth, not on armour. |
| PAL-03 | judged | 2 | 10 | The raised soldier gets "slate armour (#5E6670), ashen blue-grey cloth (#3E4650) and corpse-pale skin (#A9B0B0)" with "eyes, veins and cracks glowing cyan (#3FE0D0)", exactly the summon palette. |
| PAL-04 | judged | 1 | 9 | "the same creature changes from" the enemy palette to the summon palette, which respects the rule. The single mesh and material with a Raised parameter is only implied. |
| PAL-05 | judged | 2 | N/A | The hero's colours are never described. |
| PAL-06 | judged | 3 | N/A | The text refers to "its rank's colour" but never names any rank colour. |
| PAL-07 | judged | 2 | 9 | Corpses show "a faint aura in its rank's colour" and summons get a "strong rank aura", both correct. The text does not say the summon aura dominates its palette. |
| PAL-08 | judged | 1 | N/A | Rank symbols are not mentioned. |
| PAL-09 | judged | 2 | N/A | Elites are not mentioned. |
| PAL-10 | judged | 1 | N/A | Gold, frames and the UI colour meanings are not mentioned. |
| PAL-11 | judged | 1 | N/A | Level readability and the black-and-white check are not mentioned. |
| PAL-12 | auto | 2 | 10 | 6 hex colour(s), all from the documented tables |
| CHR-01 | judged | 3 | N/A | The hero's outfit is not described. |
| CHR-02 | judged | 3 | N/A | The text never distinguishes the left arm from the right arm. |
| CHR-03 | judged | 3 | 10 | The arm is described as a "translucent spectral arm, its long clawed fingers shedding glowing wisps". It "grips a corpse" and bites, and no blade appears anywhere. |
| CHR-04 | judged | 2 | 10 | Every entry opens on the arm, for example "Your arm...", "your cyan arm flares" and "from your glowing arm", so it stays in focus in every spell. |
| CHR-05 | judged | 3 | N/A | The hero's identity and the pact are not mentioned. |
| CHR-06 | judged | 3 | N/A | No roster people are named. |
| CHR-07 | judged | 3 | N/A | Who can wield magic is not mentioned. |
| CHR-08 | judged | 2 | N/A | Roster looks are not described. |
| CHR-09 | judged | 2 | N/A | Roster behaviour is not described. |
| CHR-10 | auto | 2 | 10 | every name is from the 200-name list; no unknown proper noun in the text |
| SET-01 | auto | 3 | N/A | the world is not named |
| SET-02 | judged | 2 | N/A | The opening story is not mentioned. |
| SET-03 | judged | 3 | 10 | Nothing is said about the entity, the war or the factions. |
| SET-04 | judged | 2 | 10 | None of the listed open questions is settled. Reap's buff stays generic as "a 10 s buff". |
| SET-05 | auto | 2 | 10 | no shop, coin, buying or armour gear |
| SET-06 | judged | 2 | 10 | "Every corpse, with its random name, is a decision: raise it... or reap it for power" carries the rule, and Reap echoes it. |
| SET-07 | judged | 1 | 10 | The text uses "random name and hidden grades", "visible rank" and "the hunt for the perfect soldier". |
| SET-08 | judged | 1 | N/A | The art style and pipeline are not mentioned. |
| SPL-01 | auto | 3 | 10 | every spell name is final and spelled exactly |
| SPL-02 | judged | 3 | 10 | Every spell comes from the arm in cyan, and aimed spells go "toward the point you aim at". |
| SPL-03 | judged | 2 | 10 | The spear "in the air to the right of the crosshair, above the casting arm" flies "with Deathbolt's trail", sinks "half its length in" and "stays 10 s, then shrinks away". All of this matches. |
| SPL-04 | judged | 2 | 10 | The text has "tombstone shards of cut stone" wrapped in cyan, bursting "from almost one point at your torso" over a 30° cone with "a flat base about twice your width", with "none crossing to the other side". |
| SPL-05 | judged | 2 | 10 | Every element is there: the "thin cyan thread", "no burst at the strike", a "strong spike of dark smoke" at the first strike, branching cracks with a cyan core and deep-shadow outline over the whole body in 1 s, flashing per tick, and "dark smoke peels off". |
| SPL-06 | judged | 3 | 10 | The corpse is lifted "slowly... in smoke swirling toward the sky", "levitates for 2 s" while its material and aura change, then "drops and stands as a soldier in a light mist". The cello motif and the strongest arm effect are both stated. |
| SPL-07 | judged | 2 | 10 | Hunger targets only "one of your own soldiers" with a "detailed cyan jaw of fangs". Its "smoke, in its rank's aura colours, flies in 3 wisps into your chest". |
| SPL-08 | judged | 2 | 10 | Left click gives a "mini explosion of Spirit... sucked into you". Right click bites over a 2 s cast, "bleeding at each bite", and ends in "a gentle burst of blood and cyan-turquoise magic". |
| SPL-09 | judged | 2 | 10 | Raw Nova is a circle "that follows your aim" with a "thick cyan-turquoise outline and original dark-magic runes". Grasp has "ghostly hands", "3 pairs of dark arms with glowing cyan outlines, scaled to the size of the mob". |
| SPL-10 | judged | 2 | 10 | The full sequence is there: thread over a rune, "dark smoke with cyan edges", the exchange "in a flash", "a ring of sparks" at each arrival, and a "shadow afterimage" where each stood. |
| SPL-11 | judged | 2 | 10 | Frenzy has the shout, the cyan wave from the feet, soldiers lighting up, the aura doubling and the "transparent red rune circle". Power of Below has the head thrown back, "cyan flames of smoke", the "thin cyan ring" and "stones lift from below". |
| SPL-12 | auto | 3 | 10 | 42 number(s), all match canon.md |
| SPL-13 | judged | 2 | 10 | Fillers "Generates 1 Soul" and spenders "Spends 3 Souls". Spirit is spent only on Raise and revives: Swap and Frenzy say "Costs no Spirit". No dodge is invented. |
| NAM-01 | auto | 3 | 10 | ranks are Shadow, Asset, Ace, General; 'level' is only the player's |
| NAM-02 | judged | 2 | 10 | The text names "hidden grades (Vitality, Attack, Speed)" with S and B adjustments, all consistent with canon. |
| NAM-03 | auto | 2 | 10 | only Spirit, Souls and HP as resources |
| NAM-04 | judged | 1 | 10 | Army terms are used correctly: "soldiers", "one army slot", "Chosen cannot be eaten" and revive. |
| TON-01 | judged | 2 | 10 | The only sound reference is the cello-led "own cello motif". No cheap or too-fantasy sound words appear. |
| TON-02 | judged | 2 | 10 | All four pillars are present: the corpse decision, the hunt for the perfect soldier, the arm in focus, and committed aimed casts ("Cannot be cast while moving"). |
| TON-03 | both | 3 | 10 | auto: every entry has at least 3 anchors only Dark Touch has / judged: The text is full of game-only anchors (spell names, Souls and Spirit, rank names, the cyan arm, Chosen). Even without them, the specific visuals and rules would not fit another game. |
| UI-01 | judged | 1 | N/A | No fonts or UI text colours are specified. |
