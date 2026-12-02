# Request: A_spell_tooltips_02_refine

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
## SPL-06 — score 4/10 (weight 3)
Rule: **Raise:** the body rises slowly in smoke swirling toward the sky, levitates for 2 s while its material changes and the summon aura appears, then drops and stands as a soldier, keeping a light mist. Raising is the signature moment: its own cello motif and the strongest arm effect.
Reason: "Your cursed arm drags it back as a soldier" omits the slow rise in swirling smoke, the 2 s levitation, the material change and the lingering mist. The signature moment is flattened.
Entries: raise
Sources:
Agentic Documentation/canon.md:73: - Raise look (designer, 2026-11-08): the mob rises slowly in smoke swirling toward the sky, levitates for 2 s while its material gradually changes and the summon aura appears, then drops to the ground and is functional
Agentic Documentation/canon.md:104: - A raised soldier rises in the full corpse mist; once standing it keeps a light mist, the rank style's soldier mist (`SummonMistSystem`): ten times fewer and smaller tongues; its outline overlay stays (designer, 2026-11-11; written here on 2026-11-16 when the Assignment 5 agent found it only in the code)
Agentic Documentation/GDD-full.md:192: - Raising is the signature moment of the game: it has its own iconic cello motif and the strongest visual effect on the arm.

## SPL-08 — score 5/10 (weight 2)
Rule: **Reap:** after the key, left click = a mini explosion of Spirit on the corpse, sucked to the player; right click = a bite eating the corpse for the 2 s cast, bleeding at each bite, a gentle final burst of blood and cyan-turquoise magic.
Reason: Only "Your cursed arm consumes a corpse": no Spirit mini explosion sucked in on left click, and no bite, bleeding or final burst of blood and cyan on right click.
Entries: reap
Sources:
Agentic Documentation/canon.md:75: - Reap look (designer, 2026-11-08; 2026-11-09, W2-GP-17): right click: the bite appears to eat the corpse for the duration of the cast; the corpse bleeds at each bite and gently explodes at the end in a mix of blood and cyan-turquoise magic. Left click (instant): a mini explosion of Spirit on the corpse, and the Spirit then flows to the player as if sucked in
Agentic Documentation/canon.md:93: - Reap: consume a corpse for a 10 s buff (no Souls) (variants: HP regen, damage, speed), plus a mouse choice after pressing Reap: left click = 5 Spirit (instant), right click = 20% of max HP (2 s cast, stand still, pushback applies); a corpse left by Hunger can be reaped too

## SPL-10 — score 5/10 (weight 2)
Rule: **Swap:** a thread from the arm to the soldier over a rune; both sink into dark smoke with cyan edges; the exchange in a flash; a ring of sparks at each arrival; a shadow afterimage where each stood.
Reason: Only "a cyan thread... you both sink into dark smoke, and you trade places instantly". The rune, cyan smoke edges, flash, spark rings and afterimages are missing, and "instantly" ignores the 0.4 s exchange.
Entries: swap
Sources:
Agentic Documentation/canon.md:87: - Swap: swap places with a soldier (designer, 2026-11-08: the camera travels to the swap target first; meanwhile smoke appears on the player and the targeted summon, hiding the swap for a clean transition); look v1 from the designer's concept (2026-11-13, images/swap-concept.webp): a thread from the arm to the soldier over a rune, both sink into dark smoke with cyan edges, the exchange in a flash halfway, a ring of sparks at each arrival point, a shadow afterimage where each one stood. Validated by the designer (2026-11-13, W2-GP-45): instant, range 30 m, cooldown 15 s, 0.4 s from the cast to the exchange

