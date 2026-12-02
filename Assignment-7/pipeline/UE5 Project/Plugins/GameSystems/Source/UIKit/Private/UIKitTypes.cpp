#include "UIKitTypes.h"

float FUIKitGradient::GetStop(int32 Index) const
{
	if (Stops.IsValidIndex(Index))
	{
		return Stops[Index];
	}
	const int32 Count = Colors.Num();
	return Count > 1 ? static_cast<float>(Index) / static_cast<float>(Count - 1) : 0.f;
}

FLinearColor FUIKitGradient::Evaluate(float T) const
{
	const int32 Count = Colors.Num();
	if (Count == 0)
	{
		return FLinearColor::Transparent;
	}
	if (Count == 1 || T <= GetStop(0))
	{
		return Colors[0];
	}
	for (int32 Index = 1; Index < Count; ++Index)
	{
		const float B = GetStop(Index);
		if (T <= B)
		{
			const float A = GetStop(Index - 1);
			const float Alpha = B > A ? (T - A) / (B - A) : 1.f;
			return FMath::Lerp(Colors[Index - 1], Colors[Index], Alpha);
		}
	}
	return Colors.Last();
}

void FUIKitDamageTrail::Reset(float Fraction)
{
	Fill = FMath::Clamp(Fraction, 0.f, 1.f);
	Trail = Fill;
	DrainFrom = Fill;
	Age = 0.f;
}

void FUIKitDamageTrail::Set(float Fraction)
{
	const float NewFill = FMath::Clamp(Fraction, 0.f, 1.f);
	if (NewFill < Fill)
	{
		// The trail keeps everything lost since it last finished draining, and its hold restarts.
		Trail = FMath::Max(Trail, Fill);
		DrainFrom = Trail;
		Age = 0.f;
	}
	Fill = NewFill;
	if (Trail < Fill)
	{
		Trail = Fill;
		DrainFrom = Fill;
	}
}

void FUIKitDamageTrail::Tick(float DeltaSeconds, float HoldTime, float DrainTime)
{
	if (Trail <= Fill)
	{
		Trail = Fill;
		return;
	}
	Age += FMath::Max(DeltaSeconds, 0.f);
	if (Age <= HoldTime)
	{
		return;
	}
	const float Alpha = DrainTime > 0.f ? FMath::Clamp((Age - HoldTime) / DrainTime, 0.f, 1.f) : 1.f;
	Trail = FMath::Lerp(DrainFrom, Fill, Alpha);
}
