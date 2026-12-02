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
## SPL-04 — score 1/10 (weight 2)
Rule: **Splinters:** shards of cut stone, tombstone fragments (not bone), always wrapped in the arm's effect; they burst from almost one point at the torso and fan out exactly over the 30° cone with its flat base about twice the player's width; no shard crosses to the other side.
Reason: 'a spray of bone shards' contradicts canon: the shards are cut stone (tombstone fragments), not bone. The 30° and 40 m cone is right.
Entries: splinters
Sources:
Agentic Documentation/canon.md:70: - Splinters look (designer, 2026-11-08): shards of cut stone, tombstone fragments, always wrapped in the arm's spell effect; the shards cover exactly the cone that deals the damage, its length, angle and base (designer, 2026-11-10); they fan out from the tip of the cone: the leftmost shard flies along the left edge, the rightmost along the right edge, none crosses to the other side (designer, 2026-11-10, W2-GP-30); the shards burst from almost one point at the torso and open at the cone's angle, while the area that hits keeps its wide base (designer, 2026-11-10, W2-GP-31)
Agentic Documentation/canon.md:80: - Splinters: instant AoE cone toward the aim, 30° wide, starting from a flat base about twice the player's width (hits enemies right next to him), rounded far edge; weak, builds Souls; 2 charges, 5 s recharge per charge (3 s during Power of Below); cone length 40 m (provisional, to check in play, designer 2026-10-29)
Agentic Documentation/GDD-full.md:172: - **Splinters is a cone:** it hits every enemy inside a **30° cone** toward the aim. The cone does not start from a point: it starts from a **flat base about twice the player's width**, so enemies right next to him are hit too, and its far edge is rounded. It is the kit's AoE filler.

## SPL-12 — score 2/10 (weight 3)
Rule: **Numbers match the canon** when the text states one: Deathbolt 1.5 s cast, 1 Soul; Unholy Impale and Raw Nova 2 s, 3 Souls; Souls max 6; Splinters 30°, 2 charges, 5 s; Rot 12 per tick, 10 s, 40 m; Swap 30 m, 15 s; Frenzy +30 %, 10 s, 60 s; Hunger 10 s, caps 30/40/50/60 %; Power of Below 15 s every 120 s; Raise 2 s, 8 m, costs 50/75/110/150; revive 60 %; Reap 5 Spirit or 20 % HP.
Reason: numbers that are not the canon's: deathbolt: "1.75 s (with Deathbolt)"; power_of_below: "0.875 s (with Deathbolt, Unholy Impale, Splinters, Raw Nova)"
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

