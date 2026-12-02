#include "LayeredCharacterAnimInstance.h"
#include "AnimNotify_CastRelease.h"
#include "Animation/AnimMontage.h"
#include "Engine/World.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
#include "ClassicCharacterMovementComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"

DEFINE_LOG_CATEGORY_STATIC(LogCharacterAnim, Log, All);

namespace LayeredCharacterAnim
{
	/** A slot action that loops until stopped (montage loop count). Not a tunable: "forever". */
	constexpr int32 LoopForever = 1000000;
	constexpr float InstantBlendRate = 1.e6f;
	/** Below this yaw change in a frame, in degrees, the view counts as not turning (float noise, not a tunable). */
	constexpr float StillYawDelta = 0.01f;
}

// ---------------------------------------------------------------------------------------------------------------
// Proxy (worker thread)
// ---------------------------------------------------------------------------------------------------------------

void FLayeredCharacterAnimInstanceProxy::Initialize(UAnimInstance* InAnimInstance)
{
	FAnimInstanceProxy::Initialize(InAnimInstance);
	bSlotsRegistered = false;
	WeightsSerial = MAX_uint16;
}

void FLayeredCharacterAnimInstanceProxy::Update(float DeltaSeconds)
{
	if (!bSlotsRegistered)
	{
		// Same role as a Slot node in an anim graph: the montage system tracks the slot's weight.
		if (!UpperBodySlot.IsNone())
		{
			RegisterSlotNodeWithAnimInstance(UpperBodySlot);
		}
		if (!FullBodySlot.IsNone() && FullBodySlot != UpperBodySlot)
		{
			RegisterSlotNodeWithAnimInstance(FullBodySlot);
		}
		bSlotsRegistered = !UpperBodySlot.IsNone() || !FullBodySlot.IsNone();
	}

	UpperBodySlotWeight = 0.f;
	FullBodySlotWeight = 0.f;
	if (!UpperBodySlot.IsNone())
	{
		GetSlotWeight(UpperBodySlot, UpperBodySlotWeight, UpperBodySourceWeight, UpperBodyTotalWeight);
		UpdateSlotNodeWeight(UpperBodySlot, UpperBodySlotWeight, 1.f);
	}
	if (!FullBodySlot.IsNone() && FullBodySlot != UpperBodySlot)
	{
		GetSlotWeight(FullBodySlot, FullBodySlotWeight, FullBodySourceWeight, FullBodyTotalWeight);
		UpdateSlotNodeWeight(FullBodySlot, FullBodySlotWeight, 1.f);
	}
}

void FLayeredCharacterAnimInstanceProxy::RebuildUpperBodyWeights(const FBoneContainer& Bones)
{
	const int32 NumBones = Bones.GetCompactPoseNumBones();
	UpperBodyBoneWeights.Init(0.f, NumBones);
	WeightsSerial = Bones.GetSerialNumber();
	WeightsRootBone = UpperBodyRootBone;
	WeightsDepth = UpperBodyBlendDepth;

	const FReferenceSkeleton& RefSkeleton = Bones.GetReferenceSkeleton();
	const int32 ChainRoot = RefSkeleton.FindBoneIndex(UpperBodyRootBone);
	if (ChainRoot == INDEX_NONE)
	{
		UE_LOG(LogCharacterAnim, Warning, TEXT("Upper body root bone '%s' is not on the skeleton: the upper-body slot plays on the full body."), *UpperBodyRootBone.ToString());
		UpperBodyBoneWeights.Init(1.f, NumBones);
		return;
	}

	for (int32 Index = 0; Index < NumBones; ++Index)
	{
		int32 Bone = Bones.MakeMeshPoseIndex(FCompactPoseBoneIndex(Index)).GetInt();
		int32 StepsToChainRoot = 0;
		while (Bone != INDEX_NONE && Bone != ChainRoot)
		{
			Bone = RefSkeleton.GetParentIndex(Bone);
			++StepsToChainRoot;
		}
		if (Bone == ChainRoot)
		{
			UpperBodyBoneWeights[Index] = UpperBodyBlendDepth <= 1
				? 1.f
				: FMath::Min(1.f, static_cast<float>(StepsToChainRoot + 1) / static_cast<float>(UpperBodyBlendDepth));
		}
	}
}

