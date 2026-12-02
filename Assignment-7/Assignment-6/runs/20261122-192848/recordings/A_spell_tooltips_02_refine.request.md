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
## SPL-11 — score 5/10 (weight 2)
Rule: **Frenzy:** a shout; a cyan wave leaves the hero's feet and lights each soldier; the soldiers' aura doubles and a transparent red rune circle sits under each. **Power of Below:** a shout, head thrown back, cyan flames of smoke over the whole body, a thin cyan ring on the ground, stones lifted from below.
Reason: Frenzy's shout is replaced by "At a flick of your arm" and the doubled aura is missing; Power of Below's look is reduced to "surges through your glowing cyan arm", with no shout, body flames, ring or stones.
Entries: frenzy, power_of_below
Sources:
Agentic Documentation/canon.md:78: - Frenzy look (designer, 2026-11-08): a shout animation on the player; the soldiers' aura doubles in volume and a transparent red circle at their feet shows the buff
Agentic Documentation/canon.md:79: - Power of Below look (designer, 2026-11-08): a shout animation; the arm's aura spreads over the whole body and a transparent cyan-turquoise circle sits under the character for the duration of the buff. Concept validated (designer, 2026-11-15, images/power-of-below-concept.webp): head thrown back, arms open, cyan flames of smoke over the body, a thin cyan ring on the ground, stones lifted from below. First version (2026-11-15, W2-GP-57): on Shift+R; a cyan burst at the feet, Frenzy's flames of smoke on the whole body in the arm's cyan, the cyan circle under the hero; shout animation and stones still to come
Agentic Documentation/canon.md:88: - Frenzy: timed buff on soldiers (designer, 2026-11-15, W2-GP-54): instant, castable while moving, no cost, cooldown 60 s; every standing soldier, wherever it is; for 10 s its swings deal +30 % damage and come 30 % faster (wind-up, recovery and interval); a recast restarts the 10 s (no stacking); a soldier that falls loses it. Look v1 from the designer's concept (2026-11-15): a cyan wave leaves the hero's feet, each soldier lights up when it reaches him; the red rune circle under each soldier is validated (W2-GP-55)

## SPL-12 — score 6/10 (weight 3)
Rule: **Numbers match the canon** when the text states one: Deathbolt 1.5 s cast, 1 Soul; Unholy Impale and Raw Nova 2 s, 3 Souls; Souls max 6; Splinters 30°, 2 charges, 5 s; Rot 12 per tick, 10 s, 40 m; Swap 30 m, 15 s; Frenzy +30 %, 10 s, 60 s; Hunger 10 s, caps 30/40/50/60 %; Power of Below 15 s every 120 s; Raise 2 s, 8 m, costs 50/75/110/150; revive 60 %; Reap 5 Spirit or 20 % HP.
Reason: numbers that are not the canon's: power_of_below: "0.75 s (with Unholy Impale, Splinters, Raw Nova)"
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

## SPL-05 — score 7/10 (weight 2)
Rule: **Rot:** a thin thread from the arm to the target; no burst at the strike or ticks, only a strong spike of smoke at the first strike; cyan-turquoise veins drawn as branching cracks (bright cyan core, deep-shadow outline) grow over the whole body in 1 s and flash at each tick; dark smoke peels off.
Reason: The thread and "branching veins spread over its whole body" are right, but the veins' cyan, the smoke spike at the first strike, the flash at each tick and the peeling dark smoke are absent.
Entries: rot
Sources:
Agentic Documentation/canon.md:71: - Rot look (designer, 2026-11-08, W2-GP-14): cyan-turquoise veins crawl over the cursed enemy from where the curse landed and pulse brighter with each damage tick; a thin thread links the arm to the target at the cast
Agentic Documentation/canon.md:90: - Rot (replaces Flying Filthy Dagger): instant, generates no Souls; hitscan curse on the aimed target, damage every 1 s for 10 s; can be on several enemies at once; recast on a cursed target refreshes the duration to 10 s (no stacking); look v1 from the designer's concept (2026-11-13, images/rot-concept.webp): the thread from the arm, no burst at the strike or at the ticks (designer, 2026-11-13: only the veins show the curse), but a strong spike of smoke off the body at the first strike (not on a refresh), veins growing over the whole body in 1 s and flashing at each tick, drawn as branching cracks with a bright cyan core and a deep-shadow outline (designer, 2026-11-13), dark smoke peeling off the body. Validated by the designer with thinner veins (2026-11-13, W2-GP-46): 12 damage per tick (120 over the curse), range 40 m, no cooldown; the first tick is the first hit (no damage at the cast); with nothing right under the crosshair, the enemy within 6 degrees or 1 m of it is taken

