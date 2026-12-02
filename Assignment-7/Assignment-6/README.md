# Assignment 6: a Style Guide Agent for *Dark Touch*

> **This folder is self-contained.** Everything the agent reads is copied into it: the game's documents in [sources/](sources/), and every run's own copy of them in `runs/<run>/sources/`. A citation like `canon.md:192` is the line of `sources/Agentic Documentation/canon.md`. Codes such as **W2-GD-01** are items of the designer's review inbox in the game's repository (not in this folder): this is how the designer chose the content and settled the questions the loop raised. Their answers are quoted where they matter.
>
> ## Verify it first (Python 3.9+, standard library only, no login, no API key)
>
> On macOS or Linux, type `python3` instead of `python`. Run the commands from this folder.
>
> ```bash
> python style_agent.py --self-test
> ```
> Tests the style guide parser, every automatic rule, the scoring and the loop with a scripted model. Expected last line: `37/37 self-tests passed`.
>
> ```bash
> python style_agent.py --replay 20261122-195554
> ```
> Runs the whole loop again on run 3's recorded Claude replies. Expected: `same scores every round: yes` for all 4 targets, `identical to the live run` for every output file, then `REPLAY OK`. Runs 1, 2 and 4 (`20261122-234433`, the bestiary) replay the same way.
>
> All of these were run from an isolated copy of this folder, with no repository around it: [self-test](verification/self_test_output.txt), [replay of run 4](verification/replay_run4_output.txt), [run 3](verification/replay_run3_output.txt), [run 2](verification/replay_run2_output.txt), [run 1](verification/replay_run1_output.txt).

**Game:** *Dark Touch*, a dark-fantasy roguelike in Unreal Engine 5.8. In the war-torn continent of Cel'ardor, a one-armed half-dragonkin makes a pact for a spectral cyan-turquoise arm, then raises the enemies he kills into an army.

## The style guide: 51 rules, all from the GDD

[style-guide.md](style-guide.md) holds 51 rules in 6 groups: palette, characters, setting, spells, names and terms, tone and specificity. **Every rule cites its source as `file:line`**: `canon.md`, `art-direction.md`, `lore.md`, `GDD-full.md`, `open-questions.md`, `audio-and-music.md` and the validated UI spec. Nothing is invented. A self-test checks that every rule cites at least one line and that every cited line exists. The guide does not even add a tone rule for written text: the documents have none beyond the pillars, so the guide says so.

A stranger would know which game these rules are for. A few of them:

| Rule | What it says | Source |
| --- | --- | --- |
| PAL-01 | The arm and all of the player's magic are cyan-turquoise `#3FE0D0`, never green, so the arm never reads as the pale-green Shadow rank | `canon.md:72`, `:185` |
| PAL-02 / PAL-03 | Living enemies are warm (burnt orange `#C8641E` on cloth, never on armour); raised soldiers are cold (slate `#5E6670`, corpse pale `#A9B0B0`, cyan cracks) | `art-direction.md:66-72` |
| CHR-07 | Only dragonkin cast. Bull warriors resist magic, can infuse their gear, never cast, cannot be stunned | `lore.md:17-25` |
| SET-03 | The dark entity, the war and its factions are still unwritten. A text that names or explains them scores 0 | `lore.md:28-30`, `open-questions.md:44` |
| SPL-04 | Splinters are tombstone fragments of cut stone, not bone, fanned exactly over the 30° cone with its flat base | `canon.md:70`, `:80` |
| NAM-01 | Ranks are Shadow, Asset, Ace, General. "Level" is only the player's level | `canon.md:142`, `:150` |

While writing the guide I found **7 places where the documents disagree** (the canon wins). For example, `GDD-full.md:150` still gives Deathbolt the old 1.75 s cast, and the gold `#E0B44A` used by two tool scripts is in no document. They are listed at the end of the guide.

## How the loop works

