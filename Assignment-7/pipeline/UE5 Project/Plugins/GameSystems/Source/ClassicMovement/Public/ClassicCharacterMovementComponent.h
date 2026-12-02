#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ClassicCharacterMovementComponent.generated.h"

/** Which way a character that faces its view (camera) is turned right now. See bTurnToRunBackward. */
UENUM(BlueprintType)
enum class EClassicFacingState : uint8
{
	/** Faces the view (the controller's yaw), the normal state: forward and strafe. */
	FaceView,
	/** Turned around: faces its movement direction while the input points behind the view. */
	FaceMovement,
	/** The backward input stopped: turning back toward the view at TurnAroundRotationRate. */
	ReturningToView
};

/**
 * Character movement with "classic MMO" rules the engine does not have:
 * - Backpedal: on the ground, moving with input that points behind the character's facing (straight back or
 *   diagonally back) is capped at BackpedalSpeed instead of MaxWalkSpeed. Strafing sideways keeps full speed.
 *   Only when the character does not orient to its movement (a character that turns to face where it runs
 *   never walks backward).
 * - Turn to run backward: for a character that faces its view (bUseControllerRotationYaw), input pointing
 *   behind the view (more than TurnAroundAngle from it) turns the character to face its movement, so it runs
 *   toward the camera instead of walking backward. Forward and strafe keep facing the view. The owner must
 *   skip the controller's yaw while IsOverridingViewFacing() is true (see README, FaceRotation).
 * - Terminal fall speed per character: falling speed along gravity is capped at TerminalFallSpeed, instead of
 *   the physics volume's TerminalVelocity (engine default 4000 cm/s). 0 = use the physics volume.
 * Every other setting (speeds, gravity, air control, braking) is the engine's own CharacterMovementComponent.
 */
UCLASS(ClassGroup = (Movement), meta = (BlueprintSpawnableComponent))
class CLASSICMOVEMENT_API UClassicCharacterMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	/** Max ground speed when moving backward (input behind the facing), in cm/s. 0 or MaxWalkSpeed and more = no cap. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character Movement: Classic", meta = (ClampMin = "0", Units = "cm/s"))
	float BackpedalSpeed = 0.f;

	/** Max falling speed along gravity, in cm/s. 0 = use the physics volume's TerminalVelocity. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character Movement: Classic", meta = (ClampMin = "0", Units = "cm/s"))
	float TerminalFallSpeed = 0.f;

	/** A character that faces its view turns around and runs when the input points behind the view. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character Movement: Classic|Turn Around")
	bool bTurnToRunBackward = false;

	/** Angle between the input and the view direction beyond which the character turns around, in degrees.
	 *  More than 90 so a pure strafe (90) never turns. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character Movement: Classic|Turn Around", meta = (ClampMin = "0", ClampMax = "180", Units = "deg"))
	float TurnAroundAngle = 100.f;

	/** How fast the character turns toward its movement, and back toward the view, in degrees per second.
	 *  0 = instant. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character Movement: Classic|Turn Around", meta = (ClampMin = "0", Units = "deg/s"))
	float TurnAroundRotationRate = 900.f;

	/** True while the current ground input points behind the facing (the backpedal cap applies). */
	UFUNCTION(BlueprintPure, Category = "Character Movement: Classic")
	bool IsBackpedaling() const;

	/** Facing state (for animation: a pivot when it switches). */
	UFUNCTION(BlueprintPure, Category = "Character Movement: Classic|Turn Around")
	EClassicFacingState GetFacingState() const { return FacingState; }

	/** True while turned around and facing the movement (running backward relative to the view). */
	UFUNCTION(BlueprintPure, Category = "Character Movement: Classic|Turn Around")
	bool IsRunningBackwardTurned() const { return FacingState == EClassicFacingState::FaceMovement; }

	/** True while the character is still rotating toward its turn-around target (movement, or back to the view). */
	UFUNCTION(BlueprintPure, Category = "Character Movement: Classic|Turn Around")
	bool IsTurningAround() const;

	/** Signed yaw, in degrees, still to turn to reach the turn-around target (0 when facing the view normally). */
	UFUNCTION(BlueprintPure, Category = "Character Movement: Classic|Turn Around")
	float GetFacingDeltaYaw() const;

	/** True when the controller's yaw must not turn the character (it is turned around or returning). */
	UFUNCTION(BlueprintPure, Category = "Character Movement: Classic|Turn Around")
	bool IsOverridingViewFacing() const { return FacingState != EClassicFacingState::FaceView; }

	/** Faces the view at once and drops the turn-around state (e.g. to fire a spell at the crosshair). If the
	 *  input still points behind the view, the character turns toward its movement again from there. */
	UFUNCTION(BlueprintCallable, Category = "Character Movement: Classic|Turn Around")
	void SnapFacingToView();

	/**
	 * The ground speed cap for an input direction: BackpedalSpeed when the input points behind Facing (dot < 0),
	 * RunSpeed otherwise. Pure, so it can be tested without a world.
	 */
	static float ComputeGroundSpeedCap(const FVector& InputDirection, const FVector& Facing, float RunSpeed, float InBackpedalSpeed);

	/** True when InputDirection is more than AngleDegrees away from ViewDirection (on the ground plane). Pure. */
	static bool IsInputBehindView(const FVector& InputDirection, const FVector& ViewDirection, float AngleDegrees);

	/** The fall velocity cap: TerminalFallSpeed if set, else the physics volume's TerminalVelocity. */
	float GetTerminalFallSpeed() const;

	virtual float GetMaxSpeed() const override;
	virtual FVector NewFallVelocity(const FVector& InitialVelocity, const FVector& Gravity, float DeltaTime) const override;
	virtual void PhysicsRotation(float DeltaTime) override;

private:
	/** Yaw of the view: the owner's control rotation (zero without a controller). */
	float GetViewYaw() const;
	float GetFacingTargetYaw() const;
	bool CanTurnAround() const;
	void UpdateTurnAround(float DeltaTime);

	EClassicFacingState FacingState = EClassicFacingState::FaceView;
	/** Yaw of the movement while turned around (kept in the air: the trajectory is the take-off one). */
	float MovementYaw = 0.f;
};
