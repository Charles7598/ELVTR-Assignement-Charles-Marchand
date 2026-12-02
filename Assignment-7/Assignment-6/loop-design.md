# Assignment 6 — Style Guide Agent: loop design (proposal, waiting for the designer's go)

Status: **validated and built** (designer, 2026-11-22, inbox W2-GD-01: content A, B and D; W2-GD-02: English). This
is the plan as proposed; what was built and run is in [README.md](README.md). Changes made while building: the
Generator gets the GDD sections but not the rules; the Evaluator also gets each rule's source lines and canon.md;
the "existing texts" seed became one hand-written generic control draft.

## The loop

```text
style-guide.md (51 rules, each with its source file:line)  -->  style-guide.json (same rules, machine-readable)
                                   |
   brief (task + the GDD sections it touches)
                                   v
GENERATOR  ----------->  draft v0
                                   v
EVALUATOR, two halves, on every rule:
   - [auto] rules: Python (hex codes in the tables, the 200-name list, final spell names, retired names,
     canon numbers, Cel'ardor spelling, banned "shop / coins / mana", anchor count)      -> score 0-10 + reason
   - judged rules: a separate Claude call with the style guide only, fresh context      -> score 0-10 + reason
     each reason quotes the offending words and the rule's source line; N/A when the text does not touch it
                                   v
SCORE = weighted mean of the applicable rules x 10  (weights 3 / 2 / 1)
                                   v
   SCORE >= 90 and no applicable rule below 7  ->  ACCEPTED
   otherwise                                     ->  REFINER
                                   v
REFINER: a third call. It gets the draft, ONLY the failing rules (score, reason, quoted words, the cited source
lines), and must fix those spans and leave the rest unchanged. Returns draft v(n+1) and a change list.
                                   v
back to the EVALUATOR ... at most 5 refinement rounds
```

**No human in the loop.** The agent never stops to ask. A text that invents the entity or a faction (SET-03) is not
sent to the designer: the Refiner must remove the invention. If round 5 still misses the threshold, the run ends with
`BEST_EFFORT`, keeps the best-scoring version, and the report shows which rules still fail. That is a result, not a question.

**Guards against a loop that games itself:**
- **Regression guard:** if a refined draft scores lower than the best one, it is dropped; the Refiner is told which
  rule it broke and tries again from the best one.
- **No grading by the writer:** Generator, Evaluator and Refiner are three separate calls with separate system
  prompts; the Evaluator never sees the Refiner's change list, only the text.
- **Diff check (Python):** the Refiner may only change the flagged spans; lines it touched that no rule flagged are
  listed in the report.
- **Stable scores:** the Evaluator runs at temperature 0, with the rule list in a fixed order; the auto rules are
  deterministic.

## What it produces (designer's choice in W2-GD-01)

Everything is a proposal written into `Assignment-6/outputs/`, never into the game.

| Option | Output | Rules it exercises most |
| --- | --- | --- |
| A | **Tooltips for the 12 spells** (name, one-line description, the canon numbers) | SPL-01..13, NAM-03, UI-01 |
| B | **Bestiary entries for the 6 roster types** (Guard, Mage, Rogue, Tank, Blademaster, Berserker), as an enemy and once raised | CHR-06..09, PAL-02..07, SET-03/04 |
| C | **GPT image prompts** for the 6 raised soldiers (summon palette + rank aura), like the Swap / Rot / Hunger / Frenzy concepts | PAL-01..09, CHR-08, SET-08 |
| D | **Loading-screen tips** (10), teaching the rules in the game's words | SPL-12/13, SET-06/07, NAM-01..04 |

**Seed input to prove the Refiner works:** besides new content, the loop also takes 3 existing texts of the repo that
drift from today's canon (for example the Deathbolt line of `GDD-full.md:150` with its 1.75 s, and a deliberately
generic "necromancer" draft written without the guide), so the recorded run shows violations found, scored and fixed.

## How it runs (same as Assignment 5)

- One Python script, `style_agent.py`, standard library only.
- Model calls through a logged-in Claude Code: `claude -p --model … --tools ""` (text in, text out), as `agent.py` does in A5.
  Generator and Refiner: the project's own agent files as system prompts (Game Director for B and D, Concept Artist
  from A4 for C, UI Designer for A). Evaluator: Opus, a system prompt holding only the style guide and the scoring rubric.
- Modes: `--live`, `--replay <run>` (same loop on recorded replies, no login), `--self-test` (the auto rules and the
  loop with a scripted model).
- Evidence in the folder (A3 lost a point for this): `runs/<run>/recordings/` (each request, reply, model, cost),
  `journal.json` (every round: per-rule score, reason, decision), the final outputs, `sources/` (copies of the
  documents read), `verification/` (self-test and replay from an isolated copy), and a README with a score table per
  round and before / after examples.

## How it differs from Assignment 4

A4 had a generator and a critic that gave one tone mark out of 5 and could stop with `NEEDS_DESIGNER`. A6 has a written,
sourced style guide; a score **and a reason for each rule**; a separate Refiner that fixes only what was flagged; and
it never hands the decision to a human.
