# Aiming (GameSystems plugin module)

Crosshair aiming for third-person games. Traces from the camera through the crosshair screen position
(data: screen centre by default, or e.g. above the character's head),
lets a pluggable resolver pick the aim point, and gives the direction from a spell-origin socket (hand)
to that point.

## Plug it into a project
1. Enable the `GameSystems` plugin; add `"Aiming"` to your module's dependencies.
2. Add a `UAimingComponent` to the player pawn and give it a `UAimingConfig` asset.
3. Make resolver assets (`UAimResolver_Raw`, `UAimResolver_SoftTarget`, or your own subclass of
   `UAimResolver`) and list them in the config. `CycleResolver()` switches between them.
4. Implement `IAimTargetable` (C++) on actors that aim assist may lock onto.
5. Spells call `GetAimOrigin()` and `GetAimDirectionFromOrigin()`; the HUD can call `ComputeAim()`.

## Data
| Asset | Fields |
| --- | --- |
| `UAimingConfig` | `TraceDistance`, `CrosshairScreenPosition` (0..1 of the viewport), `FallbackFieldOfView`, `FallbackAspectRatio`, `TraceObjectTypes`, `OriginSocketName`, `Resolvers`, `DefaultResolverIndex` |
| `UAimResolver_SoftTarget` | `MaxAngleDegrees`, `MaxDistanceFromRay`, `MaxTargetDistance` |

## Interfaces and events
- `IAimTargetable`: `IsAimTargetable()`, `GetAimTargetPoint()`.
- `OnResolverChanged(Index, Name)` (BlueprintAssignable).
- Crosshair position, single source of truth for the HUD: `GetCrosshairScreenPosition()`,
  `OnCrosshairScreenPositionChanged(Position)`, `SetCrosshairScreenPosition()` (runtime override). The HUD anchors its
  crosshair widget there; the aim ray goes through the same point (deprojected through the viewport, or
  `ComputeScreenRayDirection` when there is none).

## Tests
`GameSystems.Aiming.*`: resolver logic is pure (`Resolve(Query, Candidates)`), tested without a world.

## Dependencies
Core, CoreUObject, Engine.