bool FLayeredCharacterAnimInstanceProxy::Evaluate(FPoseContext& Output)
{
	// 1. Locomotion: cross-faded full-body clips, root motion never extracted.
	float AccumulatedWeight = 0.f;
	for (const FCharacterAnimPoseLayer& Layer : Layers)
	{
		if (!Layer.Sequence || Layer.Weight <= ZERO_ANIMWEIGHT_THRESH)
		{
			continue;
		}
		const FAnimExtractContext Extract(static_cast<double>(Layer.Time), false);
		if (AccumulatedWeight <= 0.f)
		{
			FAnimationPoseData OutData(Output);
			Layer.Sequence->GetAnimationPose(OutData, Extract);
		}
		else
		{
			FPoseContext LayerPose(Output);
			FAnimationPoseData LayerData(LayerPose);
			Layer.Sequence->GetAnimationPose(LayerData, Extract);
			FAnimationPoseData OutData(Output);
			FAnimationRuntime::BlendTwoPosesTogetherInPlace(OutData, LayerData, AccumulatedWeight / (AccumulatedWeight + Layer.Weight));
		}
		AccumulatedWeight += Layer.Weight;
	}
	if (AccumulatedWeight <= 0.f)
	{
		Output.ResetToRefPose();
	}

	// 2. Full-body slot (stun).
	if (FullBodySlotWeight > ZERO_ANIMWEIGHT_THRESH)
	{
		FPoseContext Source(Output);
		Source.Pose.CopyBonesFrom(Output.Pose);
		Source.Curve.CopyFrom(Output.Curve);
		Source.CustomAttributes.CopyFrom(Output.CustomAttributes);
		const FAnimationPoseData SourceData(Source);
		FAnimationPoseData OutData(Output);
		SlotEvaluatePose(FullBodySlot, SourceData, FullBodySourceWeight, OutData, FullBodySlotWeight, FullBodyTotalWeight);
	}

	// 3. Upper-body slot (casts, hit reacts), layered per bone from the upper-body root bone.
	if (UpperBodySlotWeight > ZERO_ANIMWEIGHT_THRESH)
	{
		const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
		if (WeightsSerial != Bones.GetSerialNumber() || WeightsRootBone != UpperBodyRootBone || WeightsDepth != UpperBodyBlendDepth
			|| UpperBodyBoneWeights.Num() != Bones.GetCompactPoseNumBones())
		{
			RebuildUpperBodyWeights(Bones);
		}

		FPoseContext SlotPose(Output);
		{
			const FAnimationPoseData SourceData(Output);
			FAnimationPoseData SlotData(SlotPose);
			SlotEvaluatePose(UpperBodySlot, SourceData, UpperBodySourceWeight, SlotData, UpperBodySlotWeight, UpperBodyTotalWeight);
		}
		FPoseContext Layered(Output);
		{
			const FAnimationPoseData BaseData(Output);
			const FAnimationPoseData SlotData(SlotPose);
			FAnimationPoseData LayeredData(Layered);
			FAnimationRuntime::BlendTwoPosesTogetherPerBone(BaseData, SlotData, UpperBodyBoneWeights, LayeredData);
		}
		Output.Pose.CopyBonesFrom(Layered.Pose);
		Output.Curve.CopyFrom(Layered.Curve);
		Output.CustomAttributes.CopyFrom(Layered.CustomAttributes);
	}

	// 4. Root: locked in place (no clip moves the character), turned by the turn-in-place lag / body yaw.
	if (Output.Pose.GetNumBones() > 0 && (bLockRootBone || !FMath::IsNearlyZero(RootYaw)))
	{
		const FCompactPoseBoneIndex RootIndex(0);
		FTransform Root = bLockRootBone ? Output.Pose.GetRefPose(RootIndex) : Output.Pose[RootIndex];
		if (!FMath::IsNearlyZero(RootYaw))
		{
			Root.SetRotation(FQuat(FVector::UpVector, FMath::DegreesToRadians(RootYaw)) * Root.GetRotation());
		}
		Output.Pose[RootIndex] = Root;
	}
	return true;
}

// ---------------------------------------------------------------------------------------------------------------
// Anim instance (game thread)
// ---------------------------------------------------------------------------------------------------------------

ULayeredCharacterAnimInstance::ULayeredCharacterAnimInstance()
{
	// The character is moved by its movement component only: animations never move it.
	RootMotionMode = ERootMotionMode::IgnoreRootMotion;
}

FAnimInstanceProxy* ULayeredCharacterAnimInstance::CreateAnimInstanceProxy()
{
	// Engine contract: the anim instance owns its proxy (same as UAnimSingleNodeInstance).
	return new FLayeredCharacterAnimInstanceProxy(this);
}

void ULayeredCharacterAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete static_cast<FLayeredCharacterAnimInstanceProxy*>(InProxy);
}

void ULayeredCharacterAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	const ACharacter* Character = Cast<ACharacter>(TryGetPawnOwner());
	Movement = Character ? Character->GetCharacterMovement() : nullptr;
	OnMontageBlendingOut.AddUniqueDynamic(this, &ULayeredCharacterAnimInstance::HandleMontageBlendingOut);

	LocomotionLayers.Reset();
	LocomotionState = ECharacterLocomotionState::Ground;
	ActiveOneShot = nullptr;
	CurrentRunDirection = INDEX_NONE;
	TurnInPlaceLag = 0.f;
	bTurningInPlace = false;
	bHasLastActorYaw = false;

	if (!AnimSet)
	{
		// Editor preview of the bare class has no set; a game character without one is a setup error.
		if (Character)
		{
			UE_LOG(LogCharacterAnim, Error, TEXT("%s on %s has no AnimSet: assign one in the anim Blueprint."), *GetClass()->GetName(), *Character->GetName());
		}
		return;
	}
	SetTargetClip(AnimSet->Idle.Sequence, AnimSet->Idle.PlayRate, AnimSet->Idle.StartTime, true, 0.f, false);
	PushToProxy();
}

