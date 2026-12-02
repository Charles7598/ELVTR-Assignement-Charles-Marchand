#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DTPlayerConfig.generated.h"

class UDTInputConfig;
class UActionBarLayout;
class UCastingConfig;
class UAimingConfig;
class UCameraRigConfig;
class UHealthConfig;
class UDTCombatConfig;
class ADTEnemyCharacter;
class UDTOrderMarkerStyle;

/**
 * Everything the player character reads at start: the configs of its systems and its movement numbers.
 * One asset, so the designer tunes the player from a single place.
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTPlayerConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Systems")
	TObjectPtr<UDTInputConfig> Input;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Systems")
	TObjectPtr<UActionBarLayout> ActionBar;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Systems")
	TObjectPtr<UCastingConfig> Casting;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Systems")
	TObjectPtr<UAimingConfig> Aiming;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Systems")
	TObjectPtr<UCameraRigConfig> Camera;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Systems")
	TObjectPtr<UHealthConfig> Health;

	/** Souls, Splinters procs, respawn delay (DA_CombatConfig). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Systems")
	TObjectPtr<UDTCombatConfig> Combat;

	/** The look of the army order markers and of the aimed corpse's ring (DA_OrderMarkerStyle). Empty = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Systems")
	TObjectPtr<UDTOrderMarkerStyle> OrderMarkers;

	/** The spell variants (DA_Variants): their colours for the looks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Systems")
	TObjectPtr<class UVariantCatalog> Variants;

	/** The looks of the spell variants: accent rings, rings under the characters, ground rings (DA_VariantLooks). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Systems")
	TObjectPtr<class UDTVariantLookStyle> VariantLooks;

	// Movement copies World of Warcraft (designer, 2026-10-27). WoW client constants, 1 yard = 91.44 cm.

	/** Run speed forward and strafing, in cm/s (WoW: 7.0 yd/s = 640 cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Ground", meta = (ClampMin = "0", Units = "cm/s"))
	float MaxWalkSpeed = 640.f;

	/** Max speed when the input points behind the character (straight or diagonally back), in cm/s.
	 *  640 = as fast backward as forward (designer, 2026-10-27; WoW's backpedal was 4.5 yd/s = 411 cm/s).
	 *  0, or MaxWalkSpeed and more = no backpedal cap. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Ground", meta = (ClampMin = "0", Units = "cm/s"))
	float BackpedalSpeed = 640.f;

	/** Moving backward (input behind the camera), the character turns around and runs toward the camera instead
	 *  of walking backward (designer, 2026-10-27). Forward and strafe keep facing the camera. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Turn Around")
	bool bTurnToRunBackward = true;

	/** Angle between the input and the camera direction beyond which the character turns around, in degrees.
	 *  More than 90 so a pure strafe never turns (backward diagonals are 135). PLACEHOLDER. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Turn Around", meta = (ClampMin = "0", ClampMax = "180", Units = "deg"))
	float TurnAroundAngle = 100.f;

	/** How fast the character turns to face its movement, and back to the camera, in degrees per second
	 *  (900 = a half-turn in 0.2 s). 0 = instant. PLACEHOLDER (feel tuning). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Turn Around", meta = (ClampMin = "0", Units = "deg/s"))
	float TurnAroundRotationRate = 900.f;

	/** How fast the character reaches its speed, in cm/s^2. Very high = instant start, like WoW. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Ground", meta = (ClampMin = "0"))
	float MaxAcceleration = 100000.f;

	/** How fast the character stops when no key is held, in cm/s^2. Very high = instant stop, no sliding. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Ground", meta = (ClampMin = "0"))
	float BrakingDecelerationWalking = 100000.f;

	/** Ground friction: how fast the character changes direction. High = instant turn, no drift. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Ground", meta = (ClampMin = "0"))
	float GroundFriction = 1000.f;

	/** Jump take-off speed, in cm/s (WoW: 7.955 yd/s = 727 cm/s; with WoW gravity: about 1.50 m high). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Air", meta = (ClampMin = "0", Units = "cm/s"))
	float JumpZVelocity = 727.f;

	/** Gravity multiplier on the world gravity (980 cm/s^2). WoW: 19.29 yd/s^2 = 1764 cm/s^2 -> 1.8. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Air", meta = (ClampMin = "0"))
	float GravityScale = 1.8f;

	/** Max falling speed, in cm/s (WoW: 60.148 yd/s = 5500 cm/s). Replaces the engine's 4000 for this character. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Air", meta = (ClampMin = "0", Units = "cm/s"))
	float TerminalFallSpeed = 5500.f;

	/** Steering in the air, 0..1. WoW: 0, the trajectory is locked at take-off (direction and speed). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Air", meta = (ClampMin = "0", ClampMax = "1"))
	float AirControl = 0.f;

	/** Extra air control at low horizontal speed (engine boost). 0 = none, so a standing jump stays straight up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Air", meta = (ClampMin = "0"))
	float AirControlBoostMultiplier = 0.f;

	/** Horizontal friction in the air. 0 = the take-off speed is kept until landing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Air", meta = (ClampMin = "0"))
	float FallingLateralFriction = 0.f;

	/** Horizontal braking in the air when no key is held, in cm/s^2. 0 = releasing the keys mid-air changes nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Air", meta = (ClampMin = "0"))
	float BrakingDecelerationFalling = 0.f;

	/** True: the character always faces the camera direction and Q/D (A/D) strafe (canon: the mouse turns the
	 *  character). False: the character faces where it runs and only turns to the crosshair when casting. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	bool bAlwaysFaceCamera = true;

	/** Turn speed toward the crosshair during a cast when bAlwaysFaceCamera is false (interp speed). PLACEHOLDER. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0"))
	float FaceAimInterpSpeed = 20.f;

	/** Debug command DTHitPlayer: damage per hit. PLACEHOLDER (test value, not a game number). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug", meta = (ClampMin = "0"))
	float DebugHitDamage = 10.f;

	/** Debug command DTStunPlayer: stun duration when none is given. PLACEHOLDER (test value). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug", meta = (ClampMin = "0", Units = "s"))
	float DebugStunDuration = 2.f;

	/** Debug page of the pause menu, "+ Spirit": Spirit given per click. PLACEHOLDER (test value). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug", meta = (ClampMin = "0"))
	int32 DebugSpiritAmount = 100;

	/** Debug page, "Summon a soldier": the unit raised at once at the player's side, free. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug")
	TSoftClassPtr<ADTEnemyCharacter> DebugSoldierClass = TSoftClassPtr<ADTEnemyCharacter>(FSoftObjectPath(TEXT("/Game/DarkTouch/Blueprints/BP_DTEnemy_Guard.BP_DTEnemy_Guard_C")));

	/** Debug page: how far to the player's side the summoned soldier stands. PLACEHOLDER (test value). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug", meta = (ClampMin = "0", Units = "cm"))
	float DebugSoldierDistance = 250.f;

	/** Debug page, "Kill nearby enemies": radius around the player. PLACEHOLDER (test value). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug", meta = (ClampMin = "0", Units = "cm"))
	float DebugKillRadius = 2000.f;

	/** Show the debug text (cast state, GCD, queue, aim mode) on the placeholder HUD. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug")
	bool bShowDebugHUD = true;
};
