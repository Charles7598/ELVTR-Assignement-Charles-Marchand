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
## SET-04 — score 0/10 (weight 2)
Rule: **Do not settle other open questions** either: the abilities given by Mages, Rogues and Berserkers, the variants, talismans' stats, the boss, the talent list, bull warriors' magic resistance as a combat rule.
Reason: "each boosting one spell of the cyan-turquoise arm" settles which stats talismans boost, which is still open.
Entries: tip_shop
Sources:
Agentic Documentation/open-questions.md:7: - [ ] The two variants of each ability.
Agentic Documentation/open-questions.md:17: - [ ] Player abilities granted by Mages, Rogues and Berserkers.
Agentic Documentation/open-questions.md:26: - [ ] The boss of the level: design and mechanics (idea: adds spawning mid-fight to switch between single target and AoE).
Agentic Documentation/open-questions.md:31: - [ ] Talismans: stats they boost, rarity, how many can be owned, whether found ones are kept after a death; the drop rate once fight sizes are known (target: 2–3 per completed run).
Agentic Documentation/open-questions.md:32: - [ ] The experience curve: how much experience a run gives and how much each level needs.
Agentic Documentation/open-questions.md:33: - [ ] The talent list, including talents that change how Souls are gained.
Agentic Documentation/open-questions.md:34: - [ ] What each variant does.
Agentic Documentation/open-questions.md:45: - [ ] Bull warriors cannot be stunned (decided). Beyond that, does their magic resistance become a combat rule (less damage from the player's spells, resistance to roots such as Grasp), or stay lore only?

## CHR-04 — score 7/10 (weight 2)
Rule: **The arm is the star.** It must stand out in every animation (casting, raising, reaping, idle): every scene and description puts it in focus.
Reason: The arm leads tooltip_nova and tooltip_bolt, but beast_guard describes raise and reap with no mention of the arm.
Entries: beast_guard, tooltip_nova, tooltip_bolt
Sources:
Agentic Documentation/art-direction.md:56: It is the game's visual signature and **must stand out in every animation**: casting, raising, reaping and idle all need a distinctive effect on the arm.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.
Agentic Documentation/GDD-full.md:395: - It **must stand out in every animation**: casting, raising, reaping and idle.

## NAM-02 — score 8/10 (weight 2)
Rule: **Grades** are hidden, one per stat: Vitality, Attack, Speed; S = 1.25x, A = 1x, B = 0.75x. In the French widget: Vitalité / Attaque / Vitesse.
Reason: "its grades" and "S grades" are correct but vague: the stats Vitality, Attack and Speed are never named.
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
   "text": "Raw Nova (2 s cast, 3 Souls): your dark-magic arm marks a circle on the ground that follows your aim. Its thick cyan-turquoise outline frames original dark-magic runes, and every enemy inside takes a heavy, grounded blow of necromantic force. You cannot move while casting."
  },
  {
   "id": "tooltip_bolt",
   "text": "Deathbolt (1.5 s cast): a bolt of cyan-turquoise dark magic leaves the arm's clawed hand toward your crosshair. A hit builds 1 Soul for your spenders; a miss or a wall gives none. You cannot move while casting, and each hit you take pushes the cast back 1.5 s."
  },
  {
   "id": "beast_guard",
   "text": "Guards are sword-and-shield footmen: a sword in the right hand, a round shield on the left forearm, a burnt-orange tabard over warm steel armour. Sometimes they raise their shields and turn slowly. A fallen Guard is a choice: raise it into a soldier or reap it for power. Aim at the corpse to read its name, its rank (Shadow, Asset, Ace or General) and its grades. A Guard with S grades is worth the Spirit."
  },
  {
   "id": "tip_shop",
   "text": "Cel'ardor has no gold to spend and no armour to loot. Before each run, at the base, equip 2 talismans, each boosting one spell of the cyan-turquoise arm, and bring up to 3 Chosen from your collection. More talismans wait in hidden chests or drop from foes."
  }
 ]
}
```

