#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "EngagementSubsystem.h"
#include "Engine/DataTable.h"
#include "DTEnemyDefinition.generated.h"

class UHealthConfig;
class UOverheadBarConfig;
class UStatGradesConfig;

/** One name of the mob name list (canon: 200 European first names, Agentic Documentation/data/mob-names.csv). */
USTRUCT(BlueprintType)
struct DARKTOUCH_API FDTMobNameRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Name")
	FText Name;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Name")
	FString Origin;
};

/** The graded stats (canon: Vitality = max HP, Attack = damage, Speed = movement speed for melee). */
namespace DTUnitStats
{
	inline const FName Vitality(TEXT("Vitality"));
	inline const FName Attack(TEXT("Attack"));
	inline const FName Speed(TEXT("Speed"));
}

/**
 * The numbers of one enemy type (Guard, Rogue, Mage, Tank). One asset per type (DA_Enemy_Guard...).
 * Visual assets (mesh, animations, effects) are assigned on the enemy's Blueprint.
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTEnemyDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy")
	FText DisplayName;

	/** Max health (designer 2026-11-07, W2-GP-01: Guard 500, provisional). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy")
	TObjectPtr<UHealthConfig> Health;

	/** Damage of one melee hit (Guard: 40, provisional). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0"))
	float AttackDamage = 40.f;

	/** Seconds between the starts of two attacks (Guard: 2, provisional). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0.1", Units = "s"))
	float AttackInterval = 2.f;

	/** Reach of the attack in cm, from the edge of the enemy's capsule to the edge of the target's (Guard: 2 m). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0", Units = "cm"))
	float AttackRange = 200.f;

	/** Seconds from the start of the swing to the hit (the windup the player can read). PLACEHOLDER (not in canon). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0", Units = "s"))
	float AttackWindup = 0.6f;

	/** Seconds the enemy stays planted after the hit before it moves again. PLACEHOLDER (not in canon). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0", Units = "s"))
	float AttackRecovery = 0.4f;

	/** The hit still lands if the target stepped this far beyond AttackRange during the windup, in cm. PLACEHOLDER. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0", Units = "cm"))
	float AttackRangeTolerance = 50.f;

	/** Distance at which the enemy notices the player, in cm (Guard: 20 m). Being hit also makes it notice. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perception", meta = (ClampMin = "0", Units = "cm"))
	float AggroRange = 2000.f;

	/** Run speed in cm/s (Guard: the player's walk speed, 640). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0", Units = "cm/s"))
	float MoveSpeed = 640.f;

	/** Turn speed toward the target, degrees per second. PLACEHOLDER. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0", Units = "deg/s"))
	float TurnRate = 540.f;

	/** How this enemy spreads around its target and pushes away from close allies (designer, 2026-11-11, W2-GP-33). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	FEngagementSpacingConfig Spacing;

	/** HP bar above the head (DA_OverheadBar_Enemy). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TObjectPtr<UOverheadBarConfig> OverheadBar;

	/** Names a unit of this type can get, one at random when it appears (DT_MobNames). Empty = no name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity", meta = (RequiredAssetDataTags = "RowStructure=/Script/DarkTouch.DTMobNameRow"))
	TObjectPtr<UDataTable> Names;

	/** Hidden grades rolled when it appears (canon: one per stat, S 1.25x, A 1x, B 0.75x; tier odds from the Rank
	 *  Odds board). They show on its corpse, price its Raise and make the soldier it becomes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	TObjectPtr<UStatGradesConfig> Grades;

	/** Raised as a soldier, it follows the player at about this distance, in cm (designer, 2026-11-11, W2-AI-01: ~4 m). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soldier", meta = (ClampMin = "0", Units = "cm"))
	float SoldierFollowDistance = 400.f;

	/** Raised as a soldier, it drops its fight and comes back when it is farther than this from the player, in cm
	 *  (W2-AI-01: 30 m). It attacks the nearest enemy within AggroRange of itself (20 m). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soldier", meta = (ClampMin = "0", Units = "cm"))
	float SoldierLeashRange = 3000.f;

	/** Order Move (group order bar, first version, provisional): the soldier walks to the ordered place, ignoring enemies on
	 *  the way, then holds it; it fights enemies that come within AggroRange but drops the fight beyond this distance
	 *  from its place, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soldier|Orders", meta = (ClampMin = "0", Units = "cm"))
	float SoldierHoldLeashRange = 1000.f;

	/** Order Move: it counts as arrived within this distance of its spot, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soldier|Orders", meta = (ClampMin = "10", Units = "cm"))
	float SoldierHoldArriveRadius = 120.f;

	/** Order Move: the soldiers of a group spread around the ordered place (a sunflower: the n-th one stands about
	 *  this times the square root of n from it), in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soldier|Orders", meta = (ClampMin = "0", Units = "cm"))
	float SoldierHoldSpacing = 150.f;

	/** Seconds between two looks for a nearer target (enemies: the nearest of the player and the soldiers). PLACEHOLDER. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perception", meta = (ClampMin = "0.05", Units = "s"))
	float RetargetInterval = 0.5f;

	/** A unit with idle-break clips plays one after this many seconds of nothing happening (no target, standing
	 *  still), picked at random between Min and Max each time (designer, 2026-11-12: 10 to 20 s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Idle Break", meta = (ClampMin = "0", Units = "s"))
	float IdleBreakIntervalMin = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Idle Break", meta = (ClampMin = "0", Units = "s"))
	float IdleBreakIntervalMax = 20.f;

	/** Team of the enemy (the player is team 0). Same team = allies. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy")
	uint8 TeamId = 1;
};