## SET-04 — score 3/10 (weight 2)
Rule: **Do not settle other open questions** either: the abilities given by Mages, Rogues and Berserkers, the variants, talismans' stats, the boss, the talent list, bull warriors' magic resistance as a combat rule.
Reason: Reap settles its buff, which is open per the variant questions: 'by default, heals every soldier of your army for 1% of its HP per second'. Unsourced procs ('5% chance to make your next Unholy Impale or Raw Nova free', '10% chance to grant a free charge') read like settled variants or talents.
Entries: reap, unholy_impale, splinters
Sources:
Agentic Documentation/open-questions.md:7: - [ ] The two variants of each ability.
Agentic Documentation/open-questions.md:17: - [ ] Player abilities granted by Mages, Rogues and Berserkers.
Agentic Documentation/open-questions.md:26: - [ ] The boss of the level: design and mechanics (idea: adds spawning mid-fight to switch between single target and AoE).
Agentic Documentation/open-questions.md:31: - [ ] Talismans: stats they boost, rarity, how many can be owned, whether found ones are kept after a death; the drop rate once fight sizes are known (target: 2–3 per completed run).
Agentic Documentation/open-questions.md:32: - [ ] The experience curve: how much experience a run gives and how much each level needs.
Agentic Documentation/open-questions.md:33: - [ ] The talent list, including talents that change how Souls are gained.
Agentic Documentation/open-questions.md:34: - [ ] What each variant does.
Agentic Documentation/open-questions.md:45: - [ ] Bull warriors cannot be stunned (decided). Beyond that, does their magic resistance become a combat rule (less damage from the player's spells, resistance to roots such as Grasp), or stay lore only?

## SPL-02 — score 5/10 (weight 3)
Rule: **Every spell comes from the arm** and is drawn in its cyan-turquoise; aimed spells leave the hand toward the crosshair's impact point.
Reason: Deathbolt leaves the arm toward the aim. Unholy Impale, Splinters, Raw Nova and Rot never come from the arm, and no spell is given its cyan-turquoise.
Entries: deathbolt, unholy_impale, splinters, raw_nova, rot
Sources:
Agentic Documentation/canon.md:38: - Aim: fixed crosshair at the exact screen centre (0.5, 0.5) (designer, 2026-10-27, W1-GP-30); the aim trace goes from the camera through the crosshair and its impact point is the target; the spell leaves the character's hand toward that impact point (the offset between camera ray and hand is accepted); the character turns toward the aim when casting and keeps aiming during the cast (designer, 2026-10-27); a switch between raw aim and soft-target assist exists from week 1 for comparison (the final choice is still made in prototyping)
Agentic Documentation/canon.md:72: - Spell colour (designer, 2026-11-08): when he says "verdâtre" he means the arm's cyan-turquoise
Agentic Documentation/GDD-full.md:394: - It still acts like a real arm: it can **strike, grab and hold things**. That is how it casts, raises and reaps.

## SPL-06 — score 5/10 (weight 3)
Rule: **Raise:** the body rises slowly in smoke swirling toward the sky, levitates for 2 s while its material changes and the summon aura appears, then drops and stands as a soldier, keeping a light mist. Raising is the signature moment: its own cello motif and the strongest arm effect.
Reason: 'Your arm reaches into a corpse and drags it back as a soldier' replaces the canon rise in swirling smoke, the 2 s levitation and the aura. The signature moment is not conveyed.
Entries: raise
Sources:
Agentic Documentation/canon.md:73: - Raise look (designer, 2026-11-08): the mob rises slowly in smoke swirling toward the sky, levitates for 2 s while its material gradually changes and the summon aura appears, then drops to the ground and is functional
Agentic Documentation/canon.md:104: - A raised soldier rises in the full corpse mist; once standing it keeps a light mist, the rank style's soldier mist (`SummonMistSystem`): ten times fewer and smaller tongues; its outline overlay stays (designer, 2026-11-11; written here on 2026-11-16 when the Assignment 5 agent found it only in the code)
Agentic Documentation/GDD-full.md:192: - Raising is the signature moment of the game: it has its own iconic cello motif and the strongest visual effect on the arm.

## CHR-04 — score 5/10 (weight 2)
Rule: **The arm is the star.** It must stand out in every animation (casting, raising, reaping, idle): every scene and description puts it in focus.
Reason: Only deathbolt, hunger and raise put the arm in focus. The other entries ('Drive a spectral spike', 'Fire a spray of bone shards', 'Dark haste surges through you', 'Consume a corpse') never mention it.
Entries: unholy_impale, splinters, raw_nova, grasp, swap, frenzy, rot, power_of_below, reap
Sources:
Agentic Documentation/art-direction.md:56: It is the game's visual signature and **must stand out in every animation**: casting, raising, reaping and idle all need a distinctive effect on the arm.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.
Agentic Documentation/GDD-full.md:395: - It **must stand out in every animation**: casting, raising, reaping and idle.

## TON-03 — score 6/10 (weight 3)
Rule: **Specificity (the stranger test).** A stranger must be able to tell this is Dark Touch: the text uses at least 3 anchors only this game has (a spell name, Cel'ardor, a rank name, Spirit/Souls, the cyan arm, a roster people or type). The judged half: would the text still fit another dark-fantasy game if the anchors were removed?
Reason: auto: entries with fewer than 3 Dark Touch anchors: raw_nova: "2 anchor(s)"; grasp: "1 anchor(s)"; swap: "1 anchor(s)"; frenzy: "1 anchor(s)"; rot: "2 anchor(s)" | judged: There are many anchors: spell names, Souls/Spirit, Shadow/Asset/Ace/General, Chosen. Stripped of them, the GCD and proc tooltips would fit any MMO-style caster, and the cyan arm is never drawn.
Entries: frenzy, grasp, hunger, power_of_below, raise, raw_nova, rot, splinters, swap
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

## SPL-03 — score 6/10 (weight 2)
Rule: **Unholy Impale:** a spear that forms in the air to the right of the crosshair, above the casting arm (not in the hand, not from the ground), flies with Deathbolt's trail, sinks half its length into what it hits, stays 10 s, then shrinks away.
Reason: Canon has a spear forming above the arm that sinks half its length in. 'Drive a spectral spike through the target' reads as a spike driven through instead.
Entries: unholy_impale
Sources:
Agentic Documentation/canon.md:69: - Unholy Impale look (designer, 2026-11-08): a spear that forms to the right of the crosshair, above the casting arm, during the cast (not in the hand; designer, 2026-11-08: FormOffset 35, 85, 75 from the caster), flies with the Deathbolt's trail, goes half its length into what it hits (wall or enemy), stays 10 s, then shrinks and is destroyed

## SPL-07 — score 6/10 (weight 2)
Rule: **Hunger:** targets only the player's own soldiers; a detailed cyan 3D jaw bites; the soldier's smoke, in its rank aura colours, flies in 3 wisps to the hero and is absorbed in his chest like healing orbs.
Reason: The targeting is right ('one of your own soldiers'). 'Your arm grabs ... and devours it' replaces the cyan 3D jaw bite, and the 3 wisps flying to the chest are absent.
Entries: hunger
Sources:
Agentic Documentation/canon.md:74: - Hunger look (designer, 2026-11-08): a cyan-turquoise bite effect on the chosen soldier, arcs of fangs snapping shut; v1 from the designer's concept (2026-11-14, images/hunger-concept.webp): two jaws of fangs open around the soldier and snap shut in a star flash, the soldier falls, its life flies back to the hero's arm and the hero glows as he is healed. v2 (designer, 2026-11-14, W2-GP-48): a detailed 3D jaw (wrapping arc, crest of hooked spikes, curved fangs with two canines, a second row of teeth), a fast impactful bite (windup, slam past shut, recoil and swell), the soldier's own smoke (its rank aura colours) flying from its body to the hero's hand in 3 wisps along gentle arcs, their smoke few, turned and stretched along the flight (designer, 2026-11-14), absorbed in the hero's chest like healing orbs: each wisp ends there and vanishes with all its smoke at once, the smoke brakes hard and is pulled in, never going through the hero (designer, 2026-11-15), healed when the last one arrives (0.57 s after the bite). Provisional: range 30 m, bite 0.16 s after the cast; Chosen are not in the game yet
Agentic Documentation/canon.md:89: - Hunger (replaces Death Trap): instant, aimed; targets only the player's own soldiers; hitting one of your summons consumes it, healing the player by its remaining HP; castable while moving; 10 s cooldown; the eaten soldier becomes a corpse again, revivable for 60% of its raise cost (intended loop); Chosen cannot be eaten; heal capped by the eaten soldier's rank: max 30% of player max HP (Shadow), 40% (Asset), 50% (Ace), 60% (General)

## SET-06 — score 7/10 (weight 2)
Rule: **Every corpse is a decision:** raise it into a soldier or reap it for power.
Reason: Raise and Reap both act on corpses and are stated correctly. The text never frames a corpse as a choice between them.
Entries: raise, reap
Sources:
Agentic Documentation/GDD-full.md:41: A one-armed half-dragonkin who had never cast a spell made a pact with a dark entity. The cursed arm it gave him casts on its own and turns every kill into a potential soldier. Every corpse is a choice: raise it to grow the army, or reap it to fuel your spells. Hidden stat grades and ranks turn army building into a hunt for the perfect soldier.
Agentic Documentation/GDD-full.md:68: - **Every corpse is a decision.** Raise or Reap, and which soldiers are worth keeping.
Agentic Documentation/GDD-full.md:184: **Every corpse is a choice: Raise it into a soldier, or Reap it for power.** Both are performed with the dark-magic arm.

## TON-02 — score 7/10 (weight 2)
Rule: **The pillars carry the text:** every corpse is a decision; skill-based casting (a cast is a commitment); the hunt for the perfect soldier; the arm is the star.
Reason: Casting as a commitment is strong ('Cannot be cast while moving'), and Raise/Reap and ranks/grades appear. The arm-as-star pillar is weak in most entries.
Entries: deathbolt, raise, reap, hunger
Sources:
Agentic Documentation/GDD-full.md:66: ### Pillars
Agentic Documentation/GDD-full.md:67: 
Agentic Documentation/GDD-full.md:68: - **Every corpse is a decision.** Raise or Reap, and which soldiers are worth keeping.
Agentic Documentation/GDD-full.md:69: - **Skill-based casting.** Abilities are aimed by the player; casting is a commitment, because you cannot move while casting.
Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.

## SET-07 — score 7/10 (weight 1)
Rule: **The hunt for the perfect soldier:** random names, hidden grades and visible ranks make each soldier unique.
Reason: Rank and grades shape the raise cost and Hunger's heal cap. Random names and the hunt itself are absent, which is a weak spot.
Entries: raise, hunger
Sources:
Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
Agentic Documentation/GDD-full.md:255: **Hunting for the right soldier is a core part of the game.**

## SPL-09 — score 8/10 (weight 2)
Rule: **Raw Nova:** a ground circle following the aim, thick cyan-turquoise outline, the inside drawn with original dark-magic runes. **Grasp:** ghostly hands from the ground, 3 pairs of arms around each target, dark bodies with glowing outlines, scaled to the mob.
Reason: 'Spectral hands rise from a ground circle' and 'Choose a circle on the ground' match canon. Raw Nova's outline and runes and Grasp's 3 pairs of arms are not mentioned.
Entries: raw_nova, grasp
Sources:
Agentic Documentation/canon.md:77: - Raw Nova zone look (designer, 2026-11-09, W2-GP-06): a thick cyan-turquoise outline, the inside drawn with original dark-magic runes
Agentic Documentation/canon.md:85: - Raw Nova: AoE spender; a circle on the ground shows the zone during the cast and follows the aim (designer, 2026-11-08)
Agentic Documentation/canon.md:86: - Grasp: root (designer, 2026-11-08: ground circle like Raw Nova; every target hit takes low damage and is rooted for 4 s; ghostly hands come out of the ground and grab the legs, 3 pairs of arms around each target (W2-GP-27), dark bodies with the glow on their outline, scaled to the size of the mob so it reads on every mob; no cast (W2-GP-25): pressing the key shows the zone on the ground, a left click launches it; a rooted enemy cannot walk but still turns and hits what is in reach; damage, radius, range and cooldown are provisional)

# The draft
```json
{
 "items": [
  {
   "id": "deathbolt",
   "name": "Deathbolt",
   "cast": "1.75 s cast",
   "text": "Hurl a bolt of dark magic from your spectral arm at the target you aim at. Generates 1 Soul. Cannot be cast while moving."
  },
  {
   "id": "unholy_impale",
   "name": "Unholy Impale",
   "cast": "2 s cast",
   "text": "Drive a spectral spike through the target you aim at. Spends 3 Souls. Cannot be cast while moving. Hits from Splinters have a 5% chance to make your next Unholy Impale or Raw Nova free."
  },
  {
   "id": "splinters",
   "name": "Splinters",
   "cast": "Instant, 2 charges (5 s recharge each)",
   "text": "Fire a spray of bone shards in a 30° cone, 40 m long, hitting every enemy inside for light damage. Generates 1 Soul. Castable while moving. Your other hits have a 10% chance to grant a free charge and double the damage of your next Splinters, and the doubled charge generates 2 Souls."
  },
  {
   "id": "raw_nova",
   "name": "Raw Nova",
   "cast": "2 s cast",
   "text": "Choose a circle on the ground and detonate it, damaging every enemy inside. Spends 3 Souls. Cannot be cast while moving."
  },
  {
   "id": "grasp",
   "name": "Grasp",
   "cast": "Castable while moving",
   "text": "Spectral hands rise from a ground circle you choose and hold the enemies inside in place. Castable while moving."
  },
  {
   "id": "swap",
   "name": "Swap",
   "cast": "Cast time and cooldown: TBD",
   "text": "Aim at one of your soldiers and trade places with them."
  },
  {
   "id": "frenzy",
   "name": "Frenzy",
   "cast": "Cast time and cooldown: TBD",
   "text": "Your whole army is seized by a frenzy, gaining a timed buff on every soldier. Castable while moving."
  },
  {
   "id": "hunger",
   "name": "Hunger",
   "cast": "Instant, 10 s cooldown",
   "text": "Your arm grabs one of your own soldiers and devours it. You regain HP equal to its remaining HP, up to 30% of your max HP for a Shadow, 40% for an Asset, 50% for an Ace and 60% for a General. The soldier falls as a corpse and can be revived for 60% of its raise cost. Castable while moving; Chosen cannot be eaten."
  },
  {
   "id": "rot",
   "name": "Rot",
   "cast": "Instant",
   "text": "Point at an enemy to curse it: it takes damage every 1 s for 10 s. Recasting on a cursed enemy refreshes the curse to 10 s without stacking, and several enemies can be cursed at once. Generates no Souls. Castable while moving."
  },
  {
   "id": "power_of_below",
   "name": "Power of Below",
   "cast": "Self, lasts 15 s, 120 s cooldown",
   "text": "Dark haste surges through you. The global cooldown drops to 0.75 s, cast times are halved (Deathbolt 0.875 s), Splinters charges recharge in 3 s, and Unholy Impale and Raw Nova become instant, so you can cast them while moving."
  },
  {
   "id": "raise",
   "name": "Raise",
   "cast": "Cast time; stand close to the corpse",
   "text": "Your arm reaches into a corpse and drags it back as a soldier, taking one army slot. Costs 20 to 180 Spirit by rank and grades: Shadow 50, Asset 75, Ace 110, General 150, +10 per S grade and -10 per B grade."
  },
  {
   "id": "reap",
   "name": "Reap",
   "cast": "Instant (Spirit) or 2 s cast (HP), no global cooldown",
   "text": "Consume a corpse for a 10 s buff that, by default, heals every soldier of your army for 1% of its HP per second. Left click restores 5 Spirit instantly; right click heals you for 20% of your max HP after a 2 s cast, standing close and still. Generates no Souls."
  }
 ]
}
```