## SPL-10 — score 7/10 (weight 2)
Rule: **Swap:** a thread from the arm to the soldier over a rune; both sink into dark smoke with cyan edges; the exchange in a flash; a ring of sparks at each arrival; a shadow afterimage where each stood.
Reason: The thread, the dark smoke with cyan edges and the flash are present, but the rune, the rings of sparks and the shadow afterimages are missing.
Entries: swap
Sources:
Agentic Documentation/canon.md:87: - Swap: swap places with a soldier (designer, 2026-11-08: the camera travels to the swap target first; meanwhile smoke appears on the player and the targeted summon, hiding the swap for a clean transition); look v1 from the designer's concept (2026-11-13, images/swap-concept.webp): a thread from the arm to the soldier over a rune, both sink into dark smoke with cyan edges, the exchange in a flash halfway, a ring of sparks at each arrival point, a shadow afterimage where each one stood. Validated by the designer (2026-11-13, W2-GP-45): instant, range 30 m, cooldown 15 s, 0.4 s from the cast to the exchange

## SET-07 — score 7/10 (weight 1)
Rule: **The hunt for the perfect soldier:** random names, hidden grades and visible ranks make each soldier unique.
Reason: "raise it only if the soldier is worth keeping" and the grade and rank costs hint at the hunt, but random names and hidden grades are never mentioned.
Entries: raise, hunger
Sources:
Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
Agentic Documentation/GDD-full.md:255: **Hunting for the right soldier is a core part of the game.**

## CHR-03 — score 8/10 (weight 3)
Rule: **The arm is the weapon. No blade.** It is not physical: translucent, glowing dark magic, swirling spectral energy drifting off as wisps and particles, long clawed fingers. It still strikes, grabs and holds: that is how it casts, raises and reaps.
Reason: No blade, and the arm grabs and lifts ("Your arm lifts a corpse"), but its spectral nature is barely shown: "spectral arm" once, with no translucency, wisps or claws.
Entries: deathbolt, raise
Sources:
Agentic Documentation/art-direction.md:50: The player fights without a blade. The right arm is not physical: it is pure dark magic, translucent and glowing **cyan-turquoise**, made of swirling spectral energy that drifts off as wisps and particles, with long clawed fingers. Although it is not flesh, it acts like a real arm: it can **strike, grab and hold things**, which is how it casts, raises and reaps.
Agentic Documentation/canon.md:98: - Weapon: a spectral dark-magic arm (no blade): non-physical, translucent, glowing, with wisps and clawed fingers, yet able to strike, grab and hold things; it must stand out in every animation
Agentic Documentation/GDD-full.md:393: - The player fights with no blade. The right arm is **not physical**: translucent, glowing dark magic, swirling spectral energy that drifts off as wisps and particles, with long clawed fingers.
Agentic Documentation/GDD-full.md:394: - It still acts like a real arm: it can **strike, grab and hold things**. That is how it casts, raises and reaps.

