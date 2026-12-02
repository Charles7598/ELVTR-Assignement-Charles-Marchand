#include "UIKitShapes.h"
#include "Rendering/DrawElements.h"
#include "Rendering/RenderingCommon.h"
#include "Widgets/SLeafWidget.h"

#define LOCTEXT_NAMESPACE "UIKit"

/** Leaf Slate widget that paints a FUIKitShapeParams with custom vertices (vertex colours on the white texture). */
class SUIKitShape : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SUIKitShape) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		SetCanTick(false);
	}

	void SetParams(const FUIKitShapeParams& InParams)
	{
		const bool bSizeChanged = !Params.DesiredSize.Equals(InParams.DesiredSize);
		Params = InParams;
		Invalidate(bSizeChanged ? EInvalidateWidgetReason::Layout : EInvalidateWidgetReason::Paint);
	}

	virtual FVector2D ComputeDesiredSize(float) const override
	{
		return Params.DesiredSize;
	}

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override
	{
		const FVector2f Size = FVector2f(AllottedGeometry.GetLocalSize());
		if (Size.X <= 0.f || Size.Y <= 0.f)
		{
			return LayerId;
		}

		TArray<FSlateVertex> Verts;
		TArray<SlateIndex> Indices;
		const FSlateRenderTransform& Transform = AllottedGeometry.GetAccumulatedRenderTransform();
		const FLinearColor Tint = Params.Tint * InWidgetStyle.GetColorAndOpacityTint();

		auto AddVertex = [&](const FVector2f& Position, const FLinearColor& Color) -> SlateIndex
		{
			const SlateIndex Index = static_cast<SlateIndex>(Verts.Num());
			Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Transform, Position, FVector2f::ZeroVector, (Color * Tint).ToFColor(true)));
			return Index;
		};
		auto AddTriangle = [&](SlateIndex A, SlateIndex B, SlateIndex C)
		{
			Indices.Add(A);
			Indices.Add(B);
			Indices.Add(C);
		};

		switch (Params.Mode)
		{
		case EUIKitShapeMode::GradientBar:
			PaintGradientBar(Size, AddVertex, AddTriangle);
			break;
		case EUIKitShapeMode::RadialSwipe:
			PaintSwipe(Size, AddVertex, AddTriangle);
			break;
		case EUIKitShapeMode::RadialGradient:
			PaintRadial(Size, AddVertex, AddTriangle);
			break;
		case EUIKitShapeMode::Glyph:
			PaintGlyph(Size, AddVertex, AddTriangle);
			break;
		}

		if (Indices.Num() > 0)
		{
			FSlateDrawElement::MakeCustomVerts(OutDrawElements, LayerId, FSlateResourceHandle(), Verts, Indices, nullptr, 0, 0);
		}
		return LayerId;
	}

