#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "UIKitTypes.h"
#include "UIKitShapes.generated.h"

class SUIKitShape;

/** What a UI kit shape draws. */
enum class EUIKitShapeMode : uint8
{
	/** Horizontal segment [Start, End] of the box, filled with a vertical gradient. */
	GradientBar,
	/** The remaining part of a clockwise cooldown swipe from 12 o'clock, covering the box. */
	RadialSwipe,
	/** Gradient from the centre to the edge of the box (or of the inscribed ellipse). */
	RadialGradient,
	/** Triangles in 0..1 box space, with a vertical gradient. */
	Glyph
};

/** Everything a shape needs to paint. Built by the UMG wrappers below. */
struct UIKIT_API FUIKitShapeParams
{
	EUIKitShapeMode Mode = EUIKitShapeMode::GradientBar;
	FUIKitGradient Gradient;
	FLinearColor Tint = FLinearColor::White;
	FVector2D DesiredSize = FVector2D(16.0, 16.0);
	float Start = 0.f;
	float End = 1.f;
	float Percent = 0.f;
	bool bEllipse = false;
	TArray<FVector2D> Triangles;
};

/** Base of the UI kit's procedural shapes: pure vertex drawing, no texture or material, so a reskin is data only. */
UCLASS(Abstract)
class UIKIT_API UUIKitShapeWidget : public UWidget
{
	GENERATED_BODY()

public:
	/** Multiplies every colour of the shape. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape")
	FLinearColor Tint = FLinearColor::White;

	/** Size the shape asks for when its slot does not size it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape")
	FVector2D DesiredSize = FVector2D(16.0, 16.0);

	UFUNCTION(BlueprintCallable, Category = "Shape")
	void SetTint(FLinearColor InTint);

	UFUNCTION(BlueprintCallable, Category = "Shape")
	void SetDesiredSize(FVector2D InSize);

	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	/** Fills the mode-specific parameters. */
	virtual void FillParams(FUIKitShapeParams& Params) const {}

	void PushParams();

	TSharedPtr<SUIKitShape> MyShape;
};

/** A bar segment with a vertical gradient: bar backgrounds, fills, trails, flashes. */
UCLASS()
class UIKIT_API UUIKitGradientBar : public UUIKitShapeWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape")
	FUIKitGradient Gradient;

	/** Left end of the drawn segment, 0..1 of the width. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape", meta = (ClampMin = "0", ClampMax = "1"))
	float Start = 0.f;

	/** Right end of the drawn segment, 0..1 of the width. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape", meta = (ClampMin = "0", ClampMax = "1"))
	float End = 1.f;

	UFUNCTION(BlueprintCallable, Category = "Shape")
	void SetGradient(const FUIKitGradient& InGradient);

	UFUNCTION(BlueprintCallable, Category = "Shape")
	void SetSegment(float InStart, float InEnd);

protected:
	virtual void FillParams(FUIKitShapeParams& Params) const override;
};

/** Cooldown swipe: the dark part covers the remaining fraction and shrinks clockwise from 12 o'clock. */
UCLASS()
class UIKIT_API UUIKitRadialSwipe : public UUIKitShapeWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape")
	FLinearColor Color = FLinearColor(0.f, 0.f, 0.f, 0.72f);

	/** Remaining fraction, 0..1 (1 = fully covered). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape", meta = (ClampMin = "0", ClampMax = "1"))
	float Percent = 0.f;

	UFUNCTION(BlueprintCallable, Category = "Shape")
	void SetPercent(float InPercent);

	UFUNCTION(BlueprintCallable, Category = "Shape")
	void SetColor(FLinearColor InColor);

protected:
	virtual void FillParams(FUIKitShapeParams& Params) const override;
};

/** Radial gradient from the centre to the edge: icon backgrounds, sparks, glows. */
UCLASS()
class UIKIT_API UUIKitRadialGradient : public UUIKitShapeWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape")
	FUIKitGradient Gradient;

	/** True: inscribed ellipse. False: fills the whole box. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape")
	bool bEllipse = false;

	UFUNCTION(BlueprintCallable, Category = "Shape")
	void SetGradient(const FUIKitGradient& InGradient);

protected:
	virtual void FillParams(FUIKitShapeParams& Params) const override;
};

/** A flat glyph made of triangles (placeholder icons). */
UCLASS()
class UIKIT_API UUIKitGlyph : public UUIKitShapeWidget
{
	GENERATED_BODY()

public:
	/** Vertical gradient of the glyph. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape")
	FUIKitGradient Gradient;

	/** Triangles (3 points each) in 0..1 box space. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape")
	TArray<FVector2D> Triangles;

	UFUNCTION(BlueprintCallable, Category = "Shape")
	void SetGlyph(const TArray<FVector2D>& InTriangles, const FUIKitGradient& InGradient);

protected:
	virtual void FillParams(FUIKitShapeParams& Params) const override;
};
