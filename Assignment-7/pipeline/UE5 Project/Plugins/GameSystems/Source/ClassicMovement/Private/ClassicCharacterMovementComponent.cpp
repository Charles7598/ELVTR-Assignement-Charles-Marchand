#include "ClassicCharacterMovementComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PhysicsVolume.h"

namespace ClassicMovement
{
	/** Below this yaw difference, in degrees, the character counts as facing its target. */
	constexpr float FacingToleranceDegrees = 0.5f;
}

float UClassicCharacterMovementComponent::ComputeGroundSpeedCap(const FVector& InputDirection, const FVector& Facing, float RunSpeed, float InBackpedalSpeed)
{
	if (InBackpedalSpeed <= 0.f)
	{
		return RunSpeed;
	}
	const FVector Input2D = InputDirection.GetSafeNormal2D();
	const FVector Facing2D = Facing.GetSafeNormal2D();
	if (Input2D.IsNearlyZero() || Facing2D.IsNearlyZero())
	{
		return RunSpeed;
	}
	// Behind the facing (straight back or diagonally back). Pure sideways (dot = 0) keeps full speed.
	const bool bBackward = FVector::DotProduct(Input2D, Facing2D) < -UE_KINDA_SMALL_NUMBER;
	return bBackward ? FMath::Min(RunSpeed, InBackpedalSpeed) : RunSpeed;
}

bool UClassicCharacterMovementComponent::IsInputBehindView(const FVector& InputDirection, const FVector& ViewDirection, float AngleDegrees)
{
	const FVector Input2D = InputDirection.GetSafeNormal2D();
	const FVector View2D = ViewDirection.GetSafeNormal2D();
	if (Input2D.IsNearlyZero() || View2D.IsNearlyZero())
	{
		return false;
	}
	const float Cos = FMath::Clamp(static_cast<float>(FVector::DotProduct(Input2D, View2D)), -1.f, 1.f);
	return FMath::RadiansToDegrees(FMath::Acos(Cos)) > AngleDegrees;
}

bool UClassicCharacterMovementComponent::IsBackpedaling() const
{
	// Turned around (or turning back): the character runs where it faces, it does not walk backward.
	if (BackpedalSpeed <= 0.f || FacingState != EClassicFacingState::FaceView || bOrientRotationToMovement || !UpdatedComponent || !IsMovingOnGround() || Acceleration.IsNearlyZero())
	{
		return false;
	}
	const float RunSpeed = Super::GetMaxSpeed();
	return ComputeGroundSpeedCap(Acceleration, UpdatedComponent->GetForwardVector(), RunSpeed, BackpedalSpeed) < RunSpeed;
}

float UClassicCharacterMovementComponent::GetMaxSpeed() const
{
	const float BaseSpeed = Super::GetMaxSpeed();
	if (IsBackpedaling())
	{
		return FMath::Min(BaseSpeed, BackpedalSpeed);
	}
	return BaseSpeed;
}

float UClassicCharacterMovementComponent::GetTerminalFallSpeed() const
{
	if (TerminalFallSpeed > 0.f)
	{
		return TerminalFallSpeed;
	}
	const APhysicsVolume* Volume = GetPhysicsVolume();
	return Volume ? FMath::Abs(Volume->TerminalVelocity) : 0.f;
}

FVector UClassicCharacterMovementComponent::NewFallVelocity(const FVector& InitialVelocity, const FVector& Gravity, float DeltaTime) const
{
	if (TerminalFallSpeed <= 0.f)
	{
		return Super::NewFallVelocity(InitialVelocity, Gravity, DeltaTime);
	}

	// Same as the engine, with this character's own limit instead of the physics volume's.
	FVector Result = InitialVelocity;
	if (DeltaTime > 0.f)
	{
		Result += Gravity * DeltaTime;
		const FVector GravityDir = Gravity.GetSafeNormal();
		if (!GravityDir.IsNearlyZero() && (Result | GravityDir) > TerminalFallSpeed)
		{
			Result = FVector::PointPlaneProject(Result, FVector::ZeroVector, GravityDir) + GravityDir * TerminalFallSpeed;
		}
	}
	return Result;
}

