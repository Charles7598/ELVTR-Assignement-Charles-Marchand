# CameraRig (GameSystems plugin module)

Over-the-shoulder third-person camera driven by data: spring arm offsets, default arm length and
mouse-wheel zoom between a min and a max. The arm follows the controller rotation, so the mouse always
turns the camera.

## Plug it into a project
1. Enable the `GameSystems` plugin; add `"CameraRig"` to your module's dependencies.
2. Give the pawn a `USpringArmComponent` with a camera on its end, and a `UCameraRigComponent` with a
   `UCameraRigConfig` asset. The rig finds the first spring arm on its owner (or call `SetSpringArm`).
3. Send mouse-wheel input to `AddZoomInput(Notches)` (positive = closer).

## Data (`UCameraRigConfig`)
`SocketOffset`, `TargetOffset`, `DefaultArmLength`, `MinArmLength`, `MaxArmLength`, `ZoomStep`,
`ZoomInterpSpeed`, `bDoCollisionTest`.

## Events
`OnZoomChanged(WantedArmLength)` (BlueprintAssignable).

## Tests
`GameSystems.CameraRig.*`: the zoom rule is the static `ComputeZoomedArmLength`.

## Dependencies
Core, CoreUObject, Engine.
