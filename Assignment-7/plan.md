# Dark Touch — Production plan

Owner: Producer (agents/producer.md). The designer validates; nothing here is final until he does.
Version 3, written 2026-11-07 (re-cut for the 24 November end date). Status: **validated** by the designer on 2026-11-07 (W1-PROD-01: plan as is, cuts P1-P9 accepted, enemies Guard, Rogue, Mage, Tank).

Facts: course ends **Monday 24 November 2026**, 17 days left. Week 1 is almost done (character, camera,
aiming, casting component, health, cast bar, Deathbolt with VFX and sounds, graybox room with a dummy).
Left of week 1: the Deathbolt flight sound (the designer generates it on ElevenLabs) and his playtest.
Nothing of Combat exists yet: no Souls, no other spell, no enemy AI. The old weeks 2-7 must fit in 17 days:
about 2.5 times the planned speed. This plan only fits with cuts; they are listed in part 1 as proposals.

## 1. Demo cut

Designer's scope (2026-11-07): one playable level, 4 enemies, a difficulty system, a few talismans,
a few variants, all 12 spells in the game, polished as far as time allows. Core loop first: aimed
casting, Raise and Reap, the army, Spirit, the arm.

### In the demo
- Player, casting, aiming, HP, input, cast bar (done in week 1)
- All 12 spells, each complete in a first version (code, UI, VFX, animation, audio): Deathbolt, Unholy Impale,
  Splinters (cone, 2 charges, both procs), Raw Nova, Raise, Reap, Hunger, Grasp, Swap, Frenzy, Rot, Power of Below
- Resources: HP, Spirit (income on section entry and by Reap), Souls (max 6)
- Army: 10 slots, raise cost by rank and grade, revive at 60%, Hunger loop, corpses, names, grades, ranks
- 4 enemy types, which are also the soldier types (proposal below), stage-1 behaviour, readable windups
- Difficulty system: tier picker before the run, enemies per fight and rank and grade odds read from the Rank Odds
  board; balanced at tiers 1, 5 and 10, higher tiers run on the same data but are not tuned
- A few talismans (proposal: 6 in the list, 2 equipped) and a few variants (proposal: 6 variants, one per
  key spell, 2-3 slots), data-driven; designer picks the lists (part 3)
- One level, run win and lose, Spirit on section entry; length and ending depend on P1 and P2
- HUD: action bar for 12 spells, cast bar, HP / Spirit / Souls, army panel, nameplates in rank colours
- A pre-run menu: tier, talismans, variants (P3); a debug panel to jump to any tier

### Proposed cuts (nothing is cut until the designer decides; recommended = R)
- **P1 (R) Boss becomes a final fight**: one big encounter of Ace and General ranks in the last section,
  no custom boss mechanics. Saves about 2 days (boss AI, adds, telegraphs, arena, boss music).
- **P2 (R) 3 sections instead of 5** (about 4 fights each). Saves about 1.5 days of level building and dressing.
- **P3 (R) No base, collection, Chosen, Rename, elites or capture**: a simple pre-run menu instead;
  soldiers are lost at run end. Saves about 2.5 days.
- **P4 (R) No command groups and order bar**: soldiers attack the first enemy they see, as the canon says
  today. Saves about 1 day.
- **P5 (R) No XP curve or levels 1-15**: all 12 spells are available from the start, Spirit cap fixed.
  Saves about 1 day and makes every spell visible in one run.
- **P6 (R) Music: one looping track, or none**; the Raise cello motif only if time allows. Saves about 1 day
  of iterations and of your review time.
- **P7 (R) One asset candidate everywhere**, no 3-candidate polish choices. Saves many reviews.
- **P8 (R) Minor sounds skipped**: footsteps, UI hover, Rot tick, soul gain (about 6 of the 42 in sons.csv).
- **P9 (R) Talismans picked in the pre-run menu**, no hidden chests or drops. Saves about 1 day.
- **Which 4 enemies (R: Guard, Rogue, Mage, Tank)**: Guard is the baseline melee unit; Rogue teaches the dash
  telegraph and targets the player; Mage tests casting pushback and stun, and ranged targets for Grasp and
  Rot; Tank is simple AI, very tough, unstunnable, and shows Taunt. Left out: Blademaster (parry and
  reflect rules are complex) and Berserker (leap and Whirlwind still undefined). Designer picks.

### After the course
- Whatever the designer does not take from P1-P9 (boss, sections 4-5, base and collection, Chosen, groups,
  levels and XP, elites and capture)
- Blademaster and Berserker, golden army slots and the abilities of Mage, Rogue and Berserker
- Rhythm capture mini-game, hidden chests and drops, talents, more than 6 variants and talismans
- Levels 2 and 3, controller, accessibility options, lore, mantle physics, tiers above 20 tuning

## 2. Milestones

Every block ends on a build the designer can play. Whole first: each feature has every layer in its first
version in the same block. One validation item per feature, not one per layer.