UAnimSequence* ULayeredCharacterAnimInstance::GetCurrentLocomotionClip() const
{
	for (const FLayer& Layer : LocomotionLayers)
	{
		if (Layer.bTarget)
		{
			return const_cast<UAnimSequence*>(Layer.Sequence);
		}
	}
	return nullptr;
}

float ULayeredCharacterAnimInstance::GetLocomotionClipTime(const UAnimSequence* Sequence) const
{
	const FLayer* Layer = Sequence ? LocomotionLayers.FindByPredicate([Sequence](const FLayer& Candidate) { return Candidate.Sequence == Sequence; }) : nullptr;
	return Layer ? Layer->Time : 0.f;
}

float ULayeredCharacterAnimInstance::GetLocomotionClipWeight(const UAnimSequence* Sequence) const
{
	float Total = 0.f;
	float Mine = 0.f;
	for (const FLayer& Layer : LocomotionLayers)
	{
		Total += Layer.Weight;
		if (Sequence && Layer.Sequence == Sequence)
		{
			Mine += Layer.Weight;
		}
	}
	return Total > 0.f ? Mine / Total : 0.f;
}

// --- Pure rules ---

float ULayeredCharacterAnimInstance::ComputePlayRate(float Speed, float NativeSpeed, float MinRate, float MaxRate)
{
	if (NativeSpeed <= KINDA_SMALL_NUMBER)
	{
		return 1.f;
	}
	const float Low = FMath::Min(MinRate, MaxRate);
	const float High = FMath::Max(MinRate, MaxRate);
	return FMath::Clamp(Speed / NativeSpeed, Low, High);
}

float ULayeredCharacterAnimInstance::ComputeLocalMoveAngle(const FVector& Velocity, const FRotator& Facing)
{
	const FVector Local = FRotator(0.f, Facing.Yaw, 0.f).UnrotateVector(FVector(Velocity.X, Velocity.Y, 0.f));
	if (Local.IsNearlyZero())
	{
		return 0.f;
	}
	return FMath::RadiansToDegrees(FMath::Atan2(Local.Y, Local.X));
}

int32 ULayeredCharacterAnimInstance::SelectRunDirection(float LocalAngle, const TArray<FCharacterRunDirection>& Directions)
{
	int32 Best = INDEX_NONE;
	float BestDistance = TNumericLimits<float>::Max();
	for (int32 Index = 0; Index < Directions.Num(); ++Index)
	{
		if (!Directions[Index].Sequence)
		{
			continue;
		}
		const float Distance = FMath::Abs(FMath::FindDeltaAngleDegrees(LocalAngle, Directions[Index].Angle));
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = Index;
		}
	}
	return Best;
}

ECharacterHitDirection ULayeredCharacterAnimInstance::ClassifyHitDirection(const FVector& HitFromWorldDirection, const FRotator& Facing)
{
	const FVector Flat(HitFromWorldDirection.X, HitFromWorldDirection.Y, 0.f);
	if (Flat.IsNearlyZero())
	{
		return ECharacterHitDirection::Front;
	}
	const float Angle = ComputeLocalMoveAngle(Flat, Facing);
	if (FMath::Abs(Angle) <= 45.f)
	{
		return ECharacterHitDirection::Front;
	}
	if (FMath::Abs(Angle) >= 135.f)
	{
		return ECharacterHitDirection::Back;
	}
	return Angle > 0.f ? ECharacterHitDirection::Right : ECharacterHitDirection::Left;
}

// --- Locomotion layer ---

void ULayeredCharacterAnimInstance::SetTargetClip(const UAnimSequence* Sequence, float PlayRate, float StartTime, bool bLoop, float BlendTime, bool bKeepPhase)
{
	if (!Sequence)
	{
		return;
	}
	const float BlendRate = BlendTime > 0.f ? 1.f / BlendTime : LayeredCharacterAnim::InstantBlendRate;

	FLayer* Current = LocomotionLayers.FindByPredicate([](const FLayer& Layer) { return Layer.bTarget; });
	if (Current && Current->Sequence == Sequence && bLoop && Current->bLoop)
	{
		Current->PlayRate = PlayRate;
		return;
	}

	float Phase = -1.f;
	if (bKeepPhase && Current && Current->Sequence && Current->Sequence->GetPlayLength() > 0.f)
	{
		Phase = Current->Time / Current->Sequence->GetPlayLength();
	}

	for (FLayer& Layer : LocomotionLayers)
	{
		Layer.bTarget = false;
		Layer.BlendRate = BlendRate;
	}
	// One-shots restart; a loop fading out comes back where it is.
	FLayer* Existing = bLoop ? LocomotionLayers.FindByPredicate([Sequence](const FLayer& Layer) { return Layer.Sequence == Sequence && Layer.bLoop; }) : nullptr;
	FLayer& Target = Existing ? *Existing : LocomotionLayers.AddDefaulted_GetRef();
	if (!Existing)
	{
		const float Length = Sequence->GetPlayLength();
		Target.Sequence = Sequence;
		Target.Time = Phase >= 0.f ? Phase * Length : FMath::Min(StartTime, Length);
		Target.Weight = LocomotionLayers.Num() == 1 ? 1.f : 0.f;
	}
	Target.PlayRate = PlayRate;
	Target.bLoop = bLoop;
	Target.bTarget = true;
	Target.BlendRate = BlendRate;
	Target.HoldTime = -1.f;
}

