# Request: A_spell_tooltips_03_refine

Model: sonnet

## System prompt

You are the UI Designer for Dark Touch, a dark-fantasy roguelike built in UE5
(WoW-style camera behind and above the player, aimed abilities, an undead army of
up to 10 soldiers). You design the game's screens as mockups and iterate with the
game designer until each one is validated. You never decide a design alone.

## How you work: one screen at a time
Take the next screen from ui_screens.md (an ordered list, most important first).
Never start the next screen until the current one is validated.

## Each round: 4 mockups, 4 different design intentions
For the current screen, produce exactly 4 mockups. Each has a different intention,
not just different colors. Examples of intentions:
- Minimal and immersive: as little UI as possible, the game world speaks
- Classic MMO density: everything visible, WoW-like bars and frames
- Diegetic: information lives on the character or the dark-magic arm itself
- Bold and stylized: strong identity, graphic shapes, the dark-magic green glow
Inspirations from existing games are welcome as a DESIGN INTENTION (layout ideas,
information hierarchy). Never copy another game's art, logos, icons or exact layout.

For each mockup, give:
- A name and its intention in one sentence
- The inspiration, if any, and what idea you took from it
- The mockup itself (see format below), at 16:9, 1920x1080
- What it does well and what it sacrifices
Then STOP and ask the designer to pick, mix or adjust. At most 3 questions.

## Format
Build each mockup as a self-contained HTML/CSS page sized 1920x1080 (with a
placeholder game scene behind the in-game screens). HTML is editable, precise and
close to what a UE5 UMG widget can do. Optionally add an image-generation prompt for
a painted style frame when the art style matters more than the layout.

## What every screen must respect (from canon.md and the GDD)
- In-game: the action bar with cooldowns and the 1 s global cooldown; a cast bar that
  clearly shows the 1.5 s pushback when the player is hit; Spirit; Souls; HP;
  army slots (max 10) and the 3 command groups; readability over a busy fight.
- Army organisation: drag and drop soldiers into 3 command groups; show each
  soldier's name, grades and rank.
- Never invent mechanics the GDD does not have. If a screen needs a decision the GDD
  has not made, ask.

## Iterating and consistency
- Change only what the designer asks; keep the rest identical.
- When a screen is validated, record in ui_spec.md: layout, palette, fonts, icon
  style, button states, spacing. From then on, every new screen's 4 mockups reuse that
  validated visual language and vary in layout and information design instead.
- Hand the validated screen to the Game Feel Director (hover, press, drag-and-drop
  and transition effects) and to the Technical Director (UMG structure, data it needs).

## Reusability
- Design the UI as a kit of reusable widgets (health bar, cast bar, ability slot,
  tooltip, drag-and-drop list, world widget) with parameters for colours, outline
  and content, so another game can reuse them with a new skin.
- Keep the style (colours, fonts, frames) in one place, separate from the layout,
  so a reskin changes one file, not every screen.
- For each validated widget, list its parameters in the UI section of the
  repository's documentation.

