# Request: S_seed_control_02_refine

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
Two tooltips, one bestiary entry and one loading-screen tip, in English.
Required ids: tooltip_nova, tooltip_bolt, beast_guard, tip_shop

# Flagged rules
## SET-05 — score 2/10 (weight 2)
Rule: **No currency, no shop, no armour drops.** Gold exists as a colour and a metal, never as money. The only gear is talismans (found in hidden chests or dropped by foes; 2 equipped; each boosts one spell).
Reason: currency or armour gear, which the game has none of: tip_shop: "coin"; tip_shop: "shop"
Entries: tip_shop
Sources:
Agentic Documentation/canon.md:59: - No currency: no gold, no shop
Agentic Documentation/canon.md:162: - Talismans only, no armour: found in hidden chests or dropped by foes
Agentic Documentation/canon.md:163: - Talisman target: 2–3 new talismans unlocked per completed run (drop rate set once fight sizes are known)
Agentic Documentation/canon.md:164: - Equip 2 before a run; each boosts the stats of one specific spell
Agentic Documentation/GDD-full.md:360: - The **only gear**: no armour.
Agentic Documentation/GDD-full.md:361: - Found in **hidden chests** or **dropped by foes**.
Agentic Documentation/GDD-full.md:362: - **2 equipped** before a run, at the base. Each boosts the stats of **one specific spell**.

## CHR-04 — score 8/10 (weight 2)
Rule: **The arm is the star.** It must stand out in every animation (casting, raising, reaping, idle): every scene and description puts it in focus.
Reason: The arm leads tooltip_nova, tooltip_bolt and the Raise line of beast_guard. Weak spot: tip_shop ends on "Raise the rest on the battlefield with Spirit" without the arm.
Entries: tooltip_nova, tooltip_bolt, beast_guard, tip_shop
Sources:
Agentic Documentation/art-direction.md:56: It is the game's visual signature and **must stand out in every animation**: casting, raising, reaping and idle all need a distinctive effect on the arm.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.
Agentic Documentation/GDD-full.md:395: - It **must stand out in every animation**: casting, raising, reaping and idle.

## NAM-02 — score 8/10 (weight 2)
Rule: **Grades** are hidden, one per stat: Vitality, Attack, Speed; S = 1.25x, A = 1x, B = 0.75x. In the French widget: Vitalité / Attaque / Vitesse.
Reason: "Hidden grades" is correct but vague: the stats Vitality, Attack and Speed are not named.
Entries: beast_guard
Sources:
Agentic Documentation/canon.md:140: - Hidden grades rolled at random, one per stat: Vitality (max HP), Attack (damage), Speed (cast speed for ranged, movement speed for melee)
Agentic Documentation/canon.md:141: - Grades: S = 1.25x, A = 1x, B = 0.75x
Agentic Documentation/canon.md:157: - Aiming at a corpse opens a world widget above it: name, rank, grade of each stat; gold outline for elites. First version (2026-11-11): name, rank in the rank's colour, Vitalité / Attaque / Vitesse grades (S gold, A plain, B dim) and the Raise price for the player; names drawn from DT_MobNames, grades from DA_StatGrades_Tier1 (tier 1 odds); a raised soldier gets base x grade x rank

# The draft
```json
{
 "items": [
  {
   "id": "tooltip_nova",
   "text": "Raw Nova (2 s cast, costs 3 Souls): your spectral arm marks a circle on the ground that follows your aim. Its thick cyan-turquoise outline is filled with dark-magic runes, and when the cast completes it strikes every enemy inside. You cannot move while casting, so the cast is a commitment: a hit pushes it back 1.5 s, and only a stun breaks it."
  },
  {
   "id": "tooltip_bolt",
   "text": "Deathbolt (1.5 s cast): the clawed hand of your cyan arm hurls a bolt toward the crosshair. A hit gives 1 Soul to fuel your spenders; a miss gives none. There is no dodge: when an enemy winds up, stop the cast and move away."
  },
  {
   "id": "beast_guard",
   "text": "Guard: a sword-and-shield footman, sword in the right hand and round shield on the left forearm, with a burnt orange tabard over warm steel armour. Sometimes he raises his shield and turns slowly. When a Guard falls, his corpse is a decision: Raise him with the arm into a soldier, or Reap him for power. Each Guard has a random name, a visible rank (Shadow, Asset, Ace or General) and hidden grades, so a General is worth the Spirit his raise costs. In a golden army slot, he gives you Guard: damage reduction for 1.5 s.",
   "example_name": "Godric"
  },
  {
   "id": "tip_shop",
   "text": "In Cel'ardor, gold is only a colour and a metal. There is no coin, no shop and no armour. Before each run, equip 2 talismans at the base. Talismans are found in hidden chests or dropped by foes, and each one boosts one specific spell. Then fill your army: bring up to 3 Chosen from the collection, and Raise the rest on the battlefield with Spirit."
  }
 ]
}
```

