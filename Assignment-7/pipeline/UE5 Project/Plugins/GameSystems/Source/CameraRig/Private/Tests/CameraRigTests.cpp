#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CameraRigComponent.h"
#include "CameraRigConfig.h"
#include "UObject/Package.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCameraRigZoomClampTest, "GameSystems.CameraRig.WheelZoomStaysInMinMax", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FCameraRigZoomClampTest::RunTest(const FString& Parameters)
{
	UCameraRigConfig* Config = NewObject<UCameraRigConfig>(GetTransientPackage());
	Config->MinArmLength = 50.f;
	Config->MaxArmLength = 600.f;
	Config->ZoomStep = 50.f;

	TestEqual(TEXT("One notch in from 200"), UCameraRigComponent::ComputeZoomedArmLength(*Config, 200.f, 1.f), 150.f, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("One notch out from 200"), UCameraRigComponent::ComputeZoomedArmLength(*Config, 200.f, -1.f), 250.f, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("Never below the min (50)"), UCameraRigComponent::ComputeZoomedArmLength(*Config, 70.f, 10.f), 50.f, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("Never above the max (600)"), UCameraRigComponent::ComputeZoomedArmLength(*Config, 580.f, -10.f), 600.f, KINDA_SMALL_NUMBER);

	UCameraRigComponent* Rig = NewObject<UCameraRigComponent>(GetTransientPackage());
	Config->DefaultArmLength = 200.f;
	Rig->Config = Config;
	Rig->ApplyConfig();
	TestEqual(TEXT("Starts at the default length"), Rig->GetWantedArmLength(), 200.f, KINDA_SMALL_NUMBER);
	Rig->AddZoomInput(100.f);
	TestEqual(TEXT("Zoomed fully in stops at the min"), Rig->GetWantedArmLength(), 50.f, KINDA_SMALL_NUMBER);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
