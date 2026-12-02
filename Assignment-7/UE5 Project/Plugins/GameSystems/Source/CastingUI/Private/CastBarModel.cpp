#include "CastBarModel.h"

// --- FCastingUIMath ---

int32 FCastingUIMath::ComputeShardCount(float LostPixels, float PixelsPerShard, int32 Min, int32 Max)
{
	if (LostPixels <= 0.f || Max <= 0)
	{
		return 0;
	}
	const int32 Raw = FMath::RoundToInt(LostPixels / FMath::Max(PixelsPerShard, 1.f));
	return FMath::Clamp(Raw, FMath::Min(Min, Max), Max);
}

FString FCastingUIMath::FormatCastTime(float Elapsed, float Total, ECastTimeFormat Format, bool bFinished)
{
	if (Format == ECastTimeFormat::Remaining)
	{
		return FString::Printf(TEXT("%.1f"), bFinished ? 0.f : FMath::Max(Total - Elapsed, 0.f));
	}
	if (bFinished)
	{
		return FString::Printf(TEXT("%.2f / %.2f"), Total, Total);
	}
	return FString::Printf(TEXT("%.1f / %.2f"), FMath::Max(Elapsed, 0.f), Total);
}

FString FCastingUIMath::FormatPushDelta(float AmountLost)
{
	// U+2212 MINUS SIGN, as in the mockup.
	return FString::Printf(TEXT("%s%.1f s"), TEXT("−"), FMath::Max(AmountLost, 0.f));
}

float FCastingUIMath::ComputeSwipePercent(float Remaining, float Duration)
{
	if (Remaining <= 0.f || Duration <= 0.f)
	{
		return 0.f;
	}
	return FMath::Clamp(Remaining / Duration, 0.f, 1.f);
}

float FCastingUIMath::ShardU(int32 Index, int32 Count)
{
	return Count > 0 ? (static_cast<float>(Index) + 0.5f) / static_cast<float>(Count) - 0.5f : 0.f;
}

FCastBarShardPose FCastingUIMath::EvaluateShard(const FCastBarShardSeed& Seed, const FCastBarTimings& Timings, float Age)
{
	FCastBarShardPose Pose;
	const float Flight = FMath::Max(Timings.PushBurstTime, KINDA_SMALL_NUMBER);
	if (Age < 0.f || Age > Flight)
	{
		return Pose; // Not started yet, or landed: invisible.
	}
	const float T = Age / Flight;
	const float Ease = 1.f - FMath::Pow(1.f - T, 3.f); // ease-out cubic
	Pose.Offset.X = (Seed.U * Timings.ShardSpread + Seed.SpreadJitter) * Ease;
	Pose.Offset.Y = -(Timings.ShardRise + Seed.RiseExtra) * Ease;
	Pose.AngleDegrees = (Seed.U * Timings.ShardSpin + Seed.SpinJitter) * Ease;
	Pose.Scale = FMath::Lerp(1.f, Timings.ShardEndScale, Ease);
	const float Opaque = FMath::Clamp(Timings.ShardOpaqueFraction, 0.f, 0.999f);
	Pose.Opacity = T <= Opaque ? 1.f : FMath::Clamp(1.f - (T - Opaque) / (1.f - Opaque), 0.f, 1.f);
	return Pose;
}

// --- FCastBarModel ---

bool FCastBarModel::EnterState(ECastBarState NewState)
{
	const bool bChanged = State != NewState;
	State = NewState;
	TimeInState = 0.f;
	return bChanged;
}

bool FCastBarModel::Start()
{
	// Any cast start resets the bar to Casting at once; fade in from what is visible now.
	FadeInFrom = LastOpacity;
	TimeSincePush = 1000.f;
	TimeSinceLoss = 1000.f;
	LastOpacity = FMath::Max(LastOpacity, 0.f);
	return EnterState(ECastBarState::Casting);
}

bool FCastBarModel::Succeed()
{
	TimeSinceFlash = 0.f;
	LastOpacity = 1.f;
	return EnterState(ECastBarState::Succeeded);
}

bool FCastBarModel::Interrupt()
{
	LastOpacity = 1.f;
	return EnterState(ECastBarState::Interrupted);
}

bool FCastBarModel::Cancel()
{
	LastOpacity = 1.f;
	return EnterState(ECastBarState::Cancelled);
}

void FCastBarModel::Pushback(float AmountLost)
{
	TimeSincePush = 0.f;
	if (AmountLost > 0.f)
	{
		TimeSinceLoss = 0.f;
		LastAmountLost = AmountLost;
	}
}

bool FCastBarModel::Tick(float DeltaSeconds, const FCastBarTimings& Timings)
{
	const float Delta = FMath::Max(DeltaSeconds, 0.f);
	TimeInState += Delta;
	TimeSinceFlash += Delta;
	TimeSincePush += Delta;
	TimeSinceLoss += Delta;

	bool bChanged = false;
	float EndTime = -1.f;
	switch (State)
	{
	case ECastBarState::Succeeded:
		EndTime = Timings.SuccessHoldTime + Timings.SuccessFadeTime;
		break;
	case ECastBarState::Interrupted:
		EndTime = Timings.InterruptedHoldTime + Timings.EndFadeTime;
		break;
	case ECastBarState::Cancelled:
		EndTime = Timings.CancelledHoldTime + Timings.EndFadeTime;
		break;
	default:
		break;
	}
	if (EndTime >= 0.f && TimeInState >= EndTime)
	{
		bChanged = EnterState(ECastBarState::Hidden);
	}
	LastOpacity = GetOpacity(Timings);
	return bChanged;
}

float FCastBarModel::GetOpacity(const FCastBarTimings& Timings) const
{
	auto HoldThenFade = [this](float Hold, float Fade)
	{
		if (TimeInState <= Hold)
		{
			return 1.f;
		}
		return Fade > 0.f ? FMath::Clamp(1.f - (TimeInState - Hold) / Fade, 0.f, 1.f) : 0.f;
	};

	switch (State)
	{
	case ECastBarState::Casting:
		return Timings.FadeInTime > 0.f ? FMath::Lerp(FadeInFrom, 1.f, FMath::Clamp(TimeInState / Timings.FadeInTime, 0.f, 1.f)) : 1.f;
	case ECastBarState::Succeeded:
		return HoldThenFade(Timings.SuccessHoldTime, Timings.SuccessFadeTime);
	case ECastBarState::Interrupted:
		return HoldThenFade(Timings.InterruptedHoldTime, Timings.EndFadeTime);
	case ECastBarState::Cancelled:
		return HoldThenFade(Timings.CancelledHoldTime, Timings.EndFadeTime);
	default:
		return 0.f;
	}
}

float FCastBarModel::GetSuccessFlashOpacity(const FCastBarTimings& Timings) const
{
	if (Timings.SuccessFlashTime <= 0.f || TimeSinceFlash >= Timings.SuccessFlashTime)
	{
		return 0.f;
	}
	return Timings.SuccessFlashOpacity * (1.f - TimeSinceFlash / Timings.SuccessFlashTime);
}

bool FCastBarModel::IsPushTinted(const FCastBarTimings& Timings) const
{
	return TimeSincePush < Timings.PushFrameTintTime;
}
