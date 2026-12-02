#pragma once

#include "CoreMinimal.h"
#include "DTSpellEffect.h"
#include "CastingComponent.h"
#include "GameplayTagContainer.h"
#include "DTSpellEffect_PowerOfBelow.generated.h"

class UMaterialInterface;
class UNiagaraSystem;
class USoundBase;
class USpellDefinition;

/**
 * Power of Below (canon: the personal offensive cooldown; unlocked by player level): for Duration seconds the hero's
 * casting is boosted through the Casting plugin's FCastingBoost: the global cooldown is GlobalCooldown, cast times are
 * scaled by CastTimeScale, spenders (spells that cost SpenderResource) are instant and so castable while moving, and
 * Splinters recharges a charge every SplintersRecharge seconds. Recast while on: restarts the time (no stacking).
 * Canon numbers (designer, 2026-10-29, provisional): 15 s, GCD 0.75 s, casts halved, spenders instant, Splinters 3 s;
 * cooldown 120 s (on the spell). Canon look (2026-11-08, concept 2026-11-15): a shout; the arm's cyan aura spreads over
 * the whole body; a transparent cyan circle on the ground under the hero for the whole buff; stones lifted from the
 * ground. The hero carries a UDTPowerOfBelowComponent while it lasts. Every number lives in this asset.
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTSpellEffect_PowerOfBelow : public UDTSpellEffect
{
	GENERATED_BODY()

public:
	// --- Rule ---

	/** Seconds the boost lasts. Canon: 15 s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power of Below", meta = (ClampMin = "0", Units = "s"))
	float Duration = 15.f;

	/** The global cooldown while it lasts (a spell with a shorter one keeps its own). Canon: 0.75 s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power of Below", meta = (ClampMin = "0", Units = "s"))
	float GlobalCooldown = 0.75f;

	/** Cast times are multiplied by this while it lasts. Canon: halved (0.5). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power of Below", meta = (ClampMin = "0"))
	float CastTimeScale = 0.5f;

	/** Spells that cost this resource (the spenders) are instant while it lasts. Canon: Souls. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power of Below")
	FGameplayTag SpenderResource;

	/** The charged spell that recharges faster while it lasts. Canon: Splinters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power of Below")
	TObjectPtr<USpellDefinition> SplintersSpell;

	/** Seconds per charge of SplintersSpell while it lasts. Canon: 3 s (5 s otherwise). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power of Below", meta = (ClampMin = "0", Units = "s"))
	float SplintersRecharge = 3.f;

	// --- Look ---

	/** Burst at the hero's feet when it starts (the shout). Receives the float user parameter "Radius" (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UNiagaraSystem> BurstSystem;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0", Units = "cm"))
	float BurstRadius = 400.f;

	/** The aura over the whole body while it lasts (user parameters AuraColor, EdgeColor, Glow, Fade). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UNiagaraSystem> AuraSystem;

	/** Colour of that aura: the arm's cyan-turquoise. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FLinearColor AuraColor = FLinearColor(0.f, 0.85f, 0.75f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FLinearColor AuraEdgeColor = FLinearColor(0.4f, 1.f, 0.95f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0"))
	float AuraGlow = 4.f;

	/** The circle on the ground under the hero (a decal; its scalars "Intensity" and "FillOpacity" are faded). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UMaterialInterface> CircleMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "1", Units = "cm"))
	float CircleRadius = 220.f;

	/** Seconds the aura and the circle take to appear and to fade at the end. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0", Units = "s"))
	float FadeTime = 0.4f;

	// --- Audio ---

	/** Played when it ends (one picked at random). The start plays the spell's CastSounds. Empty = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> EndSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0"))
	float EndVolume = 0.6f;

	/** The casting boost this asset gives. */
	FCastingBoost MakeBoost() const;

	// --- Variants (canon 2026-11-30; each works when its id, from DA_Variants, is equipped) ---

	/** Long Power: lasts longer, with a longer cooldown. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Long")
	FName LongVariant;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Long", meta = (ClampMin = "0", Units = "s"))
	float LongDuration = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Long", meta = (ClampMin = "0", Units = "s"))
	float LongCooldown = 150.f;

	/** Rage from Below: shorter, but the spenders also deal more damage while it is on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Rage")
	FName RageVariant;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Rage", meta = (ClampMin = "0", Units = "s"))
	float RageDuration = 8.f;

	/** Spender damage multiplier while it is on (1.3 = +30%). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Rage", meta = (ClampMin = "0"))
	float RageSpenderDamageScale = 1.3f;

	/** How long it lasts for this hero (its variant). */
	float GetDurationFor(const AActor* Hero) const;

	/** Long Power: its cooldown while equipped. */
	virtual void ApplyVariantRules(AActor* Caster, UCastingComponent* Casting, USpellDefinition* Spell) const override;

	virtual void Execute(const FSpellExecutionContext& Context) const override;
};
