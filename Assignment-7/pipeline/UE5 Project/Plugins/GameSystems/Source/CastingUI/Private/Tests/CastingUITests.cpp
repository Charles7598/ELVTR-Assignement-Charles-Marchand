#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySlotWidget.h"
#include "CastBarModel.h"
#include "InputCoreTypes.h"
#include "UObject/Package.h"

namespace CastingUITestUtils
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	// Rule numbers checked here (cast-bar-spec.md, validated 2026-10-27). The game's values live in the WBP class defaults.
	constexpr float FillWidth = 546.f;     // 550 bar - 2 x 2 px padding
	constexpr float DeathboltCastTime = 1.75f;
	constexpr float Pushback = 1.5f;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingUIPushbackShardCountScales, "GameSystems.CastingUI.PushbackShardCountScales", CastingUITestUtils::Flags)
bool FCastingUIPushbackShardCountScales::RunTest(const FString& Parameters)
{
	using namespace CastingUITestUtils;
	const FCastBarTimings T;
	// N = clamp(round(lost px / 40), 3, 12).
	TestEqual(TEXT("Nothing lost (progress was at 0 s): no shards"), FCastingUIMath::ComputeShardCount(0.f, T.ShardPixelsPerShard, T.ShardMin, T.ShardMax), 0);
	TestEqual(TEXT("Tiny loss: at least 3"), FCastingUIMath::ComputeShardCount(20.f, T.ShardPixelsPerShard, T.ShardMin, T.ShardMax), 3);
	TestEqual(TEXT("200 px: 5 shards"), FCastingUIMath::ComputeShardCount(200.f, T.ShardPixelsPerShard, T.ShardMin, T.ShardMax), 5);

	// A full 1.5 s pushback on Deathbolt (1.75 s) loses 468 px: 12 shards.
	const float FullLoss = Pushback / DeathboltCastTime * FillWidth;
	TestEqual(TEXT("Full pushback on Deathbolt: 12 shards"), FCastingUIMath::ComputeShardCount(FullLoss, T.ShardPixelsPerShard, T.ShardMin, T.ShardMax), 12);
	TestEqual(TEXT("Huge loss: capped at 12"), FCastingUIMath::ComputeShardCount(5000.f, T.ShardPixelsPerShard, T.ShardMin, T.ShardMax), 12);

	// More loss never means fewer shards.
	int32 Previous = 0;
	for (float Lost = 1.f; Lost < FillWidth; Lost += 7.f)
	{
		const int32 Count = FCastingUIMath::ComputeShardCount(Lost, T.ShardPixelsPerShard, T.ShardMin, T.ShardMax);
		if (Count < Previous)
		{
			AddError(FString::Printf(TEXT("Shard count went down at %.0f px"), Lost));
			break;
		}
		Previous = Count;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingUICastTimeText, "GameSystems.CastingUI.CastTimeText", CastingUITestUtils::Flags)
bool FCastingUICastTimeText::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Elapsed 1 decimal, total 2 decimals"), FCastingUIMath::FormatCastTime(0.6f, 1.75f, ECastTimeFormat::ElapsedOfTotal, false), FString(TEXT("0.6 / 1.75")));
	TestEqual(TEXT("Finished shows total / total"), FCastingUIMath::FormatCastTime(1.7f, 1.75f, ECastTimeFormat::ElapsedOfTotal, true), FString(TEXT("1.75 / 1.75")));
	TestEqual(TEXT("Remaining format"), FCastingUIMath::FormatCastTime(0.55f, 1.75f, ECastTimeFormat::Remaining, false), FString(TEXT("1.2")));
	TestEqual(TEXT("Delta label uses the real amount"), FCastingUIMath::FormatPushDelta(1.5f), FString(TEXT("−1.5 s")));
	TestEqual(TEXT("Delta label after the 0 s floor"), FCastingUIMath::FormatPushDelta(0.8f), FString(TEXT("−0.8 s")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingUISwipeFollowsRemaining, "GameSystems.CastingUI.SwipeFollowsRemaining", CastingUITestUtils::Flags)
bool FCastingUISwipeFollowsRemaining::RunTest(const FString& Parameters)
{
	// GCD 1 s (0.75 s under Power of Below): the dark part = remaining / duration, shrinking clockwise from 12 o'clock.
	TestEqual(TEXT("GCD just started: full"), FCastingUIMath::ComputeSwipePercent(1.f, 1.f), 1.f);
	TestEqual(TEXT("Quarter left"), FCastingUIMath::ComputeSwipePercent(0.25f, 1.f), 0.25f);
	TestEqual(TEXT("Short GCD"), FCastingUIMath::ComputeSwipePercent(0.375f, 0.75f), 0.5f);
	TestEqual(TEXT("Nothing running"), FCastingUIMath::ComputeSwipePercent(0.f, 1.f), 0.f);
	TestEqual(TEXT("Hand at 12 o'clock when full"), FCastingUIMath::ComputeSwipeHandAngle(1.f), 0.f);
	TestEqual(TEXT("Hand at 9 o'clock with a quarter left"), FCastingUIMath::ComputeSwipeHandAngle(0.25f), 270.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingUIShardFlight, "GameSystems.CastingUI.ShardFlight", CastingUITestUtils::Flags)
bool FCastingUIShardFlight::RunTest(const FString& Parameters)
{
	const FCastBarTimings T;
	TestEqual(TEXT("Outermost of 4 shards: u = -0.375"), FCastingUIMath::ShardU(0, 4), -0.375f);
	TestEqual(TEXT("Symmetric"), FCastingUIMath::ShardU(3, 4), 0.375f);

	FCastBarShardSeed Seed;
	Seed.U = 0.5f;
	TestEqual(TEXT("Invisible before its flight (solid block phase)"), FCastingUIMath::EvaluateShard(Seed, T, -0.01f).Opacity, 0.f);
	const FCastBarShardPose Start = FCastingUIMath::EvaluateShard(Seed, T, 0.f);
	TestEqual(TEXT("Opaque at start"), Start.Opacity, 1.f);
	TestEqual(TEXT("Full size at start"), Start.Scale, 1.f);
	const FCastBarShardPose End = FCastingUIMath::EvaluateShard(Seed, T, T.PushBurstTime);
	TestTrue(TEXT("Rises 90 px"), FMath::IsNearlyEqual(End.Offset.Y, -T.ShardRise, 0.01f));
	TestTrue(TEXT("Spreads u x 56 px"), FMath::IsNearlyEqual(End.Offset.X, 0.5f * T.ShardSpread, 0.01f));
	TestTrue(TEXT("Spins u x 160 degrees"), FMath::IsNearlyEqual(End.AngleDegrees, 0.5f * T.ShardSpin, 0.01f));
	TestTrue(TEXT("Shrinks to 0.6"), FMath::IsNearlyEqual(End.Scale, T.ShardEndScale, 0.001f));
	TestTrue(TEXT("Faded out at the end"), End.Opacity <= 0.001f);
	TestEqual(TEXT("Still opaque at 15 % of the flight"), FCastingUIMath::EvaluateShard(Seed, T, T.PushBurstTime * 0.15f).Opacity, 1.f);
	TestTrue(TEXT("Total burst = 0.08 + 0.62 = 0.70 s"), FMath::IsNearlyEqual(T.PushFlashTime + T.PushBurstTime, 0.70f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingUIBarStateTimings, "GameSystems.CastingUI.BarStateTimings", CastingUITestUtils::Flags)
bool FCastingUIBarStateTimings::RunTest(const FString& Parameters)
{
	const FCastBarTimings T;
	FCastBarModel Model;
	TestEqual(TEXT("Hidden at start"), Model.GetState(), ECastBarState::Hidden);

	Model.Start();
	TestEqual(TEXT("Casting"), Model.GetState(), ECastBarState::Casting);
	Model.Tick(T.FadeInTime * 0.5f, T);
	TestTrue(TEXT("Fading in"), FMath::IsNearlyEqual(Model.GetOpacity(T), 0.5f, 0.01f));
	Model.Tick(T.FadeInTime, T);
	TestEqual(TEXT("Fully visible after the fade-in"), Model.GetOpacity(T), 1.f);

	// Interrupted (stun): hold 1.0 s, fade 0.35 s, then hidden.
	Model.Interrupt();
	Model.Tick(0.9f, T);
	TestEqual(TEXT("Interrupted holds"), Model.GetOpacity(T), 1.f);
	Model.Tick(0.1f + T.EndFadeTime * 0.5f, T);
	TestTrue(TEXT("Interrupted half faded"), FMath::IsNearlyEqual(Model.GetOpacity(T), 0.5f, 0.02f));
	Model.Tick(T.EndFadeTime, T);
	TestEqual(TEXT("Hidden after hold + fade"), Model.GetState(), ECastBarState::Hidden);

	// Succeeded: hold 0.12 s, fade 0.30 s; the 0.25 s flash keeps playing over a queued cast.
	Model.Start();
	Model.Tick(0.5f, T);
	Model.Succeed();
	TestTrue(TEXT("Flash starts at 85 %"), FMath::IsNearlyEqual(Model.GetSuccessFlashOpacity(T), 0.85f));
	Model.Tick(0.1f, T);
	TestEqual(TEXT("Success holds"), Model.GetOpacity(T), 1.f);
	Model.Start(); // queued spell fires
	TestEqual(TEXT("A new cast resets the bar at once"), Model.GetState(), ECastBarState::Casting);
	TestTrue(TEXT("The success flash keeps playing over the new bar"), Model.GetSuccessFlashOpacity(T) > 0.f);
	TestEqual(TEXT("No fade-in from a visible bar"), Model.GetOpacity(T), 1.f);
	Model.Tick(T.SuccessFlashTime, T);
	TestEqual(TEXT("Flash over after 0.25 s"), Model.GetSuccessFlashOpacity(T), 0.f);

	// Pushback: amber frame 0.45 s for every hit, even when nothing was lost.
	Model.Pushback(0.f);
	TestTrue(TEXT("Frame flashes on a hit at 0 s"), Model.IsPushTinted(T));
	TestTrue(TEXT("No loss recorded"), Model.GetTimeSinceLoss() > 1.f);
	Model.Tick(T.PushFrameTintTime + 0.01f, T);
	TestFalse(TEXT("Frame back to gold-dim"), Model.IsPushTinted(T));

	// Cancelled (move, jump): hold 1.0 s, fade 0.35 s.
	Model.Cancel();
	TestEqual(TEXT("Cancelled"), Model.GetState(), ECastBarState::Cancelled);
	Model.Tick(T.CancelledHoldTime + T.EndFadeTime + 0.01f, T);
	TestEqual(TEXT("Hidden after Cancelled"), Model.GetState(), ECastBarState::Hidden);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingUISlotShowsProvidedKeycap, "GameSystems.CastingUI.SlotShowsProvidedKeycap", CastingUITestUtils::Flags)
bool FCastingUISlotShowsProvidedKeycap::RunTest(const FString& Parameters)
{
	// The game supplies the keycap text: on AZERTY the Deathbolt key sends Quote but the keycap shows "3".
	UAbilitySlotWidget* SlotWidget = NewObject<UAbilitySlotWidget>(GetTransientPackage());
	SlotWidget->SetKeyBindingWithLabel(EKeys::Quote, false, FText::FromString(TEXT("3")));
	TestEqual(TEXT("AZERTY Quote shows \"3\""), SlotWidget->GetKeyLabelText().ToString(), FString(TEXT("3")));
	SlotWidget->SetKeyBindingWithLabel(EKeys::Quote, true, FText::FromString(TEXT("3")));
	TestEqual(TEXT("Shift chord shows \"S3\""), SlotWidget->GetKeyLabelText().ToString(), FString(TEXT("S3")));
	SlotWidget->SetKeyBinding(EKeys::Three, false);
	TestEqual(TEXT("Without keycap text: the key's own name"), SlotWidget->GetKeyLabelText().ToString(), FString(TEXT("3")));
	return true;
}

#endif
