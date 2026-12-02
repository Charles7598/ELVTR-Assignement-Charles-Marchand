#include "UIKitLibrary.h"
#include "UIKitStyle.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ScaleBox.h"
#include "Components/TextBlock.h"

const UUIKitStyle& UUIKitLibrary::GetStyleOrDefault(const UUIKitStyle* Style)
{
	return Style ? *Style : *GetDefault<UUIKitStyle>();
}

void UUIKitLibrary::ApplyElementLayout(UScaleBox* Holder, const FUIKitElementLayout& Layout)
{
	if (!Holder)
	{
		return;
	}
	Holder->SetStretch(EStretch::UserSpecified);
	Holder->SetUserSpecifiedScale(FMath::Max(Layout.Scale, FUIKitElementLayout::MinScale));
	if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Holder->Slot))
	{
		CanvasSlot->SetPosition(Layout.Offset);
	}
}

FText UUIKitLibrary::FormatKeyLabel(const FKey& Key, bool bWithShift, const UUIKitStyle* Style)
{
	return FormatKeycapLabel(Key, FText::GetEmpty(), bWithShift, Style);
}

FText UUIKitLibrary::FormatKeycapLabel(const FKey& Key, const FText& KeycapText, bool bWithShift, const UUIKitStyle* Style)
{
	if (!Key.IsValid())
	{
		return FText::GetEmpty();
	}
	const UUIKitStyle& S = GetStyleOrDefault(Style);
	const FText* Override = S.KeyLabelOverrides.Find(Key);
	const FText Name = Override ? *Override : (KeycapText.IsEmpty() ? Key.GetDisplayName(/*bLongDisplayName*/ false) : KeycapText);
	if (!bWithShift)
	{
		return Name;
	}
	return FText::Format(NSLOCTEXT("UIKit", "ShiftChord", "{0}{1}"), S.ShiftPrefix, Name);
}

FSlateBrush UUIKitLibrary::MakeRoundedBrush(FLinearColor Fill, FLinearColor Outline, float OutlineWidth, float Radius, FVector2D Size)
{
	FSlateBrush Brush;
	Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
	Brush.TintColor = FSlateColor(Fill);
	Brush.ImageSize = Size;
	if (Radius < 0.f)
	{
		Brush.OutlineSettings = FSlateBrushOutlineSettings(FSlateColor(Outline), OutlineWidth);
		Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::HalfHeightRadius;
	}
	else
	{
		Brush.OutlineSettings = FSlateBrushOutlineSettings(Radius, FSlateColor(Outline), OutlineWidth);
	}
	return Brush;
}

void UUIKitLibrary::StyleText(UTextBlock* Text, const FSlateFontInfo& Face, float Size, const FLinearColor& Color, const UUIKitStyle& Style)
{
	if (!Text)
	{
		return;
	}
	FSlateFontInfo Font = Text->GetFont();
	if (Face.FontObject)
	{
		Font.FontObject = Face.FontObject;
		Font.TypefaceFontName = Face.TypefaceFontName;
		Font.LetterSpacing = Face.LetterSpacing;
	}
	Font.Size = Size;
	Text->SetFont(Font);
	Text->SetColorAndOpacity(FSlateColor(Color));
	Text->SetShadowOffset(Style.TextShadowOffset);
	Text->SetShadowColorAndOpacity(FLinearColor::Black);
}

namespace UIKitBadge
{
	/** Fans a convex polygon into triangles. */
	void AddConvex(TArray<FVector2D>& Out, const TArray<FVector2D>& Polygon)
	{
		for (int32 Index = 1; Index + 1 < Polygon.Num(); ++Index)
		{
			Out.Add(Polygon[0]);
			Out.Add(Polygon[Index]);
			Out.Add(Polygon[Index + 1]);
		}
	}

	TArray<FVector2D> Ellipse(const FVector2D& Centre, double Radius, int32 Segments)
	{
		TArray<FVector2D> Points;
		for (int32 Index = 0; Index < Segments; ++Index)
		{
			const double Angle = 2.0 * UE_DOUBLE_PI * Index / Segments;
			Points.Add(Centre + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius);
		}
		return Points;
	}

	TArray<FVector2D> RoundedSquare(double Min, double Max, double Radius, int32 CornerSegments)
	{
		TArray<FVector2D> Points;
		// Corner centres clockwise from the bottom-right (y down), each arc a quarter turn.
		const FVector2D Centres[4] = { { Max - Radius, Max - Radius }, { Min + Radius, Max - Radius }, { Min + Radius, Min + Radius }, { Max - Radius, Min + Radius } };
		for (int32 Corner = 0; Corner < 4; ++Corner)
		{
			for (int32 Step = 0; Step <= CornerSegments; ++Step)
			{
				const double Angle = 0.5 * UE_DOUBLE_PI * (Corner + static_cast<double>(Step) / CornerSegments);
				Points.Add(Centres[Corner] + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius);
			}
		}
		return Points;
	}

	/** The gem's facets: three on the crown, two on the pavilion. Their union is the gem's outline. */
	TArray<TArray<FVector2D>> GemFacets()
	{
		const FVector2D TableL(0.30, 0.08), TableR(0.70, 0.08), GirdleL(0.02, 0.38), GirdleR(0.98, 0.38), GirdleM(0.50, 0.38), Culet(0.50, 0.96);
		return { { GirdleL, TableL, GirdleM }, { TableL, TableR, GirdleM }, { TableR, GirdleR, GirdleM }, { GirdleL, GirdleM, Culet }, { GirdleM, GirdleR, Culet } };
	}

	/** Shrinks a polygon toward its own centroid (facet seams). */
	TArray<FVector2D> ShrinkToCentroid(const TArray<FVector2D>& Polygon, double Amount)
	{
		FVector2D Centroid = FVector2D::ZeroVector;
		for (const FVector2D& Point : Polygon)
		{
			Centroid += Point;
		}
		Centroid /= FMath::Max(1, Polygon.Num());
		TArray<FVector2D> Out;
		for (const FVector2D& Point : Polygon)
		{
			Out.Add(Centroid + (Point - Centroid) * (1.0 - Amount));
		}
		return Out;
	}
}

TArray<FVector2D> UUIKitLibrary::MakeBadgeTriangles(EUIKitBadgeShape Shape, float Inset)
{
	using namespace UIKitBadge;
	TArray<FVector2D> Triangles;
	switch (Shape)
	{
	case EUIKitBadgeShape::Circle:
		AddConvex(Triangles, Ellipse(FVector2D(0.5, 0.5), 0.5, 28));
		break;
	case EUIKitBadgeShape::Rhombus:
		AddConvex(Triangles, { { 0.5, 0.0 }, { 0.92, 0.5 }, { 0.5, 1.0 }, { 0.08, 0.5 } });
		break;
	case EUIKitBadgeShape::RoundedSquare:
		AddConvex(Triangles, RoundedSquare(0.06, 0.94, 0.24, 6));
		break;
	case EUIKitBadgeShape::Gem:
		for (const TArray<FVector2D>& Facet : GemFacets())
		{
			// Inset: the facets part a little so the dark shape behind shows as seams.
			AddConvex(Triangles, Inset > 0.f ? ShrinkToCentroid(Facet, 0.16) : Facet);
		}
		break;
	default:
		break;
	}
	const double Scale = 1.0 - 2.0 * FMath::Clamp(static_cast<double>(Inset), 0.0, 0.4);
	for (FVector2D& Point : Triangles)
	{
		Point = FVector2D(0.5, 0.5) + (Point - FVector2D(0.5, 0.5)) * Scale;
	}
	return Triangles;
}