```text
style-guide.md (51 rules, sources cited)       brief: the task + the GDD sections it touches (not the rules)
                |                                               |
                |                                               v
                |                                 GENERATOR (the project's own UI Designer / Game Director agent)
                |                                               |
                v                                               v
EVALUATOR, two halves, on every rule ------------------->  draft vN
   auto rules (Python, deterministic): hex codes from the tables, the 200-name list, unknown proper nouns,
     final spell names, canon numbers, "Cel'ardor", no shop or currency, no mana, rank vs level, 3 game anchors
   judged rules (a separate Claude Opus call: the rules, each rule's source lines and canon.md, no writer context)
                |
                v
   each rule: SCORE 0-10 + REASON (quotes the words, names the entries), or N/A
   total = weighted mean of the applicable rules (weights 3 / 2 / 1), out of 100
                |
     total >= 90 and no rule below 7  ---->  ACCEPTED
                |  otherwise
                v
REFINER (a third call): gets only the rules below 9, with their reason, the entries they name and the cited source
lines. It changes those entries only, and returns the full text plus a change list.
                |
     scored lower than the best version?  ---->  dropped; the Refiner is told which rules it broke, and starts again
                |                                from the best version
                v
back to the EVALUATOR ... at most 5 refinement rounds, then BEST_EFFORT (the best version, with what still fails)
```

**No human in the loop.** The agent never asks anything. When a text invents what the GDD leaves open, the Refiner removes it. If 5 rounds are not enough, the run ends with `BEST_EFFORT`, keeps the best version and reports the rules that still fail.

