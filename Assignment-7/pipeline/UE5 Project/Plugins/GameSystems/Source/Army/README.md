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
| `NumGroups` command groups; a member can be in several, or none; no size limit | `SetInGroup`, `ClearGroupsOf` |
| A member that leaves the army leaves its groups | `RemoveMember`, `Clear` |
| One group selected at a time; selecting it again clears the selection | `SelectGroup` |
| An order given to a group goes to each member; a member in two groups follows the last order it got | `IssueGroupOrder` |
| A member that leaves the army forgets its order | `RemoveMember`, `Clear`, `ClearOrderOf` |

## Events
`OnMemberJoined(Member)`, `OnMemberLeft(Member)`, `OnGroupChanged(Member, Group)`, `OnGroupSelected(Group)`, `OnGroupOrder(Group, Order, NumMembers)`.

## Group queries
`IsInGroup`, `GetGroupsOf`, `GetGroupMembers`, `GetSelectedGroup`, `GetOrderOf` (orders: `EArmyOrder` None, Attack + Target, Protect, Move + Location; what a member does with it is the game's).

## Queries
`IsMember`, `GetMembers`, `GetNumMembers`, `IsFull`, `GetFreePlaces`, static `FindArmy(Owner)`.

## Tests
`GameSystems.Army.*`.

## Dependencies
Core, CoreUObject, Engine.
