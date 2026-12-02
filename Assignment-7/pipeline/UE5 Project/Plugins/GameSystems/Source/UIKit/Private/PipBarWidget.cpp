#include "PipBarWidget.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Blueprint/WidgetTree.h"
#include "UIKitLibrary.h"
#include "UIKitStyle.h"

void UPipBarWidget::BuildDefaultLayout()
{
	Row = MakeWidget<UHorizontalBox>(TEXT("Row"));
	if (Row)
	{
		WidgetTree->RootWidget = Row;
	}
}

void UPipBarWidget::SetValues(int32 InValue, int32 InMax)
{
	const int32 NewMax = FMath::Max(0, InMax);
	const int32 NewValue = FMath::Clamp(InValue, 0, NewMax);
	const int32 OldValue = Value;
	if (NewMax != MaxValue)
	{
		MaxValue = NewMax;
		RebuildPips();
	}
	Value = NewValue;
	for (int32 Index = OldValue; Index < Value && PipFlashAge.IsValidIndex(Index); ++Index)
	{
		PipFlashAge[Index] = 0.f; // Just lit.
	}
	RefreshPips();
}

void UPipBarWidget::RebuildPips()
{
	if (!Row)
	{
		return;
	}
	Row->ClearChildren();
	Pips.Reset();
	PipFlashAge.Init(1000.f, MaxValue);
	for (int32 Index = 0; Index < MaxValue; ++Index)
	{
		UImage* Pip = MakeWidget<UImage>(*FString::Printf(TEXT("Pip_%02d"), Index + 1));
		if (!Pip)
		{
			continue;
		}
		Pip->SetDesiredSizeOverride(PipSize);
		if (UHorizontalBoxSlot* BoxSlot = Row->AddChildToHorizontalBox(Pip))
		{
			BoxSlot->SetPadding(FMargin(Index > 0 ? PipGap : 0.f, 0.f, 0.f, 0.f));
			BoxSlot->SetVerticalAlignment(VAlign_Center);
		}
		Pips.Add(Pip);
	}
	ApplyStyle();
}

void UPipBarWidget::ApplyStyle()
{
	RefreshPips();
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UPipBarWidget::RefreshPips()
{
	const UUIKitStyle& S = GetStyle();
	const bool bFull = bHighlightWhenFull && MaxValue > 0 && Value >= MaxValue;
	for (int32 Index = 0; Index < Pips.Num(); ++Index)
	{
		UImage* Pip = Pips[Index];
		if (!Pip)
		{
			continue;
		}
		const bool bLit = Index < Value;
		// 1 when the pip just lit, fading fast then slowly to 0.
		const float Flash = (bLit && PipFlashAge.IsValidIndex(Index) && GainFlashTime > 0.f && PipFlashAge[Index] < GainFlashTime)
			? FMath::Square(1.f - PipFlashAge[Index] / GainFlashTime) : 0.f;
		const FLinearColor RestFill = !bLit ? S.Panel : (bFull ? S.Gold : S.Cyan);
		const FLinearColor RestOutline = bLit ? (bFull ? S.Gold : S.CyanDeep) : S.Line;
		// A straight blend: going through hue would turn cyan green on its way to white.
		const FLinearColor Fill = FMath::Lerp(RestFill, GainFlashColor, Flash);
		const FLinearColor Outline = FMath::Lerp(RestOutline, GainFlashColor, Flash);
		Pip->SetBrush(UUIKitLibrary::MakeRoundedBrush(Fill, Outline, S.FrameWidth, S.BarRadius, PipSize));
		Pip->SetRenderScale(FVector2D(1.f + (FMath::Max(GainFlashScale, 1.f) - 1.f) * Flash));
	}
	RefreshPipOpacity();
}

void UPipBarWidget::RefreshPipOpacity()
{
	const float Reserved = ComputeReservedOpacity(ReservedTime, ReservedOpacity, ReservedPulseOpacity, ReservedPulsesPerSecond);
	for (int32 Index = 0; Index < Pips.Num(); ++Index)
	{
		if (UImage* Pip = Pips[Index])
		{
			const bool bReserved = Index < Value && Index >= Value - ReservedCount;
			Pip->SetRenderOpacity(bReserved ? Reserved : 1.f);
		}
	}
}

float UPipBarWidget::ComputeReservedOpacity(float Time, float Low, float High, float PulsesPerSecond)
{
	if (PulsesPerSecond <= 0.f)
	{
		return Low;
	}
	return FMath::Lerp(Low, High, 0.5f - 0.5f * FMath::Cos(UE_TWO_PI * PulsesPerSecond * Time));
}

void UPipBarWidget::SetReservedCount(int32 Count)
{
	const int32 NewCount = FMath::Max(0, Count);
	if (NewCount != ReservedCount)
	{
		if (ReservedCount == 0)
		{
			ReservedTime = 0.f; // Each reservation starts on its dim phase.
		}
		ReservedCount = NewCount;
		RefreshPips();
	}
}

float UPipBarWidget::GetPipOpacity(int32 Index) const
{
	const UImage* Pip = Pips.IsValidIndex(Index) ? Pips[Index].Get() : nullptr;
	return Pip ? Pip->GetRenderOpacity() : 1.f;
}

float UPipBarWidget::GetPipScale(int32 Index) const
{
	const UImage* Pip = Pips.IsValidIndex(Index) ? Pips[Index].Get() : nullptr;
	return Pip ? Pip->GetRenderTransform().Scale.X : 1.f;
}

void UPipBarWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	bool bWasFlashing = false;
	for (float& Age : PipFlashAge)
	{
		if (Age < GainFlashTime)
		{
			bWasFlashing = true;
		}
		Age += InDeltaTime;
	}
	ReservedTime += InDeltaTime;
	if (bWasFlashing)
	{
		RefreshPips();
	}
	else if (ReservedCount > 0)
	{
		RefreshPipOpacity();
	}
}
