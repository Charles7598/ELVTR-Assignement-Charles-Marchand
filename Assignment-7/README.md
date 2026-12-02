# Dark Touch — the AI development pipeline

**Play the game:** https://logoshelio.itch.io/dark-touch (Windows, download, unzip, run; about 1 min 20 s from the
click to playing).
**Watch the pipeline run:** https://youtu.be/e6pQw-A5Ya0

*Dark Touch* is a dark-fantasy action roguelike in Unreal Engine 5.8. One designer, no hand-written code: every
gameplay rule is C++ written by a crew of Claude Code agents, every number lives in a data asset, and every design
decision goes through one review page. This repository is that pipeline. The game's own assets (meshes,
animations, textures, sounds, levels) stay in a private repository: several of them are under licences that forbid
republishing the files.

## The flow in one picture

```text
  designer's decision (review/index.html)  ──>  canon.md (every validated rule and number)
                                                     │
          ┌──────────────────────────────────────────┼──────────────────────────────────────────┐
          v                                          v                                          v
  1. C++ (types and rules)              2. headless Unreal Python                  3. live editor through MCP
  UE5 Project/Source/DarkTouch/         UE5 Project/Tools/Python/make_*.py          Blueprint subclasses, compile,
  Plugins/GameSystems/Source/<Module>/  run_ue_python.ps1 -> UnrealEditor-Cmd       save, Play-In-Editor, read the log
  + an automation test per rule         writes .uasset files, PY_FAIL fails the run
          └──────────────────────────────────────────┼──────────────────────────────────────────┘
                                                     v
                 GATE (.claude/hooks/verify.ps1, every time an agent stops): build, crash reports, editor log;
                 automation tests (213); 3 failed tries -> the agent must report the exact error, never hide it
                                                     v
                         a "validation" item on the review page -> the designer plays it
```

A worked example, the 26 spell variants: the designer fills the variant list on the review page (W2-GD-05/06) →
the rules go into `Agentic Documentation/canon.md` → the `Variants` module of the plugin defines the data types
(`UVariantCatalog`) → the agent writes `UE5 Project/Tools/Python/make_variants.py` → Unreal runs it with no window
and saves `DA_Variants` → the Builds screen and the spells read it in play → `DarkTouch.Variants.*` tests pass →
the designer validates in play (W2-GP-61, W2-GP-62).

## What is where

| Path | What it is |
| --- | --- |
| `CLAUDE.md` | The rule book every agent reads first: C++ first, numbers in data, the verify loop, the 3-tries rule |
| `.claude/agents/` | 14 agent definitions (role, model, rules); the 15th, the Review Desk, is `review/review-desk.agent.md` |
| `.claude/hooks/` | `verify.ps1` (the gate), `coordinator.sh` (syncs the designer's three machines), `test-verify.ps1` |
| `.claude/scripts/` | `build.ps1`, `launch-editor.ps1`, `close-editor.ps1`, `run-tests.ps1`, `package.ps1`, `export-pipeline.ps1` |
| `review/` | The single inbox page (`index.html` + `inbox.js`), every decision (`decisions.md`), the sound tracker (`sons.csv`), prompts, proposals and mockups |
| `Agentic Documentation/` | The shared memory: `canon.md`, `open-questions.md`, `art-direction.md`, the GDD |
| `UE5 Project/Source/DarkTouch/` | The game module: all gameplay C++ and its tests |
| `UE5 Project/Plugins/GameSystems/` | 17 reusable runtime and editor modules (Casting, Army, Variants, EffectWarmUp, UIKit…), each with a README; never references the game |
| `UE5 Project/Tools/Python/` | 113 editor scripts, 63 of which create or import assets headless |
| `Assignment-3` … `Assignment-7` | The course deliverables built on this pipeline: the agent crew, a content pipeline with a critic loop, a goal-oriented coding agent, a style-guide agent, and this assignment's audit and cost analysis |
| `EXPORT-MANIFEST.txt` | What this export left out, and why |

## Running it

You need Claude Code, Unreal Engine 5.8 and Windows. The pipeline expects the full Unreal project (with its
`Content/` folder), which is not public, so this repository is meant to be read and reused, not run as is. The
generic parts run anywhere:
- `UE5 Project/Plugins/GameSystems/` drops into any UE 5.8 project;
- `.claude/hooks/verify.ps1` and the scripts work on any UE5 project (they find the `.uproject` themselves);
- `review/index.html` + `review/review-desk.agent.md` are a reusable review inbox for any project;
- `Assignment-4` to `Assignment-6` each have a `--self-test` and a `--replay` that run with Python alone, no key.

## Cost

The audit with the measured token spend is in `Assignment-7/audit/pipeline-audit.md`, and the script that measures
it is `Assignment-7/audit/tools/usage.py`.
