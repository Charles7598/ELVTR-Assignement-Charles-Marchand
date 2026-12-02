#pragma once

#include "CoreMinimal.h"
#include "DTGraspHands.h"
#include "DTSpellEffect_GroundBurst.h"
#include "DTSpellEffect_GroundRoot.generated.h"

/**
 * A ground circle that damages like a burst and then holds every target in place, with ghost arms around its legs.
 * Used by Grasp. All numbers live in the asset.
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTSpellEffect_GroundRoot : public UDTSpellEffect_GroundBurst
{
	GENERATED_BODY()

public:
	/** Seconds a target stays rooted (designer 2026-11-08: 4). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Root", meta = (ClampMin = "0", Units = "s"))
	float RootDuration = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FDTGraspHandsSettings Hands;

	// --- Variants (canon 2026-11-30; each works when its id, from DA_Variants, is equipped) ---

	/** Greedy Hands: rooted enemies take more damage from every source while rooted. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Greedy")
	FName GreedyVariant;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Greedy", meta = (ClampMin = "0"))
	float GreedyDamageTakenScale = 1.15f;

	/** Thorned Hands: a shorter root, much more damage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Thorned")
	FName ThornedVariant;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Thorned", meta = (ClampMin = "0", Units = "s"))
	float ThornedRootDuration = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Thorned", meta = (ClampMin = "0"))
	float ThornedDamageScale = 3.f;

	/** Creeping Hands: the circle grows during the root and roots whoever walks in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Creeping")
	FName CreepingVariant;

	/** How much the radius grows by the end of the root (0.5 = 50% wider). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Creeping", meta = (ClampMin = "0"))
	float CreepingGrowth = 0.5f;

	/** How often the circle looks for newcomers, in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Creeping", meta = (ClampMin = "0.05", Units = "s"))
	float CreepingPulse = 0.2f;

	/** The root duration with the caster's variants. */
	float GetRootDuration(const AActor* Caster) const;

protected:
	virtual void OnEnemyHit(const FSpellExecutionContext& Context, AActor* Enemy) const override;
	virtual float GetVariantDamageScale(const AActor* Caster) const override;
	virtual void OnBurst(const FSpellExecutionContext& Context, const FVector& Center) const override;

	/** Roots one enemy for Duration seconds, with its ghost arms (and Greedy Hands' mark). */
	void RootEnemy(const AActor* Caster, AActor* Enemy, float Duration) const;
};
