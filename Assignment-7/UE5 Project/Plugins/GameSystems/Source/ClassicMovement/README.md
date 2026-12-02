# ClassicMovement (GameSystems plugin module)

A `UCharacterMovementComponent` with "classic MMO" movement rules the engine does not have:

- **Backpedal cap**: on the ground, input that points behind the character's facing (straight back or
  diagonally back) is capped at `BackpedalSpeed`; forward and pure sideways strafe keep `MaxWalkSpeed`.
  Only applies when `bOrientRotationToMovement` is false (a character that turns toward its movement never
  walks backward). `BackpedalSpeed` 0, or equal to / above `MaxWalkSpeed`, = no cap.
- **Turn to run backward** (`bTurnToRunBackward`): for a character that faces its view
  (`bUseControllerRotationYaw` true), input more than `TurnAroundAngle` degrees away from the view direction
  turns the character toward its movement at `TurnAroundRotationRate` deg/s (0 = instant): it runs toward the
  camera instead of walking backward. When the backward input stops it turns back toward the view at the same
  rate, then the controller drives it again. Forward and strafe (angle <= `TurnAroundAngle`) keep facing the
  view. The facing only changes on the ground (in the air it keeps the take-off facing).
  `SnapFacingToView()` faces the view at once (e.g. to fire at the crosshair); if the input still points
  backward, the character turns toward its movement again from there.
- **Per-character terminal fall speed**: falling speed along gravity is capped at `TerminalFallSpeed`
  instead of the physics volume's `TerminalVelocity` (engine default 4000 cm/s). 0 = engine behaviour.

Everything else (run speed, jump velocity, gravity scale, air control, acceleration, braking) is the engine's
own `UCharacterMovementComponent` settings: set them from your data.

## Plug it into a project
1. Enable the `GameSystems` plugin; add `"ClassicMovement"` to your module's dependencies.
2. In your character's constructor, swap the movement component class:
   ```cpp
   AMyCharacter::AMyCharacter(const FObjectInitializer& ObjectInitializer)
       : Super(ObjectInitializer.SetDefaultSubobjectClass<UClassicCharacterMovementComponent>(ACharacter::CharacterMovementComponentName)) {}
   ```
3. Set `BackpedalSpeed`, `TerminalFallSpeed` and the turn-around settings (from your data asset), plus the
   engine settings.
4. If you use the turn-around: the controller turns a view-facing character every frame, so skip its yaw while
   the component overrides the facing:
   ```cpp
   void AMyCharacter::FaceRotation(FRotator NewControlRotation, float DeltaTime)
   {
       const UClassicCharacterMovementComponent* Move = Cast<UClassicCharacterMovementComponent>(GetCharacterMovement());
       if (Move && Move->IsOverridingViewFacing())
       {
           NewControlRotation.Yaw = GetActorRotation().Yaw;
       }
       Super::FaceRotation(NewControlRotation, DeltaTime);
   }
   ```

"No air control" (trajectory locked at take-off) needs no code: `AirControl = 0`,
`AirControlBoostMultiplier = 0`, `FallingLateralFriction = 0`, `BrakingDecelerationFalling = 0` and
`bUseSeparateBrakingFriction = false` (a separate braking friction would also brake in the air).

## API
- `BackpedalSpeed`, `TerminalFallSpeed`, `bTurnToRunBackward`, `TurnAroundAngle`, `TurnAroundRotationRate`
  (EditAnywhere, BlueprintReadWrite).
- For animation (BlueprintPure): `IsBackpedaling()`, `GetFacingState()` (`EClassicFacingState`: FaceView,
  FaceMovement, ReturningToView), `IsRunningBackwardTurned()`, `IsTurningAround()` (still rotating toward the
  turn-around target: hook a pivot here), `GetFacingDeltaYaw()` (signed degrees left to turn),
  `IsOverridingViewFacing()`.
- `SnapFacingToView()` (BlueprintCallable).
- `ComputeGroundSpeedCap(Input, Facing, RunSpeed, BackpedalSpeed)` and
  `IsInputBehindView(Input, View, AngleDegrees)`: the rules as pure functions.
- `GetTerminalFallSpeed()`.

## Tests
`GameSystems.ClassicMovement.*`.

## Dependencies
Core, CoreUObject, Engine.
