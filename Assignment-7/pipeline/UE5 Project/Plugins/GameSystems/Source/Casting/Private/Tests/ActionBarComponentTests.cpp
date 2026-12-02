#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ActionBarComponent.h"
#include "ActionBarLayout.h"
#include "SpellDefinition.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FActionBarSwapTest, "GameSystems.Casting.ActionBar.SwapAndMove", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FActionBarSwapTest::RunTest(const FString& Parameters)
{
	USpellDefinition* SpellA = NewObject<USpellDefinition>();
	USpellDefinition* SpellB = NewObject<USpellDefinition>();
	UActionBarLayout* Layout = NewObject<UActionBarLayout>();
	Layout->Slots = { SpellA, SpellB, nullptr };

	UActionBarComponent* Bar = NewObject<UActionBarComponent>();
	Bar->InitFromLayout(Layout);
	TestTrue(TEXT("Starts as the layout"), Bar->GetSpellInSlot(0) == SpellA && Bar->GetSpellInSlot(1) == SpellB && Bar->GetSpellInSlot(2) == nullptr);

	TestTrue(TEXT("Two spells swap"), Bar->SwapSlots(0, 1));
	TestTrue(TEXT("Slot 0 holds B"), Bar->GetSpellInSlot(0) == SpellB);
	TestTrue(TEXT("Slot 1 holds A"), Bar->GetSpellInSlot(1) == SpellA);

	TestTrue(TEXT("A spell moves to an empty slot"), Bar->SwapSlots(1, 2));
	TestNull(TEXT("Its old slot is empty"), Bar->GetSpellInSlot(1));
	TestTrue(TEXT("Its new slot holds it"), Bar->GetSpellInSlot(2) == SpellA);

	TestFalse(TEXT("A slot onto itself changes nothing"), Bar->SwapSlots(0, 0));
	TestFalse(TEXT("An index out of range changes nothing"), Bar->SwapSlots(0, 3));
	TestFalse(TEXT("A negative index changes nothing"), Bar->SwapSlots(INDEX_NONE, 0));
	TestTrue(TEXT("Slot 0 still holds B"), Bar->GetSpellInSlot(0) == SpellB);

	TestTrue(TEXT("The layout asset is untouched"), Layout->Slots[0] == SpellA && Layout->Slots[1] == SpellB && Layout->Slots[2] == nullptr);
	return true;
}

#endif
