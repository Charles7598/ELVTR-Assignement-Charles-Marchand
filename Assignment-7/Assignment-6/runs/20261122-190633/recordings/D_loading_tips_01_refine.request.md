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
## TON-03 — score 1/10 (weight 3)
Rule: **Specificity (the stranger test).** A stranger must be able to tell this is Dark Touch: the text uses at least 3 anchors only this game has (a spell name, Cel'ardor, a rank name, Spirit/Souls, the cyan arm, a roster people or type). The judged half: would the text still fit another dark-fantasy game if the anchors were removed?
Reason: auto: entries with fewer than 3 Dark Touch anchors: tip_01: "1 anchor(s)"; tip_02: "0 anchor(s)"; tip_03: "0 anchor(s)"; tip_04: "2 anchor(s)"; tip_05: "2 anchor(s)"; tip_07: "1 anchor(s)" ... | judged: There are many anchors (Splinters, Spirit, Souls, Reap, Raise, Hunger, Chosen), but tip_02 and tip_03 would fit any action game once those are removed.
Entries: tip_01, tip_02, tip_03, tip_04, tip_05, tip_07, tip_08, tip_09, tip_10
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
Reason: tip_08's "S grades add to the price, and B grades lower it" matches canon, but it never says the grades are hidden or that there is one per stat (Vitality/Attack/Speed).
Entries: tip_08
Sources:
Agentic Documentation/canon.md:140: - Hidden grades rolled at random, one per stat: Vitality (max HP), Attack (damage), Speed (cast speed for ranged, movement speed for melee)
Agentic Documentation/canon.md:141: - Grades: S = 1.25x, A = 1x, B = 0.75x
Agentic Documentation/canon.md:157: - Aiming at a corpse opens a world widget above it: name, rank, grade of each stat; gold outline for elites. First version (2026-11-11): name, rank in the rank's colour, Vitalité / Attaque / Vitesse grades (S gold, A plain, B dim) and the Raise price for the player; names drawn from DT_MobNames, grades from DA_StatGrades_Tier1 (tier 1 odds); a raised soldier gets base x grade x rank

## SPL-13 — score 8/10 (weight 2)
Rule: **Combat truths:** no dodge (answer a windup by stopping the cast and moving away); only stuns interrupt a cast, a hit pushes it back 1.5 s; fillers build Souls, spenders consume them; Spirit is spent only on Raise and revives.
Reason: No dodge, the 1.5 s pushback, stun-only interrupts and Spirit spent only on Raise and revives all match canon. Weak spot: tip_06 ("50 Spirit on entering each section", no regeneration), tip_07 ("cap at 6", "each spender costs 3") and tip_09 ("lost, and you cannot go back") state numbers and rules not found in the given sources.
Entries: tip_02, tip_03, tip_06, tip_07, tip_08, tip_09
Sources:
Agentic Documentation/canon.md:29: - No dodge: enemy windups are answered by stopping a cast and moving away
Agentic Documentation/canon.md:31: - Taking a hit pushes the current cast back by 1.5 s; each hit pushes back again (no cap on pushbacks per cast); a cast can be pushed back down to 0 s remaining and no further; only stuns interrupt a cast; after a pushback the cast cannot be pushed back again for 0.5 s (hits taken meanwhile cost nothing), a new cast starts unlocked (designer, 2026-11-07)
Agentic Documentation/canon.md:41: - Fillers build Souls, spenders consume them
Agentic Documentation/canon.md:52: - Spirit: spent only on Raise and revives; revive cost = 60% of that soldier's raise cost, rounded down (revivePercent on the economy/spirit doc)
Agentic Documentation/canon.md:53: - Raise cost: Shadow 50, Asset 75, Ace 110, General 150; +10 per S grade, -10 per B grade (so 20 to 180); numbers on the Rank Odds board, economy/spirit doc; no other spell costs Spirit

## TON-02 — score 8/10 (weight 2)
Rule: **The pillars carry the text:** every corpse is a decision; skill-based casting (a cast is a commitment); the hunt for the perfect soldier; the arm is the star.
Reason: Three pillars are carried: corpse decision (tip_04), casting as commitment (tip_01) and the hunt through grades and ranks (tip_08). The fourth, the arm is the star, never appears.
Entries: tip_01, tip_04, tip_08
Sources:
Agentic Documentation/GDD-full.md:66: ### Pillars
Agentic Documentation/GDD-full.md:67: 
Agentic Documentation/GDD-full.md:68: - **Every corpse is a decision.** Raise or Reap, and which soldiers are worth keeping.
Agentic Documentation/GDD-full.md:69: - **Skill-based casting.** Abilities are aimed by the player; casting is a commitment, because you cannot move while casting.
Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.

## SET-07 — score 8/10 (weight 1)
Rule: **The hunt for the perfect soldier:** random names, hidden grades and visible ranks make each soldier unique.
Reason: tip_08 ties rank and grades to a soldier's value ("Check the grades before you Raise"), but it never calls the grades hidden and never mentions random names.
Entries: tip_08
Sources:
Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
Agentic Documentation/GDD-full.md:255: **Hunting for the right soldier is a core part of the game.**

# The draft
```json
{
 "items": [
  {
   "id": "tip_01",
   "text": "Casting is a commitment: most spells cannot be cast while moving. Only a few, like Splinters, let you cast on the move."
  },
  {
   "id": "tip_02",
   "text": "A hit does not break your cast. It pushes the cast back by 1.5 seconds, and only a stun can interrupt it."
  },
  {
   "id": "tip_03",
   "text": "There is no dodge. When a foe winds up a heavy attack, stop your cast and step away."
  },
  {
   "id": "tip_04",
   "text": "Every corpse is a choice. Raise it to grow your army, or Reap it to fuel your power."
  },
  {
   "id": "tip_05",
   "text": "After pressing Reap, left click to Reap for Spirit instantly. Right click to Reap for HP: a 2-second cast that heals 20% of your max HP."
  },
  {
   "id": "tip_06",
   "text": "Neither Spirit nor HP regenerates over time. You gain 50 Spirit on entering each section, 5 more with each Reap for Spirit, and you heal with Hunger or by reaping for HP."
  },
  {
   "id": "tip_07",
   "text": "Souls cap at 6, and each spender costs 3. Spend at the cap, because Souls above 6 are lost."
  },
  {
   "id": "tip_08",
   "text": "A raised soldier's cost depends on its corpse: a higher rank costs more Spirit, S grades add to the price, and B grades lower it. Check the grades before you Raise."
  },
  {
   "id": "tip_09",
   "text": "A fallen soldier can be revived for 60% of its raise cost. If you leave the section without reviving it, it is lost, and you cannot go back."
  },
  {
   "id": "tip_10",
   "text": "Raised soldiers join your collection only if you win the run. If you fall, this run's raises are lost, but your Chosen stay in the collection."
  }
 ]
}
```

