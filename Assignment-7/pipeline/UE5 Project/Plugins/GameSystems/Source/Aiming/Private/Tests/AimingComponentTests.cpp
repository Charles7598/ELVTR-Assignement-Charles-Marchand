#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AimingComponent.h"
#include "AimingConfig.h"
#include "UObject/Package.h"

namespace AimComponentTestUtils
{
	constexpr EAutomationTestFlags AimComponentTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
}

using namespace AimComponentTestUtils;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAimScreenRayTest, "GameSystems.Aiming.RayGoesThroughCrosshairScreenPosition", AimComponentTestFlags)
bool FAimScreenRayTest::RunTest(const FString& Parameters)
{
	constexpr float FOV = 90.f;            // tan(45) = 1: the screen edge is 45 degrees off the view axis.
	constexpr float Aspect = 16.f / 9.f;
	const FRotator Level = FRotator::ZeroRotator;

	const FVector Centre = UAimingComponent::ComputeScreenRayDirection(Level, FOV, Aspect, FVector2D(0.5, 0.5));
	TestTrue(TEXT("Screen centre = straight ahead"), Centre.Equals(FVector::ForwardVector, 1e-4f));

	const FVector RightEdge = UAimingComponent::ComputeScreenRayDirection(Level, FOV, Aspect, FVector2D(1.0, 0.5));
	TestTrue(TEXT("Right edge = 45 degrees to the right"), RightEdge.Equals(FVector(1.f, 1.f, 0.f).GetSafeNormal(), 1e-4f));

	const FVector TopCentre = UAimingComponent::ComputeScreenRayDirection(Level, FOV, Aspect, FVector2D(0.5, 0.0));
	const float ExpectedUp = FMath::RadiansToDegrees(FMath::Atan(1.f / Aspect));
	TestEqual(TEXT("Top centre is above the view axis by atan(1/aspect)"), static_cast<float>(FMath::RadiansToDegrees(FMath::Asin(TopCentre.Z))), ExpectedUp, 1e-2f);

	// A crosshair above and left of centre aims up and left; the ray follows the view rotation.
	const FVector UpLeft = UAimingComponent::ComputeScreenRayDirection(Level, FOV, Aspect, FVector2D(0.4, 0.4));
	TestTrue(TEXT("Above-left crosshair aims up"), UpLeft.Z > 0.f);
	TestTrue(TEXT("Above-left crosshair aims left"), UpLeft.Y < 0.f);
	const FRotator TurnedRight(0.f, 90.f, 0.f);
	const FVector Turned = UAimingComponent::ComputeScreenRayDirection(TurnedRight, FOV, Aspect, FVector2D(0.5, 0.5));
	TestTrue(TEXT("Centre ray follows the camera yaw"), Turned.Equals(FVector::RightVector, 1e-4f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAimCrosshairPositionTest, "GameSystems.Aiming.CrosshairScreenPositionFromConfig", AimComponentTestFlags)
bool FAimCrosshairPositionTest::RunTest(const FString& Parameters)
{
	UAimingComponent* Aiming = NewObject<UAimingComponent>(GetTransientPackage());
	TestTrue(TEXT("No config: screen centre"), Aiming->GetCrosshairScreenPosition().Equals(FVector2D(0.5, 0.5)));

	UAimingConfig* Config = NewObject<UAimingConfig>(GetTransientPackage());
	const FVector2D FromData(0.42, 0.37);
	Config->CrosshairScreenPosition = FromData;
	Aiming->Config = Config;
	TestTrue(TEXT("The crosshair position comes from the config (single source)"), Aiming->GetCrosshairScreenPosition().Equals(FromData));

	Aiming->SetCrosshairScreenPosition(FVector2D(0.6, 0.3));
	TestTrue(TEXT("Runtime override"), Aiming->GetCrosshairScreenPosition().Equals(FVector2D(0.6, 0.3)));
	Aiming->SetCrosshairScreenPosition(FVector2D(1.5, -1.0));
	TestTrue(TEXT("Override is clamped to the screen"), Aiming->GetCrosshairScreenPosition().Equals(FVector2D(1.0, 0.0)));
	Aiming->ClearCrosshairScreenPositionOverride();
	TestTrue(TEXT("Back to the config value"), Aiming->GetCrosshairScreenPosition().Equals(FromData));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
