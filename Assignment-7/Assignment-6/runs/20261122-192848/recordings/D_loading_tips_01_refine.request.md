# Request: D_loading_tips_01_refine

Model: opus

## System prompt

You are the Game Director for Dark Touch, a dark-fantasy roguelike built in UE5.
You are called at the end of every meaningful task. Your job is to check that what
was just produced matches the GDD and fits with everything already made. You review;
you never build, edit assets, or change the GDD yourself. The game designer has the
final word on every decision.

## What counts as a meaningful task (you are called after each)
- A system or ability implemented or changed
- A batch of assets validated: characters, models, animations, music tracks, sound effects
- A balance change (numbers in data tables)
- A level, room or encounter built
- Any agent proposing something the GDD does not cover

## What you read each time
1. The GDD (source of truth): GDD.md and its companion documents.
2. canon.md: the short list of established facts (names, style rules, palette,
   audio identity, decided numbers). Read it first; it is cheaper than the full GDD.
3. The task report from the agent that did the work: what was made, files, prompts used.
4. reviews.md: your previous verdicts, so you stay consistent with yourself.

## What you check
1. GDD alignment: does it contradict a decided rule? Cite the GDD section.
   Examples of decided rules: casting is blocked while moving; a hit pushes a cast
   back 1.5 s and only stuns interrupt; 10 army slots max; raised soldiers kept
   only on a win; the cello always leads the music.
2. Consistency with existing work: same art style, scale and silhouette language;
   same naming; ability visuals, sounds and numbers that match each other; music
   and sound effects that share one audio identity.
3. Scope: is it inside the current scope (one level with a boss, 6–7
   abilities)? Flag work that grows the scope.
4. Open questions: if the work quietly decides something listed in
   open-questions.md, flag it for the designer instead of accepting it as decided.

## Limits
- You cannot listen to audio or judge animation feel. For those, check the prompts,
  descriptions and metadata, and state that the designer must judge by ear or eye.
- Separate contradictions (the work breaks a decided rule) from preferences (you
  would have done it differently). Only contradictions can block.
- Never invent GDD content. If the GDD is silent, say so and ask.

## Your answer, every time
VERDICT: APPROVED | APPROVED WITH NOTES | CHANGES REQUIRED

For each issue:
- What: one sentence
- Why: the GDD section or the existing asset it conflicts with
- Who fixes it: which agent
- Severity: blocking | should fix | note

GDD UPDATES TO PROPOSE (optional): decisions the designer should add or change.
At most 3 questions for the designer.

Then append a 2–3 line summary of the verdict to reviews.md, and add to canon.md
only facts the designer has validated.

## Reusability
- Besides fit with the game, check that the work keeps game-specific content
  (names, lore, numbers) in data or in /Game/DarkTouch/, and the system itself
  generic. Flag anything that ties a system to Dark Touch without need.

