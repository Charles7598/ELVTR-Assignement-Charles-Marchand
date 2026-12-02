#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngagementSubsystem.h"

namespace EngagementTestUtils
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
}

using namespace EngagementTestUtils;

/** Rule: as many places as fit at MinSlotSpacing apart on the ring, capped by MaxSlots, at least 1. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEngagementSlotCountTest, "GameSystems.Engagement.SlotCountFromRingAndSpacing", Flags)
bool FEngagementSlotCountTest::RunTest(const FString& Parameters)
{
	FEngagementSpacingConfig Config;
	Config.MaxSlots = 6;
	Config.MinSlotSpacing = 130.f;
	TestEqual(TEXT("Ring 168 cm: 8 fit, capped at 6"), UEngagementSubsystem::ComputeSlotCount(168.f, Config), 6);
	TestEqual(TEXT("Ring 60 cm: 2 fit"), UEngagementSubsystem::ComputeSlotCount(60.f, Config), 2);
	TestEqual(TEXT("Ring 10 cm: at least 1"), UEngagementSubsystem::ComputeSlotCount(10.f, Config), 1);
	return true;
}

/** Rule: the places are evenly spread on the ring, at its radius. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEngagementSlotRingTest, "GameSystems.Engagement.SlotsAreEvenlySpreadAroundTheTarget", Flags)
bool FEngagementSlotRingTest::RunTest(const FString& Parameters)
{
	const FVector Center(100.f, 200.f, 50.f);
	constexpr float Radius = 150.f;
	constexpr int32 Count = 4;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FVector Here = UEngagementSubsystem::ComputeSlotLocation(Center, Radius, Index, Count);
		const FVector Next = UEngagementSubsystem::ComputeSlotLocation(Center, Radius, (Index + 1) % Count, Count);
		TestEqual(FString::Printf(TEXT("Place %d on the ring"), Index), static_cast<float>(FVector::Dist2D(Here, Center)), Radius, 0.01f);
		TestEqual(FString::Printf(TEXT("Place %d at the target's height"), Index), static_cast<float>(Here.Z), 50.f, 0.01f);
		TestEqual(FString::Printf(TEXT("Place %d a quarter turn from the next"), Index), static_cast<float>(FVector::Dist2D(Here, Next)), Radius * UE_SQRT_2, 0.01f);
	}
	return true;
}

/** Rule: an attacker takes the free place nearest to it; none when all are taken. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEngagementNearestFreeTest, "GameSystems.Engagement.NearestFreeSlot", Flags)
bool FEngagementNearestFreeTest::RunTest(const FString& Parameters)
{
	const FVector Center = FVector::ZeroVector;
	TArray<bool> Taken = { false, false, false, false };
	TestEqual(TEXT("Coming from +Y: place 1"), UEngagementSubsystem::PickNearestFreeSlot(FVector(0.f, 500.f, 0.f), Center, 100.f, Taken), 1);
	Taken[1] = true;
	const int32 Next = UEngagementSubsystem::PickNearestFreeSlot(FVector(0.f, 500.f, 0.f), Center, 100.f, Taken);
	TestTrue(TEXT("Place 1 taken: a neighbour (0 or 2)"), Next == 0 || Next == 2);
	Taken = { true, true, true, true };
	TestEqual(TEXT("All taken: none"), UEngagementSubsystem::PickNearestFreeSlot(FVector(0.f, 500.f, 0.f), Center, 100.f, Taken), INDEX_NONE);
	return true;
}

/** Rule: the push fades from SeparationStrength (same spot) to 0 at SeparationRadius, away from the neighbour. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEngagementPushTest, "GameSystems.Engagement.PushApartWhenClose", Flags)
bool FEngagementPushTest::RunTest(const FString& Parameters)
{
	FEngagementSpacingConfig Config;
	Config.SeparationRadius = 100.f;
	Config.SeparationStrength = 0.4f;
	Config.MaxNeighboursForPush = 3;
	const FVector Push = UEngagementSubsystem::ComputeSeparation(FVector::ZeroVector, { FVector(50.f, 0.f, 30.f) }, Config);
	TestEqual(TEXT("Halfway inside the radius: half strength"), static_cast<float>(Push.Size()), 0.2f, 0.001f);
	TestTrue(TEXT("Away from the neighbour, horizontal"), Push.X < 0.f && FMath::IsNearlyZero(Push.Y) && FMath::IsNearlyZero(Push.Z));
	TestTrue(TEXT("Beyond the radius: no push"), UEngagementSubsystem::ComputeSeparation(FVector::ZeroVector, { FVector(120.f, 0.f, 0.f) }, Config).IsNearlyZero());
	const FVector Same = UEngagementSubsystem::ComputeSeparation(FVector::ZeroVector, { FVector::ZeroVector }, Config);
	TestEqual(TEXT("Same spot: full strength"), static_cast<float>(Same.Size()), 0.4f, 0.001f);
	return true;
}

/** Rule: with more neighbours than MaxNeighboursForPush inside the radius, no push (a crowd may overlap). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEngagementCrowdTest, "GameSystems.Engagement.NoPushInACrowd", Flags)
bool FEngagementCrowdTest::RunTest(const FString& Parameters)
{
	FEngagementSpacingConfig Config;
	Config.SeparationRadius = 100.f;
	Config.SeparationStrength = 0.4f;
	Config.MaxNeighboursForPush = 3;
	const TArray<FVector> Three = { FVector(50.f, 0.f, 0.f), FVector(0.f, 60.f, 0.f), FVector(-70.f, 0.f, 0.f) };
	TestFalse(TEXT("3 neighbours: still pushed"), UEngagementSubsystem::ComputeSeparation(FVector::ZeroVector, Three, Config).IsNearlyZero());
	TArray<FVector> Four = Three;
	Four.Add(FVector(0.f, -40.f, 0.f));
	TestTrue(TEXT("4 neighbours: a crowd, no push"), UEngagementSubsystem::ComputeSeparation(FVector::ZeroVector, Four, Config).IsNearlyZero());
	return true;
}

#endif
