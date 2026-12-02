# CharacterAnimation (GameSystems plugin module)

A code-driven anim instance for a character whose movement is driven by code (not by root motion). No anim graph
to build: the anim Blueprint is a thin subclass that only assigns a `UCharacterAnimSet` data asset.

`ULayeredCharacterAnimInstance` (C++ proxy, evaluated on the animation worker thread):
- **Locomotion** (full body, always in place: root motion is never extracted and the root bone is locked):
  - idle <-> run; the run clip is the `RunDirections` entry whose angle is nearest to the movement direction
    relative to the facing (0 forward, 90 right, -90 left, 180 back); play rate = speed / the clip's `NativeSpeed`,
    clamped to [`MinRunPlayRate`, `MaxRunPlayRate`]; direction changes keep the cycle phase.
  - turn-around (`UClassicCharacterMovementComponent`, optional): while the movement component turns the character
    to run backward, the forward run plays (the body turns, not the clip); `TurnAroundClip` (optional) plays once.
  - turn in place (`bEnableTurnInPlace`, off = the body always follows the facing at once): standing still, the
    feet stay planted while the *view* turns the character (the root is counter-rotated); past
    `TurnInPlaceThreshold` a 90 (or 180, past `TurnInPlace180Threshold`) turn clip plays and the lag closes in step
    with the clip's own root rotation. As soon as the view stops turning (and after a clip), whatever lag is left
    closes at `TurnInPlaceRecoveryRate`: the body never stays turned away from the facing. Rotations made by the
    movement component (turn-around and the return toward the view after a stop) never feed the lag.
  - jump start (stand / run) -> fall loop -> land (stand / run), one-shots cut by `MaxDuration`. Clips that start
    before their key moment (e.g. a land clip that begins in the air) are trimmed with `StartTime`: the root is
    locked, so any airborne part would play as a fall pose on the ground.
- **Full-body slot** (`FullBodySlot`): `PlayStun` / `StopStun` (loop).
- **Upper-body slot** (`UpperBodySlot`), layered per bone from `UpperBodyRootBone` (fading in over
  `UpperBodyBlendDepth` bones): `PlayCast(castTime)`, `SyncCastRemaining(seconds)` (after a pushback),
  `PlayCastRelease`, `StopUpperBody`, `PlayHitReact(direction)`.
  A react during a cast resumes the cast when it ends; reacts are skipped during the stun.
- **Cast montage** (`CastMontage`, optional): the whole cast as one montage on the full-body slot (or the upper-body
  slot, layered per bone, for a cast while moving), with a
  `Cast Release` notify (`UAnimNotify_CastRelease`) where the spell leaves the hand. The wind-up (start up to the
  notify) is time-scaled so the notify lands exactly when the cast completes (also after a pushback); after
  `PlayCastRelease` the rest plays at the montage's own speed. Move the notify, or edit the segments, to retime it.
  `CastMontageYawOffset` turns the whole body while it plays (faded with its blend), for a clip that turns away from
  the target. Moving after the release cuts the rest of the montage (its blend out into the run), like moving
  cancels a cast. Without a montage, `CastLoop` loops during the cast and `CastRelease` plays once.

Gameplay never waits on the animation: it calls the Play/Stop functions from its own events (cast started,
spell fired, cast cancelled, damaged, stunned). Timings stay in gameplay code.

## Plug it into a project
1. Enable `GameSystems`; add `"CharacterAnimation"` to your module's dependencies.
2. Create a `UCharacterAnimSet` data asset and fill it (clips must be on your character's skeleton).
3. Create an Animation Blueprint on your skeleton with parent class `LayeredCharacterAnimInstance`; set its
   `AnimSet` in Class Defaults. Leave the anim graph empty (the C++ proxy produces the pose).
4. Use it as the mesh's anim class, and call the Play/Stop functions from your gameplay events, e.g.
   `Cast<ULayeredCharacterAnimInstance>(GetMesh()->GetAnimInstance())->PlayCast(CastTime)`.

## Data (`UCharacterAnimSet`)
Every clip, native speed, blend time and threshold. `GetMissingEntries` lists empty required entries (optional:
`TurnAroundClip`, `HitReactHead`), `GetSequencesNotOnSkeleton` lists clips on another skeleton.

## Pure rules (tested)
`ComputePlayRate`, `ComputeLocalMoveAngle`, `SelectRunDirection`, `ClassifyHitDirection` (front / right / back /
left quarters).

## Dependencies
Core, CoreUObject, Engine, IKRig; ClassicMovement (same plugin, private, only to read the turn-around state; any
`UCharacterMovementComponent` works). No game module reference.

## Retarget from parent (`URetargetFromParentAnimInstance`)
For a visible mesh on its **own skeleton** that should play animations authored on another skeleton, at runtime:
attach it to the animated skeletal mesh component (the "driver", e.g. the character's Mesh on the Mannequin
skeleton), give it this anim class and an IK Retargeter (driver skeleton -> visible skeleton) with `SetRetargeter`.
Each frame it copies the driver's pose through the retargeter (engine node `FAnimNode_RetargetPoseFromMesh`, run by a
C++ proxy, no anim graph). Hide the driver but keep it evaluating (`VisibilityBasedAnimTickOption =
AlwaysTickPoseAndRefreshBones`) and make the visible mesh tick after it (`AddTickPrerequisiteComponent`).
Retargeters made from Python: set the source and target pelvis bones of the Pelvis Motion op, or the pelvis
rotation is dropped.
Dependency: the engine plugin IKRig (enabled by GameSystems).