private:
	/** Point on the edge of the box (or ellipse) in direction Angle, clockwise from 12 o'clock, scaled by Scale. */
	FVector2f EdgePoint(const FVector2f& Size, float Angle, float Scale, bool bEllipse) const
	{
		const FVector2f Half = Size * 0.5f;
		const FVector2f Dir(FMath::Sin(Angle), -FMath::Cos(Angle));
		if (bEllipse)
		{
			return Half + FVector2f(Dir.X * Half.X, Dir.Y * Half.Y) * Scale;
		}
		const float TX = FMath::Abs(Dir.X) > KINDA_SMALL_NUMBER ? Half.X / FMath::Abs(Dir.X) : BIG_NUMBER;
		const float TY = FMath::Abs(Dir.Y) > KINDA_SMALL_NUMBER ? Half.Y / FMath::Abs(Dir.Y) : BIG_NUMBER;
		return Half + Dir * FMath::Min(TX, TY) * Scale;
	}

	/** Angles of the box corners, clockwise from 12 o'clock. */
	static void CornerAngles(const FVector2f& Size, float OutAngles[4])
	{
		const float TopRight = FMath::Atan2(Size.X, Size.Y);
		OutAngles[0] = TopRight;
		OutAngles[1] = PI - TopRight;
		OutAngles[2] = PI + TopRight;
		OutAngles[3] = TWO_PI - TopRight;
	}

	template <typename FAddVertex, typename FAddTriangle>
	void PaintGradientBar(const FVector2f& Size, FAddVertex& AddVertex, FAddTriangle& AddTriangle) const
	{
		const float X0 = FMath::Clamp(Params.Start, 0.f, 1.f) * Size.X;
		const float X1 = FMath::Clamp(Params.End, 0.f, 1.f) * Size.X;
		if (X1 - X0 <= 0.01f || Params.Gradient.IsEmpty())
		{
			return;
		}
		// Rows at 0, every colour stop and 1.
		TArray<float> Rows;
		Rows.Add(0.f);
		for (int32 Index = 0; Index < Params.Gradient.Colors.Num(); ++Index)
		{
			Rows.AddUnique(FMath::Clamp(Params.Gradient.GetStop(Index), 0.f, 1.f));
		}
		Rows.AddUnique(1.f);
		Rows.Sort();

		SlateIndex PrevLeft = 0;
		SlateIndex PrevRight = 0;
		for (int32 Row = 0; Row < Rows.Num(); ++Row)
		{
			const float T = Rows[Row];
			const FLinearColor Color = Params.Gradient.Evaluate(T);
			const SlateIndex Left = AddVertex(FVector2f(X0, T * Size.Y), Color);
			const SlateIndex Right = AddVertex(FVector2f(X1, T * Size.Y), Color);
			if (Row > 0)
			{
				AddTriangle(PrevLeft, PrevRight, Right);
				AddTriangle(PrevLeft, Right, Left);
			}
			PrevLeft = Left;
			PrevRight = Right;
		}
	}

	template <typename FAddVertex, typename FAddTriangle>
	void PaintSwipe(const FVector2f& Size, FAddVertex& AddVertex, FAddTriangle& AddTriangle) const
	{
		const float Percent = FMath::Clamp(Params.Percent, 0.f, 1.f);
		if (Percent <= 0.f)
		{
			return;
		}
		const FLinearColor Color = Params.Gradient.Evaluate(0.f);
		const float StartAngle = (1.f - Percent) * TWO_PI;

		TArray<float> Angles;
		Angles.Add(StartAngle);
		float Corners[4];
		CornerAngles(Size, Corners);
		for (float Corner : Corners)
		{
			if (Corner > StartAngle)
			{
				Angles.Add(Corner);
			}
		}
		Angles.Add(TWO_PI);

		const SlateIndex Centre = AddVertex(Size * 0.5f, Color);
		SlateIndex Prev = AddVertex(EdgePoint(Size, Angles[0], 1.f, false), Color);
		for (int32 Index = 1; Index < Angles.Num(); ++Index)
		{
			const SlateIndex Next = AddVertex(EdgePoint(Size, Angles[Index], 1.f, false), Color);
			AddTriangle(Centre, Prev, Next);
			Prev = Next;
		}
	}

	template <typename FAddVertex, typename FAddTriangle>
	void PaintRadial(const FVector2f& Size, FAddVertex& AddVertex, FAddTriangle& AddTriangle) const
	{
		if (Params.Gradient.IsEmpty())
		{
			return;
		}
		constexpr int32 Segments = 32;
		TArray<float> Angles;
		for (int32 Index = 0; Index < Segments; ++Index)
		{
			Angles.Add(TWO_PI * Index / Segments);
		}
		if (!Params.bEllipse)
		{
			float Corners[4];
			CornerAngles(Size, Corners);
			for (float Corner : Corners)
			{
				Angles.AddUnique(Corner);
			}
			Angles.Sort();
		}

		// Rings at 0, every colour stop and 1.
		TArray<float> Rings;
		Rings.Add(0.f);
		for (int32 Index = 0; Index < Params.Gradient.Colors.Num(); ++Index)
		{
			Rings.AddUnique(FMath::Clamp(Params.Gradient.GetStop(Index), 0.f, 1.f));
		}
		Rings.AddUnique(1.f);
		Rings.Sort();

		const int32 Count = Angles.Num();
		TArray<SlateIndex> PrevRing;
		for (int32 Ring = 0; Ring < Rings.Num(); ++Ring)
		{
			const FLinearColor Color = Params.Gradient.Evaluate(Rings[Ring]);
			TArray<SlateIndex> ThisRing;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				ThisRing.Add(AddVertex(EdgePoint(Size, Angles[Index], Rings[Ring], Params.bEllipse), Color));
			}
			if (Ring > 0)
			{
				for (int32 Index = 0; Index < Count; ++Index)
				{
					const int32 Next = (Index + 1) % Count;
					AddTriangle(PrevRing[Index], ThisRing[Index], ThisRing[Next]);
					AddTriangle(PrevRing[Index], ThisRing[Next], PrevRing[Next]);
				}
			}
			PrevRing = MoveTemp(ThisRing);
		}
	}

	template <typename FAddVertex, typename FAddTriangle>
	void PaintGlyph(const FVector2f& Size, FAddVertex& AddVertex, FAddTriangle& AddTriangle) const
	{
		const int32 Count = Params.Triangles.Num() - Params.Triangles.Num() % 3;
		for (int32 Index = 0; Index < Count; Index += 3)
		{
			SlateIndex Corner[3];
			for (int32 K = 0; K < 3; ++K)
			{
				const FVector2D& P = Params.Triangles[Index + K];
				Corner[K] = AddVertex(FVector2f(P.X * Size.X, P.Y * Size.Y), Params.Gradient.Evaluate(static_cast<float>(P.Y)));
			}
			AddTriangle(Corner[0], Corner[1], Corner[2]);
		}
	}

	FUIKitShapeParams Params;
};

