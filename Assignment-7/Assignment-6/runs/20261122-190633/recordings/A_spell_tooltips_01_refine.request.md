# Request: A_spell_tooltips_01_refine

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
Reason: numbers that are not the canon's: deathbolt: "1.75 s (with Deathbolt)"; power_of_below: "0.875 s (with Deathbolt, Splinters)"
Entries: deathbolt, power_of_below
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

## CHR-04 — score 4/10 (weight 2)
Rule: **The arm is the star.** It must stand out in every animation (casting, raising, reaping, idle): every scene and description puts it in focus.
Reason: The arm appears in only 4 of 12 entries. Unholy Impale, Splinters, Raw Nova, Rot, Swap, Frenzy, Power of Below and Reap never put it in focus.
Entries: unholy_impale, splinters, raw_nova, rot, swap, frenzy, power_of_below, reap
Sources:
Agentic Documentation/art-direction.md:56: It is the game's visual signature and **must stand out in every animation**: casting, raising, reaping and idle all need a distinctive effect on the arm.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.
Agentic Documentation/GDD-full.md:395: - It **must stand out in every animation**: casting, raising, reaping and idle.

## SPL-03 — score 4/10 (weight 2)
Rule: **Unholy Impale:** a spear that forms in the air to the right of the crosshair, above the casting arm (not in the hand, not from the ground), flies with Deathbolt's trail, sinks half its length into what it hits, stays 10 s, then shrinks away.
Reason: 'Drive a spear of dark magic through the enemy' contradicts the spear sinking half its length. The spear's forming above the arm and its 10 s stay are absent.
Entries: unholy_impale
Sources:
Agentic Documentation/canon.md:69: - Unholy Impale look (designer, 2026-11-08): a spear that forms to the right of the crosshair, above the casting arm, during the cast (not in the hand; designer, 2026-11-08: FormOffset 35, 85, 75 from the caster), flies with the Deathbolt's trail, goes half its length into what it hits (wall or enemy), stays 10 s, then shrinks and is destroyed

## SPL-02 — score 5/10 (weight 3)
Rule: **Every spell comes from the arm** and is drawn in its cyan-turquoise; aimed spells leave the hand toward the crosshair's impact point.
Reason: Deathbolt fires 'from your spectral arm at the target you aim at', but most spells (Impale, Splinters, Raw Nova, Rot, Power of Below) never say they come from the arm. No spell is drawn in cyan.
Entries: deathbolt, unholy_impale, splinters, raw_nova, rot
Sources:
Agentic Documentation/canon.md:38: - Aim: fixed crosshair at the exact screen centre (0.5, 0.5) (designer, 2026-10-27, W1-GP-30); the aim trace goes from the camera through the crosshair and its impact point is the target; the spell leaves the character's hand toward that impact point (the offset between camera ray and hand is accepted); the character turns toward the aim when casting and keeps aiming during the cast (designer, 2026-10-27); a switch between raw aim and soft-target assist exists from week 1 for comparison (the final choice is still made in prototyping)
Agentic Documentation/canon.md:72: - Spell colour (designer, 2026-11-08): when he says "verdâtre" he means the arm's cyan-turquoise
Agentic Documentation/GDD-full.md:394: - It still acts like a real arm: it can **strike, grab and hold things**. That is how it casts, raises and reaps.

