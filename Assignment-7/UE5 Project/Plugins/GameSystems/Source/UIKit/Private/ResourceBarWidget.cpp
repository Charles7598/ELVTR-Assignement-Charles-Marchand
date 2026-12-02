#include "ResourceBarWidget.h"
#include "UIKitLibrary.h"
#include "UIKitShapes.h"
#include "UIKitStyle.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"

void UResourceBarWidget::BuildDefaultLayout()
{
	BarRoot = MakeWidget<USizeBox>(TEXT("BarRoot"));
	USizeBox* Root = BarRoot;
	UOverlay* Overlay = MakeWidget<UOverlay>(TEXT("Layers"));
	if (!Root || !Overlay)
	{
		return;
	}
	Root->SetWidthOverride(BarSize.X);
	Root->SetHeightOverride(BarSize.Y);
	Root->SetContent(Overlay);
	WidgetTree->RootWidget = Root;

	// Row: [badge] [bar]. The badge stays collapsed until SetBadge, so a bar without one keeps its size.
	UHorizontalBox* Row = MakeWidget<UHorizontalBox>(TEXT("Row"));
	BadgeRoot = MakeWidget<USizeBox>(TEXT("BadgeRoot"));
	UOverlay* BadgeLayers = MakeWidget<UOverlay>(TEXT("BadgeLayers"));
	BadgeOutline = MakeWidget<UUIKitGlyph>(TEXT("BadgeOutline"));
	BadgeFill = MakeWidget<UUIKitGlyph>(TEXT("BadgeFill"));
	if (Row && BadgeRoot && BadgeLayers && BadgeOutline && BadgeFill)
	{
		BadgeRoot->SetContent(BadgeLayers);
		for (UWidget* Layer : { static_cast<UWidget*>(BadgeOutline), static_cast<UWidget*>(BadgeFill) })
		{
			if (UOverlaySlot* LayerSlot = BadgeLayers->AddChildToOverlay(Layer))
			{
				LayerSlot->SetHorizontalAlignment(HAlign_Fill);
				LayerSlot->SetVerticalAlignment(VAlign_Fill);
			}
		}
		if (UHorizontalBoxSlot* BadgeSlot = Row->AddChildToHorizontalBox(BadgeRoot))
		{
			BadgeSlot->SetVerticalAlignment(VAlign_Center);
		}
		if (UHorizontalBoxSlot* BarSlot = Row->AddChildToHorizontalBox(Root))
		{
			BarSlot->SetVerticalAlignment(VAlign_Center);
		}
		WidgetTree->RootWidget = Row;
	}

	auto AddLayer = [Overlay](UWidget* Widget, const FMargin& LayerPadding, EHorizontalAlignment H = HAlign_Fill, EVerticalAlignment V = VAlign_Fill)
	{
		if (UOverlaySlot* OverlaySlot = Overlay->AddChildToOverlay(Widget))
		{
			OverlaySlot->SetPadding(LayerPadding);
			OverlaySlot->SetHorizontalAlignment(H);
			OverlaySlot->SetVerticalAlignment(V);
		}
	};

	BarBackground = MakeWidget<UUIKitGradientBar>(TEXT("BarBackground"));
	Trail = MakeWidget<UUIKitGradientBar>(TEXT("Trail"));
	Fill = MakeWidget<UUIKitGradientBar>(TEXT("Fill"));
	GainFlash = MakeWidget<UUIKitGradientBar>(TEXT("GainFlash"));
	BarFrame = MakeWidget<UImage>(TEXT("BarFrame"));
	ValueText = MakeWidget<UTextBlock>(TEXT("ValueText"));

	AddLayer(BarBackground, FMargin(0.f));
	AddLayer(Trail, FMargin(FillPadding));
	AddLayer(Fill, FMargin(FillPadding));
	AddLayer(GainFlash, FMargin(FillPadding));
	AddLayer(BarFrame, FMargin(0.f));
	AddLayer(ValueText, FMargin(0.f), HAlign_Center, VAlign_Center);
}