// --- UUIKitShapeWidget ---

TSharedRef<SWidget> UUIKitShapeWidget::RebuildWidget()
{
	MyShape = SNew(SUIKitShape);
	PushParams();
	return MyShape.ToSharedRef();
}

void UUIKitShapeWidget::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	PushParams();
}

void UUIKitShapeWidget::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyShape.Reset();
}

#if WITH_EDITOR
const FText UUIKitShapeWidget::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "UI Kit");
}
#endif

void UUIKitShapeWidget::PushParams()
{
	if (!MyShape.IsValid())
	{
		return;
	}
	FUIKitShapeParams Params;
	Params.Tint = Tint;
	Params.DesiredSize = DesiredSize;
	FillParams(Params);
	MyShape->SetParams(Params);
}

void UUIKitShapeWidget::SetTint(FLinearColor InTint)
{
	if (!Tint.Equals(InTint))
	{
		Tint = InTint;
		PushParams();
	}
}

void UUIKitShapeWidget::SetDesiredSize(FVector2D InSize)
{
	DesiredSize = InSize;
	PushParams();
}

// --- Subclasses ---

void UUIKitGradientBar::SetGradient(const FUIKitGradient& InGradient)
{
	Gradient = InGradient;
	PushParams();
}

void UUIKitGradientBar::SetSegment(float InStart, float InEnd)
{
	if (!FMath::IsNearlyEqual(Start, InStart) || !FMath::IsNearlyEqual(End, InEnd))
	{
		Start = InStart;
		End = InEnd;
		PushParams();
	}
}

void UUIKitGradientBar::FillParams(FUIKitShapeParams& Params) const
{
	Params.Mode = EUIKitShapeMode::GradientBar;
	Params.Gradient = Gradient;
	Params.Start = Start;
	Params.End = End;
}

void UUIKitRadialSwipe::SetPercent(float InPercent)
{
	if (!FMath::IsNearlyEqual(Percent, InPercent))
	{
		Percent = InPercent;
		PushParams();
	}
}

void UUIKitRadialSwipe::SetColor(FLinearColor InColor)
{
	Color = InColor;
	PushParams();
}

void UUIKitRadialSwipe::FillParams(FUIKitShapeParams& Params) const
{
	Params.Mode = EUIKitShapeMode::RadialSwipe;
	Params.Gradient = FUIKitGradient({ Color });
	Params.Percent = Percent;
}

void UUIKitRadialGradient::SetGradient(const FUIKitGradient& InGradient)
{
	Gradient = InGradient;
	PushParams();
}

void UUIKitRadialGradient::FillParams(FUIKitShapeParams& Params) const
{
	Params.Mode = EUIKitShapeMode::RadialGradient;
	Params.Gradient = Gradient;
	Params.bEllipse = bEllipse;
}

void UUIKitGlyph::SetGlyph(const TArray<FVector2D>& InTriangles, const FUIKitGradient& InGradient)
{
	Triangles = InTriangles;
	Gradient = InGradient;
	PushParams();
}

void UUIKitGlyph::FillParams(FUIKitShapeParams& Params) const
{
	Params.Mode = EUIKitShapeMode::Glyph;
	Params.Gradient = Gradient;
	Params.Triangles = Triangles;
}

#undef LOCTEXT_NAMESPACE
