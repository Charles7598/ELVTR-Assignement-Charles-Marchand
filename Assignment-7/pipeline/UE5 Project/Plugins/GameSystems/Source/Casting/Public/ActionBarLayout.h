#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ActionBarLayout.generated.h"

class USpellDefinition;

/**
 * Which spell sits in which action slot. Slot index i is fired by the game's i-th slot input.
 * An empty entry is an empty slot.
 */
UCLASS(BlueprintType)
class CASTING_API UActionBarLayout : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action Bar")
	TArray<TObjectPtr<USpellDefinition>> Slots;

	UFUNCTION(BlueprintPure, Category = "Action Bar")
	USpellDefinition* GetSpellInSlot(int32 SlotIndex) const
	{
		return Slots.IsValidIndex(SlotIndex) ? Slots[SlotIndex].Get() : nullptr;
	}
};
