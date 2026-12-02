# Request: D_loading_tips_02_refine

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
## SPL-13 — score 6/10 (weight 2)
Rule: **Combat truths:** no dodge (answer a windup by stopping the cast and moving away); only stuns interrupt a cast, a hit pushes it back 1.5 s; fillers build Souls, spenders consume them; Spirit is spent only on Raise and revives.
Reason: No dodge (tip_04), the 1.5 s pushback with only stuns interrupting (tip_03) and spenders consuming Souls (tip_05) are right. But "Reap it for Spirit to fuel your cyan arm's spells" contradicts "Spirit is spent only on Raise and revives".
Entries: tip_01, tip_03, tip_04, tip_05
Sources:
Agentic Documentation/canon.md:29: - No dodge: enemy windups are answered by stopping a cast and moving away
Agentic Documentation/canon.md:31: - Taking a hit pushes the current cast back by 1.5 s; each hit pushes back again (no cap on pushbacks per cast); a cast can be pushed back down to 0 s remaining and no further; only stuns interrupt a cast; after a pushback the cast cannot be pushed back again for 0.5 s (hits taken meanwhile cost nothing), a new cast starts unlocked (designer, 2026-11-07)
Agentic Documentation/canon.md:41: - Fillers build Souls, spenders consume them
Agentic Documentation/canon.md:52: - Spirit: spent only on Raise and revives; revive cost = 60% of that soldier's raise cost, rounded down (revivePercent on the economy/spirit doc)
Agentic Documentation/canon.md:53: - Raise cost: Shadow 50, Asset 75, Ace 110, General 150; +10 per S grade, -10 per B grade (so 20 to 180); numbers on the Rank Odds board, economy/spirit doc; no other spell costs Spirit

## CHR-04 — score 7/10 (weight 2)
Rule: **The arm is the star.** It must stand out in every animation (casting, raising, reaping, idle): every scene and description puts it in focus.
Reason: The arm is named in six tips, but often as a tacked-on epithet ("your cyan arm's spells"). It is absent from tip_02, tip_05, tip_06 and tip_08.
Entries: tip_02, tip_05, tip_06, tip_08
Sources:
Agentic Documentation/art-direction.md:56: It is the game's visual signature and **must stand out in every animation**: casting, raising, reaping and idle all need a distinctive effect on the arm.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.
Agentic Documentation/GDD-full.md:395: - It **must stand out in every animation**: casting, raising, reaping and idle.

## TON-02 — score 8/10 (weight 2)
Rule: **The pillars carry the text:** every corpse is a decision; skill-based casting (a cast is a commitment); the hunt for the perfect soldier; the arm is the star.
Reason: All four pillars are carried: corpse choice, casting commitment, the soldier hunt and the arm. But tip_02 opens with a flat "You cannot cast while moving" that misstates the commitment, which applies only to cast-time spells.
Entries: tip_01, tip_02, tip_03, tip_08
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
   "text": "Every corpse is a choice. Raise it to grow your army, or Reap it for Spirit to fuel your cyan arm's spells."
  },
  {
   "id": "tip_02",
   "text": "You cannot cast while moving. Every instant, Swap included, can be cast on the move: Splinters, Grasp, Frenzy, Hunger, Rot, Swap and the rest."
  },
  {
   "id": "tip_03",
   "text": "A hit does not break a cast from your cyan arm: it pushes the cast back by 1.5 seconds, and only a stun can interrupt it. A 2-second Reap for HP can still land under fire, and instants like Splinters have nothing to push back."
  },
  {
   "id": "tip_04",
   "text": "There is no dodge. When an enemy winds up a heavy blow, stop casting and step away, keeping your cyan arm busy with instants like Rot and Grasp as you move."
  },
  {
   "id": "tip_05",
   "text": "Souls cap at 6, and any Soul above the cap is lost. When you are full, spend them on Unholy Impale or Raw Nova."
  },
  {
   "id": "tip_06",
   "text": "Spirit and HP never regenerate on their own. Entering a section grants 50 Spirit, and each Reap for Spirit grants 5, so weigh every Raise against a Reap."
  },
  {
   "id": "tip_07",
   "text": "After pressing Reap, aim your cyan arm at the corpse: left click to Reap for Spirit, which is instant. Right click to Reap for HP, a 2-second cast that heals 20% of your max HP."
  },
  {
   "id": "tip_08",
   "text": "Every soldier has a random name, hidden grades and a visible rank. A Raise costs 10 more Spirit for each S grade and 10 less for each B grade, so its price hints at the grades you cannot see."
  },
  {
   "id": "tip_09",
   "text": "A fallen soldier can be revived for 60% of its raise cost in Spirit by casting Raise on its body with your cyan arm. If you leave the section without reviving it, it is lost for the run."
  },
  {
   "id": "tip_10",
   "text": "Win the run and every soldier your cyan arm brought back with Raise joins your collection. Fall, and this run's raised soldiers and captured elites are lost, but your Chosen stay with you."
  }
 ]
}
```

