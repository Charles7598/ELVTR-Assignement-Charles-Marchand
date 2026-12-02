#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ClothToolsLibrary.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FClothMaxDistanceFromChannelTest, "GameSystems.ClothTools.MaxDistanceFromVertexColor",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FClothMaxDistanceFromChannelTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Red 0 = pinned"), UClothToolsLibrary::MaxDistanceFromChannel(0, 40.f), 0.f);
	TestEqual(TEXT("Red 255 = full max distance"), UClothToolsLibrary::MaxDistanceFromChannel(255, 40.f), 40.f);
	TestTrue(TEXT("Red 51 = 1/5 of 40 cm"), FMath::IsNearlyEqual(UClothToolsLibrary::MaxDistanceFromChannel(51, 40.f), 8.f, 1e-4f));
	TestEqual(TEXT("A negative full distance clamps to 0"), UClothToolsLibrary::MaxDistanceFromChannel(255, -5.f), 0.f);
	FString Error;
	TestFalse(TEXT("No mesh: refused"), UClothToolsLibrary::CreateClothFromSection(nullptr, 0, 0, TEXT("T"), nullptr, 10.f, Error));
	TestFalse(TEXT("No mesh: an error is given"), Error.IsEmpty());
	return true;
}

#endif
