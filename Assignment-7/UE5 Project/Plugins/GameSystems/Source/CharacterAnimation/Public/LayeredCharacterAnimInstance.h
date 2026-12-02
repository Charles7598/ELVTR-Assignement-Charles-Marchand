#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "CharacterAnimSet.h"
#include "LayeredCharacterAnimInstance.generated.h"

class UAnimMontage;
class UAnimSequence;
class UCharacterMovementComponent;

/** What the locomotion layer is doing. */
UENUM(BlueprintType)
enum class ECharacterLocomotionState : uint8
{
	/** Idle, run, turn in place. */
	Ground,
	/** Jump take-off one-shot. */
	JumpStart,
	/** Falling loop. */
	Fall,
	/** Landing one-shot, then back to Ground. */
	Land
};

/** One clip being cross-faded in the locomotion layer (evaluation data handed to the proxy). */
struct FCharacterAnimPoseLayer
{
	const UAnimSequence* Sequence = nullptr;
	float Time = 0.f;
	float Weight = 0.f;
};

/** Evaluates the pose on the animation worker thread: locomotion layers, full-body slot, upper-body slot. */
struct CHARACTERANIMATION_API FLayeredCharacterAnimInstanceProxy : public FAnimInstanceProxy
{
	FLayeredCharacterAnimInstanceProxy() = default;
	explicit FLayeredCharacterAnimInstanceProxy(UAnimInstance* InAnimInstance) : FAnimInstanceProxy(InAnimInstance) {}

	virtual void Initialize(UAnimInstance* InAnimInstance) override;
	virtual void Update(float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

	// Written on the game thread by the anim instance before each update.
	TArray<FCharacterAnimPoseLayer> Layers;
	float RootYaw = 0.f;
	FName UpperBodySlot;
	FName FullBodySlot;
	FName UpperBodyRootBone;
	int32 UpperBodyBlendDepth = 0;
	bool bLockRootBone = true;

private:
	void RebuildUpperBodyWeights(const FBoneContainer& Bones);

	bool bSlotsRegistered = false;
	float UpperBodySlotWeight = 0.f;
	float UpperBodySourceWeight = 1.f;
	float UpperBodyTotalWeight = 0.f;
	float FullBodySlotWeight = 0.f;
	float FullBodySourceWeight = 1.f;
	float FullBodyTotalWeight = 0.f;
	TArray<float> UpperBodyBoneWeights;
	uint16 WeightsSerial = MAX_uint16;
	FName WeightsRootBone;
	int32 WeightsDepth = -1;
};

/**
 * A code-driven character anim instance: no anim graph needed. The Blueprint subclass only assigns AnimSet.
 * - Locomotion (full body, in place, root motion ignored): idle <-> directional run (nearest clip to the movement
 *   direction, play rate = speed / the clip's native speed), optional turn-around one-shot, turn in place when
 *   standing still while the character is turned, jump start / fall loop / land.
 * - Full-body slot (FullBodySlot): stun loop.
 * - Upper-body slot (UpperBodySlot), layered per bone from UpperBodyRootBone: cast loop, cast release, hit reacts.
 * Gameplay calls the Play/Stop functions; it never waits on the animation (timings stay in gameplay code).
 */
UCLASS(Blueprintable, BlueprintType)
class CHARACTERANIMATION_API ULayeredCharacterAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	ULayeredCharacterAnimInstance();

	/** Every clip, blend time and threshold. Required. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UCharacterAnimSet> AnimSet;

	// --- Commands (game thread) ---

	/** Starts the cast on the upper body (it comes back after a hit react) until released or stopped. With a CastMontage,
	 *  its wind-up is time-scaled so the Cast Release notify lands CastTime seconds from now; otherwise the cast loop plays. */
	UFUNCTION(BlueprintCallable, Category = "Animation")
	void PlayCast(float CastTime);

	/** The cast now completes RemainingSeconds from now (pushback): the cast montage's wind-up is rescaled to it. */
	UFUNCTION(BlueprintCallable, Category = "Animation")
	void SyncCastRemaining(float RemainingSeconds);

	/** The spell fires: the cast montage goes on from its Cast Release notify at its own speed (or the release clip plays
	 *  once, ending the cast loop). */
	UFUNCTION(BlueprintCallable, Category = "Animation")
	void PlayCastRelease();

	/** Blends the upper body back to the locomotion (cast cancelled or interrupted). */
	UFUNCTION(BlueprintCallable, Category = "Animation")
	void StopUpperBody();

	/** Plays a hit react on the upper body. HitFromWorldDirection: from the character toward the hit source (zero =
	 *  unknown, plays Front). Skipped during the stun. Returns true if a react started. */
	UFUNCTION(BlueprintCallable, Category = "Animation")
	bool PlayHitReact(FVector HitFromWorldDirection);

	/** Stun loop on the full body until StopStun. Stops the upper body. */
	UFUNCTION(BlueprintCallable, Category = "Animation")
	void PlayStun();

	UFUNCTION(BlueprintCallable, Category = "Animation")
	void StopStun();

	// --- Queries (debug, tests) ---

	UFUNCTION(BlueprintPure, Category = "Animation")
	ECharacterLocomotionState GetLocomotionState() const { return LocomotionState; }

