# Engagement (GameSystems plugin module)

Melee spacing: attackers on the same target spread around it instead of stacking on one spot, and agents that stand
too close push apart a little. Cheap on purpose: a few vector operations per agent; a crowd is allowed to overlap.

## How it works
- **Places.** Each target gets a ring of places (radius = where the first attacker wants to stand). As many places as
  fit at `MinSlotSpacing` apart, capped by `MaxSlots`. An attacker claims the free place nearest to it, walks there and
  fights from it. Places are fixed world directions around the target, so they move with it. When every place is
  taken, the next attackers get none (`INDEX_NONE`) and walk straight in.
- **Push.** Registered agents closer than `SeparationRadius` push each other apart, fading to 0 at the radius, up to
  `SeparationStrength` (a fraction of the walk speed). With more than `MaxNeighboursForPush` neighbours inside the
  radius there is no push: a crowd may overlap.

## Plug it into a project
1. Enable the `GameSystems` plugin; add `"Engagement"` to your module's dependencies.
2. Put an `FEngagementSpacingConfig` in each attacker type's data.
3. From the AI: `UEngagementSubsystem* E = World->GetSubsystem<UEngagementSubsystem>()`;
   `RegisterAgent` at BeginPlay / `UnregisterAgent` at EndPlay or death; `ClaimSlot(Self, Target, RingRadius, Config)`
   when it engages, `GetSlotLocation` to move there, `ReleaseSlot` when it stops; add `GetSeparation(Self, Config)` as
   movement input.

## API
- `ClaimSlot`, `ReleaseSlot`, `GetSlotLocation`, `GetSlotIndex`, `GetNumEngaged`.
- `RegisterAgent`, `UnregisterAgent`, `GetSeparation`.
- Pure rules: `ComputeSlotCount`, `ComputeSlotLocation`, `PickNearestFreeSlot`, `ComputeSeparation`.

## Tests
`GameSystems.Engagement.*`.

## Dependencies
Core, CoreUObject, Engine.
