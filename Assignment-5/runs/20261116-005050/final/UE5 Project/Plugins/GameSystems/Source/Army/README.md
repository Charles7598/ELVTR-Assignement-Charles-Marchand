# Army (GameSystems plugin module)

The roster of an army: who serves its owner (raised soldiers, pets...). Reusable: no game code inside; the game
decides what a member does, when it falls and what it costs.

## Plug it into a project
1. Add `"Army"` to your module's dependencies.
2. Add a `UArmyComponent` to the commander (the player) and set `MaxMembers` from your data.
3. `AddMember` when a unit joins, `RemoveMember` when it is dismissed or lost.

## Rules
| Rule | Where |
| --- | --- |
| At most `MaxMembers` members; a full army refuses the next one | `AddMember` |
| An actor is in the roster once | `AddMember` |
| A member keeps its place until removed, alive or fallen | `RemoveMember` |
| A destroyed member no longer counts | `GetMembers`, `GetNumMembers` |

## Events
`OnMemberJoined(Member)`, `OnMemberLeft(Member)`.

## Queries
`IsMember`, `GetMembers`, `GetNumMembers`, `IsFull`, `GetFreePlaces`, static `FindArmy(Owner)`.

## Tests
`GameSystems.Army.*`.

## Dependencies
Core, CoreUObject, Engine.
