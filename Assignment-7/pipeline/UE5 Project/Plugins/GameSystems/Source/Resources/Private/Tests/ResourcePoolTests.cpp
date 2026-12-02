#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ResourcePoolComponent.h"
#include "UObject/Package.h"

namespace ResourceTestUtils
{
	constexpr EAutomationTestFlags ResourceTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	// Souls (canon): max 6, a spender costs 3.
	constexpr int32 SoulsMax = 6;
	constexpr int32 SpenderCost = 3;

	inline UResourcePoolComponent* MakePool(int32 Max)
	{
		UResourcePoolComponent* Pool = NewObject<UResourcePoolComponent>(GetTransientPackage());
		Pool->SetMaxValue(Max);
		return Pool;
	}
}

using namespace ResourceTestUtils;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FResourceNoOvercapTest, "GameSystems.Resources.NeverAboveMax6", ResourceTestFlags)
bool FResourceNoOvercapTest::RunTest(const FString& Parameters)
{
	UResourcePoolComponent* Pool = MakePool(SoulsMax);
	TestEqual(TEXT("Starts at 0"), Pool->GetValue(), 0);
	TestEqual(TEXT("Adding 5 adds 5"), Pool->Add(5), 5);
	TestEqual(TEXT("Adding 2 at 5 adds only 1"), Pool->Add(2), 1);
	TestEqual(TEXT("Capped at 6"), Pool->GetValue(), SoulsMax);
	TestTrue(TEXT("Full"), Pool->IsFull());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FResourceSpendTest, "GameSystems.Resources.SpendNeedsEnough", ResourceTestFlags)
bool FResourceSpendTest::RunTest(const FString& Parameters)
{
	UResourcePoolComponent* Pool = MakePool(SoulsMax);
	Pool->Add(2);
	TestFalse(TEXT("2 cannot pay 3"), Pool->Spend(SpenderCost));
	TestEqual(TEXT("Nothing spent"), Pool->GetValue(), 2);
	Pool->Add(4);
	TestTrue(TEXT("6 pays 3"), Pool->Spend(SpenderCost));
	TestTrue(TEXT("3 pays 3"), Pool->Spend(SpenderCost));
	TestEqual(TEXT("Empty after two spenders"), Pool->GetValue(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FResourceLowerMaxTest, "GameSystems.Resources.LowerMaxClampsValue", ResourceTestFlags)
bool FResourceLowerMaxTest::RunTest(const FString& Parameters)
{
	UResourcePoolComponent* Pool = MakePool(SoulsMax);
	Pool->Add(6);
	Pool->SetMaxValue(4);
	TestEqual(TEXT("Clamped to the new max"), Pool->GetValue(), 4);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
