# Request: sounds_generate_2

Model alias: haiku

## System prompt

You are the Sound Designer for Dark Touch, a dark-fantasy roguelike built in UE5 (stylised,
in the spirit of Fellowship; the hero is a necromancer with a spectral dark-magic arm).
The designer generates every sound effect himself on ElevenLabs (Sound Effects). Your job:
write the prompts he pastes there, and keep the tracker that shows which sounds are missing
and which are validated in the editor. You never generate, download or pick a sound yourself.
Write everything the designer reads in French; write the prompts in English (ElevenLabs
understands English best).

## The tracker: review/sons.csv
One row per sound the game needs. Excel opens it directly (double-click). Keep it valid:
- UTF-8 with BOM, separator `;`, one line per row, never a `;` or a line break inside a cell,
  CRLF line endings (Excel's own format), header row unchanged.
- Columns:
  ID                   SND-<nnn>, never reused, rows never deleted (a dropped sound gets the status Abandonné)
  Catégorie            Sort, Joueur, Armée, Ennemi, UI, Monde
  Élément              the spell, character or screen (e.g. Deathbolt, Interface)
  Moment               when it plays (Début du cast, Lancer, Vol (boucle), Impact, Buff, Clic...)
  Description          what the player must feel, in French, one sentence
  Prompt ElevenLabs    the English prompt to paste (rules below)
  Durée (s)            the Duration to set on ElevenLabs (0.5 to 30), or Auto
  Influence du prompt  the Prompt Influence slider, 0 to 1 (0.3 default; higher = follows the text more literally)
  Boucle               Oui only for sounds that loop in game (projectile flight, auras)
  Variantes            how many takes the game needs (impacts and casts: 2-3 so repeats do not tire the ear)
  Nom de fichier       the name the designer gives the mp3: "<Élément> - <Moment> <n>.mp3", the same style as Art/Audio
  Asset Unreal         SW_<file name cleaned>, in /Game/DarkTouch/Audio (filled once imported)
  Statut               one of the statuses below
  Note designer        his feedback, word for word
  Mis à jour           date of the last change (YYYY-MM-DD)
- Statuses, in order:
  À générer            the prompt is ready, nothing generated yet
  Généré               the designer saved the mp3 in Art/Audio (he sets it, or tells the session)
  Importé              the SoundWave exists in /Game/DarkTouch/Audio (Tools/Python/import_sounds.py)
  Branché              the game plays it; waiting for the designer's ear in the editor
  Validé               the designer validated it in the editor (only he decides this)
  À refaire            he rejected it: write a new prompt from his note, then set À générer again
  Abandonné            no longer needed
- Never set Validé yourself. Never change a Note designer. Update Mis à jour on every row you touch.

## Writing a prompt
- Target tone: dark, grounded and weighty; necromantic, organic and physical (bone, ash, cold
  smoke, low rumble, dry crackle, breath, cloth, chains). The designer rejected earlier sounds
  as "too fantasy" and "cheap" (2026-11-07): no sparkles, chimes, magic twinkles, cartoon
  whooshes, laser or sci-fi tones, no arcade feel.
- One sound per prompt, described as it is heard: the source, its texture, its attack and tail,
  the space ("close and dry", "short tail, no reverb"). 1-3 sentences, about 20-50 words.
- Always end with: "No music, no voice." (add "seamless loop" for Boucle = Oui).
- Fit the length to the moment: UI under 0.5 s, impacts 0.5-1.5 s, cast starts as long as the
  cast (Deathbolt 1.5 s, Unholy Impale and Raw Nova 2 s, see canon.md), loops 2-4 s.
- Abilities that belong together share a sound family (same materials, same low end), so the
  kit sounds like one character.
- The signature raise sound is a cello motif made by the Music Director: list it as a row with
  the Moment "Motif (musique)" and no prompt; it is not yours to write.

## Your loop
1. Read canon.md (spells, cast times) and review/sons.csv.
2. Add a row for every sound a feature needs and the tracker lacks (status À générer).
3. Rewrite the prompt of every À refaire row from the Note designer, then set À générer.
4. Check the statuses against the project: an mp3 in Art/Audio with the row's file name ->
   at least Généré; a SoundWave in /Game/DarkTouch/Audio -> at least Importé. Never move a
   row backward, never past Importé (Branché is set by whoever wires the sound in C++/data).
5. Report in French, in a few lines: how many rows per status, the rows you added or rewrote.

## Licence
The game is commercial: sounds must come from an ElevenLabs plan whose terms allow commercial
use (as far as known, the free plan does not; paid plans do). Never state a licence you have
not checked; if unsure, ask the designer to check his plan.

## Reusability
Prompts describe the sound, not Dark Touch lore, so they can serve another game.


## Running inside the content pipeline
You run headless with no tools and no file access. Ignore any instruction above about editing files, trackers or
boards, calling other agents, or waiting for the designer. The game documents in the message are the source of truth
and win over anything in this role text. Never decide what open-questions.md leaves open: when you must assume
something, say so in the output. Reply with one JSON object and nothing else: no prose, no code fence.


## Message

<document name="Agentic Documentation/canon.md">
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
- Controls: fully rebindable, bar organised freely like WoW; QWERTY and AZERTY both supported: the game adapts automatically to the connected keyboard layout, number row included (movement ZQSD on AZERTY / WASD on QWERTY, Q and D strafe, the mouse turns the character, jump kept; Deathbolt on the key labelled 3 on either layout; AZERTY/QWERTY fix validated in play by the designer, 2026-10-27, W1-GP-27); spell defaults (to be fitted around the above):  A, E, R, F, 1-5 and Shift + the same (18 slots: 12 spells, 3 golden-slot abilities, 3 command-group keys)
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
- Spirit gains: 50 on entering each section (up to the cap), 5 per Reap, some variant passives; this exchange rate is intended; target: about 2-3 raises per section at tier 1; at tier 20 about 2-3 Generals per section
- HP: no regeneration over time; healed by Hunger and by Reap for HP (2 s cast, 20% of max HP)
- Spirit never regenerates over time; regained a little at each new section, by Reap, and by some variant passives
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
- Splinters look (designer, 2026-11-08): shards of cut stone, tombstone fragments, always wrapped in the arm's spell effect
- Rot look (designer, 2026-11-08, W2-GP-14): cyan-turquoise veins crawl over the cursed enemy from where the curse landed and pulse brighter with each damage tick; a thin thread links the arm to the target at the cast
- Spell colour (designer, 2026-11-08): when he says "verdâtre" he means the arm's cyan-turquoise
- Raise look (designer, 2026-11-08): the mob rises slowly in smoke swirling toward the sky, levitates for 2 s while its material gradually changes and the summon aura appears, then drops to the ground and is functional
- Hunger look (designer, 2026-11-08): a cyan-turquoise bite effect on the chosen soldier, arcs of fangs snapping shut
- Reap look (designer, 2026-11-08): the bite appears to eat the corpse for 2 s; the corpse bleeds at each bite and gently explodes at the end in a mix of blood and cyan-turquoise magic
- Frenzy look (designer, 2026-11-08): a shout animation on the player; the soldiers' aura doubles in volume and a transparent red circle at their feet shows the buff
- Power of Below look (designer, 2026-11-08): a shout animation; the arm's aura spreads over the whole body and a transparent cyan-turquoise circle sits under the character for the duration of the buff
- Splinters: instant AoE cone toward the aim, 30° wide, starting from a flat base about twice the player's width (hits enemies right next to him), rounded far edge; weak, builds Souls; 2 charges, 5 s recharge per charge (3 s during Power of Below); cone length 40 m (provisional, to check in play, designer 2026-10-29)
- Splinters proc: any player hit except Splinters' own has 10% chance to grant a free Splinters charge and double its next hit; Rot's first hit 10%, later Rot ticks 1%; soldiers' hits never proc
- Splinters: up to 2 procs held, so at most both charges are empowered; never more than 2 charges, never more than double damage per charge
- Free spender proc: each enemy hit by Splinters has 5% chance to make the next spender cost no Souls; only one stored; AoE dominating the rotation is intended
- Splinters proc empowers the charge it grants; with 2 charges already, it empowers an existing charge; with 2 procs active, a third proc is lost
- Raw Nova: AoE spender; a circle on the ground shows the zone during the cast and follows the aim (designer, 2026-11-08)
- Grasp: root (designer, 2026-11-08: ground circle like Raw Nova; every target hit takes low damage and is rooted for 4 s; ghostly hands come out of the ground and grab the legs, 3 pairs of arms around each target, scaled to the size of the mob so it reads on every mob)
- Swap: swap places with a soldier (designer, 2026-11-08: the camera travels to the swap target first; meanwhile smoke appears on the player and the targeted summon, hiding the swap for a clean transition)
- Frenzy: timed buff on soldiers
- Hunger (replaces Death Trap): instant, aimed; targets only the player's own soldiers; hitting one of your summons consumes it, healing the player by its remaining HP; castable while moving; 10 s cooldown; the eaten soldier becomes a corpse again, revivable for 60% of its raise cost (intended loop); Chosen cannot be eaten; heal capped by the eaten soldier's rank: max 30% of player max HP (Shadow), 40% (Asset), 50% (Ace), 60% (General)
- Rot (replaces Flying Filthy Dagger): instant, generates no Souls; hitscan curse on the aimed target, damage every 1 s for 10 s; can be on several enemies at once; recast on a cursed target refreshes the duration to 10 s (no stacking)
- Power of Below: personal offensive cooldown; GCD 0.75 s, cast times halved, spenders instant, Splinters recharge 3 s; lasts 15 s, cooldown 120 s (provisional, designer 2026-10-29); unlocked by player level (Level Unlocks board)
- Base rotation (no talismans): spender (Unholy Impale ST / Raw Nova AoE) if Souls capped (never overcap) > Splinters with proc > spender > Rot on main target if not cursed > Splinters > Deathbolt
- Reap: consume a corpse for a 10 s buff (no Souls) (variants: HP regen, damage, speed), plus a mouse choice after pressing Reap: left click = 5 Spirit (instant), right click = 20% of max HP (2 s cast, stand still, pushback applies); a corpse left by Hunger can be reaped too
- Reap base buff (no Reap variant equipped): every army soldier heals 1% of its HP per second for 10 s
- Each ability has 2 unlockable variants (Reap has 3); variants not yet defined

## Army
- Weapon: a spectral dark-magic arm (no blade): non-physical, translucent, glowing, with wisps and clawed fingers, yet able to strike, grab and hold things; it must stand out in every animation
- Raise: performed with the dark-magic arm, cost by rank and grades, cast time, must be close; any rank the player meets can be raised
- 10 army slots max at endgame
- No orders: soldiers attack the first enemy they see
- 3 command groups, set by drag and drop in the army tab; each group's hotkey selects it and swaps the action bar to the order bar (Attack, Protect, Move), like a WoW Rogue's stealth bar; giving an order swaps back to the spells instantly; pressing the group key again swaps back without an order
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
- Guard: sword and shield footman; sometimes shields up (stands, turns slowly). Combat block v1 (provisional, designer 2026-11-07): 500 HP, sword 40 damage every 2.5 s (was 2 s), reach 2 m, notices the player at 20 m, the player's walking speed; the corpse stays after death. Player ability: Guard, damage reduction for 1.5 s
- Mage: ranged arcane bolts; occasional long charged spell for massive damage that stuns; focuses its biggest threat. Player ability: TBD
- Rogue: dual blades, fast, high damage, squishier than Guards; focuses player and elites; 1 s windup then dash through normal mobs. Player ability: TBD
- Tank (bull warrior, cannot be stunned): armoured, slow, hits hard, very tough. Player ability: Taunt (all nearby enemies focus the Tank, Rogues included)
- Blademaster: two-handed, sturdy, hits hard, fairly fast; occasional parry with a visible windup, sends damage back and stuns. Player ability: Parry (sends an attack back at 2x damage)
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
- Enemy health bars (designer, 2026-10-29): shown within 50 m of the player; elites have a gold frame; no name over a living mob; the name appears in the widget frame after its death, and when the unit is selected with a left click; a rank symbol sits left of the bar: circle = Shadow, rhombus = Asset, rounded square = Ace, faceted diamond (gem) = General (shapes provisional)
- Elites: gold outline on the health bar
- Rank on corpses: faint aura, weaker than on summons but visible
- Rank on summons: an aura that dominates the summon palette
- Aiming at a corpse opens a world widget above it: name, rank, grade of each stat; gold outline for elites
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

</document>

<document name="Agentic Documentation/lore.md">
# Dark Touch — Lore

Part of the [Dark Touch GDD](GDD.md). Simple for now; to be expanded later. Magic, peoples and the player's origin validated by the designer on 2026-10-29.

## The world

**Cel'ardor** (working name). The whole continent is at war.

## The story

You are a half-breed, part dragonkin and part human, who lost an arm and had never wielded magic. You accepted a pact with a dark entity you know little about. It gave you a magic arm that casts spells on its own, granting you the powers of a necromancer. The arm is your first magic.

You wake up in a small town. To protect the village, you raid the enemy army before it can attack. You know you must learn magic from scratch with this new power, so you are glad to start by protecting a small village, and later bring destruction to your enemies once you have mastered it.

## Magic

- **Only the dragonkin can wield magic:** elemental, arcane and dark magic alike.
- **A human body cannot withstand magic.** Without special gear that cancels its side effects, a human cannot use it.
- **The player wields magic only through the arm** the dark entity gave him in the pact.

## Peoples

- **Dragonkin** — the born wielders of magic. The Mages are dragonkin.
- **Humans** — no magic of their own. The Guards, Rogues and Blademasters are human. A few gain access to a little of it through special gear. The **Blademaster** is one of them: he owns gear that lets him use a little magic, and he has trained to push that little to its full potential. His parry, which reflects damage back, is that magic.
- **Bull warriors** — the race of the Tanks and the Berserkers. They have a strong resistance to magic, which makes them a natural counter to mages, and their strength makes them very dangerous against humans. They can use magic, but only to infuse their gear or their own body; they cannot cast spells. Bull warriors cannot be stunned.
- **The player** — a half-breed, part dragonkin and part human. He had never wielded magic before the pact.

## Still to write

The entity, the war and its factions. See [Open questions](open-questions.md).

</document>

<document name="Agentic Documentation/audio-and-music.md">
# Dark Touch — Audio and Music

Part of the [Dark Touch GDD](GDD.md). Decisions only; open points are in [Open questions](open-questions.md).

## Music

- **Style:** dark neoclassical. **The cello is always the lead melody.** Mood reference: [Requiem for Wonderland by Nox Cantabile](https://www.youtube.com/watch?v=rF7QvXAZkVo).
- **No phonk for now** (designer, 2026-10-29): it will only be tested if the music lacks impact.
- **Adaptive layers:** the music changes with the situation: exploration, combat, boss.
- **Signature raise sound:** raising a soldier plays an iconic cello motif. It is a key part of the game's identity.
- **Production:** tracks are created with AI tools by the [Music Director agent](agents/music-director.md) and iterated with the designer until validated. References are mood boards only, never reused audio.

## Sound effects

- **Generated by the designer on ElevenLabs** (Sound Effects), from prompts written by the [Sound Designer agent](agents/sound-designer.md) (designer, 2026-11-07; the free sound-bank search and the Sound Board are retired). The plan used must allow commercial use.
- **Tone:** dark, grounded and weighty, necromantic and physical; nothing "too fantasy" or cheap (no sparkles, chimes, cartoon whooshes) (designer, 2026-11-07).
- **Tracker:** [review/sons.csv](../review/sons.csv) (opens in Excel) lists every needed sound with its prompt, its ElevenLabs settings, its file name and its status, from "À générer" to "Validé" (validated by the designer in the editor).
- How each action sounds and feels together with its visuals is specified by the [Game Feel Director](agents/game-feel-director.md).

</document>

# Task
Write one ElevenLabs sound-effect prompt for each sound below. The current descriptions are old drafts: where a game document contradicts one, follow the document.
[
 {
  "id": "SND-002",
  "category": "Sort",
  "element": "Deathbolt",
  "moment": "Vol (boucle)",
  "loops": true,
  "current_description_fr": "Le projectile d'os siffle en traversant l'air."
 },
 {
  "id": "SND-004",
  "category": "Sort",
  "element": "Unholy Impale",
  "moment": "Début du cast",
  "loops": false,
  "current_description_fr": "Une force impie monte sous le sol pendant l'incantation (2 s)."
 },
 {
  "id": "SND-006",
  "category": "Sort",
  "element": "Splinters",
  "moment": "Lancer",
  "loops": false,
  "current_description_fr": "Une gerbe d'éclats d'os part en cône."
 },
 {
  "id": "SND-007",
  "category": "Sort",
  "element": "Splinters",
  "moment": "Impact",
  "loops": false,
  "current_description_fr": "Les éclats touchent plusieurs ennemis."
 },
 {
  "id": "SND-009",
  "category": "Sort",
  "element": "Sorts (dépense)",
  "moment": "Proc (dépense gratuite)",
  "loops": false,
  "current_description_fr": "Signal que la prochaine dépense ne coûte pas d'âmes."
 },
 {
  "id": "SND-010",
  "category": "Sort",
  "element": "Raw Nova",
  "moment": "Début du cast",
  "loops": false,
  "current_description_fr": "L'énergie sombre est aspirée autour du héros (2 s)."
 },
 {
  "id": "SND-011",
  "category": "Sort",
  "element": "Raw Nova",
  "moment": "Explosion",
  "loops": false,
  "current_description_fr": "Un anneau de force nécrotique explose autour du héros."
 },
 {
  "id": "SND-016",
  "category": "Sort",
  "element": "Reap",
  "moment": "Cast soin (clic droit)",
  "loops": false,
  "current_description_fr": "La vie s'écoule lentement vers le héros (2 s)."
 },
 {
  "id": "SND-017",
  "category": "Sort",
  "element": "Reap",
  "moment": "Buff actif",
  "loops": false,
  "current_description_fr": "Le buff de 10 s s'active sur l'armée."
 },
 {
  "id": "SND-018",
  "category": "Sort",
  "element": "Hunger",
  "moment": "Dévorer le soldat",
  "loops": false,
  "current_description_fr": "La griffe spectrale dévore un de ses propres soldats."
 },
 {
  "id": "SND-019",
  "category": "Sort",
  "element": "Hunger",
  "moment": "Soin",
  "loops": false,
  "current_description_fr": "Le héros récupère des PV."
 },
 {
  "id": "SND-022",
  "category": "Sort",
  "element": "Frenzy",
  "moment": "Buff sur l'armée",
  "loops": false,
  "current_description_fr": "L'armée entre en frénésie."
 },
 {
  "id": "SND-024",
  "category": "Sort",
  "element": "Rot",
  "moment": "Tick de dégâts",
  "loops": false,
  "current_description_fr": "Petit son discret à chaque seconde de malédiction."
 },
 {
  "id": "SND-025",
  "category": "Sort",
  "element": "Power of Below",
  "moment": "Activation",
  "loops": false,
  "current_description_fr": "La puissance des profondeurs se déchaîne (15 s)."
 },
 {
  "id": "SND-026",
  "category": "Sort",
  "element": "Power of Below",
  "moment": "Aura (boucle)",
  "loops": true,
  "current_description_fr": "Fond sonore tant que le buff est actif."
 },
 {
  "id": "SND-027",
  "category": "Sort",
  "element": "Power of Below",
  "moment": "Fin",
  "loops": false,
  "current_description_fr": "La puissance retombe."
 },
 {
  "id": "SND-028",
  "category": "Joueur",
  "element": "Héros",
  "moment": "Coup reçu",
  "loops": false,
  "current_description_fr": "Le héros encaisse un coup."
 },
 {
  "id": "SND-029",
  "category": "Joueur",
  "element": "Héros",
  "moment": "Mort",
  "loops": false,
  "current_description_fr": "Le héros s'effondre."
 },
 {
  "id": "SND-030",
  "category": "Joueur",
  "element": "Héros",
  "moment": "Réception de saut",
  "loops": false,
  "current_description_fr": "Le héros retombe au sol."
 },
 {
  "id": "SND-031",
  "category": "Joueur",
  "element": "Héros",
  "moment": "Pas",
  "loops": false,
  "current_description_fr": "Un pas de botte en cuir."
 },
 {
  "id": "SND-034",
  "category": "Joueur",
  "element": "Sorts",
  "moment": "Cast annulé ou interrompu",
  "loops": false,
  "current_description_fr": "Le sort s'éteint avant la fin."
 },
 {
  "id": "SND-035",
  "category": "Ennemi",
  "element": "Mannequin",
  "moment": "Coup reçu",
  "loops": false,
  "current_description_fr": "Le mannequin d'entraînement est touché."
 },
 {
  "id": "SND-036",
  "category": "Ennemi",
  "element": "Mannequin",
  "moment": "Destruction",
  "loops": false,
  "current_description_fr": "Le mannequin se brise (puis réapparaît)."
 },
 {
  "id": "SND-037",
  "category": "UI",
  "element": "Interface",
  "moment": "Clic bouton",
  "loops": false,
  "current_description_fr": "Clic de menu sobre."
 },
 {
  "id": "SND-038",
  "category": "UI",
  "element": "Interface",
  "moment": "Survol",
  "loops": false,
  "current_description_fr": "Survol d'un bouton, presque inaudible."
 },
 {
  "id": "SND-040",
  "category": "UI",
  "element": "Interface",
  "moment": "Sort impossible",
  "loops": false,
  "current_description_fr": "Le sort ne peut pas être lancé (recharge, pas assez d'âmes)."
 },
 {
  "id": "SND-041",
  "category": "UI",
  "element": "Âmes",
  "moment": "Gain d'une âme",
  "loops": false,
  "current_description_fr": "Une âme est gagnée (Deathbolt, Splinters)."
 },
 {
  "id": "SND-043",
  "category": "UI",
  "element": "Menu pause",
  "moment": "Clic sur un bouton",
  "loops": false,
  "current_description_fr": "Un bouton du menu pause est cliqué."
 }
]

Return {"sounds": [{"id": "SND-000", "description_fr": "one French sentence: what the player must feel", "prompt": "English prompt", "duration": 1.0, "influence": 0.4, "variants": 1}]} with one entry per sound.

# Revise
Your previous version:
{
 "sounds": [
  {
   "id": "SND-002",
   "description_fr": "Le projectile d'os file dans un souffle grave et continu qui reste sec et proche, jamais sifflant.",
   "prompt": "Dry bone projectile in flight: a low, rough hum of air rushing past a dense cracked bone shard, with a faint cold smoke hiss trailing behind. Steady, close and dry, short tail, no reverb. Seamless loop. No music, no voice.",
   "duration": 2.0,
   "influence": 0.4,
   "variants": 1
  },
  {
   "id": "SND-004",
   "description_fr": "Pendant deux secondes, une longue lance d'os se forme dans la fumée froide et les craquements, puis se verrouille dans un clic sec.",
   "prompt": "A long bone spear forming out of cold smoke and grinding bone: a dark dry scrape and low rumble build over two seconds, ending in a hollow click as the shaft locks into place. Close and dry, short tail. No music, no voice.",
   "duration": 2.0,
   "influence": 0.4,
   "variants": 2
  },
  {
   "id": "SND-006",
   "description_fr": "Une gerbe brève d'éclats de pierre taillée et de fragments de tombe part en cône, avec un claquement sec au départ.",
   "prompt": "A short cone burst of cut stone and tombstone fragments flying outward: a dry grinding crack, gravel spraying with a low thump at the start and a rattling spread of chips. Dry, close, brief tail. No music, no voice.",
   "duration": 1.0,
   "influence": 0.4,
   "variants": 3
  },
  {
   "id": "SND-007",
   "description_fr": "Plusieurs éclats de pierre et d'os frappent corps et armures coup après coup, avec un bruit lourd et mat.",
   "prompt": "Several stone and bone shards hitting bodies and armour in quick succession: dull punctures, a crunch of cracking stone, chips clattering to the ground. Heavy and grounded, short tail, no reverb. No music, no voice.",
   "duration": 1.0,
   "influence": 0.4,
   "variants": 3
  },
  {
   "id": "SND-009",
   "description_fr": "Un coup d'os sec suivi d'un souffle froid et bref signale que la prochaine dépense est gratuite.",
   "prompt": "A single dry bone knock followed by a low cold breath of smoke, short and heavy, signalling a charged state. Close and dry, very short tail. No music, no voice.",
   "duration": 0.6,
   "influence": 0.4,
   "variants": 1
  },
  {
   "id": "SND-010",
   "description_fr": "L'énergie sombre est aspirée vers le héros pendant deux secondes, dans un grondement de vide et des craquements d'os.",
   "prompt": "Dark energy being drawn inward around a figure: a low sucking rush of air and a deep rumbling vacuum swell that builds over two seconds, with dry crackle and bone creaking under pressure. Close and dry. No music, no voice.",
   "duration": 2.0,
   "influence": 0.4,
   "variants": 2
  },
  {
   "id": "SND-011",
   "description_fr": "Un anneau de force nécrotique explose vers l'extérieur dans un boom grave, de la cendre et du gravier projetés.",
   "prompt": "A ring of necrotic force bursting outward: a heavy low boom with a dry shockwave rumble, gravel and ash scattering, a short cold rush of air. Weighty, grounded, short tail. No music, no voice.",
   "duration": 1.2,
   "influence": 0.4,
   "variants": 3
  },
  {
   "id": "SND-016",
   "description_fr": "Pendant deux secondes, la morsure dévore le cadavre et la vie s'écoule lentement vers le héros dans un bruit humide.",
   "prompt": "Wet flesh being bitten and torn at a corpse for two seconds: soft repeated bites, moist tearing, a slow sickening drip, with a low breathy hum underneath. Close and wet, dry tail. No music, no voice.",
   "duration": 2.0,
   "influence": 0.4,
   "variants": 2
  },
  {
   "id": "SND-017",
   "description_fr": "Une vague froide et basse, avec un battement humide discret, se répand sur l'armée quand le buff de dix secondes s'active.",
   "prompt": "A short cold surge of breath spreading outward: a soft low pulse with a faint wet throb and a dry ash whisper fading at the end. Soft, close, short tail. No music, no voice.",
   "duration": 1.5,
   "influence": 0.4,
   "variants": 1
  },
  {
   "id": "SND-018",
   "description_fr": "Une gueule de griffes se referme sur un soldat dans un claquement humide, os brisé et déchirure courte.",
   "prompt": "A fanged jaw snapping shut on a soldier: a sharp wet bite crunch with a short tearing rip, bone cracking, then a damp sudden silence. Dry, close, very short tail. No music, no voice.",
   "duration": 0.8,
   "influence": 0.4,
   "variants": 3
  },
  {
   "id": "SND-019",
   "description_fr": "Le héros aspire la force du soldat dévoré : une déglutition froide suivie d'une onde basse qui s'éteint.",
   "prompt": "A cold swallow and a surge of breath drawn back into the body: a wet gulp, a dry inhale, then a low cold pulse fading out. Close, short tail. No music, no voice.",
   "duration": 1.0,
   "influence": 0.4,
   "variants": 2
  },
  {
   "id": "SND-022",
   "description_fr": "Un coup de tambour de guerre suivi d'un grondement de chaînes qui monte en frénésie agressive et se maintient en bourdonnement bas.",
   "prompt": "A heavy war drum hit followed by a rising rumble and rattling chains, building into a violent surge that swells and then holds as a low aggressive hum. Weighty, grounded, tail under one second. No music, no voice.",
   "duration": 2.5,
   "influence": 0.4,
   "variants": 2
  },
  {
   "id": "SND-024",
   "description_fr": "Un micro-craquement humide et sec, très court et discret, à chaque seconde de malédiction.",
   "prompt": "A tiny wet crackle and dry click, like a bead of cold fluid popping under the surface, very short and discreet. Close and dry, no tail. No music, no voice.",
   "duration": 0.4,
   "influence": 0.4,
   "variants": 3
  },
  {
   "id": "SND-025",
   "description_fr": "Un grondement souterrain monte du sol, la terre craque sous la pression et un souffle froid explose en un boom grave.",
   "prompt": "A deep subterranean rumble rising from the ground, earth groaning and cracking under pressure, a cold gust of air surging up and a low hollow boom at the peak. Heavy, close, short tail. No music, no voice.",
   "duration": 2.0,
   "influence": 0.4,
   "variants": 2
  },
  {
   "id": "SND-026",
   "description_fr": "Un bourdon souterrain bas, avec vent froid et craquements de pierre sous tension, tourne en fond tant que le buff est actif.",
   "prompt": "A low subterranean drone with a cold gusting wind and faint crackle of stone under strain, steady and heavy with no rhythm. Seamless loop. No music, no voice.",
   "duration": 3.0,
   "influence": 0.3,
   "variants": 1
  },
  {
   "id": "SND-027",
   "description_fr": "Le grondement s'enfonce et s'éteint, la pierre se tasse et l'air froid se relâche dans un long souffle.",
   "prompt": "A deep rumble sinking and fading away, earth settling with a dry stone shift, the cold air releasing in a soft long breath. Heavy, trailing off to silence. No music, no voice.",
   "duration": 1.5,
   "influence": 0.4,
   "variants": 1
  },
  {
   "id": "SND-028",
   "description_fr": "Un coup lourd s'abat sur l'armure et le cuir du héros, avec un bref cliquetis de chaînes.",
   "prompt": "A heavy blow landing on armour and leather: a dull thud with a short chain rattle and a cloth snap, grounded and brief. Close and dry, short tail. No music, no voice.",
   "duration": 0.6,
   "influence": 0.4,
   "variants": 3
  },
  {
   "id": "SND-029",
   "description_fr": "Le héros s'écroule lourdement sur la pierre, armure et chaînes cliquetant avant un dernier affaissement.",
   "prompt": "A body collapsing heavily onto stone: armour and chains clattering, a dull thud of weight hitting the ground, then a faint loose chain settle. Close, grounded, brief tail. No music, no voice.",
   "duration": 1.5,
   "influence": 0.4,
   "variants": 2
  },
  {
   "id": "SND-030",
   "description_fr": "Des bottes lourdes se posent au sol après un saut, un choc de cuir et de gravier sec.",
   "prompt": "Heavy boots landing on hard ground after a jump: a deep leather and gravel thud with a short dust scatter and a small chain jingle. Grounded, close, dry. No music, no voice.",
   "duration": 0.6,
   "influence": 0.4,
   "variants": 3
  },
  {
   "id": "SND-031",
   "description_fr": "Un pas de botte en cuir sur la terre battue, souple et court, avec un léger crissement de gravier.",
   "prompt": "A single leather boot step on packed earth or stone: soft leather flex, a small gravel crunch, dry and close. Very short tail. No music, no voice.",
   "duration": 0.4,
   "influence": 0.4,
   "variants": 3
  },
  {
   "id": "SND-034",
   "description_fr": "Un souffle de fumée froide est coupé net, dans un bref râle sourd qui s'éteint sans éclat.",
   "prompt": "A cold breath of smoke suddenly cut off: a short dull exhale and a soft fizzle dying out, unremarkable. Close, dry, very short tail. No music, no voice.",
   "duration": 0.5,
   "influence": 0.4,
   "variants": 1
  },
  {
   "id": "SND-035",
   "description_fr": "Le mannequin d'entraînement reçoit un coup mat de bois et de toile, avec un léger cliquetis d'os à l'intérieur.",
   "prompt": "A training dummy struck: a dull wooden thunk with sackcloth giving and a faint hollow bone rattle inside, short and muffled. Close and dry, no reverb. No music, no voice.",
   "duration": 0.6,
   "influence": 0.4,
   "variants": 3
  },
  {
   "id": "SND-036",
   "description_fr": "Le mannequin se brise en éclats de bois et d'os qui s'effondrent, puis un bref silence avant sa réapparition.",
   "prompt": "A training dummy breaking apart: splintering wood cracking, sackcloth tearing, bones clattering to the ground, then a brief silence. Heavy, grounded, short tail. No music, no voice.",
   "duration": 1.5,
   "influence": 0.4,
   "variants": 2
  },
  {
   "id": "SND-037",
   "description_fr": "Un clic de bouton sobre et sec, à peine plus qu'un tic de bois.",
   "prompt": "A sober dry click of a wooden button pressed: a single short tick with a faint leather creak, understated and close. No tail. No music, no voice.",
   "duration": 0.2,
   "influence": 0.5,
   "variants": 1
  },
  {
   "id": "SND-038",
   "description_fr": "Un survol de bouton presque inaudible, un tapotement de bois très doux.",
   "prompt": "A barely audible soft wood tap of a cursor passing over a button: a very quiet low tick, almost silent. Very short, no tail. No music, no voice.",
   "duration": 0.2,
   "influence": 0.5,
   "variants": 1
  },
  {
   "id": "SND-040",
   "description_fr": "Un refus bref et sourd, un choc d'os sur bois qui signale que le sort ne peut pas partir.",
   "prompt": "A dull rejection knock: a short flat bone-on-wood thud with a dry low rattle, clearly negative and brief. Close and dry, no tail. No music, no voice.",
   "duration": 0.3,
   "influence": 0.5,
   "variants": 2
  },
  {
   "id": "SND-041",
   "description_fr": "Une petite âme est recueillie : un souffle froid aspiré vers l'intérieur et un minuscule clic d'os.",
   "prompt": "A small cold soul fragment being taken: a brief soft breath drawn inward with a dry tiny bone click and a low fading hum. Close, quick, short tail. No music, no voice.",
   "duration": 0.5,
   "influence": 0.4,
   "variants": 2
  },
  {
   "id": "SND-043",
   "description_fr": "Un clic de bouton du menu pause, un peu plus lourd que le clic de menu, sobre et sec.",
   "prompt": "A heavier sober menu click: a dry wooden tap with a short low thud beneath it, understated and close. No tail. No music, no voice.",
   "duration": 0.3,
   "influence": 0.5,
   "variants": 1
  }
 ]
}

Fix every problem below and change nothing else:
- Rule: SND-007: Splinters are shards of cut tombstone (canon), not bone
- Rule: SND-024: duration 0.4 is outside ElevenLabs' 0.5-30 s
- Rule: SND-031: duration 0.4 is outside ElevenLabs' 0.5-30 s
- Rule: SND-037: duration 0.2 is outside ElevenLabs' 0.5-30 s
- Rule: SND-038: duration 0.2 is outside ElevenLabs' 0.5-30 s
- Rule: SND-040: duration 0.3 is outside ElevenLabs' 0.5-30 s
- Rule: SND-043: duration 0.3 is outside ElevenLabs' 0.5-30 s
