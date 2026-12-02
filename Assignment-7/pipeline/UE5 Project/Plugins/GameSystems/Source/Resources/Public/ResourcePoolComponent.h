#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "ResourcePoolComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FResourcePoolChangedSignature, int32, OldValue, int32, NewValue, int32, MaxValue);

/**
 * A whole-number resource with a cap (mana, souls, rage...).
 * Never goes below 0 or above MaxValue: extra gain is lost (no overcap).
 * The owner sets MaxValue from its data asset (SetMaxValue); the pool holds no game rule.
 */
UCLASS(ClassGroup = (GameSystems), meta = (BlueprintSpawnableComponent))
class RESOURCES_API UResourcePoolComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UResourcePoolComponent();

	/** Which resource this pool holds (e.g. Resource.Souls), so an actor can carry several pools. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource")
	FGameplayTag ResourceTag;

	/** The value changed (gain, spend, reset, new max). */
	UPROPERTY(BlueprintAssignable, Category = "Resource|Events")
	FResourcePoolChangedSignature OnValueChanged;

	/** Sets the cap and clamps the current value to it. */
	UFUNCTION(BlueprintCallable, Category = "Resource")
	void SetMaxValue(int32 NewMax);

	/** Adds Amount, never above the cap. Returns what was really added (the rest is lost). */
	UFUNCTION(BlueprintCallable, Category = "Resource")
	int32 Add(int32 Amount);

	UFUNCTION(BlueprintPure, Category = "Resource")
	bool CanSpend(int32 Amount) const { return Amount >= 0 && Amount <= CurrentValue; }

	/** Spends Amount if there is enough. Returns false (and spends nothing) otherwise. */
	UFUNCTION(BlueprintCallable, Category = "Resource")
	bool Spend(int32 Amount);

	/** Sets the value directly (clamped to 0..Max). */
	UFUNCTION(BlueprintCallable, Category = "Resource")
	void SetValue(int32 NewValue);

	UFUNCTION(BlueprintPure, Category = "Resource")
	int32 GetValue() const { return CurrentValue; }

	UFUNCTION(BlueprintPure, Category = "Resource")
	int32 GetMaxValue() const { return MaxValue; }

	UFUNCTION(BlueprintPure, Category = "Resource")
	bool IsFull() const { return CurrentValue >= MaxValue; }

	/** Finds the pool of an actor holding a resource tag. Null if none. */
	static UResourcePoolComponent* FindPool(const AActor* Actor, FGameplayTag Tag);

private:
	int32 CurrentValue = 0;
	int32 MaxValue = 0;
};
