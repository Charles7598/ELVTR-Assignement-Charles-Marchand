# Assignment 5: a goal-oriented coding agent for *Dark Touch*

> ## Verify it first (Python 3.9+, standard library only, no login, no API key, no Unreal)
>
> ```bash
> python agent.py --self-test
> ```
> Tests the scanner, the gap pass, the score, the writer and the loop with a scripted model. Expected last line: `27/27 self-tests passed`.
>
> ```bash
> python agent.py --replay 20261116-005050
> ```
> Runs the whole loop again on the recorded run: the same scans and rankings, Claude's recorded replies, and the recorded build and test results. Expected: `DONE (live run: DONE)`, `same choices, in the same order: yes`, and `identical to the live run` for every file.
>
> Both were run from an isolated copy of this folder: [self-test log](verification/self_test_output.txt), [replay of run 2](verification/replay_run2_output.txt), [replay of run 1](verification/replay_run1_output.txt).

> ## See it run in the game: [evidence/raise-in-game.mp4](evidence/raise-in-game.mp4)
>
> 87 s of play in the editor (1080p, HUD and action bar visible), recorded by the designer on 2026-11-16 with the agent's Raise in the build.

**Game:** *Dark Touch*, a dark-fantasy roguelike in Unreal Engine 5.8 (C++). A one-armed half-dragonkin raises the enemies he kills into an army. Raising is the core of the game: kill, raise, command.

## What the agent built

**Raise and the army: 17 C++ functions in 3 files.** These are the army roster in the `GameSystems` plugin, the Raise spell, and the way a corpse rises and stands up as a soldier.

| Part | File | Functions | What it does in the game |
| --- | --- | --- | --- |
| `army-roster` | `Plugins/GameSystems/Source/Army/Private/ArmyComponent.cpp` | 9 | 10 places. Each soldier holds one place. A dismissed or destroyed soldier frees its place. |
| `raise-body` | `Source/DarkTouch/Gameplay/DTEnemyCharacter.cpp` | 3 | The body rises slowly and levitates for 2 s in the summon aura. Then it drops, stands up as a soldier of the player at full health, and keeps a light mist. |
| `raise-spell` | `Source/DarkTouch/Gameplay/DTSpellEffect_Corpse.cpp` | 5 | The Spirit cost: Shadow 50, Asset 75, Ace 110, General 150, ±10 per S or B grade. A fallen soldier is revived for 60 %. Raise is refused when the army is full, when the player lacks Spirit, or when the Spirit cap is too low. Otherwise the corpse joins the army. |

It runs in the game. The agent's code builds with no warnings and passes the 12 tests that judge it. The game's full suite passes too (175/175). In play, the player casts Raise on a corpse (Shift+A), the body rises, and the soldier fights for the player. Raise is what Swap, Hunger and Frenzy build on: they act on the raised soldiers.

### It runs in the game

The [video](evidence/raise-in-game.mp4) shows the agent's code in play, in the test level:

| | |
| --- | --- |
| ![The aimed corpse's widget: name, rank, grades and the Raise price](evidence/1-corpse-widget.jpg) | **1.** The player aims at a corpse. Its widget shows its name, rank, grades and the price that `GetRaiseCost` computes. Nuno is a fallen soldier (Shadow, grades A A A): 50 Spirit, revived for 60 %, so 30. |
| ![Raise on an Asset corpse, next to a Guard](evidence/2-raise.jpg) | **2.** Raise on Gudrun (Asset, grades A B A): 75 − 10 for the B grade = 65 Spirit. The body rises in the summon mist (`BeginRaise`, `TickRaise`). |
| ![A raised soldier fights two Guards](evidence/3-soldier-fights.jpg) | **3.** A raised soldier stands and fights two Guards for the player (`FinishRaise`, then the army roster). |

### How a feature that already existed became a test

Raise existed already: we wrote it by hand in week 2. The designer wanted the agent to rebuild a central feature that we could compare against a known-good version. So the experiment is:

1. On the branch `a5/agent-run`, `agent.py --strip` replaces the bodies of those 17 functions with compilable gap stubs (`// [agent-gap]`). The headers, the Blueprints, the data assets and the tests do not change. The original bodies are kept in [experiment/original/](experiment/original/).
2. Without Raise, the game still builds, but **10 of the 12 Army tests fail** ([experiment/baseline/tests.txt](experiment/baseline/tests.txt)).
3. The agent runs. **It never sees the source of the tests.** The tests are the judges: the agent only gets the names and messages of the tests that fail, as a CI would show them.
4. Its code is compared with ours: [experiment/agent_vs_original.diff](experiment/agent_vs_original.diff).

## How the agent works

```text
requirements.json: 15 GDD features, each with its GDD section, canon keywords, code contract and judge tests
        |
        v
READ   GDD-full.md (19 sections) + canon.md          SCAN  290 .h/.cpp files, 1043 function definitions
        |                                                    |
        +-------------------------+--------------------------+
                                  v
GAP PASS: for each feature, does every function of its contract have a real body? (none, or a stub = missing)
                                  v
priority_score() ranks the features that are not met; the best writable one is chosen
                                  v
WRITE: Claude (the project's own Gameplay Programmer agent file as system prompt) gets the GDD section, the canon
lines, the contract header, the file and its context headers. It returns one block per function, or asks for a
file (=== NEED X.h ===), which the agent finds in the scan and sends with the same task
                                  v
BUILD (build.ps1): errors in its file go back to Claude, 3 repairs at most
                                  v
RE-SCAN -> next gap ... until no writable gap is left
                                  v
TESTS (run-tests.ps1, the features' judges): a failing test goes back to the features it judges, 3 repairs at most
                                  v
DONE: every writable feature is met and its tests pass   |   NEEDS_DESIGNER: stopped, with the exact errors
```

### The four parts the assignment asks for

| Part | In `agent.py` |
| --- | --- |
| Priority scoring | `priority_score()`, with the weights in `WEIGHTS` |
| Gap detection | `find_definitions()` (the C++ scanner: it skips comments, strings, namespaces and preprocessor lines), `scan_codebase()`, `detect_gaps()` |
| Code writing | `write_prompt()`, `repair_prompt()`, `parse_reply()`, `apply_reply()`, `Agent.write()` |
| Iteration loop | `Agent.run()` and `Agent._build_until_clean()`: re-scan after every write, stop when everything is met and judged |

A feature with **no code contract** is still found and scored, but the agent may not write it. These are talismans, run end, the tier picker, command groups and elite capture. In this project a new system starts with a design the designer validates (`CLAUDE.md`). The agent does not invent a header for it; it leaves the feature to the designer. It also checks the GDD: each feature's section must exist. It lists the 11 GDD sections no feature covers yet.

## Why the agent selected this feature, in this order

The designer chose Raise as the experiment, because it is the most central feature of the game. **The agent chose what to build, and in which order.** This is run 2's ranking at its first scan:

| Score | Feature | Status | Why (each term of `priority_score`) |
| --- | --- | --- | --- |
| **87** | `army-roster` | gap, **chosen** | demo 30, core loop 25, 4 unmet features wait for it 40 (the Raise spell, run end, command groups, elite capture), judged 10, 9 functions −18 |
| 79 | `raise-body` | gap, writable | demo 30, core loop 25, 2 unmet features wait for it 20 (the Raise spell, elite capture), judged 10, 3 functions −6 |
| 30 | `talismans`, `tier-picker` | no contract | demo 30: the agent may not write them |
| −35 | `raise-spell` | gap, **waiting** | it depends on the roster and on the body: −100 until both are met |
| −70 | `run-end` | no contract, waiting | it depends on the roster |

Hunger, Swap and Frenzy also depend on the roster, but they are already met, so they do not count. So it builds the roster first, because 4 features are waiting for it. Then it re-scans and writes the body. It writes the Raise spell last, once nothing it depends on is missing. Then the tests judge all three. The existing features (Reap, Hunger, Swap, Frenzy, Rot, Power of Below, cast pushback) are found complete.

## The two runs

| Run | Result | What happened |
| --- | --- | --- |
| [Run 1](runs/20261116-004003/log.txt) | **NEEDS_DESIGNER**, 11/12 tests | One test kept failing: "Its mist is the light soldier mist". **Claude refused to guess:** "the property this test checks isn't in anything you sent me … The rules say I should ask rather than invent". After 3 repairs the agent stopped, as `CLAUDE.md` says. |
| [Run 2](runs/20261116-005050/log.txt) | **DONE**, 12/12 tests | Claude asked for `DTRankStyle.h` and 3 other headers by itself, and got them. Then it wrote the 17 functions. Every build was clean the first time. About 4.5 minutes. |

Run 1 found a real hole: the rule "a standing soldier keeps a light mist" was a decision the designer made in chat (2026-11-11). It lived only in a code comment, and `canon.md` even said "stronger". Two changes came before run 2:
- **To the canon:** the rule is now written in `canon.md`.
- **To the agent:** Claude can ask for a file (`=== NEED X.h ===`). When the failing test is not caused by its code, it can answer `=== UNCHANGED ===`, because in run 1 the Raise spell was rewritten twice for nothing.

Every model call is recorded in `runs/<run>/recordings/`: the full request (system prompt and message), Claude's reply, the model (`claude-opus-5-5`) and its cost. Every build and test output is in `runs/<run>/tools/`. The files before and after are in `snapshot/` and `final/`, and every decision is in `journal.json`. Cost reported by Claude Code: $1.81 (run 1) and $1.34 (run 2).

## What I changed by hand before accepting the code into the game

I read the agent's 314 new lines against ours ([agent_vs_original.diff](experiment/agent_vs_original.diff)).

1. **One line restored** ([manual_changes.diff](experiment/manual_changes.diff)). When the soldier stands up, the agent gives its hidden animated body its animation blueprint again, but it dropped `ApplyVisualMesh()`. That call rebuilds the visible AccuRIG body's retarget. Without it, a raised Guard, Tank, Rogue or Blademaster would stand frozen in an A-pose. The tests did not catch it: they run without rendering. The reason was written only in a comment of the code we removed, so the agent could not know. After the fix it still builds with no warnings, and 175/175 tests pass.
2. **Accepted as they are**, after reading:
   - `BeginRaise` now also adds the soldier to the army. It checks first, so a soldier never joins twice.
   - The body levitates by moving the whole character instead of only its mesh, and it lands with gravity instead of a scripted 0.2 s drop.
   - The Raise cast sound plays at the corpse instead of at the player.
   - It checks more pointers than ours did, and it logs a warning when Raise has no army to join.
3. **Not changed by hand:** the context headers. In run 2 the agent asked for them itself.
4. **Documentation:** the light soldier mist rule was added to `canon.md` (see run 1).

The designer then played it in the editor with the manual change in (the [video](evidence/raise-in-game.mp4)): the raised Guard stands up animated, follows and fights.

## Files

| Path | What it is |
| --- | --- |
| `agent.py` | The agent: `--plan`, `--strip`, `--live`, `--replay`, `--self-test` |
| `requirements.json` | The GDD features and their code contracts |
| `experiment/` | The original bodies, the baseline without Raise, the agent-vs-original diff and the manual change |
| `runs/20261116-004003/` | Run 1 (stopped for the designer) |
| `runs/20261116-005050/` | Run 2 (done) |
| `verification/` | The self-test and replay logs, from an isolated copy |
| `evidence/` | The video of the feature in the game, and 3 stills from it |

`--live` needs the Dark Touch repository, Unreal Engine 5.8 (with the editor closed) and a logged-in Claude Code (`claude -p`). It makes the calls with the project's Gameplay Programmer agent file, with no tools: text in, text out.