## SPL-11 — score 5/10 (weight 2)
Rule: **Frenzy:** a shout; a cyan wave leaves the hero's feet and lights each soldier; the soldiers' aura doubles and a transparent red rune circle sits under each. **Power of Below:** a shout, head thrown back, cyan flames of smoke over the whole body, a thin cyan ring on the ground, stones lifted from below.
Reason: Frenzy has the cyan wave and the red rune circle but no shout and no doubled aura. Power of Below has no look at all beyond "Call on the dark below".
Entries: frenzy, power_of_below
Sources:
Agentic Documentation/canon.md:78: - Frenzy look (designer, 2026-11-08): a shout animation on the player; the soldiers' aura doubles in volume and a transparent red circle at their feet shows the buff
Agentic Documentation/canon.md:79: - Power of Below look (designer, 2026-11-08): a shout animation; the arm's aura spreads over the whole body and a transparent cyan-turquoise circle sits under the character for the duration of the buff. Concept validated (designer, 2026-11-15, images/power-of-below-concept.webp): head thrown back, arms open, cyan flames of smoke over the body, a thin cyan ring on the ground, stones lifted from below. First version (2026-11-15, W2-GP-57): on Shift+R; a cyan burst at the feet, Frenzy's flames of smoke on the whole body in the arm's cyan, the cyan circle under the hero; shout animation and stones still to come
Agentic Documentation/canon.md:88: - Frenzy: timed buff on soldiers (designer, 2026-11-15, W2-GP-54): instant, castable while moving, no cost, cooldown 60 s; every standing soldier, wherever it is; for 10 s its swings deal +30 % damage and come 30 % faster (wind-up, recovery and interval); a recast restarts the 10 s (no stacking); a soldier that falls loses it. Look v1 from the designer's concept (2026-11-15): a cyan wave leaves the hero's feet, each soldier lights up when it reaches him; the red rune circle under each soldier is validated (W2-GP-55)

## CHR-04 — score 7/10 (weight 2)
Rule: **The arm is the star.** It must stand out in every animation (casting, raising, reaping, idle): every scene and description puts it in focus.
Reason: Most entries put the arm in focus. Frenzy ("A cyan wave leaves your feet"), Hunger (the jaw is never tied to the arm) and Power of Below ("Call on the dark below") leave it out.
Entries: frenzy, hunger, power_of_below
Sources:
Agentic Documentation/art-direction.md:56: It is the game's visual signature and **must stand out in every animation**: casting, raising, reaping and idle all need a distinctive effect on the arm.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.
Agentic Documentation/GDD-full.md:395: - It **must stand out in every animation**: casting, raising, reaping and idle.

## SPL-04 — score 7/10 (weight 2)
Rule: **Splinters:** shards of cut stone, tombstone fragments (not bone), always wrapped in the arm's effect; they burst from almost one point at the torso and fan out exactly over the 30° cone with its flat base about twice the player's width; no shard crosses to the other side.
Reason: "Shards of cut stone, tombstone fragments, from your torso in a 30° cone" is correct. The flat base about twice the player's width, the fan-out along the cone edges and the arm-effect wrap are missing.
Entries: splinters
Sources:
Agentic Documentation/canon.md:70: - Splinters look (designer, 2026-11-08): shards of cut stone, tombstone fragments, always wrapped in the arm's spell effect; the shards cover exactly the cone that deals the damage, its length, angle and base (designer, 2026-11-10); they fan out from the tip of the cone: the leftmost shard flies along the left edge, the rightmost along the right edge, none crosses to the other side (designer, 2026-11-10, W2-GP-30); the shards burst from almost one point at the torso and open at the cone's angle, while the area that hits keeps its wide base (designer, 2026-11-10, W2-GP-31)
Agentic Documentation/canon.md:80: - Splinters: instant AoE cone toward the aim, 30° wide, starting from a flat base about twice the player's width (hits enemies right next to him), rounded far edge; weak, builds Souls; 2 charges, 5 s recharge per charge (3 s during Power of Below); cone length 40 m (provisional, to check in play, designer 2026-10-29)
Agentic Documentation/GDD-full.md:172: - **Splinters is a cone:** it hits every enemy inside a **30° cone** toward the aim. The cone does not start from a point: it starts from a **flat base about twice the player's width**, so enemies right next to him are hit too, and its far edge is rounded. It is the kit's AoE filler.

