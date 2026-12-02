#include "CrosshairWidget.h"
#include "UIKitLibrary.h"
#include "UIKitStyle.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"

void UCrosshairWidget::BuildDefaultLayout()
{
	USizeBox* Root = MakeWidget<USizeBox>(TEXT("Root"));
	UOverlay* Overlay = MakeWidget<UOverlay>(TEXT("Layers"));
	if (!Root || !Overlay)
	{
		return;
	}
	Root->SetWidthOverride(BoxSize);
	Root->SetHeightOverride(BoxSize);
	Root->SetContent(Overlay);
	WidgetTree->RootWidget = Root;

	RingOutline = MakeWidget<UImage>(TEXT("RingOutline"));
	Ring = MakeWidget<UImage>(TEXT("Ring"));
	DotOutline = MakeWidget<UImage>(TEXT("DotOutline"));
	Dot = MakeWidget<UImage>(TEXT("Dot"));
	for (UImage* Image : { RingOutline.Get(), Ring.Get(), DotOutline.Get(), Dot.Get() })
	{
		if (UOverlaySlot* OverlaySlot = Overlay->AddChildToOverlay(Image))
		{
			OverlaySlot->SetHorizontalAlignment(HAlign_Center);
			OverlaySlot->SetVerticalAlignment(VAlign_Center);
		}
	}
}

void UCrosshairWidget::ApplyStyle()
{
	const UUIKitStyle& S = GetStyle();
	const float RingOutlineSize = RingDiameter + 2.f * OutlineWidth;
	const float DotOutlineSize = DotSize + 2.f * OutlineWidth;
	if (RingOutline)
	{
		RingOutline->SetBrush(UUIKitLibrary::MakeRoundedBrush(FLinearColor::Transparent, S.OutlineDark, RingThickness + 2.f * OutlineWidth, -1.f, FVector2D(RingOutlineSize, RingOutlineSize)));
	}
	if (Ring)
	{
		Ring->SetBrush(UUIKitLibrary::MakeRoundedBrush(FLinearColor::Transparent, S.Text.CopyWithNewOpacity(RingOpacity), RingThickness, -1.f, FVector2D(RingDiameter, RingDiameter)));
	}
	if (DotOutline)
	{
		DotOutline->SetBrush(UUIKitLibrary::MakeRoundedBrush(S.OutlineDark, FLinearColor::Transparent, 0.f, -1.f, FVector2D(DotOutlineSize, DotOutlineSize)));
	}
	if (Dot)
	{
		Dot->SetBrush(UUIKitLibrary::MakeRoundedBrush(S.Text.CopyWithNewOpacity(DotOpacity), FLinearColor::Transparent, 0.f, -1.f, FVector2D(DotSize, DotSize)));
	}
	SetVisibility(ESlateVisibility::HitTestInvisible);
}