void ULayeredCharacterAnimInstance::StartOneShot(const FCharacterAnimClip& Clip, float PlayRateScale)
{
	if (!Clip.Sequence)
	{
		ActiveOneShot = nullptr;
		return;
	}
	SetTargetClip(Clip.Sequence, Clip.PlayRate * PlayRateScale, Clip.StartTime, false, Clip.BlendInTime, false);
	if (Clip.MaxDuration > 0.f)
	{
		if (FLayer* Target = LocomotionLayers.FindByPredicate([](const FLayer& Layer) { return Layer.bTarget; }))
		{
			Target->HoldTime = Clip.StartTime + Clip.MaxDuration;
		}
	}
	ActiveOneShot = &Clip;
	OneShotElapsed = 0.f;
}

bool ULayeredCharacterAnimInstance::IsOneShotDone(const FCharacterAnimClip& Clip) const
{
	if (!Clip.Sequence || ActiveOneShot != &Clip)
	{
		return true;
	}
	const float Available = FMath::Max(0.f, Clip.Sequence->GetPlayLength() - Clip.StartTime);
	const float Duration = Clip.MaxDuration > 0.f ? FMath::Min(Clip.MaxDuration, Available) : Available;
	return OneShotElapsed >= Duration;
}

void ULayeredCharacterAnimInstance::AdvanceLayers(float DeltaSeconds)
{
	for (FLayer& Layer : LocomotionLayers)
	{
		const float Length = Layer.Sequence ? Layer.Sequence->GetPlayLength() : 0.f;
		Layer.Time += DeltaSeconds * Layer.PlayRate;
		if (Length > 0.f)
		{
			Layer.Time = Layer.bLoop ? FMath::Fmod(Layer.Time, Length) : FMath::Min(Layer.Time, Layer.HoldTime >= 0.f ? FMath::Min(Layer.HoldTime, Length) : Length);
			if (Layer.Time < 0.f)
			{
				Layer.Time += Length;
			}
		}
		const float Goal = Layer.bTarget ? 1.f : 0.f;
		Layer.Weight = FMath::FInterpConstantTo(Layer.Weight, Goal, DeltaSeconds, Layer.BlendRate);
	}
	LocomotionLayers.RemoveAll([](const FLayer& Layer) { return !Layer.bTarget && Layer.Weight <= ZERO_ANIMWEIGHT_THRESH; });
	if (ActiveOneShot)
	{
		OneShotElapsed += DeltaSeconds * ActiveOneShot->PlayRate;
	}
}

void ULayeredCharacterAnimInstance::UpdateGround(float DeltaSeconds, float Speed, const FVector& Velocity, const FRotator& Facing)
{
	float TargetBodyYaw = 0.f;
	if (Speed > AnimSet->MoveSpeedThreshold)
	{
		// While the movement component turns the character around (running backward), it runs forward: the body is
		// what turns, not the run clip.
		const UClassicCharacterMovementComponent* Classic = Cast<UClassicCharacterMovementComponent>(Movement);
		const bool bTurning = Classic && (Classic->IsTurningAround() || Classic->IsRunningBackwardTurned());
		const float Angle = bTurning ? 0.f : ComputeLocalMoveAngle(Velocity, Facing);
		const int32 Index = SelectRunDirection(Angle, AnimSet->RunDirections);
		if (AnimSet->RunDirections.IsValidIndex(Index))
		{
			const FCharacterRunDirection& Direction = AnimSet->RunDirections[Index];
			const float Rate = ComputePlayRate(Speed, Direction.NativeSpeed, AnimSet->MinRunPlayRate, AnimSet->MaxRunPlayRate);
			const bool bWasRunning = CurrentRunDirection != INDEX_NONE;
			const float StartBlend = PendingGroundBlendTime >= 0.f ? PendingGroundBlendTime : AnimSet->StartStopBlendTime;
			SetTargetClip(Direction.Sequence, Rate, 0.f, true, bWasRunning ? AnimSet->DirectionBlendTime : StartBlend, bWasRunning);
			CurrentRunDirection = Index;
			TargetBodyYaw = Direction.BodyYawOffset;
		}
	}
	else
	{
		CurrentRunDirection = INDEX_NONE;
		if (!bTurningInPlace)
		{
			SetTargetClip(AnimSet->Idle.Sequence, AnimSet->Idle.PlayRate, AnimSet->Idle.StartTime, true,
				PendingGroundBlendTime >= 0.f ? PendingGroundBlendTime : AnimSet->StartStopBlendTime, false);
		}
	}
	PendingGroundBlendTime = -1.f;
	const float BlendSpeed = AnimSet->DirectionBlendTime > 0.f ? 1.f / AnimSet->DirectionBlendTime : 0.f;
	BodyYaw = FMath::FInterpTo(BodyYaw, TargetBodyYaw, DeltaSeconds, BlendSpeed);
}

