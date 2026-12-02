#pragma once

#include "CoreMinimal.h"
#include "DTSpellEffect.h"
#include "DTSpellEffect_Cone.generated.h"

class UNiagaraSystem;
class USoundBase;

/**
 * An instant cone from the caster toward the crosshair: every living enemy inside takes the damage once.
 * Used by Splinters (canon): 30 degrees wide, starting from a flat base about twice the player's width (it hits
 * enemies right next to him), rounded far edge. An empowered Splinters (proc) does EmpoweredDamageMultiplier damage.
 * All numbers live in the asset.
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTSpellEffect_Cone : public UDTSpellEffect
{
	GENERATED_BODY()

public:
	/** Damage to each enemy in the cone (before the empowered multiplier; rounded down by the target's health). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cone", meta = (ClampMin = "0"))
	float Damage = 0.f;

	/** Length of the cone in cm (canon: 40 m, provisional). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cone", meta = (ClampMin = "0", Units = "cm"))
	float Length = 0.f;

	/** Full opening angle in degrees (canon: 30). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cone", meta = (ClampMin = "0", ClampMax = "180", Units = "deg"))
	float AngleDeg = 0.f;

	/** Width of the flat base, as a multiple of the caster's width (capsule diameter). Canon: about 2. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cone", meta = (ClampMin = "0"))
	float BaseWidthInCasterWidths = 2.f;

	/** Height difference (cm) above or below the caster still inside the cone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cone", meta = (ClampMin = "0", Units = "cm"))
	float MaxHeight = 400.f;

	/** Played at VisualHeightAboveFeet, facing the cone. Receives the float user parameters "Length" (cm), "Angle" (deg,
	 *  full opening), "BaseHalfWidth" (cm, the area that hits), "StartHalfWidth" (cm, VisualStartHalfWidth: where the shards
	 *  are born) and "Empowered" (0 or 1), and the vector "ApexOffset" (local, cm): the point behind the start where the
	 *  shards' paths meet. Each shard flies away from that point, so a shard born on the left goes to the left edge
	 *  (designer 2026-11-10, W2-GP-30), at the cone's angle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UNiagaraSystem> ConeSystem;

	/** Half width (cm) of the spot the shards are born from, at the torso. Visual only: the area that hits keeps its base
	 *  of BaseWidthInCasterWidths. Small = the shards burst from almost one point (designer 2026-11-10, W2-GP-31). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual", meta = (ClampMin = "0", Units = "cm"))
	float VisualStartHalfWidth = 10.f;

	/** Where the visual starts, in cm above the caster's feet (designer 2026-11-08: the torso). Visual only: the area that hits does not move. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual", meta = (ClampMin = "0", Units = "cm"))
	float VisualHeightAboveFeet = 0.f;

	/** Played on each enemy hit (at its centre). Empty = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UNiagaraSystem> HitSystem;

	/** Played on each enemy hit (one picked at random per hit, at most MaxHitSounds per cast). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> HitSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0"))
	float HitVolume = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0"))
	int32 MaxHitSounds = 3;

	// --- Variants (canon 2026-11-30; each works when its id, from DA_Variants, is equipped) ---

	/** Heavy Splinters: fewer charges, a narrower cone, more damage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Heavy")
	FName HeavyVariant;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Heavy", meta = (ClampMin = "1"))
	int32 HeavyCharges = 1;

	/** The cone's angle and base width are multiplied by this (0.5 = half as wide). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Heavy", meta = (ClampMin = "0"))
	float HeavyWidthScale = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Heavy", meta = (ClampMin = "0"))
	float HeavyDamageScale = 2.f;

	/** Grave Splinters: the shards stay in the ground and slow the enemies in the cone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Grave")
	FName GraveVariant;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Grave", meta = (ClampMin = "0", Units = "s"))
	float GraveDuration = 3.f;

	/** Movement speed of the enemies in it (0.7 = slowed by 30%). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Grave", meta = (ClampMin = "0"))
	float GraveSlowScale = 0.7f;

	/** How often the shards look for enemies, in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Grave", meta = (ClampMin = "0.05", Units = "s"))
	float GravePulse = 0.25f;

	virtual void Execute(const FSpellExecutionContext& Context) const override;

	/** Heavy Splinters: its single charge while equipped. */
	virtual void ApplyVariantRules(AActor* Caster, UCastingComponent* Casting, USpellDefinition* Spell) const override;

	/** Base width in cm for a caster (capsule diameter times BaseWidthInCasterWidths). */
	float GetBaseWidth(const AActor* Caster) const;

	/** How far behind the base (cm) the sides of the cone meet: BaseHalfWidth / tan(AngleDeg / 2). 0 when the cone opens
	 *  180 degrees or more; MaxApexDistance when it does not open (the sides are parallel). */
	static float ComputeApexDistance(float BaseHalfWidth, float AngleDeg);

	/** Upper bound of ComputeApexDistance, for a cone that does not open. */
	static constexpr float MaxApexDistance = 1000000.f;

	/** Where ConeSystem is played for a caster: its feet, raised by VisualHeightAboveFeet. */
	FVector GetVisualOrigin(const AActor* Caster) const;

	/** Living enemies of Caster in the cone from Origin along Direction. */
	void GatherTargets(const AActor* Caster, const FVector& Origin, const FVector& Direction, TArray<AActor*>& OutTargets, float WidthScale = 1.f) const;
};