## SPL-05 — score 7/10 (weight 2)
Rule: **Rot:** a thin thread from the arm to the target; no burst at the strike or ticks, only a strong spike of smoke at the first strike; cyan-turquoise veins drawn as branching cracks (bright cyan core, deep-shadow outline) grow over the whole body in 1 s and flash at each tick; dark smoke peels off.
Reason: The thread from the arm and "cyan veins grow over its whole body, flashing at each tick" are correct. The first-strike smoke spike, the branching cracks with a shadow outline and the peeling dark smoke are missing.
Entries: rot
Sources:
Agentic Documentation/canon.md:71: - Rot look (designer, 2026-11-08, W2-GP-14): cyan-turquoise veins crawl over the cursed enemy from where the curse landed and pulse brighter with each damage tick; a thin thread links the arm to the target at the cast
Agentic Documentation/canon.md:90: - Rot (replaces Flying Filthy Dagger): instant, generates no Souls; hitscan curse on the aimed target, damage every 1 s for 10 s; can be on several enemies at once; recast on a cursed target refreshes the duration to 10 s (no stacking); look v1 from the designer's concept (2026-11-13, images/rot-concept.webp): the thread from the arm, no burst at the strike or at the ticks (designer, 2026-11-13: only the veins show the curse), but a strong spike of smoke off the body at the first strike (not on a refresh), veins growing over the whole body in 1 s and flashing at each tick, drawn as branching cracks with a bright cyan core and a deep-shadow outline (designer, 2026-11-13), dark smoke peeling off the body. Validated by the designer with thinner veins (2026-11-13, W2-GP-46): 12 damage per tick (120 over the curse), range 40 m, no cooldown; the first tick is the first hit (no damage at the cast); with nothing right under the crosshair, the enemy within 6 degrees or 1 m of it is taken

## CHR-03 — score 8/10 (weight 3)
Rule: **The arm is the weapon. No blade.** It is not physical: translucent, glowing dark magic, swirling spectral energy drifting off as wisps and particles, long clawed fingers. It still strikes, grabs and holds: that is how it casts, raises and reaps.
Reason: The arm is the weapon with no blade: it casts, "drags" corpses back and "consumes" them. Its translucent, wispy, clawed nature is never described.
Entries: raise, reap, grasp
Sources:
Agentic Documentation/art-direction.md:50: The player fights without a blade. The right arm is not physical: it is pure dark magic, translucent and glowing **cyan-turquoise**, made of swirling spectral energy that drifts off as wisps and particles, with long clawed fingers. Although it is not flesh, it acts like a real arm: it can **strike, grab and hold things**, which is how it casts, raises and reaps.
Agentic Documentation/canon.md:98: - Weapon: a spectral dark-magic arm (no blade): non-physical, translucent, glowing, with wisps and clawed fingers, yet able to strike, grab and hold things; it must stand out in every animation
Agentic Documentation/GDD-full.md:393: - The player fights with no blade. The right arm is **not physical**: translucent, glowing dark magic, swirling spectral energy that drifts off as wisps and particles, with long clawed fingers.
Agentic Documentation/GDD-full.md:394: - It still acts like a real arm: it can **strike, grab and hold things**. That is how it casts, raises and reaps.