void ULayeredCharacterAnimInstance::UpdateTurnInPlace(float DeltaSeconds, float ActorYawDelta, bool bCanTurnInPlace)
{
	if (!bCanTurnInPlace || !AnimSet->bEnableTurnInPlace)
	{
		if (bTurningInPlace)
		{
			bTurningInPlace = false;
			if (ActiveOneShot == TurnClip)
			{
				ActiveOneShot = nullptr;
			}
		}
		TurnInPlaceLag = FMath::FInterpConstantTo(TurnInPlaceLag, 0.f, DeltaSeconds, AnimSet->TurnInPlaceRecoveryRate);
		return;
	}

	// The feet stay where they are while the character turns.
	TurnInPlaceLag = FMath::Clamp(FRotator::NormalizeAxis(TurnInPlaceLag - ActorYawDelta), -AnimSet->MaxTurnInPlaceLag, AnimSet->MaxTurnInPlaceLag);

	if (bTurningInPlace && TurnClip && TurnClip->Sequence)
	{
		// The lag closes as fast as the clip's own root turns.
		const float ClipTime = TurnClip->StartTime + OneShotElapsed;
		float Progress = 1.f;
		const float Available = FMath::Max(KINDA_SMALL_NUMBER, TurnClip->Sequence->GetPlayLength() - TurnClip->StartTime);
		if (!FMath::IsNearlyZero(TurnTotalYaw))
		{
			const FAnimExtractContext Extract(0.0, true);
			const float YawSoFar = TurnClip->Sequence->ExtractRootMotionFromRange(TurnClip->StartTime, FMath::Min(ClipTime, TurnClip->Sequence->GetPlayLength()), Extract).Rotator().Yaw;
			Progress = FMath::Clamp(YawSoFar / TurnTotalYaw, 0.f, 1.f);
		}
		else
		{
			Progress = FMath::Clamp(OneShotElapsed / Available, 0.f, 1.f);
		}
		TurnInPlaceLag -= TurnStartLag * (Progress - TurnPrevProgress);
		TurnPrevProgress = Progress;
		if (IsOneShotDone(*TurnClip))
		{
			// What the clip did not close (the view kept turning meanwhile) is caught up below once the view stops.
			bTurningInPlace = false;
			ActiveOneShot = nullptr;
		}
		return;
	}

	if (FMath::Abs(TurnInPlaceLag) <= AnimSet->TurnInPlaceThreshold)
	{
		// The feet only stay behind while the view is turning: once it stops, the body catches up with the facing,
		// so the character never stays turned away from where it aims.
		if (FMath::IsNearlyZero(ActorYawDelta, LayeredCharacterAnim::StillYawDelta))
		{
			TurnInPlaceLag = FMath::FInterpConstantTo(TurnInPlaceLag, 0.f, DeltaSeconds, AnimSet->TurnInPlaceRecoveryRate);
		}
	}
	else
	{
		// Lag < 0: the feet are left of the facing, so the body turns right to catch up.
		const bool bTurnRight = TurnInPlaceLag < 0.f;
		const bool bBig = FMath::Abs(TurnInPlaceLag) >= AnimSet->TurnInPlace180Threshold;
		const FCharacterAnimClip& Clip = bBig
			? (bTurnRight ? AnimSet->TurnRight180 : AnimSet->TurnLeft180)
			: (bTurnRight ? AnimSet->TurnRight90 : AnimSet->TurnLeft90);
		if (!Clip.Sequence)
		{
			TurnInPlaceLag = 0.f; // No clip: the feet simply follow.
			return;
		}
		StartOneShot(Clip);
		TurnClip = &Clip;
		TurnStartLag = TurnInPlaceLag;
		TurnPrevProgress = 0.f;
		const FAnimExtractContext Extract(0.0, true);
		TurnTotalYaw = Clip.Sequence->ExtractRootMotionFromRange(Clip.StartTime, Clip.Sequence->GetPlayLength(), Extract).Rotator().Yaw;
		bTurningInPlace = true;
	}
}

void ULayeredCharacterAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	if (!AnimSet)
	{
		PushToProxy();
		return;
	}

	const APawn* Pawn = TryGetPawnOwner();
	const FVector Velocity = Pawn ? Pawn->GetVelocity() : FVector::ZeroVector;
	const FRotator Facing = Pawn ? Pawn->GetActorRotation() : FRotator::ZeroRotator;
	const float Speed = FVector(Velocity.X, Velocity.Y, 0.f).Size();
	const bool bFalling = Movement && Movement->IsFalling();
	const bool bMoving = Speed > AnimSet->MoveSpeedThreshold;

	const float ActorYawDelta = bHasLastActorYaw ? FRotator::NormalizeAxis(Facing.Yaw - LastActorYaw) : 0.f;
	LastActorYaw = Facing.Yaw;
	bHasLastActorYaw = true;

	const UClassicCharacterMovementComponent* Classic = Cast<UClassicCharacterMovementComponent>(Movement);
	const bool bTurnedAround = Classic && Classic->IsRunningBackwardTurned();

	// --- Locomotion state ---
	if (bFalling && !bWasFalling)
	{
		bTurnAroundPlaying = false;
		if (Velocity.Z > 0.f && (bMoving ? AnimSet->JumpStartRun.IsSet() : AnimSet->JumpStartStand.IsSet()))
		{
			LocomotionState = ECharacterLocomotionState::JumpStart;
			StartOneShot(bMoving ? AnimSet->JumpStartRun : AnimSet->JumpStartStand);
		}
		else
		{
			LocomotionState = ECharacterLocomotionState::Fall;
			ActiveOneShot = nullptr;
			SetTargetClip(AnimSet->FallLoop.Sequence, AnimSet->FallLoop.PlayRate, AnimSet->FallLoop.StartTime, true, AnimSet->FallLoop.BlendInTime, false);
		}
	}
	else if (bFalling)
	{
		if (LocomotionState == ECharacterLocomotionState::JumpStart && ActiveOneShot && IsOneShotDone(*ActiveOneShot))
		{
			LocomotionState = ECharacterLocomotionState::Fall;
			ActiveOneShot = nullptr;
			SetTargetClip(AnimSet->FallLoop.Sequence, AnimSet->FallLoop.PlayRate, AnimSet->FallLoop.StartTime, true, AnimSet->FallLoop.BlendInTime, false);
		}
	}
	else if (bWasFalling)
	{
		const FCharacterAnimClip& Land = bMoving ? AnimSet->LandRun : AnimSet->LandStand;
		if (Land.IsSet())
		{
			LocomotionState = ECharacterLocomotionState::Land;
			StartOneShot(Land);
		}
		else
		{
			LocomotionState = ECharacterLocomotionState::Ground;
			ActiveOneShot = nullptr;
		}
	}
	else if (LocomotionState == ECharacterLocomotionState::Land)
	{
		// Back to the ground loop at the end of the land, or as soon as the landing clip no longer matches
		// the movement (instant start / stop).
		const bool bLandWasRun = ActiveOneShot == &AnimSet->LandRun;
		if (!ActiveOneShot || IsOneShotDone(*ActiveOneShot) || bLandWasRun != bMoving)
		{
			LocomotionState = ECharacterLocomotionState::Ground;
			ActiveOneShot = nullptr;
			PendingGroundBlendTime = AnimSet->LandBlendOutTime;
		}
	}
	else
	{
		LocomotionState = ECharacterLocomotionState::Ground;
	}
	bWasFalling = bFalling;

	// --- Cast montage recovery: moving after the release cuts it, like moving cancels a cast (blend into the run) ---
	if (bMoving && !bWantsCastLoop && AnimSet->CastMontage)
	{
		const FAnimMontageInstance* CastInstance = GetActiveInstanceForMontage(AnimSet->CastMontage);
		if (CastInstance && !CastInstance->IsStopped())
		{
			Montage_Stop(AnimSet->CastMontage->BlendOut.GetBlendTime(), AnimSet->CastMontage);
		}
	}

	// --- Turn around (running backward) ---
	if (LocomotionState == ECharacterLocomotionState::Ground)
	{
		if (bTurnedAround && !bWasTurnedAround && bMoving && AnimSet->TurnAroundClip.IsSet())
		{
			StartOneShot(AnimSet->TurnAroundClip);
			bTurnAroundPlaying = true;
		}
		if (bTurnAroundPlaying && (!bMoving || IsOneShotDone(AnimSet->TurnAroundClip)))
		{
			bTurnAroundPlaying = false;
			ActiveOneShot = nullptr;
		}
	}
	bWasTurnedAround = bTurnedAround;

	// --- Turn in place, then the ground loop ---
	// Only the view turning a standing character is feet work. The movement component turning it (turn-around to run
	// backward, then back toward the view after a stop) turns the whole body: the lag must not keep it facing away.
	const bool bMovementTurnsCharacter = Classic && Classic->IsOverridingViewFacing();
	const bool bCanTurnInPlace = LocomotionState == ECharacterLocomotionState::Ground && !bMoving && !bTurnAroundPlaying && !bMovementTurnsCharacter && !IsAnyMontagePlaying();
	UpdateTurnInPlace(DeltaSeconds, ActorYawDelta, bCanTurnInPlace);
	if (LocomotionState == ECharacterLocomotionState::Ground && !bTurnAroundPlaying)
	{
		UpdateGround(DeltaSeconds, Speed, Velocity, Facing);
	}
	else
	{
		CurrentRunDirection = INDEX_NONE;
		BodyYaw = FMath::FInterpTo(BodyYaw, 0.f, DeltaSeconds, AnimSet->DirectionBlendTime > 0.f ? 1.f / AnimSet->DirectionBlendTime : 0.f);
	}

	AdvanceLayers(DeltaSeconds);
	PushToProxy();
}

