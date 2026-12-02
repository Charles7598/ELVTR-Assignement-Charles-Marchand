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
Reason: auto: entries with fewer than 3 Dark Touch anchors: tip_01: "2 anchor(s)"; tip_03: "0 anchor(s)"; tip_04: "0 anchor(s)"; tip_06: "2 anchor(s)"; tip_07: "2 anchor(s)"; tip_08: "2 anchor(s)" ... | judged: There are many anchors: Raise, Reap, Rot, Splinters, Unholy Impale, Raw Nova, Souls, Spirit and Chosen. Weak spot: with the names removed, tip_03 and tip_04 would read as generic WoW-style casting tips.
Entries: tip_01, tip_02, tip_03, tip_04, tip_05, tip_06, tip_07, tip_08, tip_09, tip_10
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

## TON-02 — score 6/10 (weight 2)
Rule: **The pillars carry the text:** every corpse is a decision; skill-based casting (a cast is a commitment); the hunt for the perfect soldier; the arm is the star.
Reason: The text carries the corpse decision (tip_01), casting as a commitment (tip_03, tip_04) and the grade hunt (tip_08), but never mentions the arm. tip_02's "You cannot cast while moving. Only Splinters, Grasp, Frenzy, Hunger and Rot" misstates the rule: all instants, Swap included, can be cast on the move.
Entries: tip_01, tip_02, tip_03, tip_08
Sources:
Agentic Documentation/GDD-full.md:66: ### Pillars
Agentic Documentation/GDD-full.md:67: 
Agentic Documentation/GDD-full.md:68: - **Every corpse is a decision.** Raise or Reap, and which soldiers are worth keeping.
Agentic Documentation/GDD-full.md:69: - **Skill-based casting.** Abilities are aimed by the player; casting is a commitment, because you cannot move while casting.
Agentic Documentation/GDD-full.md:70: - **The hunt for the perfect soldier.** Random names, hidden grades and visible ranks make each soldier unique.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.

## SET-07 — score 8/10 (weight 1)
Rule: **The hunt for the perfect soldier:** random names, hidden grades and visible ranks make each soldier unique.
Reason: tip_08's "read a soldier's grades before you raise it" supports the hunt. Weak spot: it does not say the grades are hidden, and it never mentions random names or ranks.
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
   "text": "Every corpse is a choice. Raise it to grow your army, or Reap it to fuel what comes next."
  },
  {
   "id": "tip_02",
   "text": "You cannot cast while moving. Only Splinters, Grasp, Frenzy, Hunger and Rot can be cast on the move."
  },
  {
   "id": "tip_03",
   "text": "A hit does not break your cast. It pushes the cast back by 1.5 seconds, and only a stun can interrupt it."
  },
  {
   "id": "tip_04",
   "text": "There is no dodge. When an enemy winds up a heavy blow, stop casting and step away."
  },
  {
   "id": "tip_05",
   "text": "Souls cap at 6, and any Soul above the cap is lost. When you are full, spend them on Unholy Impale or Raw Nova."
  },
  {
   "id": "tip_06",
   "text": "Spirit and HP never regenerate on their own. Entering a section grants 50 Spirit, and each Reap for Spirit grants 5."
  },
  {
   "id": "tip_07",
   "text": "After pressing Reap, left click to Reap for Spirit, which is instant. Right click to Reap for HP, a 2-second cast that heals 20% of your max HP."
  },
  {
   "id": "tip_08",
   "text": "Raise cost depends on the corpse. Each S grade adds 10 Spirit and each B grade removes 10, so read a soldier's grades before you raise it."
  },
  {
   "id": "tip_09",
   "text": "A fallen soldier can be revived for 60% of its raise cost by casting Raise on its body. If you leave the section without reviving it, it is lost for the run."
  },
  {
   "id": "tip_10",
   "text": "Win the run and every soldier you raised joins your collection. Fall, and this run's raised soldiers and captured elites are lost, but your Chosen stay with you."
  }
 ]
}
```

