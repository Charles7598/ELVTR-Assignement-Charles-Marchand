#include "ActionBarComponent.h"
#include "ActionBarLayout.h"
#include "SpellDefinition.h"

UActionBarComponent::UActionBarComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UActionBarComponent::InitFromLayout(const UActionBarLayout* Layout)
{
	Slots.Reset();
	if (Layout)
	{
		Slots = Layout->Slots;
	}
	OnActionBarChanged.Broadcast();
}

USpellDefinition* UActionBarComponent::GetSpellInSlot(int32 SlotIndex) const
{
	return Slots.IsValidIndex(SlotIndex) ? Slots[SlotIndex].Get() : nullptr;
}

bool UActionBarComponent::SwapSlots(int32 SlotA, int32 SlotB)
{
	if (SlotA == SlotB || !Slots.IsValidIndex(SlotA) || !Slots.IsValidIndex(SlotB) || Slots[SlotA] == Slots[SlotB])
	{
		return false;
	}
	Slots.Swap(SlotA, SlotB);
	OnActionBarChanged.Broadcast();
	return true;
}