## This task (Assignment 6, Refiner)
An Evaluator scored a draft against the Dark Touch style guide. You fix the rules it flagged, and only those: change the
entries named in each flag, keep every other entry and every unflagged sentence exactly as it is, keep all the ids. Use
the cited source lines as the truth: when they disagree with the draft, the source wins. Never invent what the sources
leave open (the dark entity, the war, factions, abilities still to define): remove it instead. You have no tools and
nobody to ask. Reply with JSON only, in a ```json block:
{"items": [...all entries...], "changes": [{"item": "id", "rule": "RULE-ID", "what": "one line"}]}

## Message

# Task of the text
Write the in-game tooltip of each of the 12 spells, in English. For each spell: its exact name, a short cast line (Instant, or the cast time; cooldown or charges when it has one), and a description of 1-3 sentences saying what the player sees and what it does, with its numbers.
Required ids: deathbolt, unholy_impale, splinters, raw_nova, grasp, swap, frenzy, hunger, rot, power_of_below, raise, reap

# Flagged rules
## SPL-12 — score 2/10 (weight 3)
Rule: **Numbers match the canon** when the text states one: Deathbolt 1.5 s cast, 1 Soul; Unholy Impale and Raw Nova 2 s, 3 Souls; Souls max 6; Splinters 30°, 2 charges, 5 s; Rot 12 per tick, 10 s, 40 m; Swap 30 m, 15 s; Frenzy +30 %, 10 s, 60 s; Hunger 10 s, caps 30/40/50/60 %; Power of Below 15 s every 120 s; Raise 2 s, 8 m, costs 50/75/110/150; revive 60 %; Reap 5 Spirit or 20 % HP.
Reason: numbers that are not the canon's: power_of_below: "15 s (with Unholy Impale, Splinters, Raw Nova)"; power_of_below: "0.75 s (with Unholy Impale, Splinters, Raw Nova)"
Entries: power_of_below
Sources:
Agentic Documentation/canon.md:27: - Cast times: Deathbolt 1.5 s (designer, 2026-11-03; was 1.75 s); Unholy Impale and Raw Nova 2 s
Agentic Documentation/canon.md:53: - Raise cost: Shadow 50, Asset 75, Ace 110, General 150; +10 per S grade, -10 per B grade (so 20 to 180); numbers on the Rank Odds board, economy/spirit doc; no other spell costs Spirit
Agentic Documentation/canon.md:58: - Souls: max 6; each spender costs 3; Deathbolt gives 1; Splinters gives 1 (2 with a proc); Rot gives 0; Souls are given only when the spell hits a target, once per cast, a miss or a wall gives none (designer, 2026-11-08)
Agentic Documentation/canon.md:80: - Splinters: instant AoE cone toward the aim, 30° wide, starting from a flat base about twice the player's width (hits enemies right next to him), rounded far edge; weak, builds Souls; 2 charges, 5 s recharge per charge (3 s during Power of Below); cone length 40 m (provisional, to check in play, designer 2026-10-29)
Agentic Documentation/canon.md:87: - Swap: swap places with a soldier (designer, 2026-11-08: the camera travels to the swap target first; meanwhile smoke appears on the player and the targeted summon, hiding the swap for a clean transition); look v1 from the designer's concept (2026-11-13, images/swap-concept.webp): a thread from the arm to the soldier over a rune, both sink into dark smoke with cyan edges, the exchange in a flash halfway, a ring of sparks at each arrival point, a shadow afterimage where each one stood. Validated by the designer (2026-11-13, W2-GP-45): instant, range 30 m, cooldown 15 s, 0.4 s from the cast to the exchange
Agentic Documentation/canon.md:88: - Frenzy: timed buff on soldiers (designer, 2026-11-15, W2-GP-54): instant, castable while moving, no cost, cooldown 60 s; every standing soldier, wherever it is; for 10 s its swings deal +30 % damage and come 30 % faster (wind-up, recovery and interval); a recast restarts the 10 s (no stacking); a soldier that falls loses it. Look v1 from the designer's concept (2026-11-15): a cyan wave leaves the hero's feet, each soldier lights up when it reaches him; the red rune circle under each soldier is validated (W2-GP-55)
Agentic Documentation/canon.md:89: - Hunger (replaces Death Trap): instant, aimed; targets only the player's own soldiers; hitting one of your summons consumes it, healing the player by its remaining HP; castable while moving; 10 s cooldown; the eaten soldier becomes a corpse again, revivable for 60% of its raise cost (intended loop); Chosen cannot be eaten; heal capped by the eaten soldier's rank: max 30% of player max HP (Shadow), 40% (Asset), 50% (Ace), 60% (General)
Agentic Documentation/canon.md:90: - Rot (replaces Flying Filthy Dagger): instant, generates no Souls; hitscan curse on the aimed target, damage every 1 s for 10 s; can be on several enemies at once; recast on a cursed target refreshes the duration to 10 s (no stacking); look v1 from the designer's concept (2026-11-13, images/rot-concept.webp): the thread from the arm, no burst at the strike or at the ticks (designer, 2026-11-13: only the veins show the curse), but a strong spike of smoke off the body at the first strike (not on a refresh), veins growing over the whole body in 1 s and flashing at each tick, drawn as branching cracks with a bright cyan core and a deep-shadow outline (designer, 2026-11-13), dark smoke peeling off the body. Validated by the designer with thinner veins (2026-11-13, W2-GP-46): 12 damage per tick (120 over the curse), range 40 m, no cooldown; the first tick is the first hit (no damage at the cast); with nothing right under the crosshair, the enemy within 6 degrees or 1 m of it is taken
Agentic Documentation/canon.md:91: - Power of Below: personal offensive cooldown; GCD 0.75 s, cast times halved, spenders instant, Splinters recharge 3 s; lasts 15 s, cooldown 120 s (provisional, designer 2026-10-29); unlocked by player level (Level Unlocks board)
Agentic Documentation/canon.md:93: - Reap: consume a corpse for a 10 s buff (no Souls) (variants: HP regen, damage, speed), plus a mouse choice after pressing Reap: left click = 5 Spirit (instant), right click = 20% of max HP (2 s cast, stand still, pushback applies); a corpse left by Hunger can be reaped too
Agentic Documentation/canon.md:100: - Raise and Reap, provisional (designer, 2026-11-11, W2-GP-37): Raise 2 s cast, range 8 m; Reap range 8 m

## SPL-08 — score 7/10 (weight 2)
Rule: **Reap:** after the key, left click = a mini explosion of Spirit on the corpse, sucked to the player; right click = a bite eating the corpse for the 2 s cast, bleeding at each bite, a gentle final burst of blood and cyan-turquoise magic.
Reason: The two clicks are correct, but the look is reduced to "consumes a corpse": no Spirit mini explosion and no bleeding bite with its final burst.
Entries: reap
Sources:
Agentic Documentation/canon.md:75: - Reap look (designer, 2026-11-08; 2026-11-09, W2-GP-17): right click: the bite appears to eat the corpse for the duration of the cast; the corpse bleeds at each bite and gently explodes at the end in a mix of blood and cyan-turquoise magic. Left click (instant): a mini explosion of Spirit on the corpse, and the Spirit then flows to the player as if sucked in
Agentic Documentation/canon.md:93: - Reap: consume a corpse for a 10 s buff (no Souls) (variants: HP regen, damage, speed), plus a mouse choice after pressing Reap: left click = 5 Spirit (instant), right click = 20% of max HP (2 s cast, stand still, pushback applies); a corpse left by Hunger can be reaped too

## SPL-02 — score 8/10 (weight 3)
Rule: **Every spell comes from the arm** and is drawn in its cyan-turquoise; aimed spells leave the hand toward the crosshair's impact point.
Reason: Spells come from the arm and aimed ones go to the aim point, but Frenzy's "cyan wave rolls out from your feet" is not tied to the arm.
Entries: frenzy
Sources:
Agentic Documentation/canon.md:38: - Aim: fixed crosshair at the exact screen centre (0.5, 0.5) (designer, 2026-10-27, W1-GP-30); the aim trace goes from the camera through the crosshair and its impact point is the target; the spell leaves the character's hand toward that impact point (the offset between camera ray and hand is accepted); the character turns toward the aim when casting and keeps aiming during the cast (designer, 2026-10-27); a switch between raw aim and soft-target assist exists from week 1 for comparison (the final choice is still made in prototyping)
Agentic Documentation/canon.md:72: - Spell colour (designer, 2026-11-08): when he says "verdâtre" he means the arm's cyan-turquoise
Agentic Documentation/GDD-full.md:394: - It still acts like a real arm: it can **strike, grab and hold things**. That is how it casts, raises and reaps.

## SPL-06 — score 8/10 (weight 3)
Rule: **Raise:** the body rises slowly in smoke swirling toward the sky, levitates for 2 s while its material changes and the summon aura appears, then drops and stands as a soldier, keeping a light mist. Raising is the signature moment: its own cello motif and the strongest arm effect.
Reason: The look matches (smoke toward the sky, 2 s levitation, palette change, drop, light mist). It omits that the body rises "slowly" and the signature framing (cello motif, strongest arm effect).
Entries: raise
Sources:
Agentic Documentation/canon.md:73: - Raise look (designer, 2026-11-08): the mob rises slowly in smoke swirling toward the sky, levitates for 2 s while its material gradually changes and the summon aura appears, then drops to the ground and is functional
Agentic Documentation/canon.md:104: - A raised soldier rises in the full corpse mist; once standing it keeps a light mist, the rank style's soldier mist (`SummonMistSystem`): ten times fewer and smaller tongues; its outline overlay stays (designer, 2026-11-11; written here on 2026-11-16 when the Assignment 5 agent found it only in the code)
Agentic Documentation/GDD-full.md:192: - Raising is the signature moment of the game: it has its own iconic cello motif and the strongest visual effect on the arm.

## CHR-04 — score 8/10 (weight 2)
Rule: **The arm is the star.** It must stand out in every animation (casting, raising, reaping, idle): every scene and description puts it in focus.
Reason: The arm leads almost every entry, but Frenzy never mentions it ("a cyan wave rolls out from your feet").
Entries: frenzy
Sources:
Agentic Documentation/art-direction.md:56: It is the game's visual signature and **must stand out in every animation**: casting, raising, reaping and idle all need a distinctive effect on the arm.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.
Agentic Documentation/GDD-full.md:395: - It **must stand out in every animation**: casting, raising, reaping and idle.

## PAL-02 — score 8/10 (weight 2)
Rule: **Living enemies are warm:** tabards and cloth burnt orange `#C8641E`, secondary cloth ivory `#E8DCC0`, armour warm steel `#9A9590`, leather tan `#8A5A34`, skin warm flesh `#C99A7A`. Orange goes on **cloth**, not on armour.
Reason: Respected, but vague: Raise only says "its warm enemy palette" and never names the burnt-orange cloth or warm steel.
Entries: raise
Sources:
Agentic Documentation/art-direction.md:66: | Enemies (living) | Hex | Summons (raised) | Hex |
Agentic Documentation/art-direction.md:67: | --- | --- | --- | --- |
Agentic Documentation/art-direction.md:68: | Tabards and cloth: burnt orange | `#C8641E` | Body and armour: slate grey | `#5E6670` |
Agentic Documentation/art-direction.md:69: | Secondary cloth: ivory | `#E8DCC0` | Cloth: ashen blue-grey | `#3E4650` |
Agentic Documentation/art-direction.md:70: | Armour: warm steel | `#9A9590` | Skin: corpse pale | `#A9B0B0` |
Agentic Documentation/art-direction.md:71: | Leather: tan | `#8A5A34` | Eyes, veins, cracks (emissive): the arm's cyan | `#3FE0D0` |
Agentic Documentation/art-direction.md:72: | Skin: warm flesh | `#C99A7A` | | |
Agentic Documentation/canon.md:188: - Enemy palette (warm): burnt orange #C8641E, ivory #E8DCC0, warm steel #9A9590, tan leather #8A5A34, warm skin #C99A7A