// --- Turn to run backward ---

bool UClassicCharacterMovementComponent::CanTurnAround() const
{
	// Only for a character that faces its view; one that orients to its movement already faces where it runs.
	return bTurnToRunBackward && CharacterOwner && CharacterOwner->bUseControllerRotationYaw && !bOrientRotationToMovement;
}

float UClassicCharacterMovementComponent::GetViewYaw() const
{
	return CharacterOwner ? static_cast<float>(CharacterOwner->GetControlRotation().Yaw) : 0.f;
}

float UClassicCharacterMovementComponent::GetFacingTargetYaw() const
{
	return FacingState == EClassicFacingState::FaceMovement ? MovementYaw : GetViewYaw();
}

float UClassicCharacterMovementComponent::GetFacingDeltaYaw() const
{
	if (FacingState == EClassicFacingState::FaceView || !UpdatedComponent)
	{
		return 0.f;
	}
	return FMath::FindDeltaAngleDegrees(static_cast<float>(UpdatedComponent->GetComponentRotation().Yaw), GetFacingTargetYaw());
}

bool UClassicCharacterMovementComponent::IsTurningAround() const
{
	return FacingState != EClassicFacingState::FaceView && FMath::Abs(GetFacingDeltaYaw()) > ClassicMovement::FacingToleranceDegrees;
}

void UClassicCharacterMovementComponent::SnapFacingToView()
{
	FacingState = EClassicFacingState::FaceView;
	if (!UpdatedComponent)
	{
		return;
	}
	FRotator Rotation = UpdatedComponent->GetComponentRotation();
	Rotation.Yaw = GetViewYaw();
	MoveUpdatedComponent(FVector::ZeroVector, Rotation.GetNormalized(), /*bSweep*/ false);
}

void UClassicCharacterMovementComponent::UpdateTurnAround(float DeltaTime)
{
	if (!CanTurnAround() || !UpdatedComponent)
	{
		FacingState = EClassicFacingState::FaceView;
		return;
	}

	// The facing only changes on the ground: in the air the trajectory (and so the facing) stays the take-off one.
	if (IsMovingOnGround())
	{
		const FVector ViewForward = FRotator(0.f, GetViewYaw(), 0.f).Vector();
		if (IsInputBehindView(Acceleration, ViewForward, TurnAroundAngle))
		{
			FacingState = EClassicFacingState::FaceMovement;
			MovementYaw = static_cast<float>(Acceleration.GetSafeNormal2D().Rotation().Yaw);
		}
		else if (FacingState == EClassicFacingState::FaceMovement)
		{
			FacingState = EClassicFacingState::ReturningToView;
		}
	}

	if (FacingState == EClassicFacingState::FaceView)
	{
		return;
	}

	const FRotator Current = UpdatedComponent->GetComponentRotation();
	const float TargetYaw = GetFacingTargetYaw();
	const float NewYaw = TurnAroundRotationRate <= 0.f
		? TargetYaw
		: FMath::FixedTurn(static_cast<float>(Current.Yaw), TargetYaw, TurnAroundRotationRate * DeltaTime);
	if (FMath::Abs(FMath::FindDeltaAngleDegrees(static_cast<float>(Current.Yaw), NewYaw)) > UE_KINDA_SMALL_NUMBER)
	{
		MoveUpdatedComponent(FVector::ZeroVector, FRotator(Current.Pitch, NewYaw, Current.Roll), /*bSweep*/ false);
	}

	// Back in front of the view: the controller turns the character again.
	if (FacingState == EClassicFacingState::ReturningToView && FMath::Abs(GetFacingDeltaYaw()) <= ClassicMovement::FacingToleranceDegrees)
	{
		SnapFacingToView();
	}
}

void UClassicCharacterMovementComponent::PhysicsRotation(float DeltaTime)
{
	if (HasValidData() && DeltaTime > 0.f)
	{
		UpdateTurnAround(DeltaTime);
	}
	Super::PhysicsRotation(DeltaTime);
}
