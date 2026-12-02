#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ClassicCharacterMovementComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FClassicMovementBackpedalCapTest, "GameSystems.ClassicMovement.BackpedalCap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FClassicMovementBackpedalCapTest::RunTest(const FString& Parameters)
{
	constexpr float Run = 640.f;
	constexpr float Back = 411.f;
	const FVector Facing = FVector::ForwardVector;
	using UComp = UClassicCharacterMovementComponent;

	TestEqual(TEXT("Forward: run speed"), UComp::ComputeGroundSpeedCap(FVector(1, 0, 0), Facing, Run, Back), Run);
	TestEqual(TEXT("Strafe right: run speed"), UComp::ComputeGroundSpeedCap(FVector(0, 1, 0), Facing, Run, Back), Run);
	TestEqual(TEXT("Strafe left: run speed"), UComp::ComputeGroundSpeedCap(FVector(0, -1, 0), Facing, Run, Back), Run);
	TestEqual(TEXT("Forward diagonal: run speed"), UComp::ComputeGroundSpeedCap(FVector(1, 1, 0), Facing, Run, Back), Run);
	TestEqual(TEXT("Backward: backpedal speed"), UComp::ComputeGroundSpeedCap(FVector(-1, 0, 0), Facing, Run, Back), Back);
	TestEqual(TEXT("Backward diagonal: backpedal speed"), UComp::ComputeGroundSpeedCap(FVector(-1, 1, 0), Facing, Run, Back), Back);
	TestEqual(TEXT("Backpedal 0 = no cap"), UComp::ComputeGroundSpeedCap(FVector(-1, 0, 0), Facing, Run, 0.f), Run);
	TestEqual(TEXT("Backpedal above run speed = run speed"), UComp::ComputeGroundSpeedCap(FVector(-1, 0, 0), Facing, Run, 900.f), Run);
	TestEqual(TEXT("Rotated facing: input behind it is backward"), UComp::ComputeGroundSpeedCap(FVector(0, -1, 0), FVector(0, 1, 0), Run, Back), Back);
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FClassicMovementTurnAroundAngleTest, "GameSystems.ClassicMovement.TurnAroundAngle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FClassicMovementTurnAroundAngleTest::RunTest(const FString& Parameters)
{
	constexpr float Angle = 100.f;
	const FVector View = FVector::ForwardVector;
	using UComp = UClassicCharacterMovementComponent;

	TestFalse(TEXT("Forward: faces the view"), UComp::IsInputBehindView(FVector(1, 0, 0), View, Angle));
	TestFalse(TEXT("Forward diagonal (45): faces the view"), UComp::IsInputBehindView(FVector(1, 1, 0), View, Angle));
	TestFalse(TEXT("Strafe right (90): faces the view"), UComp::IsInputBehindView(FVector(0, 1, 0), View, Angle));
	TestFalse(TEXT("Strafe left (90): faces the view"), UComp::IsInputBehindView(FVector(0, -1, 0), View, Angle));
	TestTrue(TEXT("Backward diagonal (135): turns around"), UComp::IsInputBehindView(FVector(-1, 1, 0), View, Angle));
	TestTrue(TEXT("Backward (180): turns around"), UComp::IsInputBehindView(FVector(-1, 0, 0), View, Angle));
	TestFalse(TEXT("95 degrees, below a 100 threshold: faces the view"), UComp::IsInputBehindView(FRotator(0, 95, 0).Vector(), View, Angle));
	TestTrue(TEXT("105 degrees, above a 100 threshold: turns around"), UComp::IsInputBehindView(FRotator(0, 105, 0).Vector(), View, Angle));
	TestTrue(TEXT("Rotated view: input behind it turns around"), UComp::IsInputBehindView(FVector(0, -1, 0), FVector(0, 1, 0), Angle));
	TestFalse(TEXT("No input: no turn"), UComp::IsInputBehindView(FVector::ZeroVector, View, Angle));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
