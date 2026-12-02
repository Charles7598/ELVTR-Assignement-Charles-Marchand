#include "ResourcePoolComponent.h"
#include "GameFramework/Actor.h"

UResourcePoolComponent::UResourcePoolComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UResourcePoolComponent::SetMaxValue(int32 NewMax)
{
	MaxValue = FMath::Max(0, NewMax);
	SetValue(CurrentValue);
}

int32 UResourcePoolComponent::Add(int32 Amount)
{
	if (Amount <= 0)
	{
		return 0;
	}
	const int32 Old = CurrentValue;
	// Rule: never above the cap; the extra is lost.
	SetValue(CurrentValue + Amount);
	return CurrentValue - Old;
}

bool UResourcePoolComponent::Spend(int32 Amount)
{
	if (!CanSpend(Amount))
	{
		return false;
	}
	SetValue(CurrentValue - Amount);
	return true;
}

void UResourcePoolComponent::SetValue(int32 NewValue)
{
	const int32 Old = CurrentValue;
	CurrentValue = FMath::Clamp(NewValue, 0, MaxValue);
	if (Old != CurrentValue)
	{
		OnValueChanged.Broadcast(Old, CurrentValue, MaxValue);
	}
}

UResourcePoolComponent* UResourcePoolComponent::FindPool(const AActor* Actor, FGameplayTag Tag)
{
	if (!Actor)
	{
		return nullptr;
	}
	TInlineComponentArray<UResourcePoolComponent*> Pools(Actor);
	for (UResourcePoolComponent* Pool : Pools)
	{
		if (Pool && Pool->ResourceTag == Tag)
		{
			return Pool;
		}
	}
	return nullptr;
}
