# Dark Touch — AI Development Pipeline: Audit and Cost Analysis

*Version 1.0, 2026-12-01. Author: the Dark Touch designer, with the pipeline's own agents (the orchestrator wrote
the drafts from the repository; every number is read from the repository, measured by a script in this folder, or
given by the designer in the review inbox; nothing is estimated silently, and the few estimates are labelled).*

**Game:** *Dark Touch*, a dark-fantasy action roguelike in Unreal Engine 5.8.
**Play it:** https://logoshelio.itch.io/dark-touch (Windows; 1 min 20 s from the click to playing, measured).
**Pipeline repository:** the public export of the pipeline (`export-pipeline.ps1`, chapter 10.4).

---

## Contents

| # | Chapter |
| --- | --- |
| 1 | Executive summary |
| 2 | Scope, method and evidence |
| 3 | Pipeline architecture |
| 4 | Cost analysis: measured token spend and money paid |
| 5 | Stage-by-stage audit (7 stages) |
| 6 | Quality gates and failure modes, with real incidents |
| 7 | The human in the loop: designer time and decisions |
| 8 | Cost per deliverable |
| 9 | Optimisation levers and their measured effect |
| 10 | Risks: licensing, privacy, security, lock-in, reproducibility |
| 11 | Recommendations and roadmap |
| A–E | Appendices: raw token data, the measuring script, agent roster, review statistics, glossary |

---

## 1. Executive summary

*Dark Touch* is a dark-fantasy action roguelike in Unreal Engine 5.8, built in five weeks (first commit
2026-10-26) by one designer and a crew of AI agents. The designer writes no code and builds nothing in the
editor by hand: every gameplay rule is C++ written by Claude Code agents, every number lives in a data
asset, and every decision the designer makes goes through one review page.

The pipeline has three ways into the engine — compiled C++, headless Unreal Python scripts that write
`.uasset` files, and the live editor through Epic's Model Context Protocol (MCP) plugin — and one gate that
every agent must pass before it may hand over its work: the build, the automation tests (213) and the
editor log.

**What it produced** (repository, 2026-12-01): 254 commits; about 86,000 lines of C++ in 266 source files
across the game module and 17 reusable plugin modules; 213 automation tests; 113 editor scripts, 63 of
which create or import assets; 185 review items, 179 decided by the designer; 66 sound-effect prompts
tracked from prompt to validated asset.

**What it cost** (chapter 4): on the laptop alone, over one month, 1,755 model calls with an API-equivalent
value of **about 288 USD** (247 USD if every cache write is priced at the 5-minute rate). 98 % of all
tokens are cache reads: the cost is driven by how much context the orchestrator carries, not by how much it
writes. What was actually paid is far lower: one Claude Pro subscription and one Meshy Pro subscription;
concept art (30 images) and sound effects (2,000 ElevenLabs credits) used free tiers only (4.4). The real
scarce resource is the designer's time: 20 hours a week. The token figures are a measured sample (the
laptop); the desktop PC's sessions are not available, so the project's full API-equivalent value is higher
than 288 USD. The amount paid does not depend on it: one flat subscription covers both machines.

**Main findings** (developed in chapters 5–9):
1. The cheapest reliable path into the engine is the headless Python script: deterministic, re-runnable,
   type-checked by the engine, reviewable as a diff.
2. The orchestrator's long context is the main cost driver; delegating reading-heavy work to cheaper
   sub-agents is under-used (26 sub-agent calls against 1,729 orchestrator calls on the laptop).
3. The review desk agent was too expensive for small edits (~65,000 tokens for a two-line change) and was
   replaced by direct edits under the same rules — the clearest cost fix in the project's history.
4. The manual steps that remain (generating images in ChatGPT and sounds in ElevenLabs, testing in play)
   are deliberate: they are where the designer's judgement is the product.

## 2. Scope, method and evidence

**Scope.** The audit covers the pipeline as it runs in the game's repository: the agent definitions
(`.claude/agents/`, `review/review-desk.agent.md`), the shared memory (`Agentic Documentation/`), the scripts
and hooks (`.claude/scripts/`, `.claude/hooks/`), the editor tooling (`UE5 Project/Tools/Python/`,
`Tools/Blender/`), the generic plugin (`Plugins/GameSystems/`), the review inbox (`review/`), and the four
earlier course pipelines that run on the same project (`Assignment-3` to `Assignment-6`). It does not judge
the game design itself.

**Method.**
- *Inventory* by reading the repository (file counts, line counts, test names) on 2026-12-01.
- *Token spend* measured from Claude Code's own session transcripts with `tools/usage.py` (in this folder):
  every API response is counted once (message id + request id) and priced at the public API rates. The raw
  output is `data/token-usage-pc-portable-2026-12-01.md`.
