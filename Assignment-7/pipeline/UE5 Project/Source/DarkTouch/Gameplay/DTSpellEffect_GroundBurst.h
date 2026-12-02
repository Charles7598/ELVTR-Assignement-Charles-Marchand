#pragma once

#include "CoreMinimal.h"
#include "DTSpellEffect.h"
#include "DTSpellEffect_GroundBurst.generated.h"

class UNiagaraSystem;
class USoundBase;

/**
 * A circle on the ground at the crosshair: every living enemy inside takes the damage once.
 * Used by Raw Nova (AoE spender). All numbers live in the asset.
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTSpellEffect_GroundBurst : public UDTSpellEffect
{
	GENERATED_BODY()

public:
	/** Damage to each enemy in the circle (rounded down by the target's health). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Burst", meta = (ClampMin = "0"))
	float Damage = 0.f;

	/** Radius of the circle in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Burst", meta = (ClampMin = "0", Units = "cm"))
	float Radius = 0.f;

	/** Farthest the circle can be placed from the caster, in cm; aiming farther puts it at this distance. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Burst", meta = (ClampMin = "0", Units = "cm"))
	float MaxRange = 0.f;

	/** Deferred decal drawn on the ground during the cast, the size of the circle. Empty = no zone shown. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UMaterialInterface> ZoneMaterial;

	/** How far above and below the centre the zone is projected, in cm (covers slopes and steps). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual", meta = (ClampMin = "1", Units = "cm"))
	float ZoneProjectionDepth = 300.f;

	/** Burst played on the ground at the centre. Receives the float user parameter "Radius" (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UNiagaraSystem> BurstSystem;

	/** Played on each enemy hit (at its centre). Empty = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UNiagaraSystem> HitSystem;

	/** Played at the centre when the burst goes off (one picked at random). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> ImpactSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0"))
	float ImpactVolume = 1.f;

	// --- Variants (canon 2026-11-30; each works when its id, from DA_Variants, is equipped) ---

	/** Slow Nova: a weaker hit on impact, then a stronger one at the same place a moment later. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Second Hit")
	FName SecondHitVariant;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Second Hit", meta = (ClampMin = "0"))
	float FirstHitScale = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Second Hit", meta = (ClampMin = "0"))
	float SecondHitScale = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Second Hit", meta = (ClampMin = "0", Units = "s"))
	float SecondHitDelay = 2.f;

	/** Guarding Nova: the caster's soldiers in the circle get a shield. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Guard")
	FName GuardVariant;

	/** Shield as a fraction of each soldier's max health. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Guard", meta = (ClampMin = "0"))
	float GuardShieldFraction = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Guard", meta = (ClampMin = "0", Units = "s"))
	float GuardDuration = 4.f;

	virtual void Execute(const FSpellExecutionContext& Context) const override;

	/** Where the circle goes for an aim point: on the ground, no farther than MaxRange (horizontally) from the caster. */
	FVector ResolveCenter(const AActor* Caster, const FVector& AimPoint) const;

	virtual bool GetCastZone(const AActor* Caster, FDTCastZone& OutZone) const override;

protected:
	/** Called for each enemy the burst hit, after its damage. */
	virtual void OnEnemyHit(const FSpellExecutionContext& Context, AActor* Enemy) const {}

	/** Damage multiplier of the variants of a subclass (Thorned Hands). */
	virtual float GetVariantDamageScale(const AActor* Caster) const { return 1.f; }

	/** After the burst, for a subclass's variants (Creeping Hands). */
	virtual void OnBurst(const FSpellExecutionContext& Context, const FVector& Center) const {}

	/** Damages every living enemy in the circle once (DamageScale x Damage), with its effects and sound. */
	void BurstAt(const FSpellExecutionContext& Context, const FVector& Center, float DamageScale) const;

private:
	/** The centre for the caster's current aim: the same point for the zone shown and the burst. */
	FVector ResolveAimedCenter(const AActor* Caster) const;
};