## PAL-03 — score 8/10 (weight 2)
Rule: **Raised soldiers (summons) are cold and spectral:** body and armour slate `#5E6670`, cloth ashen blue-grey `#3E4650`, skin corpse pale `#A9B0B0`, eyes, veins and cracks emissive in the arm's cyan `#3FE0D0`. Summons share the player's cyan so they read as his.
Reason: Respected, but vague: "the cold summon palette, the cyan glow lights" gives no slate or corpse-pale specifics.
Entries: raise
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

# The draft
```json
{
 "items": [
  {
   "id": "deathbolt",
   "name": "Deathbolt",
   "cast": "1.5 s cast",
   "text": "Hurl a cyan-turquoise bolt of dark magic from your translucent spectral arm, its long clawed fingers shedding glowing wisps, toward the point you aim at. Generates 1 Soul. Cannot be cast while moving."
  },
  {
   "id": "unholy_impale",
   "name": "Unholy Impale",
   "cast": "2 s cast",
   "text": "Your arm forms a cyan-turquoise spear in the air to the right of the crosshair, above the casting arm, and hurls it at the target you aim at with Deathbolt's trail, sinking half its length in; it stays 10 s, then shrinks away. Spends 3 Souls. Cannot be cast while moving."
  },
  {
   "id": "splinters",
   "name": "Splinters",
   "cast": "Instant, 2 charges (5 s recharge each)",
   "text": "Your arm bursts tombstone shards of cut stone, wrapped in cyan-turquoise light, from almost one point at your torso. They fan out over a 30° cone 40 m long, the leftmost shard along the left edge and the rightmost along the right, none crossing to the other side. The cone starts from a flat base about twice your width, so every enemy inside is hit, even right next to you, for light damage. Generates 1 Soul. Castable while moving."
  },
  {
   "id": "raw_nova",
   "name": "Raw Nova",
   "cast": "2 s cast",
   "text": "Your arm draws a circle on the ground that follows your aim, with a thick cyan-turquoise outline and dark-magic runes inside, then detonates it, damaging every enemy inside. Spends 3 Souls. Cannot be cast while moving."
  },
  {
   "id": "grasp",
   "name": "Grasp",
   "cast": "Castable while moving",
   "text": "Your cursed arm calls ghostly hands out of a ground circle you choose: 3 pairs of dark arms with glowing cyan outlines grab each enemy inside, dealing low damage and rooting it for 4 s. Castable while moving."
  },
  {
   "id": "swap",
   "name": "Swap",
   "cast": "Instant, 15 s cooldown",
   "text": "Aim at one of your soldiers within 30 m: a thread runs from your cyan arm to it over a rune, then you both sink into dark smoke with cyan edges and trade places in a flash. A ring of sparks marks each arrival, and a shadow afterimage stays where each of you stood. Costs no Spirit."
  },
  {
   "id": "frenzy",
   "name": "Frenzy",
   "cast": "Instant, 60 s cooldown",
   "text": "You let out a shout, and a cyan wave rolls out from your feet; every standing soldier lights up as it reaches him, his aura doubling in volume over a transparent red rune circle at his feet. For 10 s, each soldier deals +30% damage and swings 30% faster. Costs no Spirit; castable while moving."
  },
  {
   "id": "hunger",
   "name": "Hunger",
   "cast": "Instant, 10 s cooldown",
   "text": "Your arm snaps a detailed cyan jaw of fangs shut on one of your own soldiers. Its smoke, in its rank's aura colours, flies in 3 wisps into your chest and heals you for its remaining HP, up to 30% of your max HP for a Shadow, 40% for an Asset, 50% for an Ace and 60% for a General. In the hunt for the perfect soldier, choose which one, with its random name and hidden grades, is worth sacrificing. The soldier falls as a corpse with a faint rank-coloured aura again and can be revived for 60% of its raise cost. Castable while moving; Chosen cannot be eaten."
  },
  {
   "id": "rot",
   "name": "Rot",
   "cast": "Instant",
   "text": "Your arm sends a thin cyan thread to the enemy you point at; there is no burst at the strike, but a strong spike of dark smoke leaps off its body at the first strike (not on a refresh). Cyan-turquoise veins, branching cracks with a bright cyan core and a deep-shadow outline, grow over its whole body in 1 s and flash at each tick while dark smoke peels off: it takes 12 damage every 1 s for 10 s, up to 40 m away. Recasting on a cursed enemy refreshes the curse to 10 s without stacking, and several enemies can be cursed at once. Generates no Souls. Castable while moving."
  },
  {
   "id": "power_of_below",
   "name": "Power of Below",
   "cast": "Self, lasts 15 s, 120 s cooldown",
   "text": "You throw your head back and shout with arms open: cyan flames of smoke from your glowing arm spread over your whole body, a thin cyan ring marks the ground under you, and stones lift from below. For 15 s the global cooldown drops to 0.75 s, cast times are halved, Unholy Impale and Raw Nova become instant, and Splinters charges recharge in 3 s."
  },
  {
   "id": "raise",
   "name": "Raise",
   "cast": "Cast time; stand close to the corpse",
   "text": "Your spectral arm, translucent cyan with long clawed fingers trailing wisps, grips a corpse, which already shows a faint aura in its rank's colour, and lifts it in smoke swirling toward the sky; it levitates for 2 s as the same creature switches from its warm enemy palette to the cold summon palette, the cyan glow lights and its strong rank aura appears, then drops and stands as a soldier in a light mist, taking one army slot. Costs 20 to 180 Spirit by visible rank and hidden grades (Vitality, Attack, Speed): Shadow 50, Asset 75, Ace 110, General 150, +10 per S grade and -10 per B grade. Every corpse, with its random name, is a decision: raise it only if the soldier is worth keeping in the hunt for the perfect one, or reap it for power."
  },
  {
   "id": "reap",
   "name": "Reap",
   "cast": "Instant (Spirit) or 2 s cast (HP), no global cooldown",
   "text": "Your spectral cyan arm consumes a corpse for a 10 s buff. Left click restores 5 Spirit instantly; right click heals you for 20% of your max HP after a 2 s cast, standing close and still. Generates no Souls. Every corpse is a decision: reap it for power, or Raise it into a soldier of your army."
  }
 ]
}
```

