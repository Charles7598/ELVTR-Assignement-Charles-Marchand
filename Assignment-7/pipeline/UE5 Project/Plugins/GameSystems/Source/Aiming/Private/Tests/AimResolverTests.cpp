#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AimResolver.h"
#include "GameFramework/Actor.h"
#include "UObject/Package.h"

namespace AimTestUtils
{
	constexpr EAutomationTestFlags AimTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	inline FAimQuery MakeQuery()
	{
		FAimQuery Query;
		Query.ViewOrigin = FVector::ZeroVector;
		Query.ViewDirection = FVector::ForwardVector;
		Query.TracePoint = FVector(10000.f, 0.f, 0.f);
		return Query;
	}
}

using namespace AimTestUtils;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAimRawTest, "GameSystems.Aiming.RawAimsAtCrosshairPoint", AimTestFlags)
bool FAimRawTest::RunTest(const FString& Parameters)
{
	UAimResolver_Raw* Raw = NewObject<UAimResolver_Raw>(GetTransientPackage());
	AActor* Near = NewObject<AActor>(GetTransientPackage());
	FAimCandidate Candidate;
	Candidate.Actor = Near;
	Candidate.Point = FVector(1000.f, 50.f, 0.f);

	const FAimResult Result = Raw->Resolve(MakeQuery(), { Candidate });
	TestTrue(TEXT("Raw ignores candidates and keeps the crosshair point"), Result.AimPoint.Equals(FVector(10000.f, 0.f, 0.f)));
	TestFalse(TEXT("Not assisted"), Result.bAssisted);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAimSoftTargetTest, "GameSystems.Aiming.SoftTargetPicksClosestToCrosshair", AimTestFlags)
bool FAimSoftTargetTest::RunTest(const FString& Parameters)
{
	UAimResolver_SoftTarget* Soft = NewObject<UAimResolver_SoftTarget>(GetTransientPackage());
	Soft->MaxAngleDegrees = 6.f;
	Soft->MaxDistanceFromRay = 150.f;
	Soft->MaxTargetDistance = 5000.f;

	AActor* A = NewObject<AActor>(GetTransientPackage());
	AActor* B = NewObject<AActor>(GetTransientPackage());
	AActor* Far = NewObject<AActor>(GetTransientPackage());
	AActor* Wide = NewObject<AActor>(GetTransientPackage());

	FAimCandidate CA; CA.Actor = A; CA.Point = FVector(1000.f, 80.f, 0.f);    // ~4.6 deg, 80 cm off the ray
	FAimCandidate CB; CB.Actor = B; CB.Point = FVector(1000.f, 40.f, 0.f);    // ~2.3 deg: best
	FAimCandidate CF; CF.Actor = Far; CF.Point = FVector(6000.f, 0.f, 0.f);   // too far
	FAimCandidate CW; CW.Actor = Wide; CW.Point = FVector(500.f, 200.f, 0.f); // too wide

	FAimResult Result = Soft->Resolve(MakeQuery(), { CA, CB, CF, CW });
	TestTrue(TEXT("Picks the candidate closest to the crosshair"), Result.Target.Get() == B);
	TestTrue(TEXT("Aims at its point"), Result.AimPoint.Equals(CB.Point));
	TestTrue(TEXT("Flagged as assisted"), Result.bAssisted);

	Result = Soft->Resolve(MakeQuery(), { CF, CW });
	TestTrue(TEXT("No valid candidate: falls back to raw aim"), Result.AimPoint.Equals(FVector(10000.f, 0.f, 0.f)) && !Result.bAssisted);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