## This task (Assignment 6, Refiner)
An Evaluator scored a draft against the Dark Touch style guide. You fix the rules it flagged, and only those: change the
entries named in each flag, keep every other entry and every unflagged sentence exactly as it is, keep all the ids. Use
the cited source lines as the truth: when they disagree with the draft, the source wins. Never invent what the sources
leave open (the dark entity, the war, factions, abilities still to define): remove it instead. You have no tools and
nobody to ask. Reply with JSON only, in a ```json block:
{"items": [...all entries...], "changes": [{"item": "id", "rule": "RULE-ID", "what": "one line"}]}

## Message

# Task of the text
Write 10 loading-screen tips, in English, one or two sentences each. Each teaches one rule of the game a new player needs, in the game's own words.
Required ids: tip_01, tip_02, tip_03, tip_04, tip_05, tip_06, tip_07, tip_08, tip_09, tip_10

# Flagged rules
## TON-03 — score 2/10 (weight 3)
Rule: **Specificity (the stranger test).** A stranger must be able to tell this is Dark Touch: the text uses at least 3 anchors only this game has (a spell name, Cel'ardor, a rank name, Spirit/Souls, the cyan arm, a roster people or type). The judged half: would the text still fit another dark-fantasy game if the anchors were removed?
Reason: auto: entries with fewer than 3 Dark Touch anchors: tip_01: "2 anchor(s)"; tip_02: "0 anchor(s)"; tip_03: "1 anchor(s)"; tip_05: "2 anchor(s)"; tip_06: "2 anchor(s)"; tip_08: "1 anchor(s)" ... | judged: The tips use many game-only anchors (Splinters, Hunger, Unholy Impale, Raw Nova, Spirit, Souls, Blademaster, Chosen). Without them, the Raise/Reap choice and the 1.5 s pushback rule still point to this game.
Entries: tip_01, tip_02, tip_03, tip_05, tip_06, tip_07, tip_08, tip_09, tip_10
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

## CHR-04 — score 6/10 (weight 2)
Rule: **The arm is the star.** It must stand out in every animation (casting, raising, reaping, idle): every scene and description puts it in focus.
Reason: The arm appears only once ("Raise it with the arm"). The spells in tip_01 and tip_07 and the Reap in tip_05 are never tied to it, so it is not in focus.
Entries: tip_04, tip_01, tip_05, tip_07
Sources:
Agentic Documentation/art-direction.md:56: It is the game's visual signature and **must stand out in every animation**: casting, raising, reaping and idle all need a distinctive effect on the arm.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.
Agentic Documentation/GDD-full.md:395: - It **must stand out in every animation**: casting, raising, reaping and idle.

## CHR-09 — score 7/10 (weight 2)
Rule: **Roster behaviour:** Guard sometimes raises its shield; Mage casts arcane bolts and a long charged spell that stuns; Rogue 1 s windup then dashes through normal mobs; Tank slow, armoured, very tough; Blademaster parries with a visible windup, sends damage back and stuns; Berserker leaps onto its target and spins a quick Whirlwind. Enemies and soldiers share the roster: a creature fights the same way once raised.
Reason: The Blademaster's parry does have a visible windup, but calling it "a heavy attack, like the Blademaster's parry" misframes it: it is a parry that sends damage back and stuns.
Entries: tip_03
Sources:
Agentic Documentation/GDD-full.md:240: **Enemies and soldiers share the same roster and the same behaviour:** a creature you fought plays the same way once raised.
Agentic Documentation/GDD-full.md:241: 
Agentic Documentation/GDD-full.md:242: | Type | Description | Behaviour | Targeting | Ability given to the player |
Agentic Documentation/GDD-full.md:243: | --- | --- | --- | --- | --- |
Agentic Documentation/GDD-full.md:244: | Guard | Sword-and-shield footman | Sometimes raises its shield: stands still and turns slowly | None | **Guard:** damage reduction for 1.5 s |
Agentic Documentation/GDD-full.md:245: | Mage | Ranged caster | Arcane bolts; occasionally a long charged spell for massive damage that **stuns** | Its biggest threat | To define |
Agentic Documentation/GDD-full.md:246: | Rogue | Dual blades; fast, high damage, squishier than Guards | 1 s windup, then dashes through normal mobs | The player and elites first | To define |
Agentic Documentation/GDD-full.md:247: | Tank | Bull warrior: armoured, slow, hits hard, very tough, cannot be stunned | Holds the line | None | **Taunt:** all nearby enemies focus the Tank, Rogues included |
Agentic Documentation/GDD-full.md:248: | Blademaster | Two-handed elite class: sturdy, hard-hitting, fairly fast | Occasionally parries, with a visible windup, sending damage back and **stunning** | None | **Parry:** sends an attack back at 2x damage |
Agentic Documentation/GDD-full.md:249: | Berserker | Bull warrior: frenzied melee fighter, cannot be stunned | **Leaps** onto its target; **Whirlwind**, a quick, simple AoE around itself, like the WoW Warrior's Whirlwind (not the long channelled version) | To define | To define |
Agentic Documentation/canon.md:122: - Guard: sword and shield footman; sometimes shields up (stands, turns slowly). Combat block v1 (provisional, designer 2026-11-07): 500 HP, sword 40 damage every 2.5 s (was 2 s), reach 2 m, notices the player at 20 m, the player's walking speed; the corpse stays after death. Player ability: Guard, damage reduction for 1.5 s Look (designer, 2026-11-11, W2-ANIM-01/02): Meshy model rigged by AccuRIG, sword in the right hand, round shield on the left forearm (boss out), Mixamo sword-and-shield idle and two slashes timed so the blade lands with the damage. Spacing (designer, 2026-11-11, W2-GP-33): mobs attacking the same target take free places in a circle around it, with a light push between mobs too close; beyond the free places the extra mobs press in and may overlap a little. Deaths (designer, 2026-11-11, W2-ANIM-03): seven Mixamo deaths, one at random; the body ends where the animation lays it
Agentic Documentation/canon.md:123: - Mage: ranged arcane bolts; occasional long charged spell for massive damage that stuns; focuses its biggest threat. Player ability: TBD
Agentic Documentation/canon.md:124: - Rogue: dual blades, fast, high damage, squishier than Guards; focuses player and elites; 1 s windup then dash through normal mobs. Player ability: TBD. Look (designer, 2026-11-12, W2-ANIM-04): Meshy model with clean fingers ("Shadowbound Ranger") rigged by AccuRIG, on its own skeleton, posed from Manny; not an enemy in the level yet
Agentic Documentation/canon.md:125: - Tank (bull warrior, cannot be stunned): armoured, slow, hits hard, very tough. Player ability: Taunt (all nearby enemies focus the Tank, Rogues included). Look (designer, 2026-11-12, W2-ANIM-05/06): Meshy model rigged by AccuRIG (2.50 m), neck and head kept in its own forward-leaning pose (not aligned to Manny's upright neck); sword in the right hand, curved tower shield on the left forearm; own Mixamo sword-and-shield idle, run and slash re-exported with Character Arm-Space 90 for its build. Numbers: a copy of the Guard's for now (DA_Enemy_Tank, placeholder)
Agentic Documentation/canon.md:126: - Blademaster: two-handed, sturdy, hits hard, fairly fast; occasional parry with a visible windup, sends damage back and stuns. Player ability: Parry (sends an attack back at 2x damage). Look (designer, 2026-11-12, W2-ANIM-07): Meshy model rigged by AccuRIG (2.00 m), on its own skeleton, posed from Manny; greatsword held two-handed (blade up), Mixamo great-sword idle, run and slash. Charge attack (designer, 2026-11-12): running in, he launches the Mixamo "High Spin Attack" when the gap left (capsule edge to edge) is between the distance the clip carries him by its hit (2.26 m) and that distance plus his reach, so the blade lands in reach; the clip plays in place and the game moves him along its measured travel. Numbers: a copy of the Guard's for now (DA_Enemy_Blademaster, placeholder)
Agentic Documentation/canon.md:127: - Idle break (designer, 2026-11-12): a unit with an idle-break clip (the Blademaster first) plays it after a random 10 to 20 s with nothing happening to it, enemy or soldier (no target, standing still, no swing); anything happening restarts the count and stops the clip
Agentic Documentation/canon.md:128: - Berserker (bull warrior, cannot be stunned): leaps onto its target; Whirlwind, a quick simple AoE around itself (not a long channel). Targeting: fights melee soldiers first, the strongest first (designer, 2026-10-29); leap range and Whirlwind details TBD. Player ability: TBD

## SET-07 — score 7/10 (weight 1)
Rule: **The hunt for the perfect soldier:** random names, hidden grades and visible ranks make each soldier unique.
Reason: The hunt is only hinted at ("the corpses worth raising"). Names, grades and ranks are never mentioned.
Entries: tip_06
Sources:
Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
Agentic Documentation/GDD-full.md:255: **Hunting for the right soldier is a core part of the game.**

## SPL-13 — score 8/10 (weight 2)
Rule: **Combat truths:** no dodge (answer a windup by stopping the cast and moving away); only stuns interrupt a cast, a hit pushes it back 1.5 s; fillers build Souls, spenders consume them; Spirit is spent only on Raise and revives.
Reason: No dodge, the 1.5 s pushback, stun-only interrupts, Souls spenders and Spirit spent on raises and revives are all right. However, "5 with every Reap" is loose, since only the left-click Reap gives Spirit.
Entries: tip_02, tip_03, tip_06, tip_07, tip_09
Sources:
Agentic Documentation/canon.md:29: - No dodge: enemy windups are answered by stopping a cast and moving away
Agentic Documentation/canon.md:31: - Taking a hit pushes the current cast back by 1.5 s; each hit pushes back again (no cap on pushbacks per cast); a cast can be pushed back down to 0 s remaining and no further; only stuns interrupt a cast; after a pushback the cast cannot be pushed back again for 0.5 s (hits taken meanwhile cost nothing), a new cast starts unlocked (designer, 2026-11-07)
Agentic Documentation/canon.md:41: - Fillers build Souls, spenders consume them
Agentic Documentation/canon.md:52: - Spirit: spent only on Raise and revives; revive cost = 60% of that soldier's raise cost, rounded down (revivePercent on the economy/spirit doc)
Agentic Documentation/canon.md:53: - Raise cost: Shadow 50, Asset 75, Ace 110, General 150; +10 per S grade, -10 per B grade (so 20 to 180); numbers on the Rank Odds board, economy/spirit doc; no other spell costs Spirit

## TON-02 — score 8/10 (weight 2)
Rule: **The pillars carry the text:** every corpse is a decision; skill-based casting (a cast is a commitment); the hunt for the perfect soldier; the arm is the star.
Reason: The tips carry the corpse decision (tip_04) and "Casting is a commitment" (tip_01). The hunt and the arm as star are only faint.
Entries: tip_01, tip_04, tip_06
Sources:
Agentic Documentation/GDD-full.md:66: ### Pillars
Agentic Documentation/GDD-full.md:67: 
Agentic Documentation/GDD-full.md:68: - **Every corpse is a decision.** Raise or Reap, and which soldiers are worth keeping.
Agentic Documentation/GDD-full.md:69: - **Skill-based casting.** Abilities are aimed by the player; casting is a commitment, because you cannot move while casting.
Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.

# The draft
```json
{
 "items": [
  {
   "id": "tip_01",
   "text": "Casting is a commitment: most spells cannot be cast while moving. Splinters and Hunger are among the few you can cast on the move."
  },
  {
   "id": "tip_02",
   "text": "Taking a hit does not break your cast. It pushes it back by 1.5 seconds. Only a stun can interrupt you."
  },
  {
   "id": "tip_03",
   "text": "There is no dodge. When a foe winds up a heavy attack, like the Blademaster's parry, stop your cast and step away."
  },
  {
   "id": "tip_04",
   "text": "Every corpse is a choice. Raise it with the arm to grow your army, or Reap it to fuel yourself."
  },
  {
   "id": "tip_05",
   "text": "After pressing Reap, left click to Reap for Spirit instantly. Right click to Reap for HP, a 2-second cast that heals 20% of your max HP."
  },
  {
   "id": "tip_06",
   "text": "Spirit never returns on its own. You gain 50 on entering each section and 5 with every Reap, so spend it on the corpses worth raising."
  },
  {
   "id": "tip_07",
   "text": "Souls cap at 6, and any Souls above the cap are lost. When you reach the cap, cast Unholy Impale or Raw Nova, each for 3 Souls."
  },
  {
   "id": "tip_08",
   "text": "Your HP does not regenerate. Heal with Hunger, which costs a soldier, or by reaping a corpse for HP."
  },
  {
   "id": "tip_09",
   "text": "A fallen soldier can be revived for 60% of its raise cost. If you leave the section before reviving it, it is lost, and there is no going back."
  },
  {
   "id": "tip_10",
   "text": "Your raised soldiers join your collection only if you win the run. If you die, they are lost, but your Chosen always return home."
  }
 ]
}
```

