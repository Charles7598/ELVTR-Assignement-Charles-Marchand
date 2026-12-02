# Health (GameSystems plugin module)

Whole-number health. Damage and healing are rounded down to whole numbers before they apply.
Listens to the engine's damage (`UGameplayStatics::ApplyDamage` -> `OnTakeAnyDamage`), so any damage
source works without knowing this component.

## Plug it into a project
1. Enable the `GameSystems` plugin; add `"Health"` to your module's dependencies.
2. Add a `UHealthComponent` to any actor and give it a `UHealthConfig` asset (`MaxHealth`).
3. Deal damage with `UGameplayStatics::ApplyDamage` or `ApplyDamage(Amount, Instigator)` directly.

## API
- `ApplyDamage(RawAmount, Instigator)` -> whole damage applied; `Heal(RawAmount, Instigator)`;
  `ResetToMax()`; `Revive()`; `SetMaxHealthMultiplier(Multiplier)` (max = config x multiplier, rounded down;
  health keeps its fraction, e.g. a units grade and rank).
- `GetHealth()`, `GetMaxHealth()`, `GetHealthPercent()`, `IsDead()`.
- Events (BlueprintAssignable): `OnHealthChanged(OldHealth, NewHealth, MaxHealth, Instigator)`,
  `OnDamaged(Amount, Instigator)` (fires for every hit, even one rounded down to 0),
  `OnDeath(Killer)`, `OnRevived()`.

## Tests
`GameSystems.Health.*`.

## Dependencies
Core, CoreUObject, Engine.