- *Run costs* of the earlier course pipelines taken from their recorded runs (`Assignment-4` to `-6`).
- *Failure modes* taken from the hand-over notes (`HANDOFF.md`), the decisions log (`review/decisions.md`)
  and the git history, not from memory.

**Limits.**
- **The token data is a sample: the laptop (pc-portable) only.** The desktop PC's (pc-fixe) session
  transcripts are not reachable for this audit, and the phone sessions run in the cloud. The audit
  therefore reports measured figures for the laptop and does not extrapolate them to the whole project.
  For scale, the git history shows where the work was done (table below).
- Commits are a poor proxy for tokens (on 2026-12-01 the laptop made 364 calls for a handful of
  commits), so the counts below are context, not a multiplier.
- API-equivalent cost is not the amount paid: Claude Code under a subscription bills a flat monthly fee,
  the same on every machine. Both figures are shown side by side (4.4).
- Haiku 5.5's cache-read rate is taken as 10 % of its input rate, the same ratio as the other models.

| Commits | pc-fixe | pc-portable | no machine trailer (before 2026-10-30, and a few after) |
| --- | ---: | ---: | ---: |
| 254 in total | 92 | 33 | 129 |

## 3. Pipeline architecture

### 3.1 Roles

| Layer | Component | Model | Job |
| --- | --- | --- | --- |
| Orchestration | Main Claude Code session | Opus 5.5 | Reads the rules, the canon and the plan; does most of the work; delegates |
| Builders | Gameplay Programmer, UI Designer, Animation Scraper, Level Designer, Sound Designer, Music Director, Environment Scraper | Opus / Sonnet / Haiku / inherit | C++, UI, animation retargeting, rooms, sound prompts |
| Judges | Technical Director, Game Director, Game Feel Director, Balance Analyst | Opus / Sonnet | Review work against the GDD, the systems and the numbers |
| Operations | Review Desk, Machine Coordinator, Producer | Sonnet / Haiku / Sonnet | The inbox; git sync between three machines; the plan |
| Human | The designer | — | Every design decision, every validation in play, the external generators |

### 3.2 Shared memory and rules

All agents read the same files first: `CLAUDE.md` (how to build: C++ first, numbers in data, the verify loop,
the three-tries rule, git safety), `canon.md` (every validated rule and number), `open-questions.md` (what is
not decided: never invent an answer) and `art-direction.md`. When the designer settles a question on the
review page, the answer is written into the canon, so every later agent builds from it.

### 3.3 Three paths into the engine

```text
              design decision (review page) ──> canon.md
                                                   │
             ┌─────────────────────────────────────┼─────────────────────────────────────┐
             v                                     v                                     v
   1. C++ (types and rules)          2. headless Unreal Python              3. live editor through MCP
   Source/DarkTouch/,                Tools/Python/make_*.py                 create a Blueprint subclass,
   Plugins/GameSystems/<Module>/     run_ue_python.ps1 -> UnrealEditor-Cmd  set assets, compile, save,
   + an automation test per rule     (-nullrhi -unattended), PY_FAIL fails  start PIE, read the log
             │                                     │                                     │
             v                                     v                                     v
     build.ps1 (UBT)                  .uasset written in /Game/DarkTouch     saved Blueprint / level
             └─────────────────────────────────────┼─────────────────────────────────────┘
                                                   v
                       GATE: build · 213 tests · PIE smoke test · editor log
                       (.claude/hooks/verify.ps1, on every agent stop; 3 tries, then report)
                                                   v
                              "validation" item on the review page -> designer plays it
```

Why path 2 works without reformatting: the data types are C++ classes (`UVariantCatalog`, the spell and
enemy definitions), so the engine itself type-checks every field the script sets. A wrong name raises an
error and the run fails instead of saving a broken asset.

### 3.4 External generators

| Tool | Who runs it | What the agents provide | How the result enters the engine |
| --- | --- | --- | --- |
| ChatGPT (image) | Designer | Concept prompts (e.g. `review/prompts/W2-UI-16-tree-concept.txt`) | Image read by the UI Designer, rebuilt as a UMG screen in C++/Blueprint |
| ElevenLabs (sound effects) | Designer | 66 prompts with duration, loop and influence (`review/sons.csv`) | `import_sounds.py` imports a folder as `SoundWave` assets named after the tracker; data assets point to them |
| Meshy, AccuRIG / ActorCore | Designer | Prepared FBX and instructions | `make_char_ar.py <Name>` imports the rig, then retargeting scripts |
| Blender (Python) | Agent | — | Agent-written `Tools/Blender/vfx/*.py` model meshes and paint textures; `make_*_assets.py` imports them |
| Mixamo | Designer | Selection of clips | `import_mixamo*.py`, `retarget_mixamo.py` |

### 3.5 Several machines

A session-start hook (`coordinator.sh`) detects the machine (desktop, laptop, phone), pulls the other
machine's work and says what this machine can do. On the phone there is no Unreal: agents must mark C++ as
"not compiled yet". The Machine Coordinator (Haiku) commits and pushes at hand-over.