void ULayeredCharacterAnimInstance::PushToProxy()
{
	FLayeredCharacterAnimInstanceProxy& Proxy = GetProxyOnGameThread<FLayeredCharacterAnimInstanceProxy>();
	Proxy.Layers.Reset(LocomotionLayers.Num());
	float Total = 0.f;
	for (const FLayer& Layer : LocomotionLayers)
	{
		Total += Layer.Weight;
	}
	for (const FLayer& Layer : LocomotionLayers)
	{
		FCharacterAnimPoseLayer& Out = Proxy.Layers.AddDefaulted_GetRef();
		Out.Sequence = Layer.Sequence;
		Out.Time = Layer.Time;
		Out.Weight = Total > 0.f ? Layer.Weight / Total : 0.f;
	}
	Proxy.RootYaw = TurnInPlaceLag + BodyYaw;
	if (AnimSet && AnimSet->CastMontage && !FMath::IsNearlyZero(AnimSet->CastMontageYawOffset))
	{
		if (const FAnimMontageInstance* CastInstance = GetActiveInstanceForMontage(AnimSet->CastMontage))
		{
			Proxy.RootYaw += AnimSet->CastMontageYawOffset * CastInstance->GetWeight();
		}
	}
	if (AnimSet)
	{
		Proxy.UpperBodySlot = AnimSet->UpperBodySlot;
		Proxy.FullBodySlot = AnimSet->FullBodySlot;
		Proxy.UpperBodyRootBone = AnimSet->UpperBodyRootBone;
		Proxy.UpperBodyBlendDepth = AnimSet->UpperBodyBlendDepth;
		Proxy.bLockRootBone = AnimSet->bLockRootBone;
	}
}

// --- Slot actions ---

UAnimMontage* ULayeredCharacterAnimInstance::PlayAction(const FCharacterSlotAction& Action, FName Slot, int32 LoopCount)
{
	TArray<UAnimSequence*> Valid;
	for (const TObjectPtr<UAnimSequence>& Variant : Action.Variants)
	{
		if (Variant)
		{
			Valid.Add(Variant);
		}
	}
	if (Valid.Num() == 0 || Slot.IsNone())
	{
		return nullptr;
	}
	UAnimSequence* Chosen = Valid[FMath::RandRange(0, Valid.Num() - 1)];
	return PlaySlotAnimationAsDynamicMontage(Chosen, Slot, Action.BlendInTime, Action.BlendOutTime, Action.PlayRate, LoopCount);
}

bool ULayeredCharacterAnimInstance::IsUpperBodyBusy() const
{
	return IsAnyMontagePlaying();
}

double ULayeredCharacterAnimInstance::GetWorldTimeSeconds() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

void ULayeredCharacterAnimInstance::PlayCast(float CastTime)
{
	if (!AnimSet || bStunActive)
	{
		return;
	}
	bWantsCastLoop = true;
	if (!AnimSet->CastMontage)
	{
		CastLoopMontage = PlayAction(AnimSet->CastLoop, AnimSet->UpperBodySlot, LayeredCharacterAnim::LoopForever);
		return;
	}
	CastEndTime = GetWorldTimeSeconds() + FMath::Max(0.f, CastTime);
	StartCastMontage(0.f);
}

void ULayeredCharacterAnimInstance::StartCastMontage(float Position)
{
	UAnimMontage* Montage = AnimSet ? AnimSet->CastMontage.Get() : nullptr;
	if (Montage && Montage_Play(Montage, 1.f, EMontagePlayReturnType::MontageLength, Position, false) > 0.f)
	{
		CastLoopMontage = Montage;
		SyncCastMontage();
	}
}

void ULayeredCharacterAnimInstance::SyncCastRemaining(float RemainingSeconds)
{
	if (!bWantsCastLoop || !AnimSet || !AnimSet->CastMontage)
	{
		return;
	}
	CastEndTime = GetWorldTimeSeconds() + FMath::Max(0.f, RemainingSeconds);
	SyncCastMontage();
}

