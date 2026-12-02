# Dark Touch — Canon

Validated facts only. The Game Director reads this file first on every review.
Only the game designer validates a fact; agents may propose additions, never write them unapproved.
This is the AI-agent version of the GDD. Human versions: GDD.md (6 pages) and GDD-full.md (full reference).
Source of truth for anything not listed here: GDD-full.md and its companion documents.
When a fact changes, GDD.md, GDD-full.md and canon.md are updated together.
Last validated: 2026-10-27

## Identity
- Title: Dark Touch
- Genre: roguelike, army building, aimed WoW-style ability combat
- Engine: UE 5.8; all gameplay code in C++ written by the agents; Blueprints are thin subclasses that only assign assets; the designer builds nothing by hand
- Platform: PC, mouse and keyboard; controller may come later, so never block it
- Camera: behind and above the player, over the shoulder, zoom in and out with the mouse wheel; fixed crosshair at the exact screen centre (0.5, 0.5) (designer, 2026-10-27, W1-GP-30; supersedes the (0.5, 0.35) interpretation of W1-GP-25); spring arm socket offset (X=20, Y=50, Z=70) (Y=50 since 2026-10-27), arm length 200 by default, wheel zoom 50-600, default 200 (designer, 2026-10-27, W1-GP-29: no zoom down to 0, min 50); the mouse always controls the camera, TPS-style, no button to hold (2026-10-27)
- World: Cel'ardor (working name)
- Art style: stylised, in the spirit of Fellowship
- Magic: only dragonkin can wield magic (elemental, arcane, dark); a human body cannot withstand magic without special gear that cancels its side effects; the player wields magic only through the arm from the pact (designer, 2026-10-29)
- Peoples: Mage = dragonkin; Guard, Rogue and Blademaster = human; Tank and Berserker = bull warriors. The Blademaster's gear grants him a little magic, trained to its full potential: his reflecting parry is that magic. Bull warriors are strongly resistant to magic (a counter to mages), very strong against humans, can infuse their gear or body with magic but cannot cast spells (designer, 2026-10-29)
- Player: a half-breed, part dragonkin and part human; had never wielded magic before the pact; the arm is his first magic (designer, 2026-10-29)
- Story: a one-armed half-dragonkin made a pact with an unknown dark entity for a magic arm that casts on its own; wakes in a village during a continent-wide war and raids the enemy army to protect it

## Combat rules
- Abilities are instant or have a cast time
- All instant spells can be cast while moving (designer, 2026-10-27). "No casting while moving" applies only to spells with a cast time, except Grasp, Frenzy, Hunger and Rot (Splinters and Hunger are instant anyway)
- Global cooldown: 1 s by default, set per spell (data): Reap has its own 0.5 s GCD (designer, 2026-10-27, W1-GP-21); Power of Below 0.75 s
- Cast times: Deathbolt 1.5 s (designer, 2026-11-03; was 1.75 s); Unholy Impale and Raw Nova 2 s
- Damage and HP loss are always rounded down to whole numbers
- No dodge: enemy windups are answered by stopping a cast and moving away
- Controls: fully rebindable, bar organised freely like WoW; QWERTY and AZERTY both supported: the game adapts automatically to the connected keyboard layout, number row included (movement ZQSD on AZERTY / WASD on QWERTY, Q and D strafe, the mouse turns the character, jump kept; Deathbolt on the key labelled 3 on either layout; AZERTY/QWERTY fix validated in play by the designer, 2026-10-27, W1-GP-27); spell defaults (to be fitted around the above):  A, E, R, F, 1-5 and Shift + the same (18 slots: 12 spells, 3 golden-slot abilities, 3 command-group keys). Default bar (designer, 2026-11-15): A Rot, E Splinters, R Swap, F Reap, 1 Power of Below, 2 Raw Nova, 3 Deathbolt, 4 Unholy Impale, 5 Grasp, Shift+A Raise, Shift+E Hunger, Shift+R Frenzy
- Taking a hit pushes the current cast back by 1.5 s; each hit pushes back again (no cap on pushbacks per cast); a cast can be pushed back down to 0 s remaining and no further; only stuns interrupt a cast; after a pushback the cast cannot be pushed back again for 0.5 s (hits taken meanwhile cost nothing), a new cast starts unlocked (designer, 2026-11-07)
- A stun cancels the cast in progress, with no other penalty than the stun's duration
- The global cooldown starts at the beginning of the cast
- Spell queue, WoW-style: the next spell can be pressed shortly before the end of the GCD or the cast and fires right away (designer: very important); the queued spell's action-bar button gets a pulsing gold outline (designer, 2026-10-27); the queue is cleared by a stun and by jumping, and by moving only while a cast is in progress (moving without a cast does not clear it, so instants queued while running survive) (designer, 2026-10-27, W1-GP-26)
- Reap is no longer off the GCD: it triggers a GCD of its own, 0.5 s (designer, 2026-10-27, W1-GP-21; supersedes the earlier "Reap off GCD, castable during a cast" answer of W1-GP-09). Reap cannot be cast during another cast or during a GCD: it waits like every other spell (can be queued) (designer, 2026-10-27, W1-GP-24)
- Moving or jumping cancels a cast (shown as a discreet grey Cancelled state, distinct from a stun interruption)
- Cast-time spells are cast on the ground only and standing still: not while jumping or falling, even with no movement key held; leaving the ground cancels a cast in progress (designer, 2026-11-03)
- Aim: fixed crosshair at the exact screen centre (0.5, 0.5) (designer, 2026-10-27, W1-GP-30); the aim trace goes from the camera through the crosshair and its impact point is the target; the spell leaves the character's hand toward that impact point (the offset between camera ray and hand is accepted); the character turns toward the aim when casting and keeps aiming during the cast (designer, 2026-10-27); a switch between raw aim and soft-target assist exists from week 1 for comparison (the final choice is still made in prototyping)
- Stun sources: the Mage's long charged spell, the Blademaster's parry
- Bull warriors (Tank, Berserker) cannot be stunned, as enemies and as soldiers (designer, 2026-10-29)
- Fillers build Souls, spenders consume them