## 4. Cost analysis: measured token spend

### 4.1 Prices used (USD per million tokens, Anthropic API)

| Model | Input | Output | Cache write (1 h / 5 min) | Cache read |
| --- | ---: | ---: | ---: | ---: |
| Claude Opus 5.5 | 4.00 | 20.00 | 8.00 / 5.00 | 0.20 |
| Claude Sonnet 5.5 | 2.00 | 10.00 | 4.00 / 2.50 | 0.10 |
| Claude Haiku 5.5 | 0.10 | 0.50 | 0.20 / 0.125 | 0.01 |

### 4.2 pc-portable, 2026-11-01 to 2026-12-01

| Model | Role | Calls | Output tokens | Cache write | Cache read | USD (1 h cache) | USD (5-min) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Opus 5.5 | orchestrator | 1,729 | 1,645,196 | 13,348,126 | 735,817,216 | 286.87 | 246.82 |
| Sonnet 5.5 | sub-agents | 8 | 15,242 | 102,361 | 608,767 | 0.62 | 0.47 |
| Haiku 5.5 | sub-agents | 18 | 13,514 | 216,778 | 973,920 | 0.06 | 0.04 |
| **Total** | | **1,755** | **1,673,952** | **13,667,265** | **737,399,903** | **287.55** | **247.34** |

Where the money goes (Opus, 1-hour pricing): cache reads 147 USD (51 %), cache writes 107 USD (37 %),
output 33 USD (11 %), fresh input under 0.1 USD. **The orchestrator re-reads its context on every call**:
on average 425,000 cached tokens per call against 950 tokens written. The cost of a working day therefore
tracks the number of calls and the length of the session, not the size of the code written.

Busiest days: 2026-12-01 (364 calls, 332,000 output tokens: main menu, Builds screen, variant looks),
2026-11-08 (174 calls, 283,000 output tokens), 2026-11-30 (230 calls).

### 4.3 Unit costs

