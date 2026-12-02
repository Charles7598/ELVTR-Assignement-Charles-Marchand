#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "SpellDefinition.generated.h"

class USpellEffect;
class UTexture2D;

/**
 * One spell: its timing rules and what it does. All its numbers live in this asset (one asset per spell).
 */
UCLASS(BlueprintType)
class CASTING_API USpellDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Identifies the spell (e.g. Spell.Deathbolt). Optional. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell")
	FGameplayTag SpellTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell")
	TSoftObjectPtr<UTexture2D> Icon;

	/** Cast time in seconds. 0 = instant. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", Units = "s"))
	float CastTime = 0.f;

	/** Own cooldown in seconds, started when the spell fires. 0 = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", Units = "s"))
	float Cooldown = 0.f;

	/** Charges the spell holds. 1 = a normal spell (Cooldown starts when it fires). More than 1: each cast uses a charge,
	 *  and Cooldown is the recharge time of one charge; charges recharge one at a time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "1"))
	int32 MaxCharges = 1;

	/** Which resource this spell spends and gives (e.g. Resource.Souls). Read by the caster's ICastCostPayer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource")
	FGameplayTag ResourceTag;

	/** Resource spent when the spell fires. The cast cannot start (or fire) if the caster cannot pay. 0 = free. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource", meta = (ClampMin = "0"))
	int32 ResourceCost = 0;

	/** The caster's ICastCostPayer prices this spell on each cast (e.g. by the rank of its target), and may refuse it:
	 *  it is asked even when ResourceCost is 0, which is then ignored. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource")
	bool bVariableCost = false;

	/** Does a payer have to agree to this spell (a fixed cost, or a variable one)? */
	bool HasCost() const { return ResourceCost > 0 || bVariableCost; }

	/** Resource given when the spell fires (after its effect ran). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource", meta = (ClampMin = "0"))
	int32 ResourceGain = 0;

	/** Does this spell start the global cooldown (at the start of its cast)? False for off-GCD spells. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing")
	bool bTriggersGlobalCooldown = true;

	/** Use this spell's own global cooldown duration instead of the caster's (UCastingConfig::GlobalCooldown, 1 s by default). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (InlineEditConditionToggle))
	bool bOverrideGlobalCooldown = false;

	/** This spell's own global cooldown, in seconds (e.g. a spell with a short 0.5 s GCD). Used when the toggle is on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", Units = "s", EditCondition = "bOverrideGlobalCooldown"))
	float GlobalCooldownOverride = 1.f;

	/** Can this spell be cast while the global cooldown runs? True for off-GCD spells. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing")
	bool bCastableDuringGlobalCooldown = false;

	/** Can this spell be cast during another spell's cast, without stopping it? Only works for instant spells. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing")
	bool bCastableDuringOtherCast = false;

	/** Can this cast-time spell be cast while moving? If false, moving or jumping cancels its cast.
	 *  Instant spells (CastTime 0) are always castable while moving; this flag only matters for spells with a cast time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing")
	bool bCastableWhileMoving = false;

	/** What the spell does when it fires. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	TObjectPtr<USpellEffect> Effect;

	bool IsInstant() const { return CastTime <= 0.f; }

	bool UsesCharges() const { return MaxCharges > 1; }

	/** Can it be started (or keep casting) while the caster moves? Always true for instant spells. */
	bool CanCastWhileMoving() const { return IsInstant() || bCastableWhileMoving; }

	/** Global cooldown this spell starts, given the caster's default. 0 if it does not trigger the GCD. */
	float GetGlobalCooldownDuration(float DefaultGlobalCooldown) const
	{
		if (!bTriggersGlobalCooldown)
		{
			return 0.f;
		}
		return FMath::Max(0.f, bOverrideGlobalCooldown ? GlobalCooldownOverride : DefaultGlobalCooldown);
	}
};