	/** The clip currently driving the locomotion layer (the one fading in). */
	UFUNCTION(BlueprintPure, Category = "Animation")
	UAnimSequence* GetCurrentLocomotionClip() const;

	/** Yaw of the planted feet relative to the character (turn in place), degrees. */
	UFUNCTION(BlueprintPure, Category = "Animation")
	float GetTurnInPlaceLag() const { return TurnInPlaceLag; }

	/** Total yaw of the body relative to the character (turn-in-place lag + run body offset), degrees. */
	UFUNCTION(BlueprintPure, Category = "Animation")
	float GetBodyYawOffset() const { return TurnInPlaceLag + BodyYaw; }

	/** Time (seconds of the clip) and normalized weight of a clip in the locomotion layer; 0 if it is not playing. */
	float GetLocomotionClipTime(const UAnimSequence* Sequence) const;
	float GetLocomotionClipWeight(const UAnimSequence* Sequence) const;

	UFUNCTION(BlueprintPure, Category = "Animation")
	bool IsStunPlaying() const { return bStunActive; }

	// --- Pure rules (tested) ---

	/** Play rate of a clip authored at NativeSpeed for a character moving at Speed, clamped to [MinRate, MaxRate]. */
	static float ComputePlayRate(float Speed, float NativeSpeed, float MinRate, float MaxRate);

	/** Movement direction relative to the facing, degrees in (-180, 180]: 0 forward, 90 right, -90 left. */
	static float ComputeLocalMoveAngle(const FVector& Velocity, const FRotator& Facing);

	/** Index of the run direction whose angle is nearest to LocalAngle (wraps around 180). INDEX_NONE if none. */
	static int32 SelectRunDirection(float LocalAngle, const TArray<FCharacterRunDirection>& Directions);

	/** Which side a hit came from. HitFromWorldDirection points from the character toward the source. */
	static ECharacterHitDirection ClassifyHitDirection(const FVector& HitFromWorldDirection, const FRotator& Facing);

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

private:
	struct FLayer
	{
		const UAnimSequence* Sequence = nullptr;
		float Time = 0.f;
		float PlayRate = 1.f;
		float Weight = 0.f;
		float BlendRate = 0.f;
		bool bLoop = true;
		/** The layer fading in (only one); the others fade out. */
		bool bTarget = false;
		/** One-shot cut by MaxDuration: clip time it holds at (its last played pose) while it fades out. < 0 = none. */
		float HoldTime = -1.f;
	};

	/** Fades a clip in (others out). Same clip already the target: only its rate is updated. */
	void SetTargetClip(const UAnimSequence* Sequence, float PlayRate, float StartTime, bool bLoop, float BlendTime, bool bKeepPhase);
	void StartOneShot(const FCharacterAnimClip& Clip, float PlayRateScale = 1.f);
	bool IsOneShotDone(const FCharacterAnimClip& Clip) const;
	void AdvanceLayers(float DeltaSeconds);
	void UpdateGround(float DeltaSeconds, float Speed, const FVector& Velocity, const FRotator& Facing);
	void UpdateTurnInPlace(float DeltaSeconds, float ActorYawDelta, bool bCanTurnInPlace);
	void PushToProxy();
	UAnimMontage* PlayAction(const FCharacterSlotAction& Action, FName Slot, int32 LoopCount);
	bool IsUpperBodyBusy() const;
	double GetWorldTimeSeconds() const;
	/** Plays the cast montage from Position, its wind-up timed to CastEndTime. */
	void StartCastMontage(float Position);
	/** Sets the cast montage's rate so its Cast Release notify lands at CastEndTime. */
	void SyncCastMontage();

	UFUNCTION()
	void HandleMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted);

	UPROPERTY(Transient)
	TObjectPtr<UCharacterMovementComponent> Movement;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> CastLoopMontage;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> HitReactMontage;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> StunMontage;

	TArray<FLayer> LocomotionLayers;
	ECharacterLocomotionState LocomotionState = ECharacterLocomotionState::Ground;
	const FCharacterAnimClip* ActiveOneShot = nullptr;
	float OneShotElapsed = 0.f;
	int32 CurrentRunDirection = INDEX_NONE;
	float RunPhase = 0.f;
	float BodyYaw = 0.f;
	float LastActorYaw = 0.f;
	bool bHasLastActorYaw = false;
	bool bWasFalling = false;
	bool bWasTurnedAround = false;
	bool bWantsCastLoop = false;
	bool bStunActive = false;
	/** Blend time for the next ground loop clip (after a land clip), < 0 = the usual start/stop blend. */
	float PendingGroundBlendTime = -1.f;
	/** Cast montage: world time the cast completes, and where it was when a hit react took the slot. */
	double CastEndTime = 0.0;
	float CastResumePosition = 0.f;

	// Turn in place.
	float TurnInPlaceLag = 0.f;
	const FCharacterAnimClip* TurnClip = nullptr;
	float TurnStartLag = 0.f;
	float TurnTotalYaw = 0.f;
	float TurnPrevProgress = 0.f;
	bool bTurningInPlace = false;
	bool bTurnAroundPlaying = false;
};
