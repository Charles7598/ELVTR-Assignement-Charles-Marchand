#pragma once

#include "CoreMinimal.h"
#include "UIKitTypes.generated.h"

/**
 * A colour gradient: colours placed at positions 0..1 (top to bottom for a bar, centre to edge for a radial).
 * Positions empty = colours evenly spaced.
 */
USTRUCT(BlueprintType)
struct UIKIT_API FUIKitGradient
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gradient")
	TArray<FLinearColor> Colors;

	/** Position of each colour, 0..1, increasing. Empty = evenly spaced. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gradient")
	TArray<float> Stops;

	FUIKitGradient() = default;
	FUIKitGradient(std::initializer_list<FLinearColor> InColors, std::initializer_list<float> InStops = {})
		: Colors(InColors), Stops(InStops)
	{
	}

	/** Position of colour Index (0..1). */
	float GetStop(int32 Index) const;

	/** Colour at position T (0..1). Transparent when the gradient has no colour. */
	FLinearColor Evaluate(float T) const;

	bool IsEmpty() const { return Colors.Num() == 0; }
};

/** A small symbol drawn next to a bar (a unit's rank on its overhead bar). Built by UUIKitLibrary::MakeBadgeTriangles. */
UENUM(BlueprintType)
enum class EUIKitBadgeShape : uint8
{
	None,
	Circle,
	Rhombus,
	RoundedSquare,
	/** A cut gem seen from the side: flat table, crown, point; facets show as thin seams when inset. */
	Gem
};

/** Where one HUD element sits and how big it is. Applied with UUIKitLibrary::ApplyElementLayout. */
USTRUCT(BlueprintType)
struct UIKIT_API FUIKitElementLayout
{
	GENERATED_BODY()

	/** Smallest scale applied, so an element can never vanish by accident. */
	static constexpr float MinScale = 0.1f;

	/** Position in reference pixels (1920x1080), from the element's anchor on the screen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layout", meta = (Delta = "1"))
	FVector2D Offset = FVector2D::ZeroVector;

	/** Size of the element, everything in it included (1 = normal). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layout", meta = (ClampMin = "0.1", ClampMax = "5", UIMin = "0.25", UIMax = "3", Delta = "0.05"))
	float Scale = 1.f;

	FUIKitElementLayout() = default;
	FUIKitElementLayout(const FVector2D& InOffset, float InScale = 1.f)
		: Offset(InOffset), Scale(InScale)
	{
	}
};

/**
 * Damage trail of a bar (HP): when the value drops, the lost part stays visible, holds, then drains to the new value.
 * Pure logic so it can be tested without a widget. Fractions are 0..1.
 */
USTRUCT(BlueprintType)
struct UIKIT_API FUIKitDamageTrail
{
	GENERATED_BODY()

	/** Current fill. */
	UPROPERTY(BlueprintReadOnly, Category = "Trail")
	float Fill = 1.f;

	/** End of the trail (>= Fill). Equal to Fill when there is no trail. */
	UPROPERTY(BlueprintReadOnly, Category = "Trail")
	float Trail = 1.f;

	/** Sets the fill at once (no trail): used on bind. */
	void Reset(float Fraction);

	/** New value. A drop starts (or restarts) the trail hold; a gain moves the fill at once. */
	void Set(float Fraction);

	/** Advances the trail: holds HoldTime after the last drop, then drains to the fill over DrainTime. */
	void Tick(float DeltaSeconds, float HoldTime, float DrainTime);

private:
	float DrainFrom = 1.f;
	float Age = 0.f;
};