## Resources
- Week 1 provisional numbers (designer, 2026-10-27): player HP 1000, training dummy HP 400 (it dies and respawns), player movement = WoW values (see the movement line, W1-GP-31), Deathbolt 60 base damage, infinite range, fast projectile speed (placeholder, designer will tune)
- Week 1 provisional values, confirmed as provisional (designer, 2026-10-27, W1-GP-20; to adjust after playing): spell queue window 0.4 s; soft-target assist angle 6 degrees, 150 cm around the ray, range 5000 cm; projectile 5000 cm/s, lifetime 10 s, radius 10 cm; dummy respawn 3 s; mouse wheel 50 cm per notch; debug hit 10 damage, debug stun 2 s; enemy overhead HP bar (designer, 2026-10-27, W1-UI-28): 120 x 12 px, 125 cm above the base, visible up to 5000 cm (50 m, designer 2026-10-29), hidden on death, full on revive, no value text
- Movement copies WoW (designer, 2026-10-27, W1-GP-31; 1 yd = 91.44 cm; WoW values, to confirm in game; the Gameplay Programmer may adjust a value after checking sources): run forward, strafe and backward all 640 cm/s (7 yd/s; no backpedal speed, W1-GP-32), gravity 1764 cm/s² (GravityScale 1.80, 19.29 yd/s²), jump take-off 727 cm/s (7.96 yd/s, about a 1.5 m jump), terminal fall speed 5500 cm/s (60.15 yd/s), no air control (trajectory locked at take-off; turning in the air does not change velocity), instant start and stop on the ground
- Facing while moving (designer, 2026-10-27, W1-GP-32): moving backward is as fast as forward (640 cm/s) and the character turns around to face its movement direction and runs toward the camera (no backpedal walk); forward and strafe (Q/D) still face the camera. When casting, the character turns toward the aim; an instant cast while running backward turns to the crosshair to fire, then resumes (main-session default, to confirm in play). Transition animations (180° pivot, turn in place) are being searched by the Animation Scraper.
- HUD layout (designer, 2026-10-27): player HP bar below the action bar; enemy HP bars above their heads (world widget); the week-1 HP bar and 12-slot action bar are provisional, the full HUD frame comes later
- Mouse and action bar (designer, 2026-11-08, for now): right click shows the cursor and the camera stops following the mouse; right click again hides it. With the cursor shown, spells are dragged between action bar slots (swap); the keys stay on the slots
- Pause menu (designer, 2026-11-08): Escape freezes the game and opens Continue, Settings (mouse sensitivity, volume, graphics quality, display), Quit
- Spirit: max 100 at level 1, +20 per player level (380 at level 15)
- Spirit: spent only on Raise and revives; revive cost = 60% of that soldier's raise cost, rounded down (revivePercent on the economy/spirit doc)
- Raise cost: Shadow 50, Asset 75, Ace 110, General 150; +10 per S grade, -10 per B grade (so 20 to 180); numbers on the Rank Odds board, economy/spirit doc; no other spell costs Spirit
- Spirit gains: 50 on entering each section (up to the cap), 5 per Reap (no variant gives Spirit, designer 2026-11-30); this exchange rate is intended; target: about 2-3 raises per section at tier 1; at tier 20 about 2-3 Generals per section
- HP: no regeneration over time; healed by Hunger and by Reap for HP (2 s cast, 20% of max HP)
- Spirit never regenerates over time; regained a little at each new section, and by Reap
- Souls: short-loop resource, Soul Shard-style; kills and Reap give no Souls
- Souls: max 6; each spender costs 3; Deathbolt gives 1; Splinters gives 1 (2 with a proc); Rot gives 0; Souls are given only when the spell hits a target, once per cast, a miss or a wall gives none (designer, 2026-11-08)
- No currency: no gold, no shop