## TON-03 — score 5/10 (weight 3)
Rule: **Specificity (the stranger test).** A stranger must be able to tell this is Dark Touch: the text uses at least 3 anchors only this game has (a spell name, Cel'ardor, a rank name, Spirit/Souls, the cyan arm, a roster people or type). The judged half: would the text still fit another dark-fantasy game if the anchors were removed?
Reason: auto: entries with fewer than 3 Dark Touch anchors: unholy_impale: "2 anchor(s)"; raw_nova: "2 anchor(s)"; grasp: "2 anchor(s)"; swap: "1 anchor(s)"; frenzy: "1 anchor(s)"; rot: "2 anchor(s)" | judged: Many anchors appear (Deathbolt, Souls, Spirit, Shadow/Asset/Ace/General, Chosen). Without them, lines like 'a bolt of dark magic' and 'a spear of dark magic' would fit any dark-fantasy game.
Entries: deathbolt, frenzy, grasp, raw_nova, rot, swap, unholy_impale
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

## SPL-07 — score 5/10 (weight 2)
Rule: **Hunger:** targets only the player's own soldiers; a detailed cyan 3D jaw bites; the soldier's smoke, in its rank aura colours, flies in 3 wisps to the hero and is absorbed in his chest like healing orbs.
Reason: Targeting only your own soldiers is correct, but 'your arm grabs it and consumes its HP' replaces the 3D jaw bite. The 3 wisps absorbed in the chest are missing.
Entries: hunger
Sources:
Agentic Documentation/canon.md:74: - Hunger look (designer, 2026-11-08): a cyan-turquoise bite effect on the chosen soldier, arcs of fangs snapping shut; v1 from the designer's concept (2026-11-14, images/hunger-concept.webp): two jaws of fangs open around the soldier and snap shut in a star flash, the soldier falls, its life flies back to the hero's arm and the hero glows as he is healed. v2 (designer, 2026-11-14, W2-GP-48): a detailed 3D jaw (wrapping arc, crest of hooked spikes, curved fangs with two canines, a second row of teeth), a fast impactful bite (windup, slam past shut, recoil and swell), the soldier's own smoke (its rank aura colours) flying from its body to the hero's hand in 3 wisps along gentle arcs, their smoke few, turned and stretched along the flight (designer, 2026-11-14), absorbed in the hero's chest like healing orbs: each wisp ends there and vanishes with all its smoke at once, the smoke brakes hard and is pulled in, never going through the hero (designer, 2026-11-15), healed when the last one arrives (0.57 s after the bite). Provisional: range 30 m, bite 0.16 s after the cast; Chosen are not in the game yet
Agentic Documentation/canon.md:89: - Hunger (replaces Death Trap): instant, aimed; targets only the player's own soldiers; hitting one of your summons consumes it, healing the player by its remaining HP; castable while moving; 10 s cooldown; the eaten soldier becomes a corpse again, revivable for 60% of its raise cost (intended loop); Chosen cannot be eaten; heal capped by the eaten soldier's rank: max 30% of player max HP (Shadow), 40% (Asset), 50% (Ace), 60% (General)

## SPL-09 — score 5/10 (weight 2)
Rule: **Raw Nova:** a ground circle following the aim, thick cyan-turquoise outline, the inside drawn with original dark-magic runes. **Grasp:** ghostly hands from the ground, 3 pairs of arms around each target, dark bodies with glowing outlines, scaled to the mob.
Reason: Raw Nova's ground circle is right, but in grasp 'held in place by your spectral arm' contradicts ghostly hands rising from the ground in 3 pairs of arms.
Entries: raw_nova, grasp
Sources:
Agentic Documentation/canon.md:77: - Raw Nova zone look (designer, 2026-11-09, W2-GP-06): a thick cyan-turquoise outline, the inside drawn with original dark-magic runes
Agentic Documentation/canon.md:85: - Raw Nova: AoE spender; a circle on the ground shows the zone during the cast and follows the aim (designer, 2026-11-08)
Agentic Documentation/canon.md:86: - Grasp: root (designer, 2026-11-08: ground circle like Raw Nova; every target hit takes low damage and is rooted for 4 s; ghostly hands come out of the ground and grab the legs, 3 pairs of arms around each target (W2-GP-27), dark bodies with the glow on their outline, scaled to the size of the mob so it reads on every mob; no cast (W2-GP-25): pressing the key shows the zone on the ground, a left click launches it; a rooted enemy cannot walk but still turns and hits what is in reach; damage, radius, range and cooldown are provisional)

## SET-07 — score 5/10 (weight 1)
Rule: **The hunt for the perfect soldier:** random names, hidden grades and visible ranks make each soldier unique.
Reason: Ranks and S/B grades appear only as cost modifiers in raise. There are no random names and no sense of hunting for a unique soldier.
Entries: raise
Sources:
Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
Agentic Documentation/GDD-full.md:255: **Hunting for the right soldier is a core part of the game.**

## SET-06 — score 6/10 (weight 2)
Rule: **Every corpse is a decision:** raise it into a soldier or reap it for power.
Reason: Raise and Reap both act on a corpse, but no entry frames the corpse as a choice between them.
Entries: raise, reap
Sources:
Agentic Documentation/GDD-full.md:41: A one-armed half-dragonkin who had never cast a spell made a pact with a dark entity. The cursed arm it gave him casts on its own and turns every kill into a potential soldier. Every corpse is a choice: raise it to grow the army, or reap it to fuel your spells. Hidden stat grades and ranks turn army building into a hunt for the perfect soldier.
Agentic Documentation/GDD-full.md:68: - **Every corpse is a decision.** Raise or Reap, and which soldiers are worth keeping.
Agentic Documentation/GDD-full.md:184: **Every corpse is a choice: Raise it into a soldier, or Reap it for power.** Both are performed with the dark-magic arm.

## TON-02 — score 6/10 (weight 2)
Rule: **The pillars carry the text:** every corpse is a decision; skill-based casting (a cast is a commitment); the hunt for the perfect soldier; the arm is the star.
Reason: Casting as a commitment shows through pushback and 'castable while moving', and grades appear in the raise cost. The corpse decision and the arm as star are weakly carried.
Entries: raise, reap, deathbolt
Sources:
Agentic Documentation/GDD-full.md:66: ### Pillars
Agentic Documentation/GDD-full.md:67: 
Agentic Documentation/GDD-full.md:68: - **Every corpse is a decision.** Raise or Reap, and which soldiers are worth keeping.
Agentic Documentation/GDD-full.md:69: - **Skill-based casting.** Abilities are aimed by the player; casting is a commitment, because you cannot move while casting.
Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.

## CHR-03 — score 8/10 (weight 3)
Rule: **The arm is the weapon. No blade.** It is not physical: translucent, glowing dark magic, swirling spectral energy drifting off as wisps and particles, long clawed fingers. It still strikes, grabs and holds: that is how it casts, raises and reaps.
Reason: The arm is the weapon with no blade, and it grabs and holds ('your arm grabs it', 'held in place by your spectral arm'). Weak spot: 'spectral' is its only trait, with no translucency, wisps or claws.
Entries: deathbolt, grasp, hunger, raise
Sources:
Agentic Documentation/art-direction.md:50: The player fights without a blade. The right arm is not physical: it is pure dark magic, translucent and glowing **cyan-turquoise**, made of swirling spectral energy that drifts off as wisps and particles, with long clawed fingers. Although it is not flesh, it acts like a real arm: it can **strike, grab and hold things**, which is how it casts, raises and reaps.
Agentic Documentation/canon.md:98: - Weapon: a spectral dark-magic arm (no blade): non-physical, translucent, glowing, with wisps and clawed fingers, yet able to strike, grab and hold things; it must stand out in every animation
Agentic Documentation/GDD-full.md:393: - The player fights with no blade. The right arm is **not physical**: translucent, glowing dark magic, swirling spectral energy that drifts off as wisps and particles, with long clawed fingers.
Agentic Documentation/GDD-full.md:394: - It still acts like a real arm: it can **strike, grab and hold things**. That is how it casts, raises and reaps.

## NAM-02 — score 8/10 (weight 2)
Rule: **Grades** are hidden, one per stat: Vitality, Attack, Speed; S = 1.25x, A = 1x, B = 0.75x. In the French widget: Vitalité / Attaque / Vitesse.
Reason: 'S grade' and 'B grade' are used correctly. Weak spot: the grades are never called hidden, and the stats are not named.
Entries: raise
Sources:
Agentic Documentation/canon.md:140: - Hidden grades rolled at random, one per stat: Vitality (max HP), Attack (damage), Speed (cast speed for ranged, movement speed for melee)
Agentic Documentation/canon.md:141: - Grades: S = 1.25x, A = 1x, B = 0.75x
Agentic Documentation/canon.md:157: - Aiming at a corpse opens a world widget above it: name, rank, grade of each stat; gold outline for elites. First version (2026-11-11): name, rank in the rank's colour, Vitalité / Attaque / Vitesse grades (S gold, A plain, B dim) and the Raise price for the player; names drawn from DT_MobNames, grades from DA_StatGrades_Tier1 (tier 1 odds); a raised soldier gets base x grade x rank

## SPL-04 — score 8/10 (weight 2)
Rule: **Splinters:** shards of cut stone, tombstone fragments (not bone), always wrapped in the arm's effect; they burst from almost one point at the torso and fan out exactly over the 30° cone with its flat base about twice the player's width; no shard crosses to the other side.
Reason: The 30° cone with a 'flat base about twice your width' is correct. Weak spot: the 'shards' are never stone or tombstone fragments, nor wrapped in the arm's effect.
Entries: splinters
Sources:
Agentic Documentation/canon.md:70: - Splinters look (designer, 2026-11-08): shards of cut stone, tombstone fragments, always wrapped in the arm's spell effect; the shards cover exactly the cone that deals the damage, its length, angle and base (designer, 2026-11-10); they fan out from the tip of the cone: the leftmost shard flies along the left edge, the rightmost along the right edge, none crosses to the other side (designer, 2026-11-10, W2-GP-30); the shards burst from almost one point at the torso and open at the cone's angle, while the area that hits keeps its wide base (designer, 2026-11-10, W2-GP-31)
Agentic Documentation/canon.md:80: - Splinters: instant AoE cone toward the aim, 30° wide, starting from a flat base about twice the player's width (hits enemies right next to him), rounded far edge; weak, builds Souls; 2 charges, 5 s recharge per charge (3 s during Power of Below); cone length 40 m (provisional, to check in play, designer 2026-10-29)
Agentic Documentation/GDD-full.md:172: - **Splinters is a cone:** it hits every enemy inside a **30° cone** toward the aim. The cone does not start from a point: it starts from a **flat base about twice the player's width**, so enemies right next to him are hit too, and its far edge is rounded. It is the kit's AoE filler.

## SPL-08 — score 8/10 (weight 2)
Rule: **Reap:** after the key, left click = a mini explosion of Spirit on the corpse, sucked to the player; right click = a bite eating the corpse for the 2 s cast, bleeding at each bite, a gentle final burst of blood and cyan-turquoise magic.
Reason: The click split is correct (left = 5 Spirit instant, right = 20% max HP over a 2 s cast). Weak spot: neither click's look is described.
Entries: reap
Sources:
Agentic Documentation/canon.md:75: - Reap look (designer, 2026-11-08; 2026-11-09, W2-GP-17): right click: the bite appears to eat the corpse for the duration of the cast; the corpse bleeds at each bite and gently explodes at the end in a mix of blood and cyan-turquoise magic. Left click (instant): a mini explosion of Spirit on the corpse, and the Spirit then flows to the player as if sucked in
Agentic Documentation/canon.md:93: - Reap: consume a corpse for a 10 s buff (no Souls) (variants: HP regen, damage, speed), plus a mouse choice after pressing Reap: left click = 5 Spirit (instant), right click = 20% of max HP (2 s cast, stand still, pushback applies); a corpse left by Hunger can be reaped too

# The draft
```json
{
 "items": [
  {
   "id": "deathbolt",
   "name": "Deathbolt",
   "cast": "1.75 s cast",
   "text": "Fire a bolt of dark magic from your spectral arm at the target you aim at. It hits a single enemy and grants 1 Soul. Taking a hit while casting pushes the cast back by 1.5 s."
  },
  {
   "id": "unholy_impale",
   "name": "Unholy Impale",
   "cast": "2 s cast",
   "text": "Drive a spear of dark magic through the enemy you aim at. It is your single-target spender and consumes 3 Souls. Taking a hit while casting pushes the cast back by 1.5 s."
  },
  {
   "id": "splinters",
   "name": "Splinters",
   "cast": "Instant, 2 charges (5 s recharge each)",
   "text": "Hurl a burst of shards in a 30° cone, 40 m long, that starts from a flat base about twice your width and hits every enemy inside it. It deals weak damage and grants 1 Soul. Can be cast while moving. Each hit you deal has a 10% chance (1% on later Rot ticks) to grant a free charge and double the next Splinters, up to 2 empowered charges. An empowered Splinters grants 2 Souls."
  },
  {
   "id": "raw_nova",
   "name": "Raw Nova",
   "cast": "2 s cast",
   "text": "Place a circle on the ground and detonate it, hitting every enemy inside. It is your area spender and consumes 3 Souls. Taking a hit while casting pushes the cast back by 1.5 s."
  },
  {
   "id": "grasp",
   "name": "Grasp",
   "cast": "Castable while moving",
   "text": "Place a circle on the ground. Enemies inside are held in place by your spectral arm. Can be cast while moving."
  },
  {
   "id": "swap",
   "name": "Swap",
   "cast": "Aimed",
   "text": "Aim at one of your soldiers and trade places with it. Use it to get out of danger or to reposition."
  },
  {
   "id": "frenzy",
   "name": "Frenzy",
   "cast": "Castable while moving",
   "text": "Gives every soldier in your army a timed buff. Can be cast while moving."
  },
  {
   "id": "hunger",
   "name": "Hunger",
   "cast": "Instant, 10 s cooldown",
   "text": "Aim at one of your own soldiers: your arm grabs it and consumes its HP. You regain HP equal to its remaining HP, up to 30% of your max HP for a Shadow, 40% for an Asset, 50% for an Ace and 60% for a General. The soldier becomes a corpse again and can be revived. Chosen cannot be eaten. Can be cast while moving."
  },
  {
   "id": "rot",
   "name": "Rot",
   "cast": "Instant",
   "text": "Aim at an enemy to curse it instantly, with no projectile. The curse deals damage every 1 s for 10 s. Rot can be on several enemies at once, and recasting it on a cursed target refreshes it to 10 s without stacking. It grants no Souls. Can be cast while moving."
  },
  {
   "id": "power_of_below",
   "name": "Power of Below",
   "cast": "120 s cooldown",
   "text": "Haste for 15 s. The global cooldown drops to 0.75 s, cast times are halved (Deathbolt takes 0.875 s) and Splinters charges recharge in 3 s instead of 5 s. Unholy Impale and Raw Nova become instant, so you can cast them while moving."
  },
  {
   "id": "raise",
   "name": "Raise",
   "cast": "Cast time, you must stand close to the corpse",
   "text": "Aim at a corpse and your arm turns it into a soldier that takes one army slot. It costs Spirit by rank: Shadow 50, Asset 75, Ace 110, General 150, plus 10 per S grade and minus 10 per B grade. You must stay close to the corpse while casting."
  },
  {
   "id": "reap",
   "name": "Reap",
   "cast": "Instant (Spirit) or 2 s cast (HP), no global cooldown",
   "text": "Consume a corpse for a 10 s buff on you and your army, which heals every soldier by 1% of its HP per second. Left click reaps for 5 Spirit, instantly. Right click reaps for 20% of your max HP with a 2 s cast, standing close and still. It grants no Souls."
  }
 ]
}
```

