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
Reason: "Each one boosts one specific spell" settles the talismans' stats, which are open. The 2 slots and where talismans are found are decided and do not count against it.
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

## SET-05 — score 6/10 (weight 2)
Rule: **No currency, no shop, no armour drops.** Gold exists as a colour and a metal, never as money. The only gear is talismans (found in hidden chests or dropped by foes; 2 equipped; each boosts one spell).
Reason: currency or armour gear, which the game has none of: tip_shop: "merchant"
Entries: tip_shop
Sources:
Agentic Documentation/canon.md:59: - No currency: no gold, no shop
Agentic Documentation/canon.md:162: - Talismans only, no armour: found in hidden chests or dropped by foes
Agentic Documentation/canon.md:163: - Talisman target: 2–3 new talismans unlocked per completed run (drop rate set once fight sizes are known)
Agentic Documentation/canon.md:164: - Equip 2 before a run; each boosts the stats of one specific spell
Agentic Documentation/GDD-full.md:360: - The **only gear**: no armour.
Agentic Documentation/GDD-full.md:361: - Found in **hidden chests** or **dropped by foes**.
Agentic Documentation/GDD-full.md:362: - **2 equipped** before a run, at the base. Each boosts the stats of **one specific spell**.

## TON-03 — score 8/10 (weight 3)
Rule: **Specificity (the stranger test).** A stranger must be able to tell this is Dark Touch: the text uses at least 3 anchors only this game has (a spell name, Cel'ardor, a rank name, Spirit/Souls, the cyan arm, a roster people or type). The judged half: would the text still fit another dark-fantasy game if the anchors were removed?
Reason: auto: entries with fewer than 3 Dark Touch anchors: tip_shop: "2 anchor(s)" | judged: Many anchors appear (Raw Nova, Deathbolt, Souls, Spirit, Cel'ardor, Shadow/General, Guard, the cyan arm). tip_shop's gear framing is the most generic part.
Entries: tip_shop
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

## CHR-04 — score 8/10 (weight 2)
Rule: **The arm is the star.** It must stand out in every animation (casting, raising, reaping, idle): every scene and description puts it in focus.
Reason: The arm leads tooltip_nova, tooltip_bolt and tip_shop. In beast_guard, "Raise it into a soldier for Spirit, or Reap it for power" leaves the arm out of the Raise/Reap moment.
Entries: beast_guard
Sources:
Agentic Documentation/art-direction.md:56: It is the game's visual signature and **must stand out in every animation**: casting, raising, reaping and idle all need a distinctive effect on the arm.
Agentic Documentation/GDD-full.md:71: - **The arm is the star.** The cursed arm is the visual and audio signature of the game.
Agentic Documentation/GDD-full.md:395: - It **must stand out in every animation**: casting, raising, reaping and idle.

## PAL-07 — score 8/10 (weight 2)
Rule: **Where the rank shows:** on a living enemy only on its health bar (modern WoW retail nameplate), **no effect on the body**; on a corpse a faint aura (a glowing rim hugging the silhouette, thin tongues of mist curling up in the rank colour); on a summon a strong aura that dominates its palette.
Reason: "His rank shows" does not contradict the rule, but it is vague: it never says the rank shows on the health bar of the living Guard or as an aura on his corpse.
Entries: beast_guard
Sources:
Agentic Documentation/canon.md:152: - Rank on enemies: shown on the health bar (default modern WoW retail nameplate style), no effect on the body
Agentic Documentation/canon.md:155: - Rank on corpses: faint aura, weaker than on summons but visible. Look (designer, 2026-11-11, concept): once the body lies still, a glowing rim hugging the corpse's silhouette and thin tongues of mist curling up from it, in the rank's colour (Shadow pale green kept away from the arm's cyan, Asset purple, Ace black with a silver edge, General deep red with a black outline); each tongue is born small and transparent, then grows and fades in, so none pops in (W2-GP-35); nothing on the living. For now each placed enemy has a fixed rank set on it in the level
Agentic Documentation/canon.md:156: - Rank on summons: an aura that dominates the summon palette
Agentic Documentation/art-direction.md:89: - **On enemies:** no effect on the body. The rank shows on the **health bar**, styled like the default modern WoW (retail) nameplate health bar, with no add-ons. **Elites** get a **gold outline** on their health bar.
Agentic Documentation/art-direction.md:90: - **On corpses:** a **faint aura**, weaker than on summons but still visible, so the player can scan the battlefield for good ranks. Aiming at a corpse opens a world widget above it with its name, rank and stat grades (gold outline for elites); holding **Alt** shows every health bar and corpse widget at once.
Agentic Documentation/art-direction.md:91: - **On summons:** the rank is an **aura**, an overlay on the skeletal mesh material plus a little smoke. It **dominates the summon palette** and is more visible than the base material.

## SET-06 — score 8/10 (weight 2)
Rule: **Every corpse is a decision:** raise it into a soldier or reap it for power.
Reason: The corpse choice is stated: "Raise it into a soldier for Spirit, or Reap it for power". However, "for Spirit" could be read as Raise earning Spirit rather than costing it.
Entries: beast_guard
Sources:
Agentic Documentation/GDD-full.md:41: A one-armed half-dragonkin who had never cast a spell made a pact with a dark entity. The cursed arm it gave him casts on its own and turns every kill into a potential soldier. Every corpse is a choice: raise it to grow the army, or reap it to fuel your spells. Hidden stat grades and ranks turn army building into a hunt for the perfect soldier.
Agentic Documentation/GDD-full.md:68: - **Every corpse is a decision.** Raise or Reap, and which soldiers are worth keeping.
Agentic Documentation/GDD-full.md:184: **Every corpse is a choice: Raise it into a soldier, or Reap it for power.** Both are performed with the dark-magic arm.

# The draft
```json
{
 "items": [
  {
   "id": "tooltip_nova",
   "text": "Raw Nova (2 s cast, 3 Souls): your spectral arm marks a circle on the ground that follows your aim. Its thick cyan-turquoise edge is filled with dark runes, and the arm strikes everything inside. A cast is a commitment: stand still until it lands."
  },
  {
   "id": "tooltip_bolt",
   "text": "Deathbolt (1.5 s cast): your cyan arm hurls a bolt of dark magic from its clawed hand toward the point under your crosshair. A hit builds 1 Soul; a miss builds none. There is no roll to save you: when a foe winds up, stop the cast and step away."
  },
  {
   "id": "beast_guard",
   "text": "The Guard is a sword-and-shield footman, sword in the right hand and round shield on the left forearm, with a burnt-orange tabard over warm steel armour. Sometimes he raises his shield and turns slowly. When he falls, his corpse stays: Raise it into a soldier for Spirit, or Reap it for power. His rank shows, from Shadow to General, but his grades stay hidden.",
   "example_name": "Godric"
  },
  {
   "id": "tip_shop",
   "text": "The cyan arm, not gold, is your power in Cel'ardor: there is no merchant and no armour. Talismans are your only gear. Find them in hidden chests or take them from fallen foes, then equip 2 at the base before a run. Each one boosts one specific spell."
  }
 ]
}
```