**Guards, so the loop cannot grade itself:**
- The three roles are separate calls with separate prompts. The Evaluator never sees the Refiner's change list, only the text.
- The Generator never sees the rules: it writes from the GDD, as a writer would. So the first draft has real violations to find.
- Python refuses a refinement that drops or renames entries, and checks every reply's format.
- Regressions are dropped (see run 2's tooltips, rounds 3 to 4).

## What it wrote (run 3; the bestiary from run 4)

The designer chose the content from 4 options in the [loop design](loop-design.md): the spell tooltips, the bestiary and the loading tips, not the image prompts (inbox W2-GD-01). The text is in English (W2-GD-02). The bestiary was run again (run 4) after the designer settled the enemy cloth colours (W2-GD-03). `outputs/` holds the latest run of each target.

| Target | Output | Round 0 | Final | Rounds |
| --- | --- | --- | --- | --- |
| A | [Tooltips for the 12 spells](outputs/A_spell_tooltips.md) | 75.4 | **94.8, ACCEPTED** | 2 |
| B | [Bestiary: the 6 roster types, as enemy and raised](outputs/B_bestiary.md) (run 4) | 81.2 | **95.9, ACCEPTED** | 2 |
| D | [10 loading-screen tips](outputs/D_loading_tips.md) | 90.0 | **96.6, ACCEPTED** | 2 |
| control | [A generic draft I wrote by hand without the guide](outputs/S_seed_control.md) | 21.0 | **97.3, ACCEPTED** | 2 |

Every round of every target, with all 52 scores (the 51 rules plus a format check) and their reasons: [outputs/scorecards.md](outputs/scorecards.md).

**The control.** The Generator works from the GDD, so its drafts already sound like the game. To show that the loop also catches a text that sounds like *any* dark-fantasy game, I wrote [inputs/seed_generic.json](inputs/seed_generic.json) by hand: Death Nova for 40 mana, a green necrotic wave, Guards serving the "Lich King Malzahar" of the "Iron Legion", gold coins spent at a merchant in "Celardor". It is labelled as a control and is never passed off as generated.

### What the Evaluator caught, and what the Refiner did

**An outdated number, copied from the GDD (tooltips, SPL-12, Python).** The Generator read `GDD-full.md`, which still says 1.75 s.

| Round 0 | Score and reason | Final |
| --- | --- | --- |
| Deathbolt: "1.75 s cast" | **2/10**: numbers that are not the canon's: "1.75 s (with Deathbolt)"; "0.875 s" under Power of Below | "1.5 s cast" (`canon.md:27`) |

**A wrong spell look (tooltips, SPL-03, judged).**

| Round 0 | Score and reason |
| --- | --- |
| Unholy Impale: "Impale an aimed enemy on spectral claws." | **2/10**: "contradicts canon: the spell is a spear that forms in the air above the arm, flies, sinks half its length and stays 10 s." |

Final: "During the cast, a spear forms in the air to the right of the crosshair, above your casting arm. It flies with Deathbolt's trail, sinks half its length into what it hits, stays there for 10 s, then shrinks away."

**Splinters made of wood (SPL-04, 6/10).** "'a spray of splinters' reads as wood. The cut-stone tombstone shards wrapped in the arm's effect are missing." Final: "Your cyan arm bursts shards of cut stone, tombstone fragments, each wrapped in its cyan effect…"

**Invented names and a lore slip (bestiary, run 3, Python and judged).**
- CHR-10, **4/10**: "names not in data/mob-names.csv: guard: "Matthias"; mage: "Leander"". The Refiner took names from the list (Leandros, Bogdan).
- CHR-07, **6/10**: the Mage is "one of the few peoples of Cel'ardor born able to wield magic", "which implies other magic-born peoples when only dragonkin cast". Final: "of the only people of Cel'ardor able to wield magic".
- SET-04, **0/10** in round 2: the Refiner had written that the Tank is "a wall the cursed arm's spells struggle to break". The Evaluator: this "makes bull-warrior magic resistance a combat rule against the player's spells, which is still open" (`open-questions.md:45`). Round 3 removed the clause, and the bestiary was accepted at 97.0.

**Generic tips (TON-03, 2/10).** Eight of the ten tips had fewer than 3 anchors only Dark Touch has, and "with the names removed, tip_03 and tip_04 would read as generic WoW-style casting tips". Round 0: "Every corpse is a choice. Raise it to grow your army, or Reap it to fuel what comes next." Final: "… or Reap it with your cyan arm for Spirit, the price of every Raise and every revive."

**The control, 21.0 → 94.5 in one round → 97.3.** 24 rules below 9 at round 0, nine of them at 0 (SET-03: the Lich King and his legions; SPL-01: Death Nova; SET-01: Celardor; NAM-03: mana; SET-05: shop and coins). The merchant tip became: "In Cel'ardor, gold is only a colour and a metal. Your only gear is talismans, never armour…". Round 1 still had "coin" and "shop" in it (SET-05 **2/10**). Round 2 removed them.

## Three runs: the loop found holes in the game's documents, and in itself

| Run | Agent | Result | Cost | What it showed, and what changed after it |
| --- | --- | --- | --- | --- |
| [Run 1](runs/20261122-190633/) | v1 | A, D, control accepted; **bestiary BEST_EFFORT 94.9** | $6.26 | **A real conflict in the art direction.** The Mage's reference is a navy and cream robe and the Tank's is a red cape (`art-direction.md:41-44`), but living enemies wear burnt orange and ivory cloth (`:66-68`). The Evaluator penalised each version in turn (CHR-08 4/10 for "burnt-orange robes", PAL-02 for navy). No document says which wins, so the loop could not settle it, and it ended in BEST_EFFORT instead of picking a side. **I put it to the designer (inbox W2-GD-03)**, who settled it on 2026-11-23: the palette wins on cloth, the references keep the shapes (now `canon.md:192`). Also two holes in the agent: possessives ("Tank's") were read as invented names, and the Refiner was never given the 200 names, so it wrote the placeholder "[a name from data/mob-names.csv]". |
| [Run 2](runs/20261122-192848/) | v2 | A, D, control accepted; **bestiary BEST_EFFORT 93.6** | $7.51 | Two of my automatic rules were wrong, and they wasted rounds. Power of Below's own "15 s" was rejected, because the sentence did not name the spell. The word "energy" was banned, but the arm *is* "swirling spectral energy" (`art-direction.md:50`), so three of the bestiary's refinements were dropped for it. Also, the Evaluator called decided facts "open" (Reap's 1 % buff, the Splinters procs), because it had only the rule lines and not the canon. |
| [Run 3](runs/20261122-195554/) | v3 | **all 4 accepted** | $7.48 | The final tooltips, tips and control. |
| [Run 4](runs/20261122-234433/) | v3 | **bestiary accepted, 81.2 → 95.9** | $2.01 | The bestiary again, with the designer's answer to run 1's conflict in the guide (PAL-02, CHR-08; `canon.md:192`). The Mage now wears "a robe of burnt orange and ivory with geometric trims" and keeps his scaled dragon head and blue crystal staff. The Tank has "a torn burnt-orange cape and tabard" and keeps the red dragon emblem on his shield. |

Each fix is tied to the version that brought it (`VERSION` in `style_agent.py`), and each run's journal records its version. Each run also keeps its own copy of the style guide and of the documents it read (`runs/<run>/inputs/`, `runs/<run>/sources/`), so `--replay` of an older run behaves exactly as that run did.

## Limits

- **The Evaluator is a model.** It can still be inconsistent: in run 2 it gave SET-04 a 3/10 for a canon fact, in round 0 of the tooltips. Giving it canon.md (v3) fixed that case. The automatic rules are deterministic, but they are heuristics. Runs 1 and 2 show two of them were wrong.
- **A loop that rewards rules can stuff them in.** The final bestiary scores 95.9 (run 4), but its "raised" paragraphs grew long (about 850 characters each): the Refiner packs in every look rule the Evaluator could check (the smoke, the 2 s levitation, the cello motif, the rank aura). It reads like a checklist. Nothing in the guide limits length, because the documents say nothing about it. A length rule would be the designer's call.
- **The Mage's palette** in run 3's bestiary mixes both rules: "a navy-and-cream robe with burnt-orange geometric trims". That was a compromise the Refiner made, not a decision. On 2026-11-23 the designer settled it (W2-GD-03: the palette wins on cloth, the references keep the shapes). It is now in `canon.md:192`, `art-direction.md:76` and the guide's PAL-02 and CHR-08, and run 4 redid the bestiary with it.
- **These are proposals.** The agent writes only to `outputs/` and `runs/`, never to the game.

## Files

| Path | What it is |
| --- | --- |
| `style-guide.md` | The 51 rules, each with its sources, and the conflicts found in the documents |
| `loop-design.md` | The plan the designer validated before the build (inbox W2-GD-01) |
| `style_agent.py` | The agent: `--live`, `--replay`, `--self-test`, `--check FILE.json` (auto rules on any file) |
| `inputs/seed_generic.json` | The hand-written control draft |
| `outputs/` | The latest run of each target (run 3; the bestiary from run 4): `.json`, `.md` with the final scorecard, and `scorecards.md` (every round) |
| `runs/<run>/` | Each run: `journal.json` (every round: each rule's score, reason and entries, the decision, the Refiner's changes), `recordings/` (each model call: full system prompt, message, reply, model, cost), `final/`, `inputs/`, `sources/` |
| `sources/` | Copies of every document the agent reads |
| `verification/` | The self-test and the 4 replays, from an isolated copy |

`--live` needs a logged-in [Claude Code](https://claude.com/claude-code) CLI (`claude -p`, no tools: text in, text out, run outside the repository so no project hook runs). Models: the Evaluator is Opus. The Generator and the Refiner use the project's own agent files: the Game Director (Opus) for the bestiary, the tips and the control, and the UI Designer (Sonnet) for the tooltips. Run 3 made 25 calls in 20 minutes.
