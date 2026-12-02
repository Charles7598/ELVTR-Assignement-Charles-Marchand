# Resources (GameSystems plugin module)

A whole-number resource pool with a cap: mana, souls, rage... Reusable: no game code inside.

## Plug it into a project
1. Add `"Resources"` (and `"GameplayTags"`) to your module's dependencies.
2. Add a `UResourcePoolComponent` to the actor, give it a `ResourceTag`, and call `SetMaxValue` from your data asset.
3. Gain with `Add`, pay with `CanSpend` / `Spend`. To make spells cost it, implement the Casting module's
   `ICastCostPayer` in your game and spend from this pool there.

## Rules
| Rule | Where |
| --- | --- |
| Never below 0, never above the cap: extra gain is lost (no overcap) | `Add`, `SetValue` |
| A spend that cannot be paid spends nothing | `Spend` |
| Lowering the cap clamps the value | `SetMaxValue` |

## Events
`OnValueChanged(OldValue, NewValue, MaxValue)`.

## Queries
`GetValue`, `GetMaxValue`, `IsFull`, `CanSpend`, static `FindPool(Actor, Tag)`.

## Tests
`GameSystems.Resources.*`.

## Dependencies
Core, CoreUObject, Engine, GameplayTags.
