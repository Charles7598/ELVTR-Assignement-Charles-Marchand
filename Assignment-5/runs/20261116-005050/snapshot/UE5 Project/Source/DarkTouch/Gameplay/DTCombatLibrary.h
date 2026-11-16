#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DTCombatLibrary.generated.h"

class USpellDefinition;

/** Shared combat helpers: spell damage (with procs), who is an enemy, targets in an area. */
UCLASS()
class DARKTOUCH_API UDTCombatLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * A spell of Caster hits Target for Damage: applies the damage (rounded down by the target's health) and tells
	 * the caster's combat component, which rolls the procs. Does nothing on a dead or invalid target.
	 * Returns true if the hit landed.
	 */
	static bool DealSpellDamage(AActor* Caster, AActor* Target, float Damage, const USpellDefinition* Spell, AActor* DamageCauser, bool bLaterTick = false);

	/** The skeletal mesh the player sees on an actor: visible, with the most bones (the body, not a held item). */
	static class USkeletalMeshComponent* FindVisibleBody(const AActor* Actor);

	/** Is Other an enemy of Viewer? Same team (IGenericTeamAgentInterface on the actor or its controller) = not hostile;
	 *  an actor without a team (training dummy) is hostile to everyone. Never hostile to itself. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch|Combat")
	static bool IsHostile(const AActor* Viewer, const AActor* Other);

	/** Has a health component and is not dead. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch|Combat")
	static bool IsAlive(const AActor* Actor);

	/** Living enemies of Caster whose collision touches the sphere (pawns only), each once. */
	static void GatherEnemiesInRadius(const AActor* Caster, const FVector& Center, float Radius, TArray<AActor*>& OutEnemies);

	/**
	 * The Splinters cone, seen from above: starts as a flat base of width BaseWidth at Origin, its sides open by
	 * HalfAngleDeg each, its far edge is rounded at Length from Origin. TargetRadius widens it by the target's size.
	 * Height is ignored up to MaxHeight.
	 */
	static bool IsInCone(const FVector& Origin, const FVector& Direction, float Length, float HalfAngleDeg, float BaseWidth, float MaxHeight, const FVector& TargetLocation, float TargetRadius);

	/** Where the ground is under (or near) a point: a downward trace, or the point itself if nothing is found. */
	static FVector FindGroundBelow(const UWorld* World, const FVector& Point, const AActor* Ignore);

	/**
	 * The corpse a corpse spell (Raise, Reap) would take: among the corpses within Range of the caster (to the body
	 * the player sees), the one closest to the crosshair ray, if it lies within AimAngleDeg of the ray or within
	 * AimRadius cm of it. Null when there is none. Uses the caster's UAimingComponent ray (its eyes without one).
	 */
	static class ADTEnemyCharacter* FindAimedCorpse(const AActor* Caster, float Range, float AimAngleDeg, float AimRadius);

	/** Same search among the living pawns hostile to the caster (Rot), to their centre. Null when there is none. */
	static AActor* FindAimedEnemy(const AActor* Caster, float Range, float AimAngleDeg, float AimRadius);

	/** Same search among the caster's own soldiers that stand and fight (Swap). Null when there is none. */
	static class ADTEnemyCharacter* FindAimedSoldier(const AActor* Caster, float Range, float AimAngleDeg, float AimRadius);

	/** Is Unit one of Commander's soldiers, alive and standing (not rising, not fallen)? */
	static bool IsStandingSoldierOf(const class ADTEnemyCharacter* Unit, const AActor* Commander);
};
