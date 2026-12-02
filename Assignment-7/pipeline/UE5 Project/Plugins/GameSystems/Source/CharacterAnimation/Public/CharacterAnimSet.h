#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CharacterAnimSet.generated.h"

class UAnimMontage;
class UAnimSequence;
class USkeleton;

/** One full-body clip of the locomotion layer (idle, jump, fall, land, turn in place, pivot). */
USTRUCT(BlueprintType)
struct CHARACTERANIMATION_API FCharacterAnimClip
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clip")
	TObjectPtr<UAnimSequence> Sequence;

	/** Playback speed multiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clip", meta = (ClampMin = "0.01"))
	float PlayRate = 1.f;

	/** Where the clip starts, in seconds of the clip (skip a long wind-up). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clip", meta = (ClampMin = "0", Units = "s"))
	float StartTime = 0.f;

	/** One-shot clips: seconds of the clip played before moving on (0 = to the end). Loops ignore it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clip", meta = (ClampMin = "0", Units = "s"))
	float MaxDuration = 0.f;

	/** Cross-fade time when this clip starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clip", meta = (ClampMin = "0", Units = "s"))
	float BlendInTime = 0.15f;

	bool IsSet() const { return Sequence != nullptr; }
};

/** One running direction. Angle is the movement direction relative to the character's facing. */
USTRUCT(BlueprintType)
struct CHARACTERANIMATION_API FCharacterRunDirection
{
	GENERATED_BODY()

	/** Movement direction relative to the facing, in degrees: 0 forward, 90 right, -90 left, 180 backward. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run", meta = (ClampMin = "-180", ClampMax = "180", Units = "deg"))
	float Angle = 0.f;

	/** Looping run clip for this direction (played in place, its root motion is ignored). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run")
	TObjectPtr<UAnimSequence> Sequence;

	/** Speed the clip was authored at (its root motion speed), in cm/s. Play rate = character speed / this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run", meta = (ClampMin = "1", Units = "cm/s"))
	float NativeSpeed = 100.f;

	/** Extra yaw of the whole body while this clip plays, in degrees (e.g. play the forward run turned 45 deg for a
	 *  diagonal). 0 = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run", meta = (ClampMin = "-180", ClampMax = "180", Units = "deg"))
	float BodyYawOffset = 0.f;
};

/** An upper-body (or full-body slot) action played as a montage: one variant picked at random. */
USTRUCT(BlueprintType)
struct CHARACTERANIMATION_API FCharacterSlotAction
{
	GENERATED_BODY()

	/** Variants; one is picked at random each time. Empty = the action plays nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action")
	TArray<TObjectPtr<UAnimSequence>> Variants;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action", meta = (ClampMin = "0.01"))
	float PlayRate = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action", meta = (ClampMin = "0", Units = "s"))
	float BlendInTime = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action", meta = (ClampMin = "0", Units = "s"))
	float BlendOutTime = 0.2f;

	bool IsSet() const;
};

/** Direction a hit came from, relative to the character's facing. */
UENUM(BlueprintType)
enum class ECharacterHitDirection : uint8
{
	Front,
	Right,
	Back,
	Left
};

/**
 * Every animation choice of a character, swappable by data: which clip per state, the speeds the clips were
 * authored at, blend times and thresholds. Read by ULayeredCharacterAnimInstance.
 */
UCLASS(BlueprintType)
class CHARACTERANIMATION_API UCharacterAnimSet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// --- Locomotion ---

