#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Fonts/SlateFontInfo.h"
#include "InputCoreTypes.h"
#include "UIKitTypes.h"
#include "UIKitStyle.generated.h"

/**
 * The whole look of a UI kit skin in one asset: palette, gradients, fonts, frame shapes, key label names.
 * Widgets read every colour and font from here; layout stays in the widgets. A reskin replaces this asset only.
 * The C++ defaults are the validated Dark Touch values (ui_spec.md), so a widget without a style still looks right.
 */
UCLASS(BlueprintType)
class UIKIT_API UUIKitStyle : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UUIKitStyle();

	// --- Palette ---

	/** Player magic: cast fill, cast ring. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FLinearColor Cyan;

	/** Highlights: spark, success flash, swipe hand, heal flash. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FLinearColor CyanHi;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FLinearColor CyanDeep;

	/** Trims, "armed": the queued-spell ring. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FLinearColor Gold;

	/** Default frames. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FLinearColor GoldDim;

	/** Pushback: shards, frame flash, delta label. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FLinearColor Push;

	/** Shard edges. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FLinearColor PushDeep;

	/** Interrupted (stun) frame; failed-cast tint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FLinearColor Stop;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FLinearColor Ash;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FLinearColor Ink;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FLinearColor Panel;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FLinearColor Panel2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FLinearColor SlotBackground;

	/** Neutral slot frames. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FLinearColor Line;

	/** Ivory text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FLinearColor Text;

	/** Secondary text, Cancelled. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FLinearColor Muted;

	/** Thin dark outline around frames, crosshair and text shadows. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FLinearColor OutlineDark;

	/** The dark part of a cooldown swipe. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FLinearColor SwipeDark;

	/** Damage trail of resource bars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FLinearColor Trail;

	// --- Gradients ---

	/** Cast bar fill while casting, top to bottom. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gradients")
	FUIKitGradient CastFill;

	/** Cast bar fill when interrupted (stun). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gradients")
	FUIKitGradient InterruptedFill;

	/** Cast bar fill when cancelled (move, jump). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gradients")
	FUIKitGradient CancelledFill;

	/** Empty part of every bar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gradients")
	FUIKitGradient BarBackground;

	/** Resource bar fills by name (e.g. "Health"). A resource bar widget picks one with its FillName. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gradients")
	TMap<FName, FUIKitGradient> BarFills;

	/** Icon background, centre to edge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gradients")
	FUIKitGradient IconBackground;

	/** The spark at the head of the cast fill, centre to edge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gradients")
	FUIKitGradient Spark;

	/** Glyph of the placeholder icon (spells without an icon yet), top to bottom. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gradients")
	FUIKitGradient PlaceholderGlyph;

	/** Placeholder glyph shape: triangles (3 points each) in 0..1 icon space. Default: a bolt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gradients")
	TArray<FVector2D> PlaceholderGlyphTriangles;

	// --- Fonts (sizes are set by each widget; only the face comes from here) ---

	/** Spell names, titles. No font object = the engine default font. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fonts")
	FSlateFontInfo FontDisplay;

	/** Big stylised headings. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fonts")
	FSlateFontInfo FontBold;

	/** Numbers, timers, key labels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fonts")
	FSlateFontInfo FontNumbers;

	/** Body text, tooltips. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fonts")
	FSlateFontInfo FontBody;

	/** Offset of the text drop shadow, in pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fonts")
	FVector2D TextShadowOffset = FVector2D(1.0, 1.0);

	// --- Shapes ---

	/** Frame line width, pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shapes", meta = (ClampMin = "0"))
	float FrameWidth = 2.f;

	/** Corner radius of bars, pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shapes", meta = (ClampMin = "0"))
	float BarRadius = 3.f;

	/** Corner radius of ability slots, pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shapes", meta = (ClampMin = "0"))
	float SlotRadius = 6.f;

	/** Corner radius of icons, pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shapes", meta = (ClampMin = "0"))
	float IconRadius = 4.f;

	// --- Key labels ---

	/** Short names for keys whose display name is too long for a slot ("Left Shift" -> "Sh"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Key Labels")
	TMap<FKey, FText> KeyLabelOverrides;

	/** Prefix for Shift + key chords ("S" + "3" = "S3"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Key Labels")
	FText ShiftPrefix;

	/** Fill gradient for a resource bar, or the first one when the name is unknown. */
	const FUIKitGradient& GetBarFill(FName FillName) const;
};
