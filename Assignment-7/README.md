# Assignment 7 — Complete AI Dev Pipeline: *Dark Touch*

*Dark Touch* is a dark-fantasy action roguelike in Unreal Engine 5.8. One designer, no hand-written code: every
gameplay rule is C++ written by a crew of Claude Code agents, every number lives in a data asset, and every design
decision goes through one review page. This folder is the pipeline, the proof that it runs, and its audit.

| Deliverable | Link |
| --- | --- |
| **Playable build** | https://logoshelio.itch.io/dark-touch — Windows 10/11: download, unzip, run `DarkTouch.exe` (1 min 20 s from the click to playing, measured) |
| **Video of the pipeline running** | https://youtu.be/e6pQw-A5Ya0 — English subtitles in [`video/`](video/) |
| **Pipeline source code** | [`pipeline/`](pipeline/) (this folder) |
| **Integration Breakdown & Automated Flow** | [`submission-texts.md`](submission-texts.md) |
| **Pipeline audit & cost analysis** | [`audit/pipeline-audit.pdf`](audit/pipeline-audit.pdf) — 22 pages |

## What the video shows

The designer asks the agent to unlock one spell variant (*Executioner's Lance*) at level 1 instead of 10. The agent
edits `make_variants.py`, Unreal runs headless and rewrites the data asset `DA_Variants`, the 18 Variants tests pass,
and the Builds screen shows the change in play. No one opens the data asset or wires anything by hand.

## The flow

```text
  designer's decision (review page)  ──>  canon.md (every validated rule and number)
                                               │
       ┌───────────────────────────────────────┼───────────────────────────────────────┐
       v                                       v                                       v
 1. C++ (types and rules)          2. headless Unreal Python              3. live editor through MCP
 Source/DarkTouch/,                Tools/Python/make_*.py                 Blueprint subclasses, compile,
 Plugins/GameSystems/<Module>/     run_ue_python.ps1 -> UnrealEditor-Cmd  save, Play-In-Editor, read the log
 + an automation test per rule     writes .uasset files, PY_FAIL fails
       └───────────────────────────────────────┼───────────────────────────────────────┘
                                               v
     GATE (.claude/hooks/verify.ps1, every time an agent stops): build, crash reports, editor log;
     213 automation tests; after 3 failed tries the agent must report the exact error, never hide it
                                               v
                    a "validation" item on the review page -> the designer plays it
```

## What is in this folder

| Path | What it is |
| --- | --- |
| `submission-texts.md` | Target engine, Integration Breakdown, Automated Flow Description |
| `audit/` | The audit (PDF and Markdown), the raw token data, and the tools that measured it: `tools/usage.py` (token spend from Claude Code's transcripts), `tools/measure-warmup.ps1` (effect warm-up in a packaged build), `tools/md2html.py` (the PDF) |
| `video/` | English subtitles of the video (`.srt`) |
| `playable-build/` | The itch.io cover and `make_cover.ps1`, which generates it from the game's own menu art |
| `pipeline/CLAUDE.md` | The rule book every agent reads first: C++ first, numbers in data, the verify loop, the 3-tries rule |
| `pipeline/.claude/agents/` | 14 agent definitions (role, model, rules); the 15th, the Review Desk, is `pipeline/review/review-desk.agent.md` |
| `pipeline/.claude/hooks/` | `verify.ps1` (the gate), `coordinator.sh` (syncs the designer's three machines), `test-verify.ps1` |
| `pipeline/.claude/scripts/` | `build.ps1`, `launch-editor.ps1`, `close-editor.ps1`, `run-tests.ps1`, `package.ps1` (the itch.io build), `export-pipeline.ps1` (this folder) |
| `pipeline/review/` | The single review page (`index.html` + `inbox.js`), every decision (`decisions.md`), the sound tracker (`sons.csv`), the image prompts |
| `pipeline/Agentic Documentation/` | The agents' shared memory: `canon.md`, `open-questions.md`, `art-direction.md`, the GDD |
| `pipeline/UE5 Project/Source/DarkTouch/` | The game module: all gameplay C++ and its tests |
| `pipeline/UE5 Project/Plugins/GameSystems/` | 17 reusable modules (Casting, Army, Variants, EffectWarmUp, UIKit…), each with a README; never references the game |
| `pipeline/UE5 Project/Tools/Python/` | 113 editor scripts, 63 of which create or import assets headless (`make_variants.py` is the one in the video) |
| `pipeline/EXPORT-MANIFEST.txt` | What this export left out, and why |

Paths in the documents (`.claude/…`, `review/…`, `UE5 Project/…`) are relative to `pipeline/`.

## What is not here, on purpose

The game's assets (meshes, animations, textures, sounds, levels) stay in a private repository: several are under
licences that forbid republishing the files (Mixamo). The review page's mockup images are left out to keep the
folder small; the page and every decision are here. The export checks every file for keys, e-mail addresses and
local user paths before it is published.

## Earlier assignments

The course pipelines that the audit measures are at the root of this repository: `Assignement #3` (the agent crew),
`Assignment#4.zip` (content pipeline with a critic loop), `Assignment-5` (goal-oriented coding agent) and
`Assignment-6.zip` (style-guide agent).