## TON-03 — score 8/10 (weight 3)
Rule: **Specificity (the stranger test).** A stranger must be able to tell this is Dark Touch: the text uses at least 3 anchors only this game has (a spell name, Cel'ardor, a rank name, Spirit/Souls, the cyan arm, a roster people or type). The judged half: would the text still fit another dark-fantasy game if the anchors were removed?
Reason: auto: entries with fewer than 3 Dark Touch anchors: swap: "2 anchor(s)"; frenzy: "2 anchor(s)" | judged: Many anchors (spell names, Souls and Spirit, Shadow/Asset/Ace/General, Chosen, the cyan arm), and even without them the Raise/Reap and Hunger loops stay specific.
Entries: frenzy, hunger, raise, reap, swap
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

## NAM-02 — score 8/10 (weight 2)
Rule: **Grades** are hidden, one per stat: Vitality, Attack, Speed; S = 1.25x, A = 1x, B = 0.75x. In the French widget: Vitalité / Attaque / Vitesse.
Reason: S and B grades are used correctly in Raise's cost, but they are not said to be hidden or tied to their stats.
Entries: raise
Sources:
Agentic Documentation/canon.md:140: - Hidden grades rolled at random, one per stat: Vitality (max HP), Attack (damage), Speed (cast speed for ranged, movement speed for melee)
Agentic Documentation/canon.md:141: - Grades: S = 1.25x, A = 1x, B = 0.75x
Agentic Documentation/canon.md:157: - Aiming at a corpse opens a world widget above it: name, rank, grade of each stat; gold outline for elites. First version (2026-11-11): name, rank in the rank's colour, Vitalité / Attaque / Vitesse grades (S gold, A plain, B dim) and the Raise price for the player; names drawn from DT_MobNames, grades from DA_StatGrades_Tier1 (tier 1 odds); a raised soldier gets base x grade x rank

## PAL-07 — score 8/10 (weight 2)
Rule: **Where the rank shows:** on a living enemy only on its health bar (modern WoW retail nameplate), **no effect on the body**; on a corpse a faint aura (a glowing rim hugging the silhouette, thin tongues of mist curling up in the rank colour); on a summon a strong aura that dominates its palette.
Reason: Consistent with the summon aura ("its smoke, in its rank's aura colours", "the summon aura appears"), but it stays vague and corpse auras are not shown.
Entries: hunger, raise
Sources:
Agentic Documentation/canon.md:152: - Rank on enemies: shown on the health bar (default modern WoW retail nameplate style), no effect on the body
Agentic Documentation/canon.md:155: - Rank on corpses: faint aura, weaker than on summons but visible. Look (designer, 2026-11-11, concept): once the body lies still, a glowing rim hugging the corpse's silhouette and thin tongues of mist curling up from it, in the rank's colour (Shadow pale green kept away from the arm's cyan, Asset purple, Ace black with a silver edge, General deep red with a black outline); each tongue is born small and transparent, then grows and fades in, so none pops in (W2-GP-35); nothing on the living. For now each placed enemy has a fixed rank set on it in the level
Agentic Documentation/canon.md:156: - Rank on summons: an aura that dominates the summon palette
Agentic Documentation/art-direction.md:89: - **On enemies:** no effect on the body. The rank shows on the **health bar**, styled like the default modern WoW (retail) nameplate health bar, with no add-ons. **Elites** get a **gold outline** on their health bar.
Agentic Documentation/art-direction.md:90: - **On corpses:** a **faint aura**, weaker than on summons but still visible, so the player can scan the battlefield for good ranks. Aiming at a corpse opens a world widget above it with its name, rank and stat grades (gold outline for elites); holding **Alt** shows every health bar and corpse widget at once.
Agentic Documentation/art-direction.md:91: - **On summons:** the rank is an **aura**, an overlay on the skeletal mesh material plus a little smoke. It **dominates the summon palette** and is more visible than the base material.

## SPL-03 — score 8/10 (weight 2)
Rule: **Unholy Impale:** a spear that forms in the air to the right of the crosshair, above the casting arm (not in the hand, not from the ground), flies with Deathbolt's trail, sinks half its length into what it hits, stays 10 s, then shrinks away.
Reason: Correct on forming "in the air to the right of the crosshair", sinking half its length, staying 10 s and shrinking away, but "above the casting arm" and Deathbolt's trail are missing.
Entries: unholy_impale
Sources:
Agentic Documentation/canon.md:69: - Unholy Impale look (designer, 2026-11-08): a spear that forms to the right of the crosshair, above the casting arm, during the cast (not in the hand; designer, 2026-11-08: FormOffset 35, 85, 75 from the caster), flies with the Deathbolt's trail, goes half its length into what it hits (wall or enemy), stays 10 s, then shrinks and is destroyed

## SPL-04 — score 8/10 (weight 2)
Rule: **Splinters:** shards of cut stone, tombstone fragments (not bone), always wrapped in the arm's effect; they burst from almost one point at the torso and fan out exactly over the 30° cone with its flat base about twice the player's width; no shard crosses to the other side.
Reason: Tombstone shards of cut stone, wrapped in cyan, "from almost one point at your torso" over a 30° cone are correct, but the flat base about twice the player's width and the no-crossing edges are missing.
Entries: splinters
Sources:
Agentic Documentation/canon.md:70: - Splinters look (designer, 2026-11-08): shards of cut stone, tombstone fragments, always wrapped in the arm's spell effect; the shards cover exactly the cone that deals the damage, its length, angle and base (designer, 2026-11-10); they fan out from the tip of the cone: the leftmost shard flies along the left edge, the rightmost along the right edge, none crosses to the other side (designer, 2026-11-10, W2-GP-30); the shards burst from almost one point at the torso and open at the cone's angle, while the area that hits keeps its wide base (designer, 2026-11-10, W2-GP-31)
Agentic Documentation/canon.md:80: - Splinters: instant AoE cone toward the aim, 30° wide, starting from a flat base about twice the player's width (hits enemies right next to him), rounded far edge; weak, builds Souls; 2 charges, 5 s recharge per charge (3 s during Power of Below); cone length 40 m (provisional, to check in play, designer 2026-10-29)
Agentic Documentation/GDD-full.md:172: - **Splinters is a cone:** it hits every enemy inside a **30° cone** toward the aim. The cone does not start from a point: it starts from a **flat base about twice the player's width**, so enemies right next to him are hit too, and its far edge is rounded. It is the kit's AoE filler.

## PAL-04 — score 8/10 (weight 1)
Rule: **Same unit, two palettes:** one mesh and one material per type; a "Raised" parameter switches the enemy palette to the summon palette and lights the cyan glow. A raised soldier is the same creature, not a new design.
Reason: "its material changes and the summon aura appears" fits the Raised-parameter switch on the same creature, but the palette swap is only implied.
Entries: raise
Sources:
Agentic Documentation/art-direction.md:64: **Enemies are warm and alive; summons are cold and spectral.** Warm against cool reads fastest, and orange against cyan stays clear for colour-blind players. Each type uses one mesh with one material: a "Raised" parameter switches it from the enemy palette to the summon palette and lights up the cyan glow.
Agentic Documentation/canon.md:190: - One material per type; a Raised parameter switches enemy palette to summon palette
Agentic Documentation/GDD-full.md:240: **Enemies and soldiers share the same roster and the same behaviour:** a creature you fought plays the same way once raised.

# The draft
```json
{
 "items": [
  {
   "id": "deathbolt",
   "name": "Deathbolt",
   "cast": "1.5 s cast",
   "text": "Hurl a cyan-turquoise bolt of dark magic from your spectral arm toward the point you aim at. Generates 1 Soul. Cannot be cast while moving."
  },
  {
   "id": "unholy_impale",
   "name": "Unholy Impale",
   "cast": "2 s cast",
   "text": "Your arm forms a cyan-turquoise spear in the air to the right of the crosshair and hurls it at the target you aim at, sinking half its length in; it stays 10 s, then shrinks away. Spends 3 Souls. Cannot be cast while moving."
  },
  {
   "id": "splinters",
   "name": "Splinters",
   "cast": "Instant, 2 charges (5 s recharge each)",
   "text": "Your arm bursts tombstone shards of cut stone, wrapped in cyan-turquoise light, from almost one point at your torso. They fan out over a 30° cone 40 m long and hit every enemy inside, even right next to you, for light damage. Generates 1 Soul. Castable while moving."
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
   "text": "Aim at one of your soldiers within 30 m: a thread runs from your arm to it, then you both sink into dark smoke with cyan edges and trade places in a flash."
  },
  {
   "id": "frenzy",
   "name": "Frenzy",
   "cast": "Instant, 60 s cooldown",
   "text": "At a flick of your arm, a cyan wave rolls out from your feet and every standing soldier lights up over a red rune circle as it reaches him. For 10 s, each soldier deals +30% damage and swings 30% faster. Castable while moving."
  },
  {
   "id": "hunger",
   "name": "Hunger",
   "cast": "Instant, 10 s cooldown",
   "text": "Your arm snaps a detailed cyan jaw of fangs shut on one of your own soldiers. Its smoke, in its rank's aura colours, flies in 3 wisps into your chest and heals you for its remaining HP, up to 30% of your max HP for a Shadow, 40% for an Asset, 50% for an Ace and 60% for a General, so choose which soldier is worth sacrificing. The soldier falls as a corpse and can be revived for 60% of its raise cost. Castable while moving; Chosen cannot be eaten."
  },
  {
   "id": "rot",
   "name": "Rot",
   "cast": "Instant",
   "text": "Your arm sends a cyan thread to the enemy you point at, and branching veins spread over its whole body: it takes 12 damage every 1 s for 10 s, up to 40 m away. Recasting on a cursed enemy refreshes the curse to 10 s without stacking, and several enemies can be cursed at once. Generates no Souls. Castable while moving."
  },
  {
   "id": "power_of_below",
   "name": "Power of Below",
   "cast": "Self, lasts 15 s, 120 s cooldown",
   "text": "Dark power from below surges through your glowing cyan arm. The global cooldown drops to 0.75 s, cast times are halved, Splinters charges recharge in 3 s, and Unholy Impale and Raw Nova become instant, so you can cast them while moving."
  },
  {
   "id": "raise",
   "name": "Raise",
   "cast": "Cast time; stand close to the corpse",
   "text": "Your arm lifts a corpse in smoke swirling toward the sky; it levitates for 2 s as its material changes and the summon aura appears, then drops and stands as a soldier in a light mist, taking one army slot. Costs 20 to 180 Spirit by rank and grades: Shadow 50, Asset 75, Ace 110, General 150, +10 per S grade and -10 per B grade. Every corpse is a decision: raise it only if the soldier is worth keeping, or reap it for power."
  },
  {
   "id": "reap",
   "name": "Reap",
   "cast": "Instant (Spirit) or 2 s cast (HP), no global cooldown",
   "text": "Your arm consumes a corpse for a 10 s buff. Left click restores 5 Spirit instantly; right click heals you for 20% of your max HP after a 2 s cast, standing close and still. Generates no Souls. Every corpse is a decision: reap it for power, or raise it into a soldier."
  }
 ]
}
```