void UResourceBarWidget::ApplyStyle()
{
	const UUIKitStyle& S = GetStyle();
	if (BarBackground)
	{
		BarBackground->SetGradient(S.BarBackground);
	}
	if (Trail)
	{
		Trail->SetGradient(FUIKitGradient({ S.Trail }));
	}
	if (Fill)
	{
		Fill->SetGradient(S.GetBarFill(FillName));
	}
	if (GainFlash)
	{
		GainFlash->SetGradient(FUIKitGradient({ S.CyanHi }));
	}
	if (BarFrame)
	{
		BarFrame->SetBrush(UUIKitLibrary::MakeRoundedBrush(FLinearColor::Transparent, S.GoldDim, S.FrameWidth, S.BarRadius));
	}
	if (ValueText)
	{
		UUIKitLibrary::StyleText(ValueText, S.FontNumbers, ValueFontSize, S.Text, S);
		ValueText->SetVisibility(bShowValueText ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	SetVisibility(ESlateVisibility::HitTestInvisible);
	Refresh();
	RefreshBadge();
}

void UResourceBarWidget::SetBadge(EUIKitBadgeShape Shape, FLinearColor Color)
{
	BadgeShape = Shape;
	BadgeColor = Color;
	RefreshBadge();
}

void UResourceBarWidget::RefreshBadge()
{
	const bool bHasBadge = BadgeShape != EUIKitBadgeShape::None;
	if (BadgeRoot)
	{
		BadgeRoot->SetWidthOverride(BadgeSize);
		BadgeRoot->SetHeightOverride(BadgeSize);
		BadgeRoot->SetVisibility(bHasBadge ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (UHorizontalBoxSlot* BadgeSlot = Cast<UHorizontalBoxSlot>(BadgeRoot->Slot))
		{
			BadgeSlot->SetPadding(FMargin(0.f, 0.f, BadgeGap, 0.f));
		}
	}
	if (!bHasBadge)
	{
		return;
	}
	if (BadgeOutline)
	{
		BadgeOutline->SetGlyph(UUIKitLibrary::MakeBadgeTriangles(BadgeShape), FUIKitGradient({ BadgeOutlineColor }));
	}
	if (BadgeFill)
	{
		// Lit from above: lighter at the top, deeper at the bottom.
		const FLinearColor Top = FMath::Lerp(BadgeColor, FLinearColor::White, 0.35f).CopyWithNewOpacity(BadgeColor.A);
		const FLinearColor Bottom = (BadgeColor * 0.7f).CopyWithNewOpacity(BadgeColor.A);
		BadgeFill->SetGlyph(UUIKitLibrary::MakeBadgeTriangles(BadgeShape, BadgeOutlineInset), FUIKitGradient({ Top, Bottom }));
	}
}

void UResourceBarWidget::SetBarSize(FVector2D InSize)
{
	BarSize = InSize;
	if (BarRoot)
	{
		BarRoot->SetWidthOverride(BarSize.X);
		BarRoot->SetHeightOverride(BarSize.Y);
	}
}

void UResourceBarWidget::SetShowValueText(bool bShow)
{
	bShowValueText = bShow;
	if (ValueText)
	{
		ValueText->SetVisibility(bShowValueText ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

FText UResourceBarWidget::FormatValueText(float Current, float Max)
{
	return FText::FromString(FString::Printf(TEXT("%d / %d"), FMath::RoundToInt(Current), FMath::RoundToInt(Max)));
}

void UResourceBarWidget::SetValues(float Current, float Max, bool bInstant)
{
	const float Fraction = Max > 0.f ? FMath::Clamp(Current / Max, 0.f, 1.f) : 0.f;
	if (bInstant)
	{
		TrailState.Reset(Fraction);
		GainAge = HealFlashTime + 1.f;
	}
	else
	{
		if (Fraction > TrailState.Fill)
		{
			GainFrom = TrailState.Fill;
			GainTo = Fraction;
			GainAge = 0.f;
		}
		TrailState.Set(Fraction);
	}
	if (ValueText)
	{
		ValueText->SetText(FormatValueText(Current, Max));
	}
	Refresh();
}

void UResourceBarWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	TrailState.Tick(InDeltaTime, TrailHoldTime, TrailDrainTime);	GainAge += InDeltaTime;
	Refresh();
}

void UResourceBarWidget::Refresh()
{
	if (Fill)
	{
		Fill->SetSegment(0.f, TrailState.Fill);
	}
	if (Trail)
	{
		Trail->SetSegment(TrailState.Fill, TrailState.Trail);
	}
	if (GainFlash)
	{
		const float Alpha = HealFlashTime > 0.f ? FMath::Clamp(1.f - GainAge / HealFlashTime, 0.f, 1.f) : 0.f;
		GainFlash->SetSegment(GainFrom, Alpha > 0.f ? GainTo : GainFrom);
		GainFlash->SetTint(FLinearColor(1.f, 1.f, 1.f, Alpha));
	}
}