## Abilities
- Names are final; Death Nova was renamed Raw Nova and Deathbolt keeps its name (designer, 2026-10-29)
- Aimed: Deathbolt, Unholy Impale, Rot (hitscan), Swap, Raise, Reap (soft targeting decided in prototyping)
- Cone toward the aim: Splinters. Ground circle: Raw Nova, Grasp. Aimed: Hunger
- 7 spells at the start (Deathbolt, Unholy Impale, Splinters, Raw Nova, Raise, Reap, Hunger); 5 unlocked by player level (Grasp, Swap, Frenzy, Rot, Power of Below)
- Variants are equipped in variant slots unlocked by player level (6 by level 15); one variant per spell at most
- Deathbolt: single-target cast-time filler, last in priority
- Unholy Impale: single-target spender
- Unholy Impale look (designer, 2026-11-08): a spear that forms to the right of the crosshair, above the casting arm, during the cast (not in the hand; designer, 2026-11-08: FormOffset 35, 85, 75 from the caster), flies with the Deathbolt's trail, goes half its length into what it hits (wall or enemy), stays 10 s, then shrinks and is destroyed
- Splinters look (designer, 2026-11-08): shards of cut stone, tombstone fragments, always wrapped in the arm's spell effect; the shards cover exactly the cone that deals the damage, its length, angle and base (designer, 2026-11-10); they fan out from the tip of the cone: the leftmost shard flies along the left edge, the rightmost along the right edge, none crosses to the other side (designer, 2026-11-10, W2-GP-30); the shards burst from almost one point at the torso and open at the cone's angle, while the area that hits keeps its wide base (designer, 2026-11-10, W2-GP-31)
- Rot look (designer, 2026-11-08, W2-GP-14): cyan-turquoise veins crawl over the cursed enemy from where the curse landed and pulse brighter with each damage tick; a thin thread links the arm to the target at the cast
- Spell colour (designer, 2026-11-08): when he says "verdâtre" he means the arm's cyan-turquoise
- Raise look (designer, 2026-11-08): the mob rises slowly in smoke swirling toward the sky, levitates for 2 s while its material gradually changes and the summon aura appears, then drops to the ground and is functional
- Hunger look (designer, 2026-11-08): a cyan-turquoise bite effect on the chosen soldier, arcs of fangs snapping shut; v1 from the designer's concept (2026-11-14, images/hunger-concept.webp): two jaws of fangs open around the soldier and snap shut in a star flash, the soldier falls, its life flies back to the hero's arm and the hero glows as he is healed. v2 (designer, 2026-11-14, W2-GP-48): a detailed 3D jaw (wrapping arc, crest of hooked spikes, curved fangs with two canines, a second row of teeth), a fast impactful bite (windup, slam past shut, recoil and swell), the soldier's own smoke (its rank aura colours) flying from its body to the hero's hand in 3 wisps along gentle arcs, their smoke few, turned and stretched along the flight (designer, 2026-11-14), absorbed in the hero's chest like healing orbs: each wisp ends there and vanishes with all its smoke at once, the smoke brakes hard and is pulled in, never going through the hero (designer, 2026-11-15), healed when the last one arrives (0.57 s after the bite). Provisional: range 30 m, bite 0.16 s after the cast; Chosen are not in the game yet
- Reap look (designer, 2026-11-08; 2026-11-09, W2-GP-17): right click: the bite appears to eat the corpse for the duration of the cast; the corpse bleeds at each bite and gently explodes at the end in a mix of blood and cyan-turquoise magic. Left click (instant): a mini explosion of Spirit on the corpse, and the Spirit then flows to the player as if sucked in
- Souls gauge (designer, 2026-11-09): during a spender's cast, the shards it will use pulse between low opacities to read as about to be spent, including when spells are chained (W2-GP-22, validated); a gained shard has a clearly visible flash (validated)
- Raw Nova zone look (designer, 2026-11-09, W2-GP-06): a thick cyan-turquoise outline, the inside drawn with original dark-magic runes
- Frenzy look (designer, 2026-11-08): a shout animation on the player; the soldiers' aura doubles in volume and a transparent red circle at their feet shows the buff
- Power of Below look (designer, 2026-11-08): a shout animation; the arm's aura spreads over the whole body and a transparent cyan-turquoise circle sits under the character for the duration of the buff. Concept validated (designer, 2026-11-15, images/power-of-below-concept.webp): head thrown back, arms open, cyan flames of smoke over the body, a thin cyan ring on the ground, stones lifted from below. First version (2026-11-15, W2-GP-57): on Shift+R; a cyan burst at the feet, Frenzy's flames of smoke on the whole body in the arm's cyan, the cyan circle under the hero; shout animation and stones still to come
- Splinters: instant AoE cone toward the aim, 30° wide, starting from a flat base about twice the player's width (hits enemies right next to him), rounded far edge; weak, builds Souls; 2 charges, 5 s recharge per charge (3 s during Power of Below); cone length 40 m (provisional, to check in play, designer 2026-10-29)
- Splinters proc: any player hit except Splinters' own has 10% chance to grant a free Splinters charge and double its next hit; Rot's first hit 10%, later Rot ticks 1%; soldiers' hits never proc
- Splinters: up to 2 procs held, so at most both charges are empowered; never more than 2 charges, never more than double damage per charge
- Free spender proc: each enemy hit by Splinters has 5% chance to make the next spender cost no Souls; only one stored; AoE dominating the rotation is intended
- Splinters proc empowers the charge it grants; with 2 charges already, it empowers an existing charge; with 2 procs active, a third proc is lost
- Raw Nova: AoE spender; a circle on the ground shows the zone during the cast and follows the aim (designer, 2026-11-08)
- Grasp: root (designer, 2026-11-08: ground circle like Raw Nova; every target hit takes low damage and is rooted for 4 s; ghostly hands come out of the ground and grab the legs, 3 pairs of arms around each target (W2-GP-27), dark bodies with the glow on their outline, scaled to the size of the mob so it reads on every mob; no cast (W2-GP-25): pressing the key shows the zone on the ground, a left click launches it; a rooted enemy cannot walk but still turns and hits what is in reach; damage, radius, range and cooldown are provisional)
- Swap: swap places with a soldier (designer, 2026-11-08: the camera travels to the swap target first; meanwhile smoke appears on the player and the targeted summon, hiding the swap for a clean transition); look v1 from the designer's concept (2026-11-13, images/swap-concept.webp): a thread from the arm to the soldier over a rune, both sink into dark smoke with cyan edges, the exchange in a flash halfway, a ring of sparks at each arrival point, a shadow afterimage where each one stood. Validated by the designer (2026-11-13, W2-GP-45): instant, range 30 m, cooldown 15 s, 0.4 s from the cast to the exchange
- Frenzy: timed buff on soldiers (designer, 2026-11-15, W2-GP-54): instant, castable while moving, no cost, cooldown 60 s; every standing soldier, wherever it is; for 10 s its swings deal +30 % damage and come 30 % faster (wind-up, recovery and interval); a recast restarts the 10 s (no stacking); a soldier that falls loses it. Look v1 from the designer's concept (2026-11-15): a cyan wave leaves the hero's feet, each soldier lights up when it reaches him; the red rune circle under each soldier is validated (W2-GP-55)
- Hunger (replaces Death Trap): instant, aimed; targets only the player's own soldiers; hitting one of your summons consumes it, healing the player by its remaining HP; castable while moving; 10 s cooldown; the eaten soldier becomes a corpse again, revivable for 60% of its raise cost (intended loop); Chosen cannot be eaten; heal capped by the eaten soldier's rank: max 30% of player max HP (Shadow), 40% (Asset), 50% (Ace), 60% (General)
- Rot (replaces Flying Filthy Dagger): instant, generates no Souls; hitscan curse on the aimed target, damage every 1 s for 10 s; can be on several enemies at once; recast on a cursed target refreshes the duration to 10 s (no stacking); look v1 from the designer's concept (2026-11-13, images/rot-concept.webp): the thread from the arm, no burst at the strike or at the ticks (designer, 2026-11-13: only the veins show the curse), but a strong spike of smoke off the body at the first strike (not on a refresh), veins growing over the whole body in 1 s and flashing at each tick, drawn as branching cracks with a bright cyan core and a deep-shadow outline (designer, 2026-11-13), dark smoke peeling off the body. Validated by the designer with thinner veins (2026-11-13, W2-GP-46): 12 damage per tick (120 over the curse), range 40 m, no cooldown; the first tick is the first hit (no damage at the cast); with nothing right under the crosshair, the enemy within 6 degrees or 1 m of it is taken
- Power of Below: personal offensive cooldown; GCD 0.75 s, cast times halved, spenders instant, Splinters recharge 3 s; lasts 15 s, cooldown 120 s (provisional, designer 2026-10-29); unlocked by player level (Level Unlocks board)
- Base rotation (no talismans): spender (Unholy Impale ST / Raw Nova AoE) if Souls capped (never overcap) > Splinters with proc > spender > Rot on main target if not cursed > Splinters > Deathbolt
- Reap: consume a corpse for a 10 s buff (no Souls) (variants: HP regen, damage, defence), plus a mouse choice after pressing Reap: left click = 5 Spirit (instant), right click = 20% of max HP (2 s cast, stand still, pushback applies); a corpse left by Hunger can be reaped too
- Reap base buff (no Reap variant equipped): every army soldier heals 1% of its HP per second for 10 s
- Variants (designer, 2026-11-30, W2-GD-05, variants doc https://claude.ai/artifact/QdKva3jCfGPLtMbovEzyzN): each spell has 2 unlockable variants, except Raise (none), Reap, Frenzy, Unholy Impale and Grasp (3 each): 26 variants in all (round 2: W2-GD-06, 2026-11-30). Each player level unlocks 1 or 2 variants (which ones at which level: to be proposed; the strongest come last); everything is unlocked by level 15. Variants are changed only at the base between runs (Builds tab), never during a run. No variant gives Spirit. Each variant changes the spell's look a little (a tint or a detail) so the equipped one reads in play. All numbers are starting points:
  - Deathbolt: Piercing Bolt (goes through the first enemy and hits the next one, -40% damage on the second); Marking Bolt (the enemy hit takes +15% damage from the soldiers for 4 s)
  - Unholy Impale: Nailing Lance (the enemy hit is pinned in place 2 s, it still strikes around it); Executioner's Lance (+40% damage on a target under 30% HP; if the lance kills it, 1 of the Souls spent comes back); Building Lance (each lance raises the damage of the next lance by 25% for 3 s, stacking, no bleed)
  - Splinters: Heavy Splinters (1 charge, cone half as wide, damage doubled); Grave Splinters (the splinters stay in the ground 3 s and slow enemies walking on them by 30%)
  - Raw Nova: Slow Nova (the circle hits once at 50% on impact, then a second time at 150% 2 s later); Guarding Nova (soldiers inside the circle get a shield of 10% of their HP for 4 s)
  - Raise: no variant
  - Reap (replaces the base buff, 10 s): Regeneration (soldiers heal 2% of their HP per second, no extra Spirit); Damage (soldiers deal +15% damage); Defence (soldiers take 20% less damage)
  - Hunger: Feast (heal cap +10 points per rank, but the devoured soldier can never be raised again); Shared Hunger (half the heal goes to the hero, half to the soldiers within 8 m)
  - Grasp: Greedy Hands (rooted enemies take +15% damage from every source); Thorned Hands (root 2 s instead of 4 s, damage tripled); Creeping Hands (the circle grows by 50% during the root and roots whoever walks in)
  - Swap: Smoke Swap (the player and the swapped soldier move 20% faster for 5 s); Protective Swap (the swapped soldier gets a shield of 20% of its HP for 5 s)
  - Frenzy: Voracious Frenzy (soldiers heal 10% of the damage they deal during the rage); War Cry (the cry also slows enemies within 10 m for 3 s, rage still 10 s); Focused Frenzy (one single soldier, +75% instead of +30%)
  - Rot: Contagion (when the cursed enemy dies, the curse jumps to the nearest enemy within 8 m, its duration reset to 10 s); Weakening Rot (the cursed enemy deals 20% less damage while cursed)
  - Power of Below: Long Power (lasts 20 s, cooldown 150 s); Rage from Below (lasts 8 s, but spenders also deal +30% damage)
- Builds screen (variants; designer, 2026-12-01, W2-UI-15): proposal B, the action bar as in play at the bottom; clicking a spell opens its variants as large cards beside the base spell (Diablo IV-like look). A variant unlocked by a level-up shows a "new" badge on its spell on the bar, removed when the player hovers it. A second view, the tree (spells grouped by category: Fillers, Spenders, Army, Mastery, variants branching from each spell), is one button away, switched at once like the main menu's 2D / 3D; the tree's look is to be redone prettier (concept first)

## Army
- Weapon: a spectral dark-magic arm (no blade): non-physical, translucent, glowing, with wisps and clawed fingers, yet able to strike, grab and hold things; it must stand out in every animation
- Raise: performed with the dark-magic arm, cost by rank and grades, cast time, must be close; any rank the player meets can be raised, once the player can afford it: early on a General (150) costs more than the Spirit cap (100 at level 1), so Generals cannot be raised at first, and the game shows it clearly (intended; designer, 2026-11-11, W2-GP-38). The same holds for the Ace (110): at level 1 only Shadow (50) and Asset (75) can be raised; Ace from level 2 (max 120), General from level 4 (max 160) (intended; designer, 2026-11-11, W2-GP-40)
- Raise and Reap, provisional (designer, 2026-11-11, W2-GP-37): Raise 2 s cast, range 8 m; Reap range 8 m
- Corpse spells target the corpse under the crosshair within their range (the visible body, which a death throw can carry away from where the unit died); that corpse's aura glows brighter while aimed. A raised soldier stands where its body lay (first version, 2026-11-11, W2-GP-36)
- Right click: shows the cursor (2026-11-08), except while the Reap key waits for its mouse choice: then it is Reap's right click (validated, designer, 2026-11-11, W2-GP-41)
- A raised soldier keeps its rank aura, stronger, with the cold summon palette washed over its body; the player's spells pass through and never hurt its own soldiers (first version, 2026-11-11)
- A raised soldier rises in the full corpse mist; once standing it keeps a light mist, the rank style's soldier mist (`SummonMistSystem`): ten times fewer and smaller tongues; its outline overlay stays (designer, 2026-11-11; written here on 2026-11-16 when the Assignment 5 agent found it only in the code)
- 10 army slots max at endgame
- No orders: soldiers attack the first enemy they see
- Soldier behaviour v1 (designer, 2026-11-11, W2-AI-01; provisional values): soldiers follow the player at about 4 m; they attack the nearest enemy within 20 m of them; when more than 30 m from the player they drop the fight and come back. Enemies hit the nearest of the player and the player's soldiers
- 3 command groups, set by drag and drop in the army tab; each group's hotkey selects it and swaps the action bar to the order bar (Attack, Protect, Move), like a WoW Rogue's stealth bar; giving an order swaps back to the spells instantly; pressing the group key again swaps back without an order
- Command groups (designer, 2026-11-17, W2-UI-09): set on the army screen (T) with the group seals (option C "Les Sceaux"); a soldier can be in several groups at once, or in none; no size limit per group; group keys Ctrl+1, Ctrl+2, Ctrl+3
- Order bar (designer, 2026-11-17, W2-UI-11): option A "La Bascule": selecting a group flips the whole action bar; the three orders take three slots, the other slots go empty, the bar frame and a seal above it take the group colour
- All 10 army slots are open from the start
- Dismissing a soldier frees its slot
- 3 golden army slots: a soldier there gives its type ability to the player as a spell
- Orders: Attack, Protect (attack the biggest threat to the player), Move
- Collection: winning a run adds the soldiers raised and won with; Chosen (soldiers brought from it, 0-3 by player level) stay in it whatever happens
- Each run: bring up to 3 Chosen from the collection (none at level 1), raise the rest on the battlefield
- Raised soldiers: join the collection on a win; lost on a defeat
- Any fallen soldier can be revived for 60% of its raise cost, during combat too: casting Raise on a dead summon revives it (designer, 2026-10-29); a raised soldier not revived before leaving the current section is lost for the run
- All kept soldiers revive automatically when a run ends

## Soldier roster (enemies and soldiers share it)
- Guard: sword and shield footman; sometimes shields up (stands, turns slowly). Combat block v1 (provisional, designer 2026-11-07): 500 HP, sword 40 damage every 2.5 s (was 2 s), reach 2 m, notices the player at 20 m, the player's walking speed; the corpse stays after death. Player ability: Guard, damage reduction for 1.5 s Look (designer, 2026-11-11, W2-ANIM-01/02): Meshy model rigged by AccuRIG, sword in the right hand, round shield on the left forearm (boss out), Mixamo sword-and-shield idle and two slashes timed so the blade lands with the damage. Spacing (designer, 2026-11-11, W2-GP-33): mobs attacking the same target take free places in a circle around it, with a light push between mobs too close; beyond the free places the extra mobs press in and may overlap a little. Deaths (designer, 2026-11-11, W2-ANIM-03): seven Mixamo deaths, one at random; the body ends where the animation lays it
- Mage: ranged arcane bolts; occasional long charged spell for massive damage that stuns; focuses its biggest threat. Player ability: TBD
- Rogue: dual blades, fast, high damage, squishier than Guards; focuses player and elites; 1 s windup then dash through normal mobs. Player ability: TBD. Look (designer, 2026-11-12, W2-ANIM-04): Meshy model with clean fingers ("Shadowbound Ranger") rigged by AccuRIG, on its own skeleton, posed from Manny; not an enemy in the level yet
- Tank (bull warrior, cannot be stunned): armoured, slow, hits hard, very tough. Player ability: Taunt (all nearby enemies focus the Tank, Rogues included). Look (designer, 2026-11-12, W2-ANIM-05/06): Meshy model rigged by AccuRIG (2.50 m), neck and head kept in its own forward-leaning pose (not aligned to Manny's upright neck); sword in the right hand, curved tower shield on the left forearm; own Mixamo sword-and-shield idle, run and slash re-exported with Character Arm-Space 90 for its build. Numbers: a copy of the Guard's for now (DA_Enemy_Tank, placeholder)
- Blademaster: two-handed, sturdy, hits hard, fairly fast; occasional parry with a visible windup, sends damage back and stuns. Player ability: Parry (sends an attack back at 2x damage). Look (designer, 2026-11-12, W2-ANIM-07): Meshy model rigged by AccuRIG (2.00 m), on its own skeleton, posed from Manny; greatsword held two-handed (blade up), Mixamo great-sword idle, run and slash. Charge attack (designer, 2026-11-12): running in, he launches the Mixamo "High Spin Attack" when the gap left (capsule edge to edge) is between the distance the clip carries him by its hit (2.26 m) and that distance plus his reach, so the blade lands in reach; the clip plays in place and the game moves him along its measured travel. Numbers: a copy of the Guard's for now (DA_Enemy_Blademaster, placeholder)
- Idle break (designer, 2026-11-12): a unit with an idle-break clip (the Blademaster first) plays it after a random 10 to 20 s with nothing happening to it, enemy or soldier (no target, standing still, no swing); anything happening restarts the count and stops the clip
- Berserker (bull warrior, cannot be stunned): leaps onto its target; Whirlwind, a quick simple AoE around itself (not a long channel). Targeting: fights melee soldiers first, the strongest first (designer, 2026-10-29); leap range and Whirlwind details TBD. Player ability: TBD
- Elites: any mob can be one; aura, slightly different palette, stat boost
- A raised elite is captured (Pokémon-style) and sent to the collection at the base, not to the run's army; every fallen elite can be captured, with no limit per run
- A captured elite keeps its elite status and stats, but is lost if the player loses the run (no death farming)
- Capture works like a normal raise for now; a special capture (rhythm mini-game?) is planned for later
- The base = the menu between runs, holding the collection: choose Chosen to bring (up to 3), talismans, difficulty
- Player level: max 15; levels 2-15 unlock 5 spells, 6 variant slots, 3 Chosen slots (first at level 2) (order on the Level Unlocks board); levels are gained at the end of a run; experience is kept even on a lost run
- At the base, a Rename button lets the player rename any soldier (optional)

## Names and grades
- Every mob gets a random name from a list of 200 European first names (data/mob-names.csv)
- Alive, all mobs of a type share the same stats
- Hidden grades rolled at random, one per stat: Vitality (max HP), Attack (damage), Speed (cast speed for ranged, movement speed for melee)
- Grades: S = 1.25x, A = 1x, B = 0.75x
- Rank (Solo Leveling-inspired): Shadow = 1, Asset = 2, Ace = 3, General = 4; boosts all stats, never changes grades
- A better rank almost always means a better soldier (intended); grades decide within a rank
- Difficulty tiers are endless; tier 20 = top end game; beating a tier unlocks the next
- Up to tier 20, enemies get stronger through their number and ranks
- Above tier 20: odds and enemy numbers stay as at tier 20; each tier adds +20% damage and HP to every enemy (21: +20%, 22: +40%...); enemies only, not kept when raised or captured
- Enemies per fight: a random number in a range per tier (2-3 at tier 1, 12-15 at tier 20), on the Rank Odds board
- Ranks by tier: Asset from tier 3, Ace from tier 8, General from tier 14; exact rank and grade odds live on the Rank Odds board (source of truth)
- A Chosen above the tier's highest rank fights at that rank
- "Level" means only the player's level (1-15); ranks use a rank number (1-4)
- Effective stat = (Base x Grade) x (1 + (Rank number − 1) x 0.5): Shadow 1x, Asset 1.5x, Ace 2x, General 2.5x
- Rank on enemies: shown on the health bar (default modern WoW retail nameplate style), no effect on the body
- Enemy health bars (designer, 2026-10-29): shown within 50 m of the player; elites have a gold frame; no name over a living mob; the name appears in the widget frame after its death, and when the unit is selected with a left click; a rank symbol sits left of the bar: circle = Shadow, rhombus = Asset, rounded square = Ace, faceted diamond (gem) = General (first version validated in game, designer, 2026-11-11, W2-UI-05; shapes and size tweakable in DA_RankStyle and WBP_OverheadBar)
- Elites: gold outline on the health bar
- Rank on corpses: faint aura, weaker than on summons but visible. Look (designer, 2026-11-11, concept): once the body lies still, a glowing rim hugging the corpse's silhouette and thin tongues of mist curling up from it, in the rank's colour (Shadow pale green kept away from the arm's cyan, Asset purple, Ace black with a silver edge, General deep red with a black outline); each tongue is born small and transparent, then grows and fades in, so none pops in (W2-GP-35); nothing on the living. For now each placed enemy has a fixed rank set on it in the level
- Rank on summons: an aura that dominates the summon palette
- Aiming at a corpse opens a world widget above it: name, rank, grade of each stat; gold outline for elites. First version (2026-11-11): name, rank in the rank's colour, Vitalité / Attaque / Vitesse grades (S gold, A plain, B dim) and the Raise price for the player; names drawn from DT_MobNames, grades from DA_StatGrades_Tier1 (tier 1 odds); a raised soldier gets base x grade x rank
- Holding Alt shows all health bars and all corpse widgets at once
- Higher difficulty tiers: better odds of high grades

## Gear
- Talismans only, no armour: found in hidden chests or dropped by foes
- Talisman target: 2–3 new talismans unlocked per completed run (drop rate set once fight sizes are known)
- Equip 2 before a run; each boosts the stats of one specific spell

## Run
- Current scope: one level with a boss at the end
- The level is outdoors, 5 sections per run, each of about 5 fights, cleared one after another; no going back to a previous section
- Win: kill the boss. Lose: player HP reaches 0
- Difficulty tiers like Mythic+: stronger mobs, better grade odds, more experience

## Art
- Concepts: GPT images → 3D with Meshy AI
- Animations are authored on the UE5 Mannequin skeleton (SK_Mannequin); a character on another skeleton (the Hero) plays them through an IK Retargeter at runtime
- Python Editor Script Plugin enabled (designer 2026-10-28, W1-TD-42) for editor tooling only: import, naming, cutting and retargeting of animations (Mixamo/GASP → Manny); no gameplay logic in Python, gameplay stays C++
- Hit reactions (designer 2026-10-28, W1-ANIM-44): only the Mixamo "Small" reacts are used, never the "Large" ones; damage feedback must never make the character or mobs step back (in-place, upper body)
- GASP clips: the agent selects the ~40 needed M_Neutral_* clips by script (exact names from the inventory) and migrates them itself, headless (W1-ANIM-43)
- Mixamo clips are converted to the UE5 Mannequin skeleton with Mixamo Converter before import (designer's pipeline, 2026-10-28, W1-ANIM-45): imported directly onto SKM_Manny_Simple / SK_Mannequin, no skinned FBX and no IK retarget; source folder %USERPROFILE%\Desktop\Mixamo's DarkTouch Assets
- Animation sources, week 1 (2026-10-28): GASP (Epic, Unreal-only licence) for locomotion, pivots, turns, jumps; Rokoko free magic pack + Mixamo for one-hand casts; Mixamo in-place "React" clips for hit reactions, played on the upper body through a per-bone layered blend so the character keeps running; free sources first, no paid packs for now; raw source art (FBX) in UE5 Project/SourceArt/ is never committed (ignored in git, designer 2026-10-28, W1-ANIM-41), only imported .uasset files are
- Player = 1 skeletal mesh (body and cursed arm together, 1 material) shown by the player; designer 2026-11-02: the 2-mesh split caused more problems than it solved
- Hero rigged by AccuRIG (designer 2026-11-02, W1-ANIM-59 option C): Meshy v4 model (Art/Characters/Hero_Meshy_v4: short mantle on the shoulders, no strips down to the hips; cloth simulation later only on the mantle fringes, designer 2026-11-02), AccuRIG rig with Unreal bone names on its OWN skeleton (SK_Hero_AR, SKM_Hero_AR, MI_Hero_v4); the player runs the animation on a hidden SKM_Manny_Simple and the visible Hero copies the pose at runtime through RTG_Manny_to_Hero (C++ URetargetFromParentAnimInstance); all Manny/Mixamo/GASP clips stay on SK_Mannequin. No cloth simulation for now. Before any rig hand-over: the test bench (9 clips, close-ups of hands, elbows, neck, shoulders, cloak) is rendered and checked. The previous Hero (SKM_Hero, hero_v2) stays in the project, unused
- The Hero AccuRIG v4 setup is validated (designer 2026-11-02, W1-ANIM-60). Next: Chaos Cloth on the mantle fringes only (SKM_Hero_AR), done by the main animation session.
- Player locomotion for now: the UE5 template clips (MM_Idle, MF_Unarmed_Jog_*, MM_Jump / Fall_Loop / Land), turn in place off; the GASP clips stay in the project, unused (designer 2026-11-02)
- Main character look: horned hood, ornate golden mask with glowing cyan eyes, tattered olive-green mantle, dark leather armour with gold trims and chains, no long coat (trousers, straps, wrapped boots), athletic build close to Manny; reference images/main-character.png
- The dark-magic arm is cyan-turquoise
- Rank colours: Shadow pale green, Asset purple, Ace black with thin silver edge, General deep red with black outline
- Summon aura: overlay on the skeletal mesh material + small smoke, dominates the base material
- Enemy palette (warm): burnt orange #C8641E, ivory #E8DCC0, warm steel #9A9590, tan leather #8A5A34, warm skin #C99A7A
- Summon palette (cold): slate #5E6670, ashen blue-grey #3E4650, corpse pale #A9B0B0, emissive cyan #3FE0D0
- One material per type; a Raised parameter switches enemy palette to summon palette
- Elites: enemy palette, richer: darker saturated orange, dark-bronze armour, bigger trims
- Enemy cloth for every type (designer, 2026-11-23, W2-GD-03, found by the Assignment 6 loop): the warm palette wins on cloth over a type's reference colours: the Mage's robe is burnt orange and ivory, the Tank's cape and tabard burnt orange; the type references (art-direction.md) keep the shapes, not the cloth colours

## Audio
- Dark neoclassical; the cello always leads the melody
- No phonk for now; tested only if the music lacks impact (designer, 2026-10-29)
- Adaptive layers: exploration, combat, boss
- Raising a soldier has an iconic cello motif
- Sound effects: generated by the designer on ElevenLabs from the Sound Designer's prompts, on a plan that allows commercial use; tracked in review/sons.csv (designer, 2026-11-07; was: free sound banks CC0, Pixabay, CC-BY)
- Sound tone: dark, grounded, weighty; nothing too fantasy or cheap-sounding (designer, 2026-11-07, W1-SND-02)

## Production rules
- Course end date: 24 November 2026 (designer, 2026-11-07); the demo must be playable by then (the plan assumed 13 December)
- Whole first, then polish: a feature is added complete in a first version on every layer (code, UI, feel and VFX, animation, audio, level); polish comes after
- Everything must be reusable in a future project: generic systems as C++ Actor Components driven by data tables or data assets, UInterfaces, delegates and Gameplay Tags; an automation test for every rule with a number
- Generic systems in the C++ plugin Plugins/GameSystems/ (one module per system); Dark Touch code in Source/DarkTouch/, content in /Game/DarkTouch/; the plugin never references the game module
- Generic names; a README.md per system; systems.md marks each system reusable or game-specific
- Assets (animations, sounds, music) only under licences that allow reuse; source and licence recorded
- Verify before handing over: build the C++ and fix every error and warning, relaunch the editor, run the automation tests, compile and save any Blueprint touched, PIE smoke test when gameplay changed, read the log and crash reports; fix it yourself; never hide an error; after 3 failed tries report it to the designer (rules in the UE5 project's CLAUDE.md, enforced by a hook)

## Tuning boards (source of truth for data tables)
- Level Unlocks board: https://claude.ai/artifact/NqX8sL4fDcjPXyauHew4vz (ArtifactData collection "progression", doc "order": unlocks for levels 2-15 in order)
- Rank Odds board: https://claude.ai/artifact/DfuKmSVMsquH5RjLVcJHt3 (ArtifactData collection "tiers", one doc per tier, plus collection "economy", doc "spirit": raise costs by rank, grade adjustments, revive % of raise cost (revivePercent), section entry, reap, max Spirit base and per level; tiers docs: enemiesMin, enemiesMax, then shadow, asset, ace, general, gradeS, gradeA, gradeB as whole %)
- Tiers above the last row use the last row's odds

## Validated assets
(Add one line per validated asset: name, file, date.)
- Main character concept, front and back: images/main-character.png, 2026-10-22