	/** Standing still (loop). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Locomotion")
	FCharacterAnimClip Idle;

	/** Run clips by direction. The nearest angle to the movement direction is played. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Locomotion")
	TArray<FCharacterRunDirection> RunDirections;

	/** Ground speed above which the character runs instead of idling, in cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Locomotion", meta = (ClampMin = "0", Units = "cm/s"))
	float MoveSpeedThreshold = 10.f;

	/** Run play rate limits (speed / native speed is clamped to this range). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Locomotion", meta = (ClampMin = "0.01"))
	float MinRunPlayRate = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Locomotion", meta = (ClampMin = "0.01"))
	float MaxRunPlayRate = 2.f;

	/** Cross-fade idle <-> run. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Locomotion", meta = (ClampMin = "0", Units = "s"))
	float StartStopBlendTime = 0.1f;

	/** Cross-fade between two run directions. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Locomotion", meta = (ClampMin = "0", Units = "s"))
	float DirectionBlendTime = 0.15f;

	// --- Turn around (running backward: the movement component turns the character) ---

	/** Optional one-shot played when the character turns around to run backward. Empty = the rotation alone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turn Around")
	FCharacterAnimClip TurnAroundClip;

	// --- Turn in place (standing still while the camera turns the character) ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turn In Place")
	FCharacterAnimClip TurnLeft90;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turn In Place")
	FCharacterAnimClip TurnRight90;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turn In Place")
	FCharacterAnimClip TurnLeft180;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turn In Place")
	FCharacterAnimClip TurnRight180;

	/** Turn in place on/off. Off: standing still, the whole body follows the character's facing at once (the feet
	 *  never stay behind). On: while the view turns, the feet stay planted, a turn clip plays past the threshold, and
	 *  once the view stops the body always catches up fully (it is never left facing elsewhere). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turn In Place")
	bool bEnableTurnInPlace = true;

	/** Standing still, the feet stay planted while the character turns; past this angle a turn clip plays. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turn In Place", meta = (ClampMin = "0", ClampMax = "180", Units = "deg"))
	float TurnInPlaceThreshold = 70.f;

	/** Past this angle the 180 clip plays instead of the 90 one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turn In Place", meta = (ClampMin = "0", ClampMax = "180", Units = "deg"))
	float TurnInPlace180Threshold = 135.f;

	/** The planted feet never lag more than this behind the character (the body is dragged beyond). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turn In Place", meta = (ClampMin = "0", ClampMax = "180", Units = "deg"))
	float MaxTurnInPlaceLag = 170.f;

	/** How fast the lag goes back to 0 when the view stops turning, after a turn clip, or when the character moves,
	 *  jumps, is turned by its movement (turn-around) or plays an upper-body action, deg/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turn In Place", meta = (ClampMin = "0", Units = "deg/s"))
	float TurnInPlaceRecoveryRate = 720.f;

	// --- Air ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Air")
	FCharacterAnimClip JumpStartStand;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Air")
	FCharacterAnimClip JumpStartRun;

	/** Falling (loop). Also played when walking off a ledge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Air")
	FCharacterAnimClip FallLoop;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Air")
	FCharacterAnimClip LandStand;

	/** Landing while moving. Optional: empty = straight back to the run loop (a standing land would stop the run). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Air")
	FCharacterAnimClip LandRun;

	/** Cross-fade from a land clip to the ground loop (idle or run). A land cut by its MaxDuration holds its last pose
	 *  while it fades out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Air", meta = (ClampMin = "0", Units = "s"))
	float LandBlendOutTime = 0.3f;

	// --- Slots (montages) ---

	/** Upper-body slot: casts and hit reactions, layered on the locomotion from UpperBodyRootBone up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slots")
	FName UpperBodySlot = TEXT("UpperBody");

	/** Full-body slot: the stun. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slots")
	FName FullBodySlot = TEXT("FullBody");

	/** First bone of the upper body (it and every bone under it take the upper-body slot). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slots")
	FName UpperBodyRootBone = TEXT("spine_01");

	/** Number of bones down the chain over which the upper body fades in (0 or 1 = full from the root bone). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slots", meta = (ClampMin = "0"))
	int32 UpperBodyBlendDepth = 2;

	/** Keeps the root bone at its reference pose: no clip ever moves the character, whatever its root motion. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slots")
	bool bLockRootBone = true;

	// --- Actions ---

	/** The whole cast as one montage (wind-up, release, recovery), on the full-body slot (or the upper-body slot to cast
	 *  while moving, layered per bone). It needs a Cast Release notify:
	 *  the wind-up (start up to the notify) is time-scaled to the cast time so the release lands when the spell fires,
	 *  then the rest plays at its own speed. When set, CastLoop and CastRelease are not used. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions|Cast")
	TObjectPtr<UAnimMontage> CastMontage;

	/** Turns the whole body by this while the cast montage plays (faded with its blend), so the caster faces the target
	 *  when the spell leaves the hand even if the clip itself turns the body. Positive = to the right. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions|Cast", meta = (ClampMin = "-180", ClampMax = "180", Units = "deg"))
	float CastMontageYawOffset = 0.f;

	/** Loops on the upper body while a cast is in progress (when there is no CastMontage). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions|Cast")
	FCharacterSlotAction CastLoop;

	/** Plays once on the upper body when the spell fires. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions|Cast")
	FCharacterSlotAction CastRelease;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions|Hit React")
	FCharacterSlotAction HitReactFront;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions|Hit React")
	FCharacterSlotAction HitReactRight;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions|Hit React")
	FCharacterSlotAction HitReactBack;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions|Hit React")
	FCharacterSlotAction HitReactLeft;

	/** Optional head react, played instead of the directional one with HeadReactChance. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions|Hit React")
	FCharacterSlotAction HitReactHead;

	/** 0..1 chance that a hit plays the head react instead of the directional one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions|Hit React", meta = (ClampMin = "0", ClampMax = "1"))
	float HeadReactChance = 0.f;

	/** Loops on the full-body slot for the whole stun. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions|Stun")
	FCharacterSlotAction Stun;

	/** The hit react for a direction. */
	const FCharacterSlotAction& GetHitReact(ECharacterHitDirection Direction) const;

	/** Names of required entries that are empty (optional ones: TurnAroundClip, HitReactHead). Empty = complete. */
	void GetMissingEntries(TArray<FString>& OutMissing) const;

	/** Every sequence referenced (for checks: skeleton, root motion). */
	void GetAllSequences(TArray<UAnimSequence*>& OutSequences) const;

	/** Sequences that are not on Skeleton. */
	void GetSequencesNotOnSkeleton(const USkeleton* Skeleton, TArray<UAnimSequence*>& OutWrong) const;
};
