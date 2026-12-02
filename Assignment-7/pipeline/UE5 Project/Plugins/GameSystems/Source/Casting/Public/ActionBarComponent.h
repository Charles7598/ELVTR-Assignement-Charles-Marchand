#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ActionBarComponent.generated.h"

class UActionBarLayout;
class USpellDefinition;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FActionBarChangedSignature);

/**
 * The action bar of one character while the game runs: starts as a copy of a UActionBarLayout, then the player can
 * move spells between slots. The layout asset itself is never changed. Lives as long as its owner.
 */
UCLASS(ClassGroup = (Casting), meta = (BlueprintSpawnableComponent))
class CASTING_API UActionBarComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UActionBarComponent();

	/** Starts from this layout (null = an empty bar). */
	UFUNCTION(BlueprintCallable, Category = "Action Bar")
	void InitFromLayout(const UActionBarLayout* Layout);

	/** Spell in a slot (null = empty slot or index out of range). */
	UFUNCTION(BlueprintPure, Category = "Action Bar")
	USpellDefinition* GetSpellInSlot(int32 SlotIndex) const;

	/** Number of slots. */
	UFUNCTION(BlueprintPure, Category = "Action Bar")
	int32 GetNumSlots() const { return Slots.Num(); }

	/** Exchanges two slots. An empty target means the spell simply moves. False if nothing changed. */
	UFUNCTION(BlueprintCallable, Category = "Action Bar")
	bool SwapSlots(int32 SlotA, int32 SlotB);

	/** A slot changed. */
	UPROPERTY(BlueprintAssignable, Category = "Action Bar")
	FActionBarChangedSignature OnActionBarChanged;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<USpellDefinition>> Slots;
};
