#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HealthComponent.generated.h"

class UHealthConfig;
class UDamageType;
class AController;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FHealthChangedSignature, int32, OldHealth, int32, NewHealth, int32, MaxHealth, AActor*, Instigator);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDamagedSignature, int32, Amount, AActor*, Instigator);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDeathSignature, AActor*, Killer);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FRevivedSignature);

/**
 * Whole-number health. Damage is always rounded down to a whole number before it is applied.
 * Listens to the owner's engine damage (UGameplayStatics::ApplyDamage), so any damage source works
 * without knowing this component. Max health comes from a UHealthConfig asset.
 */
UCLASS(ClassGroup = (GameSystems), meta = (BlueprintSpawnableComponent))
class HEALTH_API UHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHealthComponent();

	/** Max health. Required. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	TObjectPtr<UHealthConfig> Config;

	/** Health changed (damage, heal, revive). */
	UPROPERTY(BlueprintAssignable, Category = "Health|Events")
	FHealthChangedSignature OnHealthChanged;

	/** A hit landed (even one rounded down to 0 damage). Amount = whole damage applied. */
	UPROPERTY(BlueprintAssignable, Category = "Health|Events")
	FDamagedSignature OnDamaged;

	/** Health reached 0. */
	UPROPERTY(BlueprintAssignable, Category = "Health|Events")
	FDeathSignature OnDeath;

	/** Back to full health after a death. */
	UPROPERTY(BlueprintAssignable, Category = "Health|Events")
	FRevivedSignature OnRevived;

	/** Applies damage. The amount is rounded down to a whole number. Returns the whole damage really applied. */
	UFUNCTION(BlueprintCallable, Category = "Health")
	int32 ApplyDamage(float RawAmount, AActor* InInstigator);

	/** Heals by a whole amount (rounded down), never above max. Does nothing when dead. Returns the amount healed. */
	UFUNCTION(BlueprintCallable, Category = "Health")
	int32 Heal(float RawAmount, AActor* InInstigator);

	/** Sets health to max (from the config). Used at start and on revive. */
	UFUNCTION(BlueprintCallable, Category = "Health")
	void ResetToMax();

	/** Brings a dead owner back at full health. */
	UFUNCTION(BlueprintCallable, Category = "Health")
	void Revive();

	UFUNCTION(BlueprintPure, Category = "Health")
	int32 GetHealth() const { return CurrentHealth; }

	/** Max health = the config's MaxHealth x Multiplier, rounded down (at least 1); e.g. a unit's grade and rank.
	 *  Health keeps its fraction of the max. */
	UFUNCTION(BlueprintCallable, Category = "Health")
	void SetMaxHealthMultiplier(float Multiplier);

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetMaxHealthMultiplier() const { return MaxHealthMultiplier; }

	UFUNCTION(BlueprintPure, Category = "Health")
	int32 GetMaxHealth() const;

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetHealthPercent() const;

	UFUNCTION(BlueprintPure, Category = "Health")
	bool IsDead() const { return bDead; }

	/** The rounding rule, shared with tests: damage and HP loss are rounded down to a whole number. */
	static int32 RoundDamage(float RawAmount);

	// --- Damage taken modifiers and shields (spell effects: a mark, a curse, a ward) ---

	/** Who a damage modifier applies to: null = every hit; else only the hits whose instigator it accepts. */
	using FInstigatorFilter = TFunction<bool(const AActor* Instigator)>;

	/** Damage taken is multiplied by Multiplier (1.15 = +15%, 0.8 = -20%) for Duration seconds (0 or less = until
	 *  removed). One modifier per Source: setting it again replaces it (and refreshes its time). Modifiers multiply. */
	void SetDamageTakenModifier(FName Source, float Multiplier, float Duration, FInstigatorFilter AppliesTo = nullptr);

	void RemoveDamageTakenModifier(FName Source);

	/** The product of the live modifiers that apply to a hit from Instigator. */
	float GetDamageTakenMultiplier(const AActor* Instigator) const;

	/** A shield that absorbs Amount whole damage for Duration seconds (0 or less = until used up). One per Source:
	 *  setting it again replaces it. Shields take the damage before health, the oldest first. */
	UFUNCTION(BlueprintCallable, Category = "Health")
	void SetShield(FName Source, int32 Amount, float Duration);

	/** Whole damage the live shields can still absorb. */
	UFUNCTION(BlueprintPure, Category = "Health")
	int32 GetShield() const;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser);

	struct FDamageModifier
	{
		FName Source;
		float Multiplier = 1.f;
		double EndTime = 0.0;
		FInstigatorFilter AppliesTo;
	};
	struct FShield
	{
		FName Source;
		int32 Amount = 0;
		double EndTime = 0.0;
	};

	/** World time now (0 without a world: timed modifiers then never expire). */
	double GetNow() const;
	void RemoveExpired() const;

	mutable TArray<FDamageModifier> DamageModifiers;
	mutable TArray<FShield> Shields;

	int32 CurrentHealth = 0;
	float MaxHealthMultiplier = 1.f;
	bool bDead = false;
};