| Unit | Tokens | API-equivalent cost | Source |
| --- | ---: | ---: | --- |
| One orchestrator call (average) | ~426,000 read from cache, ~950 written | ~0.17 USD | 4.2 |
| One Review Desk run (small inbox edit) | ~65,000 | ~0.20–0.65 USD on Sonnet, depending on the share served from cache | designer, 2026-11-03 |
| Assignment 4 content pipeline, one full run (4 targets, critic loop) | — | 6.09 USD | `Assignment-4` |
| Assignment 5 goal-oriented coding agent, one run (17 functions) | — | 1.81 USD (Claude Code's own report) | `Assignment-5` |
| Assignment 6 style-guide loop, runs 1–4 | — | 6.26 / 7.51 / 7.48 / 2.01 USD | `Assignment-6` |
| Replaying any of those runs (`--replay`) | 0 | 0 USD | recorded replies |

The course pipelines are cheap per run because they are bounded: a fixed task, three rounds at most, a critic
with a written rubric. The orchestrator's open-ended sessions cost more per day, but they produce the game itself.

### 4.4 What was actually paid (designer, 2026-12-01, inbox W2-PROD-03)

| Tool | Plan | Usage on the project | Monthly price |
| --- | --- | --- | --- |
| Claude (Claude Code) | Pro subscription (Claude Code included) | All agent work (4.2) | 20 USD billed monthly (17 USD/month billed yearly), before tax — claude.com/pricing, read 2026-12-01 |
| Meshy | Pro subscription | Character models (hero, enemies) | 19 EUR (designer) |
| ChatGPT | Free, no subscription | 30 concept images | 0 |
| ElevenLabs | Free, no subscription | 2,000 credits (sound effects of `review/sons.csv`) | 0 |
| itch.io | Free | Hosting of the playable build | 0 |
| Designer time | — | 20 hours a week, 26 Oct – 1 Dec (about 5 weeks, ~105 hours) | — |

Three consequences for the analysis:
- **API-equivalent vs paid.** On a flat subscription the marginal cost of a call is zero, but the
  subscription's usage limits become the constraint: the cost shows up as waiting time, not money. This audit
  was itself interrupted once by the usage limit on the evening of 2026-12-01 and resumed when it reset. The
  free tiers behave the same way: the variant-tree concept (W2-UI-16) waits for ChatGPT's daily image limit.
- **Money paid: about 20 USD + 19 EUR a month**, against ~288 USD of API-equivalent Claude usage on the
  laptop alone in one month: the subscription costs about 7 % of what the same calls would cost on the API.
- **Time is the largest cost.** ~105 designer hours for 254 commits and 179 decisions: about 35 minutes per
  decision, play tests included. Chapter 7 splits this time.

### 4.5 What the figures do not include

- The desktop PC's sessions (out of reach for this audit, chapter 2). If they become available,
  `tools/usage.py` adds them with no other change.
- Electricity and hardware: the pipeline runs on the designer's own two PCs; the GPU is needed for the editor,
  not for the agents.
- The course itself and the designer's learning time.

---

## 5. Stage-by-stage audit

Each stage is scored out of 5 on four criteria: **reliability** (does its output work the first time it reaches
the engine?), **cost** (tokens and time, 5 = cheapest), **speed** (from request to usable result) and
**reusability** (could another project take it as is?). The scores are the audit's judgement, argued in the text.

| Stage | Reliability | Cost | Speed | Reusability |
| --- | :---: | :---: | :---: | :---: |
| 5.1 Decision capture (review page) | 5 | 4 | 3 | 5 |
| 5.2 C++ generation | 4 | 3 | 3 | 4 |
| 5.3 Headless asset generation (Python) | 5 | 5 | 4 | 3 |
| 5.4 Live editor through MCP | 3 | 4 | 4 | 4 |
| 5.5 External generators | 3 | 5 | 2 | 3 |
| 5.6 Synchronisation and hand-over | 4 | 4 | 4 | 4 |
| 5.7 Delivery (package, itch.io) | 4 | 4 | 2 | 4 |

### 5.1 Decision capture: the review page

**What it does.** Every agent that needs the designer writes one item into `review/inbox.js`: a choice with
options and a recommended option, a question, a proposal, or a "validation" with step-by-step test instructions.
`review/index.html` shows them; the designer answers in the page, copies a "RÉPONSES REVIEW" block into the
session, and the session records each answer in the item, in `review/decisions.md`, and — when it settles a rule
or a number — in `canon.md`.

**Evidence.** 185 items since 2026-10-26, 179 answered; 209 rows in the decisions log (some items produced two
rows). 99 items are validations of built features, 49 choices, 31 questions, 5 proposals, 1 feedback.

**How it fails.** Early on, a Review Desk sub-agent did every edit, and a two-line change cost about 65,000
tokens. Since 2026-11-03 the session makes small edits itself under the same written rules (French text, next free
id, the JSON must still parse, the diff touches only its own lines) and keeps the agent for heavy reorganisations.

**Why it scores well.** It is the one channel to the human, so no question is lost in a chat; every decision is
quoted later when an agent builds on it (the W2-GD-05/06 answers became the 26 variants). It is generic: the page
and the agent prompt only depend on a project name and area codes.

**Improvement.** Answers come in batches; a validation can wait a day while the agent moves on. A "blocks" field
exists on each item; surfacing blocking items first on the page would shorten the wait.

### 5.2 C++ generation

**What it does.** All gameplay is C++ written by the agents, in the game module (`Source/DarkTouch/`) or in the
generic plugin (`Plugins/GameSystems/`, 17 modules, each with a README, never referencing the game). Every number
lives in a data asset. Every rule with a number has an automation test named after the rule
(`GameSystems.<System>.<Rule>`, `DarkTouch.<Feature>.<Rule>`).

**Evidence.** About 86,000 lines in 266 source files; 213 tests, all passing on 2026-12-01; builds with no warning
in project files (the build script fails on a warning in a touched file).

**How it fails.** Compiler errors and warnings are caught at once by `build.ps1`. The subtler failures are code
that compiles and passes its tests but is wrong in play, and code that compiles in the editor build but not in
another configuration. Both happened on 2026-12-01 (chapter 6): the controls card's Play button returned to a main
page that does not exist on the first-run card, and a test file used editor-only mesh data, which only a
Development game build revealed.

**Improvement.** Build the Development game target in the gate once a day, not only the editor target; add one
widget-level test that clicks the first-run button.

### 5.3 Headless asset generation

**What it does.** The agent writes a Python script against Unreal's `unreal` module; `run_ue_python.ps1` runs it in
`UnrealEditor-Cmd` with no window (`-nullrhi -unattended`) and fails the run on any `PY_FAIL` line. The scripts
create or update data assets, import sounds, icons, meshes and animations, retarget animations to each skeleton,
and build the test level's rooms. They are idempotent: running one twice gives the same assets.

**Evidence.** 113 scripts, 63 of which create or import assets. The 26 variants, the six test rooms, the spell
icons and every imported sound went through this path.

**Why it is the strongest stage.** The output is checked by the engine itself: the script sets fields on C++ types,
so a wrong field name or type fails the run instead of producing a broken asset. It costs no editor time, is
reviewable as a diff, and reruns in seconds when the canon changes ("unlock levels are provisional: change them
here and run again", `make_variants.py`).

**How it fails.** An open editor locks the packages, so the script cannot save (the scripts say so). Actors saved
one file per actor need `modify()` and their own package saved, or nothing reaches the disk even though the script
reports success — found in week 2 and written into the hand-over notes.

**Reusability: 3.** The runner and the pattern are generic; the scripts themselves are about this game.

### 5.4 Live editor through MCP

**What it does.** Epic's Model Context Protocol plugin exposes the editor as tools: create a Blueprint subclass,
set properties, compile and save, start and stop Play-In-Editor, read the log, capture the viewport. On
2026-12-01 it turned off the debug HUD (`bShowDebugHUD` on `DA_PlayerConfig`), started the play tests and read the
log after each change.

**How it fails.** It only exists while the editor is open, and after an editor restart the session can be stale
("connection refused" at the start of this session). Calls with wrong arguments return errors that the gate then
reads as editor errors (a memory note now records the right call).

**Improvement.** Keep using it for what needs a live editor (PIE, captures, Blueprint compiles) and prefer the
headless path for anything that can be a script.

### 5.5 External generators

**What it does.** The agents write the prompts; the designer generates with the tool and judges the result; the
import and the wiring are automated. ChatGPT made the concept images (30, free tier), ElevenLabs the sound effects
(2,000 credits, free tier, 66 prompts tracked in `review/sons.csv` with their duration, loop and influence
settings), Meshy and AccuRIG the characters, Mixamo the animations.

**Why it scores low on speed.** The quotas set the pace (the variant-tree concept waits for a daily limit), and the
designer's time is spent in four web tools. **Why it stays manual:** these are the places where taste is the
product; the agents prepare everything around the choice.

**Improvement.** An ElevenLabs API key would let the Sound Designer generate the three candidates per sound itself
and put them on the review page; the designer would still choose. The cost would move from time to money.

### 5.6 Synchronisation and hand-over

**What it does.** A session-start hook detects the machine (desktop, laptop, phone), pulls, and reports what this
machine can do. Every commit carries a `Machine:` trailer. `HANDOFF.md` carries the state between sessions,
including the pitfalls learned.

**Evidence.** 92 commits carry the desktop's trailer and 33 the laptop's; 129 commits predate the trailer or were
made without it.

**How it fails.** Content that git must not carry (licensed sources in `SourceArt/`) has to be copied by hand
between machines; the session transcripts stay on each machine, which is why this audit has only the laptop's.

### 5.7 Delivery: package and itch.io

**What it does.** `package.ps1` builds a Windows Shipping package with compressed paks, cooks only the main menu
and the test level (plus the effects folder), places the Visual C++ runtime next to the executable so nothing
needs installing, and zips it. The designer created the itch.io page and uploaded the zip.

**Evidence.** First package: 30 minutes, a 482 MB zip. Measured by the designer from a private window:
**1 min 20 s** from clicking Download to controlling the hero (50 s download, then unzip and play), under the
assignment's two-minute rule.

**Added for delivery.** A controls card (the first time a level starts, the pause menu opens on a Controls page
whose keys follow the keyboard layout: Z Q S D in AZERTY, W A S D in QWERTY) and an effect warm-up (chapter 6.2).
The debug text in the corner of the screen was turned off for players.

**How it fails.** A Shipping build writes no log and ignores a map passed on the command line, so the agent could
not check the first-run card in the package by itself; the designer's play test did. The itch.io page first said
"currently unavailable": the cause was the page's visibility setting, found by the designer.

---

## 6. Quality gates and failure modes

### 6.1 The gate

`.claude/hooks/verify.ps1` runs every time an agent (or a sub-agent) tries to stop. It rebuilds changed C++ (or
checks that Live Coding succeeded), looks for new crash reports and scans the editor log for new errors. If any is
found, it blocks the stop with the reason, and the agent must fix it. After three blocked attempts on the same error
the agent may stop, but must write the exact error, the file, what it tried and its best guess to the designer.
`test-verify.ps1` checks the gate itself (11 of 11 checks pass).

The rules around it are written down because the failure they prevent is real: an agent under pressure "fixes" a
failing test by deleting it, commenting it out, adding an early return, lowering a log level or disabling a plugin.
`CLAUDE.md` forbids each of these by name.

### 6.2 Incidents, with cause, detection and fix

| # | Incident | Cause | Caught by | Fix |
| --- | --- | --- | --- | --- |
| 1 | A headless script reported "saved" but nothing changed on disk | Actors saved one file per actor need `modify()` and their own package saved | The designer, in the editor | Rule written in `HANDOFF.md`; scripts updated |
| 2 | Two types appeared under the same Python name | A `UENUM` and a `USTRUCT` with close names (`EArmyOrder` / `FArmyOrder`) both map to `unreal.ArmyOrder` | Script failure | Struct renamed `FArmyMemberOrder`; naming rule recorded |
| 3 | Shell edits silently did nothing | `sed`/`perl` patterns did not match CRLF files | Diff review | Rule: check the diff after every shell edit |
| 4 | Headless scripts failed with "Error saving" | The open editor locked the packages | Script output | Scripts and rules: close the editor first |
| 5 | The gate fired on a tool call | The MCP log reader called with wrong arguments | The gate itself | A memory note records the right call |
| 6 | The first effect of each kind was never drawn in the packaged game | Unreal 5.8 delays drawing a component until its GPU pipeline states are compiled (`r.PSOPrecache.ProxyCreationStrategy` 1); a half-second impact ends before that | The designer, playing the package | New plugin module `EffectWarmUp`: at level start, hidden copies of every effect (66 assets in the package: 23 Niagara systems, 17 meshes, 22 surface and 4 decal materials) are created so the engine compiles them; the first-run card's Play button waits ("Preparing effects…") |
| 7 | The first-run card's Play button did nothing | Its handler went "back" to a main page that the first-run card does not have | Code review while adding #6 (the designer's test had passed through Escape) | Back with nothing behind it now closes the menu |
| 8 | The packaged game opened the menu, not the level, in an automated check | Shipping ignores a map passed on the command line | Settings file left by the run | Recorded in `CLAUDE.md`; checked by the designer through the menu |
| 9 | The Development game build did not compile | A test file used editor-only mesh data, never compiled outside the editor | The Development package | The file is limited to editor builds, like the other editor-tool tests |
| 10 | The public export flagged a "secret" | The key pattern matched base64 image data case-insensitively | The export's own check | Key patterns are matched case-sensitively |
| 11 | The public export carried the designer's Windows user name | A local folder path quoted in the canon and copied into recorded runs | The export's own check | The export replaces it with `%USERPROFILE%`; the replays still pass on the cleaned copy |

**Incident 6, measured.** In a packaged Development build (which, unlike Shipping, writes a log), the first
version of the warm-up waited for the engine's whole compile queue: 5,345 compiles were queued at the first frame,
and after 20 seconds (its cap) 3,808 were still waiting, most of them low-priority work for the rest of the level.
The second version waits only for its own 48 hidden copies, raised to high priority: on the next launch it finished
in 0.5 s, and for the rest of the session the engine met **no** pipeline state it had not prepared
(`PSOPrecacheState: Missed` count after the warm-up: 0). That launch benefited from the GPU driver's own cache; on
a machine that has never run the game the first warm-up is longer, which is why the card shows "Preparing
effects…" and why the wait is capped at 20 seconds. The measurement is repeatable with `tools/measure-warmup.ps1`.

Incidents 6 to 11 all happened on 2026-12-01, while preparing this delivery. They show the gate's limit: it
proves that the code builds, loads and passes its tests, not that the game is right in a configuration it never
runs. The package, the play test and the export checks are gates too, and each caught something the others could
not.

### 6.3 What no gate can see

Feel, readability, art quality and fun. These are what the 99 validation items are for: each one tells the
designer what to test, step by step, and ends with "Validé / Validé avec changements / À revoir".

---

## 7. The human in the loop

### 7.1 What the designer decides

| Kind of item | Count | Share |
| --- | ---: | ---: |
| Validation of a built feature | 99 | 54 % |
| Choice between options | 49 | 26 % |
| Open question | 31 | 17 % |
| Proposal | 5 | 3 % |
| Feedback | 1 | 1 % |
| **Total** | **185** | |

By area: gameplay 93, animation 43, UI 20, VFX 7, game direction 6, production 5, sound 4, technical direction 3,
AI 2, level design 2.

### 7.2 How often the agents were right

- Of 95 answered validations: 41 validated as built, 27 validated with changes, 16 sent back ("À revoir"),
  11 answered otherwise (questions inside the validation). **About seven in ten builds were usable as delivered
  or after small changes**; one in six needed real rework.
- 142 items carried a recommended option. In about 111 of them (78 %, a text match, so approximate) the answer
  starts with the recommended option. The recommendations are mostly accepted, but the designer overrules one in
  five, which is the point of asking.

### 7.3 When the decisions happen

The decision log has 209 rows. They cluster on working days: 33 on 2026-10-27 (the canon's first day), 24 on
2026-11-03, 15–17 on several days of the second week, then a handful a day once the systems settled. The agents'
work follows the same rhythm (commits: 46 on 2026-11-03, 28 on 2026-11-16).

### 7.4 The designer's time

20 hours a week from 2026-10-26 to 2026-12-01, about 105 hours (designer, W2-PROD-03). Divided by 179 decisions:
**about 35 minutes per decision**, which includes reading the item, playing the build, and the time spent in the
external generators. It is the largest cost of the pipeline (chapter 8) and the one the pipeline is designed to
spend well: the agents do everything that is not a judgement.

---

## 8. Cost per deliverable

All money figures are API-equivalent and come from the laptop sample (chapter 4); the subscription cost is shown
beside them. They are orders of magnitude, not invoices.

| Deliverable | Count | API-equivalent per unit (laptop sample) | Paid per unit (subscriptions, one month) |
| --- | ---: | ---: | ---: |
| Decision recorded (November–December rows) | 159 | ~1.80 USD | ~0.13 USD + 0.12 EUR |
| Commit (2026-11-01 to 12-01) | 203 | ~1.40 USD | ~0.10 USD + 0.09 EUR |
| Automation test (whole project) | 213 | ~1.35 USD | — |
| One course pipeline run | 6 runs | 1.81–7.51 USD | included |
| The playable build (package + controls card + effect warm-up), one day | 1 | part of 2026-12-01's 364 calls | included |

What one more spell costs, from the record: a spell such as Rot or Hunger took about one working session (a day of
the designer's time with the agents), produced its C++ with tests, its data asset by script, its VFX through the
VFX lab and Blender scripts, and one to three validation items. At the laptop's average of about 18 USD of
API-equivalent per day with activity (288 USD over 16 such days), a spell costs in the order of **10–20 USD of model usage and 3–6 designer hours**. The hours, not the tokens, decide
how many spells the demo can have.

---

## 9. Optimisation levers

| Lever | Status | Effect |
| --- | --- | --- |
| Small inbox edits done by the session instead of a Review Desk run | Done 2026-11-03 | ~65,000 tokens saved per small edit |
| Recorded replays of the course pipelines (`--replay`, `--self-test`) | Done (A4–A6) | Re-checking a run costs nothing; the replays were re-run on 2026-12-01 to validate the public export |
| Prompt caching | Automatic in Claude Code | 98 % of tokens are cache reads, priced at 5 % of fresh input; without the cache the laptop's month would cost about ten times more (~3,000 USD instead of ~288) |
| Reading-heavy work in cheaper sub-agents | Under-used (26 calls) | Searches and audits on Sonnet or Haiku would keep the orchestrator's context short; cache reads scale with context length |
| Shorter sessions, a fresh session per task | Partly (sessions hand over through `HANDOFF.md`) | Same reason: the average call re-reads ~426,000 tokens |
| Headless scripts instead of live editor steps | Done for assets | Deterministic, cheap, rerunnable; the MCP is kept for play tests |
| A paid image or sound API | Not done | Removes the quota waits; moves the cost from time to money |
| Lower effort for routine edits | To try | Fewer output tokens; output is only 11 % of the cost, so the gain is small |

**The ranking that matters.** On this pipeline the money is in cache reads, and cache reads follow context length.
The two levers that act on it — delegating reading to sub-agents and keeping sessions short — are the cheapest to
apply and the most under-used. Output tokens are only 11 % of the spend, so writing less code would save little.

---

## 10. Risks

### 10.1 Licensing

Mixamo forbids republishing its files (W1-ANIM-41): the raw FBX are kept out of git (`SourceArt/`), and the game
repository stays private because `Content/` holds the imported animations. Audio found in an early proposal folder
came from a sound library of unknown licence and is left out of the public export. Cinzel, the UI font, is under
the SIL Open Font License, which allows it in the game and on the cover.

### 10.2 Privacy

The public export checks every text file for e-mail addresses, keys and the designer's local user folder, and
replaces the folder (chapter 6.2, incident 11). The Claude Code transcripts used for chapter 4 stay on the machine;
only the totals are published.

### 10.3 Security

No API key is stored in the repository (checked by the export). The agents run with the designer's permissions on
his machines; the gate and the rules restrict what they may do (never kill the editor, never mass-move assets or
delete files without the designer's go, never push without being asked).

### 10.4 Lock-in and reproducibility

- **Vendor.** The agents are Claude Code sub-agents; the rules are plain markdown, the gate is PowerShell, the
  assets are made by Python against Unreal's API. Moving to another model provider would mean rewriting the
  agent files' front matter and the hooks' wiring, not the pipeline.
- **Quotas.** The free tiers of ChatGPT and ElevenLabs, and the Pro plan's usage limit, set the pace (chapter 4.4).
- **Reproducibility.** The game builds from git on any machine with Unreal 5.8, except that re-running the
  animation import scripts needs the git-ignored `SourceArt/` folder. The public export
  (`export-pipeline.ps1`) contains everything except licensed assets, binaries and audio; its manifest lists what
  it left out.

---

## 11. Recommendations and roadmap

Ranked by what they save or protect, for the remaining weeks of the demo:

1. **Delegate reading.** Send searches, inventories and audits to Sonnet or Haiku sub-agents and keep the
   orchestrator for decisions and code: the largest token saving available (chapter 9).
2. **Gate the game build too.** Build the Development game target once a day, and play the packaged build after any
   change to start-up, menus or effects: two of the day's incidents were invisible to the editor-only gate.
3. **Sort the review page by what blocks work.** Shortens the designer's queue without adding items.
4. **Record a bundled PSO cache** before the final build: the warm-up compiles effects at start; a cache recorded
   from a play-through would also cover materials only reached in rare situations.
5. **Consider an audio API key** for the Sound Designer, keeping the designer's choice among three candidates.
6. **Keep the public export in step** (`export-pipeline.ps1` before each course deliverable) and keep the private
   repository as the source of truth.

---

## Appendix A — Raw token data (laptop, 2026-11-01 to 2026-12-01)

From `data/token-usage-pc-portable-2026-12-01.md`:

| Day | API calls | Output tokens |
| --- | ---: | ---: |
| 2026-11-01 | 6 | 2,259 |
| 2026-11-06 | 95 | 41,531 |
| 2026-11-07 | 132 | 93,792 |
| 2026-11-08 | 174 | 282,539 |
| 2026-11-12 | 5 | 2,210 |
| 2026-11-13 | 210 | 204,868 |
| 2026-11-14 | 110 | 140,716 |
| 2026-11-15 | 201 | 143,253 |
| 2026-11-18 | 24 | 9,426 |
| 2026-11-19 | 82 | 94,127 |
| 2026-11-20 | 7 | 8,008 |
| 2026-11-22 | 70 | 96,274 |
| 2026-11-23 | 42 | 28,478 |
| 2026-11-24 | 3 | 400 |
| 2026-11-30 | 230 | 193,687 |
| 2026-12-01 | 364 | 332,384 |

## Appendix B — How the spend is measured

`tools/usage.py` reads the session transcripts Claude Code keeps on each machine (`~/.claude/projects/<project>/`,
one JSON line per event, sub-agents in their own files). It counts every API response once (message id plus request
id: a response is logged once per content block), sums input, output, cache-write and cache-read tokens per model
and per role (orchestrator or sub-agent), and prices them with the public rates of chapter 4.1. Cache writes are
priced twice: at the one-hour rate Claude Code uses, and at the five-minute rate as a lower bound. Run it with
`python -I tools/usage.py ~/.claude/projects/<project folder>`; it uses the standard library only.

The other tools of this folder: `tools/measure-warmup.ps1` runs a packaged Development build on the test level and
reads the warm-up lines and the unprepared-PSO count from its log (chapter 6.2); `tools/md2html.py` turns this
Markdown into the printable page from which the PDF is made (Chrome's print-to-PDF), with the standard library only.

## Appendix C — Agent roster

| Agent | Model | Role |
| --- | --- | --- |
| Main session | Opus (session model) | Orchestrator: reads the rules, the canon and the plan, builds, delegates |
| Gameplay Programmer | Opus | All gameplay in C++, a test for every numbered rule |
| UI Designer | inherit | Four mockups per screen, then the widget |
| Animation Scraper | Sonnet | Finds animations, gets them validated, retargets them |
| Technical Director | Opus | Checks that the systems fit together and run well |
| Game Director | Opus | Reviews work against the GDD; the critic of the course pipelines |
| Game Feel Director | Sonnet | Readable, polished feedback for every action |
| AI Director | Opus | Enemy and soldier behaviour, in stages |
| Level Designer | Opus | Rooms, fights, onboarding |
| Balance Analyst | Sonnet | Simulates the numbers before they are built |
| Sound Designer | Haiku | ElevenLabs prompts and the sound tracker |
| Music Director | Sonnet | Music with AI tools |
| Environment Scraper | Sonnet | Environment assets, validated before import |
| Producer | Sonnet | The seven-week plan and its cut list |
| Machine Coordinator | Haiku | Git sync between the three machines |
| Review Desk | Sonnet | The review inbox (heavy edits only since 2026-11-03) |

## Appendix D — Review statistics

185 items (86 in week 1, 99 in week 2), 179 answered, 6 pending on 2026-12-01. Items by agent: Gameplay Programmer
77 (plus 16 shared with another agent), Animation Scraper 18, the main session on animation 16, Game Director 13,
UI Designer 12, Game Feel Director 7, Producer 4, Level Designer 4, Sound Designer 3 (plus 2 from the main
session), AI Director 1 (plus 2 shared). Computed from `review/inbox.js` and `review/decisions.md`.

## Appendix E — Glossary

- **Canon** — `canon.md`, the validated rules and numbers; an agent never contradicts it.
- **Data asset** — an Unreal asset holding numbers and references (e.g. `DA_Variants`); the designer tunes the game
  there without code.
- **Blueprint subclass** — a thin asset child of a C++ class that only assigns meshes, sounds and effects.
- **Headless** — Unreal run without a window (`UnrealEditor-Cmd -nullrhi`), driven by a Python script.
- **MCP** — Model Context Protocol: the editor exposed as tools an agent can call.
- **PIE** — Play-In-Editor.
- **PSO** — pipeline state object: the GPU's compiled combination of shaders and render state for one material on
  one kind of mesh. Compiled on first use in a packaged game unless warmed up or recorded.
- **Cache read / cache write** — prompt caching: a request that repeats an earlier prefix reads it from cache at a
  fraction of the input price; writing the cache costs more than plain input.
- **Gate** — the verify hook that runs when an agent stops (chapter 6.1).
