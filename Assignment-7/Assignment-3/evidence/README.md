# Evidence: the crew on real work

Everything here can be opened and checked from this folder alone. To re-check it (Windows PowerShell, no login,
no network, no Unreal):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File check.ps1
```

Expected last line: `14/14 checks passed`.

## Three recorded crew runs

Each trace is made from the Claude Code transcript of the subagent (`~/.claude/projects/<project>/<session>/subagents/`)
by [tools/make_trace.ps1](tools/make_trace.ps1): the brief the orchestrator sent, then every tool call the agent made
with its input and its result.

| Run | Agent | What it did | Proof |
| --- | --- | --- | --- |
| [1](run-1-machine-coordinator/trace.md) | Machine Coordinator | Hand-over from pc-fixe (2026-11-11): commit and push so the work continues on another account | Trace; commit `69b89a8` in the repo history |
| [2](run-2-machine-coordinator/trace.md) | Machine Coordinator | Hand-over to the laptop (2026-11-13): commit the designer's files, push, report what the laptop must do on pull | Trace; commit `dbb6dbe` in the repo history |
| [3](run-3-sound-designer/report.md) | Sound Designer | Updated the game's sound tracker for 3 new enemies and 5 new spells: 18 new sound rows with ElevenLabs prompts, 7 questions for the designer instead of guesses (2026-11-16) | Inputs before the run, trace, output file, diff, the agent's report, the orchestrator's checks |

Run 3 is the content run the review asked for: a small real task, run on purpose, recorded end to end. Its output is
the live sound tracker (`review/sons.csv`) that the Sound Designer keeps for the game, and its 7 questions went into
the designer's review inbox (item W2-SND-01), the crew's single human channel.

## An external board, pulled in

The Rank Odds board is a claude.ai artifact with its own database (shared with the designer). Its 20 tiers (enemy
count, rank odds, grade odds) and its Spirit economy are copied here as JSON: [boards/rank-odds/](boards/rank-odds/).
The game reads these numbers: `DA_StatGrades_Tier1` (grades S 5 %, A 60 %, B 35 %) comes from tier 1, and the Raise
costs from the economy document; the automation tests `DarkTouch.Army.CorpseShowsNameRankAndGrades` and `DarkTouch.Army.SpellAndSpiritNumbers` check them.

The Sound board is the tracker itself (`review/sons.csv`), snapshotted before and after run 3.

## What is not proven here

`Agentic Documentation/data/mob-names.csv` (200 names) came in with the very first commit of the project
(`3582653`, 2026-10-27), before run transcripts were kept. No trace ties it to a crew run, so this folder does not
claim one.