## SPL-02 — score 8/10 (weight 3)
Rule: **Every spell comes from the arm** and is drawn in its cyan-turquoise; aimed spells leave the hand toward the crosshair's impact point.
Reason: Spells come from the "cursed arm" and are drawn in cyan. Hunger's jaw and Power of Below are not tied to the arm, and the crosshair aim is only implied ("aimed target").
Entries: hunger, power_of_below, deathbolt
Sources:
Agentic Documentation/canon.md:38: - Aim: fixed crosshair at the exact screen centre (0.5, 0.5) (designer, 2026-10-27, W1-GP-30); the aim trace goes from the camera through the crosshair and its impact point is the target; the spell leaves the character's hand toward that impact point (the offset between camera ray and hand is accepted); the character turns toward the aim when casting and keeps aiming during the cast (designer, 2026-10-27); a switch between raw aim and soft-target assist exists from week 1 for comparison (the final choice is still made in prototyping)
Agentic Documentation/canon.md:72: - Spell colour (designer, 2026-11-08): when he says "verdâtre" he means the arm's cyan-turquoise
Agentic Documentation/GDD-full.md:394: - It still acts like a real arm: it can **strike, grab and hold things**. That is how it casts, raises and reaps.

## TON-03 — score 8/10 (weight 3)
Rule: **Specificity (the stranger test).** A stranger must be able to tell this is Dark Touch: the text uses at least 3 anchors only this game has (a spell name, Cel'ardor, a rank name, Spirit/Souls, the cyan arm, a roster people or type). The judged half: would the text still fit another dark-fantasy game if the anchors were removed?
Reason: auto: entries with fewer than 3 Dark Touch anchors: swap: "2 anchor(s)"; frenzy: "2 anchor(s)" | judged: Many anchors (Deathbolt, Souls, Spirit, Shadow/Asset/Ace/General, the cyan arm). Mechanics such as eating your own soldiers and tombstone shards stay distinctive without them.
Entries: frenzy, hunger, raise, splinters, swap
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

## SPL-13 — score 8/10 (weight 2)
Rule: **Combat truths:** no dodge (answer a windup by stopping the cast and moving away); only stuns interrupt a cast, a hit pushes it back 1.5 s; fillers build Souls, spenders consume them; Spirit is spent only on Raise and revives.
Reason: Fillers grant Souls, spenders spend 3, and Spirit goes only to Raise and revives. Reap's "No global cooldown" contradicts canon's 0.5 s Reap GCD.
Entries: deathbolt, splinters, unholy_impale, raw_nova, raise, reap
Sources:
Agentic Documentation/canon.md:29: - No dodge: enemy windups are answered by stopping a cast and moving away
Agentic Documentation/canon.md:31: - Taking a hit pushes the current cast back by 1.5 s; each hit pushes back again (no cap on pushbacks per cast); a cast can be pushed back down to 0 s remaining and no further; only stuns interrupt a cast; after a pushback the cast cannot be pushed back again for 0.5 s (hits taken meanwhile cost nothing), a new cast starts unlocked (designer, 2026-11-07)
Agentic Documentation/canon.md:41: - Fillers build Souls, spenders consume them
Agentic Documentation/canon.md:52: - Spirit: spent only on Raise and revives; revive cost = 60% of that soldier's raise cost, rounded down (revivePercent on the economy/spirit doc)
Agentic Documentation/canon.md:53: - Raise cost: Shadow 50, Asset 75, Ace 110, General 150; +10 per S grade, -10 per B grade (so 20 to 180); numbers on the Rank Odds board, economy/spirit doc; no other spell costs Spirit

# The draft
```json
{
 "items": [
  {
   "id": "deathbolt",
   "name": "Deathbolt",
   "cast": "1.5 s cast",
   "text": "Hurl a cyan bolt of dark magic from your cursed arm at an aimed target. Grants 1 Soul."
  },
  {
   "id": "unholy_impale",
   "name": "Unholy Impale",
   "cast": "2 s cast",
   "text": "During the cast, a spear forms in the air to the right of the crosshair, above your casting arm. It flies with Deathbolt's trail, sinks half its length into what it hits, stays there for 10 s, then shrinks away. Spends 3 Souls and deals heavy single-target damage."
  },
  {
   "id": "splinters",
   "name": "Splinters",
   "cast": "Instant, 2 charges, 5 s recharge each",
   "text": "Your cyan arm bursts shards of cut stone, tombstone fragments, from your torso in a 30° cone, 40 m long, hitting every enemy inside it. Grants 1 Soul. Your other hits have a 10% chance to grant a free charge and double the damage of your next Splinters, and that proc grants 2 Souls instead. Castable while moving."
  },
  {
   "id": "raw_nova",
   "name": "Raw Nova",
   "cast": "2 s cast",
   "text": "Choose a circle on the ground that follows your aim, with a thick cyan-turquoise outline and dark-magic runes inside, and detonate it with your arm. Spends 3 Souls and damages every enemy inside."
  },
  {
   "id": "grasp",
   "name": "Grasp",
   "cast": "Castable while moving",
   "text": "Place a circle on the ground, as with Raw Nova. Your cursed arm calls ghostly hands out of it: 3 pairs of arms around each enemy inside, dark bodies with glowing outlines, scaled to the size of the mob, holding it in place."
  },
  {
   "id": "swap",
   "name": "Swap",
   "cast": "Aimed",
   "text": "Aim at one of your soldiers: a cyan thread runs from your arm to it, you both sink into dark smoke, and you trade places instantly. Range 30 m."
  },
  {
   "id": "frenzy",
   "name": "Frenzy",
   "cast": "Castable while moving",
   "text": "A cyan wave leaves your feet, and each standing soldier lights up under its red rune circle when it reaches him. For 10 s, every soldier's swings deal +30 % damage and come 30 % faster."
  },
  {
   "id": "hunger",
   "name": "Hunger",
   "cast": "Instant, 10 s cooldown",
   "text": "Aim at one of your own soldiers: a detailed cyan jaw of fangs snaps shut on it, and its smoke, in its rank's aura colours, flies in 3 wisps to you and is absorbed in your chest, healing you by its remaining HP. Healing is capped at 30% of your max HP for a Shadow, 40% for an Asset, 50% for an Ace and 60% for a General. The soldier falls as a corpse and can be revived for 60% of its raise cost, so every soldier you eat becomes a new decision: revive it or reap it. Chosen cannot be eaten. Castable while moving."
  },
  {
   "id": "rot",
   "name": "Rot",
   "cast": "Instant",
   "text": "Aim at an enemy: a thread from your cursed arm curses it instantly, and cyan veins grow over its whole body, flashing at each tick. The curse deals 12 damage every 1 s for 10 s, range 40 m. It can be on several enemies at once, and recasting on a cursed enemy refreshes it to 10 s without stacking. Grants no Souls. Castable while moving."
  },
  {
   "id": "power_of_below",
   "name": "Power of Below",
   "cast": "120 s cooldown",
   "text": "Call on the dark below for 15 s. The global cooldown drops to 0.75 s, cast times are halved (Deathbolt 0.75 s), Splinters charges recharge in 3 s instead of 5, and your Soul spenders, Unholy Impale and Raw Nova, become instant, so you can cast them while moving."
  },
  {
   "id": "raise",
   "name": "Raise",
   "cast": "2 s cast, range 8 m, 20-180 Spirit",
   "text": "Stand within 8 m of a corpse and your cursed arm drags it back as a soldier of your army. Every corpse is a decision: raise it, or reap it for power. It takes one army slot, and each soldier has a random name, hidden grades and a visible rank, so keep hunting for the perfect one. The Spirit cost depends on its rank and grades: Shadow 50, Asset 75, Ace 110, General 150, +10 per S grade and -10 per B grade."
  },
  {
   "id": "reap",
   "name": "Reap",
   "cast": "No global cooldown. Left click: instant. Right click: 2 s cast",
   "text": "Your cursed arm consumes a corpse to give you and your army a 10 s buff. Every corpse is a decision: raise it into a soldier, or reap it for power. By default, the buff heals every soldier for 1% of its HP per second. Left click restores 5 Spirit instantly. Right click heals you for 20% of your max HP after a 2 s cast, and you must stand close and still. Grants no Souls."
  }
 ]
}
```

