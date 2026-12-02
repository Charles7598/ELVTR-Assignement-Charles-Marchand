# Assignment 7 — texts ready to paste

Final, 2026-12-02. All links are filled in.
Every number below was read from the repository on 2026-12-01.

---

## Playable link

https://logoshelio.itch.io/dark-touch — Windows 10/11. Download, unzip, run `DarkTouch.exe`. No installer, no account.

## Pipeline repository

https://github.com/Charles7598/ELVTR-Assignement-Charles-Marchand/tree/main/Assignment-7

## Video

https://youtu.be/e6pQw-A5Ya0 — the pipeline turns a design decision into a data asset, a Builds screen entry and a
changed spell in play, without anyone opening the editor by hand.

## Pipeline audit & cost analysis

https://github.com/Charles7598/ELVTR-Assignement-Charles-Marchand/blob/main/Assignment-7/audit/pipeline-audit.pdf
— 22 pages: architecture, measured token spend and money paid, stage-by-stage audit, 11 real incidents,
the human in the loop, cost per deliverable, optimisation levers, risks, recommendations.

---

## Integration Breakdown

**Target engine:** Unreal Engine 5.8 (C++ game module + a reusable C++ plugin, `GameSystems`, with 17
modules: 14 runtime, 3 editor tools). The playable build is a packaged Windows (Shipping) build of the same project.

**What the pipeline is.** *Dark Touch* is built by a crew of 15 Claude Code agents (an Opus orchestrator, a
Gameplay Programmer, UI Designer, Sound Designer, Animation Scraper, Level Designer, Technical Director, a
Review Desk and others), each defined as a markdown file in `.claude/agents/`. They share one memory — the
game's canon (`canon.md`: every validated rule and number), the GDD and the open questions — and one rule
book (`CLAUDE.md`). The human designer makes every design decision on a single review page
(`review/index.html`); 183 decisions have gone through it so far.

**Three ways agent output reaches the engine — none of them needs a person to reformat anything:**

| Path | When | How | What it produces |
| --- | --- | --- | --- |
| 1. C++ source | Every game rule | The agent writes UE-style C++ (`UCLASS`, `UPROPERTY`) in `Source/DarkTouch/` or a `GameSystems` module, plus an automation test for every rule with a number. `build.ps1` compiles it with Unreal Build Tool | ~86,000 lines of C++, 213 automation tests |
| 2. Headless Unreal Python | Data assets, imports, level edits, editor closed | The agent writes a Python script against Unreal's `unreal` API; `run_ue_python.ps1` runs it in `UnrealEditor-Cmd` with no window (`-nullrhi -unattended`) and fails on any `PY_FAIL` line | `.uasset` files written straight into `/Game/DarkTouch/` (63 asset-making scripts: data assets, sound and icon imports, animation retargeting, test rooms) |
| 3. Live editor via MCP | Blueprint subclasses, property edits, play tests, editor open | Epic's Model Context Protocol plugin exposes the editor as tools: create a Blueprint subclass, set its assets, compile, save, start Play-In-Editor, read the log | Compiled, saved Blueprints; PIE smoke tests; log checks |

**Why the output works in a scene on arrival.** The C++ defines the data types (for example
`UVariantCatalog`, a `UDataAsset`), so a script that fills one is type-checked by the engine itself: a wrong
field name or type stops the script, it does not produce a broken asset. Every number lives in a data asset,
never in code, so the designer can retune the game in the editor without an agent. Blueprints are thin
subclasses that only assign meshes, sounds and effects.

**What checks it.** A Claude Code hook (`.claude/hooks/verify.ps1`) runs every time an agent tries to finish.
It rebuilds changed C++, looks for new crash reports and scans the editor log for new errors; on any of them
the agent is sent back to fix it, and after 3 failed tries it must stop and write the exact error to the
designer instead of hiding it. The automation tests (`GameSystems.<System>.<Rule>`,
`DarkTouch.<Feature>.<Rule>`) are the judges for every numbered rule.

**External generators.** Concept art (ChatGPT image generation) and sound effects (ElevenLabs) are produced
by the designer from prompts the agents write (the sound tracker `review/sons.csv` holds 66 prompts with
duration, loop and prompt-influence settings). The import and the wiring are automated: `import_sounds.py`
turns a folder of audio files into `SoundWave` assets named after the tracker, and the game's data assets
point to them. This hand-off is the one manual step in the chain; it is deliberate, because the designer
judges sounds and images by ear and eye.

---

## Automated Flow Description

Example from the live project: the 26 spell variants of the Builds screen (2026-11-30). The video shows this
flow running live: the agent changes one unlock level in `make_variants.py`, Unreal rewrites `DA_Variants`
headless, the 18 Variants tests pass, and the Builds screen shows the change in play.

1. **Decision.** The designer fills in the variant list on the review page (items W2-GD-05 and W2-GD-06).
   The session records the answers in `review/decisions.md` and writes the settled rules into `canon.md`.
2. **Types (C++).** The Gameplay Programmer adds a `Variants` module to the `GameSystems` plugin:
   `UVariantCatalog` (data asset: id, spell, name, text, tint, unlock level of every variant; the slots),
   `FVariantLoadout` (the player's saved choices) and `UVariantLoadoutLibrary` (the loadout rules). The game
   module applies each variant to its spell. Tests: `GameSystems.Variants.*` and 7 `DarkTouch.Variants.*`.
3. **Data (agent-written script).** The agent writes `Tools/Python/make_variants.py`: the 26 variants and
   12 spells as plain Python tables taken from the canon.
4. **Into the engine, headless.** `run_ue_python.ps1 -Script make_variants.py` starts `UnrealEditor-Cmd`
   without a window. The script creates or updates `/Game/DarkTouch/Data/DA_Variants` (a `UVariantCatalog`),
   assigns it, the player's action bar and the equip sound to `DA_MainMenu`, and saves both packages. It is
   safe to run twice; any missing asset raises `PY_FAIL` and the run fails.
5. **In the scene.** Nothing else is done by hand. The main menu map loads `DA_MainMenu`; the Builds screen
   lists the variants from `DA_Variants`; an equipped variant changes its spell in the next run (damage,
   statuses, zones) and shows its own ring and colour accent (`DA_VariantLooks`).
6. **Verification.** `build.ps1` (no warnings in touched files) → `run-tests.ps1` (213/213) → a
   Play-In-Editor smoke test through the MCP → the log is read for `Error|Warning|Accessed None|Ensure`.
   The verify hook blocks the agent's hand-over if any of these fails.
7. **Designer review.** A "validation" item lands on the review page with what to test, step by step
   (W2-GP-61, W2-GP-62). The designer's answer goes back into step 1.

The same chain carries every other content type: `make_six_rooms.py` builds the six combat rooms of the test
level; for a spell's look, an agent-written Blender script (`Tools/Blender/vfx/make_deathbolt.py`) models the
mesh and paints its texture, then `make_deathbolt_assets.py` imports both, builds the material and its
instance and assigns them to the projectile Blueprint; `import_sounds.py` and `import_spell_icons.py` bring generated audio and icons in, and the
`make_*_anims.py` scripts retarget animations to each enemy's skeleton.
