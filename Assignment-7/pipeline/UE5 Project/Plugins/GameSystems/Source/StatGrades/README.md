# StatGrades (GameSystems plugin module)

Hidden grades per stat (S, A, B), rolled once per unit. Reusable: what a stat does (health, damage, speed...) is the
game's; this module only keeps the grades, their odds and their multipliers.

## Plug it into a project
1. Add `"StatGrades"` to your module's dependencies.
2. Make a `UStatGradesConfig` asset: the graded stats (id + display name), the odds, the multipliers.
3. Add a `UStatGradesComponent` to the unit, give it the config, call `Roll(Seed)` when the unit appears.
4. Read `GetMultiplier(StatId)` where the game computes the stat.

## Rules
| Rule | Where |
| --- | --- |
| One grade per graded stat, drawn independently with the odds' weights | `RollWith`, `FStatGradeOdds::Roll` |
| A weight of 0 never rolls; all weights 0 = A | `FStatGradeOdds::Roll` |
| Multipliers per grade (default S 1.25, A 1, B 0.75) | `FStatGradeScale` |
| A stat that is not graded counts as A | `GetGrade`, `GetMultiplier` |
| Same seed, same grades | `Roll` |

## Queries
`GetGrade`, `GetMultiplier`, `CountGrade`, `HasGrades`; `UStatGradesConfig::GetGradeText`.

## Tests
`GameSystems.StatGrades.*`.

## Dependencies
Core, CoreUObject, Engine.