| Dates | Goal (playable state) | Systems built | Agents |
| --- | --- | --- | --- |
| 7-10 Nov (Fri-Mon) | **Combat**: fight 3 Guards with 4 damage spells | Close week 1 (flight sound, playtest); Souls; Unholy Impale, Splinters (procs), Raw Nova; Guard AI; death, corpses, enemy HP bars; first numbers | Gameplay Programmer, AI Director, UI Designer, Game Feel Director, Animation Scraper, Sound Designer, Balance Analyst, Technical Director |
| 11-14 Nov (Tue-Fri) | **Necromancy**: kill, raise, army of 10, Reap, Hunger, revive | Spirit; Raise; army and soldier AI; Reap; Hunger; names, grades, ranks; Rogue; graybox of the level starts | Gameplay Programmer, AI Director, UI Designer, Game Feel Director, Animation Scraper, Sound Designer, Level Designer, Balance Analyst |
| 15-18 Nov (Sat-Tue) | **All 12 spells, 4 enemies, a tier**: pick a tier, fight a mixed encounter with the full bar | Grasp, Swap, Frenzy, Rot, Power of Below; Mage, Tank; encounters from the Rank Odds board; tier picker; variant and talisman framework with 2 examples | Gameplay Programmer, AI Director, UI Designer, Game Feel Director, Animation Scraper, Sound Designer, Balance Analyst, Technical Director |
| 19-21 Nov (Wed-Fri) | **Full run**: pre-run menu, 3 to 5 sections, final fight, win and lose | 6 variants, 6 talismans; level sections built and dressed; onboarding; final fight; run end screens | Level Designer, Environment Scraper, Gameplay Programmer, UI Designer, Game Feel Director, Sound Designer, Music Director, Balance Analyst |
| 22-23 Nov (Sat-Sun) | **Polish pass**, core loop first (casting, Raise, the arm), balance at tiers 1, 5, 10, bug fixing | Feel, readability, mix, performance with 10 soldiers and 15 enemies | Balance Analyst, Technical Director, Game Feel Director, Game Director, Gameplay Programmer |
| 24 Nov (Mon) | **Delivery**: packaged build, designer's last playtest, canon.md updated | Packaging, last fixes | Technical Director, Game Director, Producer |

Gate each feature goes through: explain, designer validates, build and verify, Technical Director,
Game Director, designer tests. In the first versions the gate is shortened to one explanation per block.

## 3. Decisions

| Decision | Blocks | Decide by |
| --- | --- | --- |
| ~~Validate this plan and the cuts P1-P9~~ Done 7 Nov: plan as is, P1-P9 accepted (W1-PROD-01) | Everything | 9 Nov |
| ~~Which 4 enemies~~ Done 7 Nov: Guard, Rogue, Mage, Tank (W1-PROD-01) | Guard AI now, Rogue 11 Nov | 9 Nov |
| Raw aim or soft-target assist (final choice) | All aimed spells | 10 Nov |
| Level: number of sections, shape, exit marker, ending (final fight or boss) | Level Designer, 11 Nov | 10 Nov |
| Talismans and variants: how many, how they work (talisman = stat boost of one spell, variant = one change to a spell), how obtained | Framework, 15 Nov | 11 Nov |
| Spirit cap and Splinters / Rot / Grasp / Swap / Frenzy first numbers (agents propose, designer corrects) | Spells 15-18 Nov | 12 Nov |
| Exact list of 6 talismans and 6 variants (agents propose, designer picks) | Content, 19 Nov | 14 Nov |
| Difficulty rules: tiers shown in the demo, what each tier changes, odds from the Rank Odds board | Encounters, 15 Nov | 13 Nov |
| Default key assignment for 12 spells (and order bar if P4 is refused) | Bar of 12 | 13 Nov |
| UI screen order (pre-run menu, army panel) | UI mockups | 12 Nov |
| Berserker, Blademaster leap and parry details | Only if chosen as an enemy | After the course |
| XP curve, talent list, collection size, mantle physics, accessibility, lore, bull magic resistance, abilities from Mage/Rogue/Berserker, special capture | Nothing in the demo | After the course |
| All numbers (damage, HP, cooldowns, Reap buffs, boosts) | Balance | First pass 14 Nov, final 23 Nov |

Settled in canon.md (tick them in open-questions.md): Souls per kill and per Reap, Splinters cone length (provisional 40 m).

## 4. Risks and usage

| Risk | Effect | Mitigation |
| --- | --- | --- |
| 17 days for what was planned as 6 weeks | The demo misses the date or ships unpolished | Decide P1-P9 by 9 Nov; each cut refused is a day lost elsewhere, and I will say which |
| Designer review load: about 12 spells, 4 enemies, 12 variants and talismans each need a play-test, plus ElevenLabs generation (about 36 sounds left, about 2 h) | Reviews pile up on 11-14 and 15-18 Nov | One validation per feature, 1 candidate, P7 and P8, sounds generated in batches, one per slot, Sound Designer sends them by block |
| Variants and talismans are not designed | Empty or late content on 19 Nov | Framework with 2 examples on 15-18 Nov; agents propose the lists on 12 Nov |
| Animation was the bottleneck on every past project | Placeholder poses | Arm VFX carries the casts; one shared cast pose for minor spells |
| Claude Pro weekly limit | Work stops before the date | See below |
| Epic MCP is experimental | Stale sessions, failed edits | C++ first, Blueprints thin, reconnect with /mcp |
| Raise, army and soldier AI is the biggest system (11-14 Nov) | The core loop slips | It is the first priority of the block; the other spells wait |

**Usage:** the designer has not reported the Settings percentage yet. Report it now and every Monday (10, 17, 24 Nov).
The remaining work is about 2.5 times the old daily pace, so unless most agents run on Sonnet and no
review-desk run is launched for small edits, the weekly limit will probably be hit before 24 Nov.
I will compare the percentage with the work left at each block and warn at 60% used on day 4 of a week.

**This week (7-10 Nov):** close week 1 (flight sound, playtest), then Combat. Decisions due: validate the plan,
the 4 enemies (9 Nov), aim mode and level shape (10 Nov).