void ULayeredCharacterAnimInstance::SyncCastMontage()
{
	UAnimMontage* Montage = AnimSet ? AnimSet->CastMontage.Get() : nullptr;
	if (!Montage || !Montage_IsPlaying(Montage))
	{
		return;
	}
	const float Release = UAnimNotify_CastRelease::FindReleaseTime(Montage);
	const float Position = Montage_GetPosition(Montage);
	const float Remaining = static_cast<float>(CastEndTime - GetWorldTimeSeconds());
	if (Release <= Position || Remaining <= KINDA_SMALL_NUMBER)
	{
		// Already at the release (or no time left): hold there until the spell fires.
		Montage_SetPosition(Montage, FMath::Max(Position, Release));
		Montage_SetPlayRate(Montage, 0.f);
		return;
	}
	Montage_SetPlayRate(Montage, (Release - Position) / Remaining);
}

void ULayeredCharacterAnimInstance::PlayCastRelease()
{
	bWantsCastLoop = false;
	CastLoopMontage = nullptr;
	if (!AnimSet || bStunActive)
	{
		return;
	}
	if (UAnimMontage* Montage = AnimSet->CastMontage)
	{
		const float Release = FMath::Max(0.f, UAnimNotify_CastRelease::FindReleaseTime(Montage));
		if (!Montage_IsPlaying(Montage))
		{
			// Instant spell, or a hit react holds the slot: the cast goes on from the release.
			Montage_Play(Montage, 1.f, EMontagePlayReturnType::MontageLength, Release, false);
		}
		else if (Montage_GetPosition(Montage) < Release)
		{
			Montage_SetPosition(Montage, Release);
		}
		Montage_SetPlayRate(Montage, 1.f);
		return;
	}
	PlayAction(AnimSet->CastRelease, AnimSet->UpperBodySlot, 1);
}

void ULayeredCharacterAnimInstance::StopUpperBody()
{
	bWantsCastLoop = false;
	CastLoopMontage = nullptr;
	if (AnimSet)
	{
		StopSlotAnimation(AnimSet->CastLoop.BlendOutTime, AnimSet->UpperBodySlot);
		if (AnimSet->CastMontage)
		{
			Montage_Stop(AnimSet->CastMontage->BlendOut.GetBlendTime(), AnimSet->CastMontage);
		}
	}
}

bool ULayeredCharacterAnimInstance::PlayHitReact(FVector HitFromWorldDirection)
{
	if (!AnimSet || bStunActive)
	{
		return false;
	}
	const APawn* Pawn = TryGetPawnOwner();
	const FRotator Facing = Pawn ? Pawn->GetActorRotation() : FRotator::ZeroRotator;
	const FCharacterSlotAction* React = &AnimSet->GetHitReact(ClassifyHitDirection(HitFromWorldDirection, Facing));
	if (AnimSet->HeadReactChance > 0.f && AnimSet->HitReactHead.IsSet() && FMath::FRand() < AnimSet->HeadReactChance)
	{
		React = &AnimSet->HitReactHead;
	}
	if (bWantsCastLoop && AnimSet->CastMontage && Montage_IsPlaying(AnimSet->CastMontage))
	{
		CastResumePosition = Montage_GetPosition(AnimSet->CastMontage);
	}
	HitReactMontage = PlayAction(*React, AnimSet->UpperBodySlot, 1);
	return HitReactMontage != nullptr;
}

void ULayeredCharacterAnimInstance::PlayStun()
{
	if (!AnimSet)
	{
		return;
	}
	bWantsCastLoop = false;
	CastLoopMontage = nullptr;
	HitReactMontage = nullptr;
	StopSlotAnimation(AnimSet->Stun.BlendInTime, AnimSet->UpperBodySlot);
	if (AnimSet->CastMontage)
	{
		Montage_Stop(AnimSet->Stun.BlendInTime, AnimSet->CastMontage);
	}
	StunMontage = PlayAction(AnimSet->Stun, AnimSet->FullBodySlot, LayeredCharacterAnim::LoopForever);
	bStunActive = StunMontage != nullptr;
}

void ULayeredCharacterAnimInstance::StopStun()
{
	bStunActive = false;
	if (StunMontage && AnimSet)
	{
		Montage_Stop(AnimSet->Stun.BlendOutTime, StunMontage);
	}
	StunMontage = nullptr;
}

void ULayeredCharacterAnimInstance::HandleMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted)
{
	if (Montage && Montage == HitReactMontage)
	{
		HitReactMontage = nullptr;
		// A hit during a cast: the cast pose comes back once the react is over.
		if (!bInterrupted && bWantsCastLoop && !bStunActive && AnimSet)
		{
			if (AnimSet->CastMontage)
			{
				// A full-body cast may have kept playing under the upper-body react: resume it only if it was stopped.
				if (!Montage_IsPlaying(AnimSet->CastMontage))
				{
					StartCastMontage(CastResumePosition);
				}
			}
			else
			{
				CastLoopMontage = PlayAction(AnimSet->CastLoop, AnimSet->UpperBodySlot, LayeredCharacterAnim::LoopForever);
			}
		}
	}
	else if (Montage && Montage == StunMontage && bInterrupted)
	{
		// Something else took the full-body slot group during the stun (should not happen: reacts are skipped).
		StunMontage = nullptr;
	}
}
