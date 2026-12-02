#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Styling/SlateBrush.h"
#include "InputCoreTypes.h"
#include "UIKitTypes.h"
#include "UIKitLibrary.generated.h"

class UUIKitStyle;
class UScaleBox;
class UTextBlock;
struct FSlateFontInfo;

/** Helpers shared by the UI kit widgets: style lookup, frame brushes, text styling, key labels. */
UCLASS()
class UIKIT_API UUIKitLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** The given style, or the class defaults of UUIKitStyle (the validated values) when null. */
	static const UUIKitStyle& GetStyleOrDefault(const UUIKitStyle* Style);

	/**
	 * Text for a key label: the style's short name for the key if it has one, else the key's short display name;
	 * with the style's Shift prefix for Shift + key chords ("S3"). Empty for an invalid key.
	 */
	UFUNCTION(BlueprintPure, Category = "UI Kit")
	static FText FormatKeyLabel(const FKey& Key, bool bWithShift, const UUIKitStyle* Style);

	/**
	 * Same, with the text the key's keycap shows, given by the game (it knows the keyboard layout: AZERTY Quote -> "3").
	 * The style's short name still wins when it has one; empty KeycapText = the key's own short name.
	 */
	UFUNCTION(BlueprintPure, Category = "UI Kit")
	static FText FormatKeycapLabel(const FKey& Key, const FText& KeycapText, bool bWithShift, const UUIKitStyle* Style);

	/** A rounded box brush: fill colour, outline colour and width, corner radius (negative = fully round ends). */
	UFUNCTION(BlueprintPure, Category = "UI Kit")
	static FSlateBrush MakeRoundedBrush(FLinearColor Fill, FLinearColor Outline, float OutlineWidth, float Radius, FVector2D Size = FVector2D::ZeroVector);

	/** Sets a text block's font face (from the style; engine font when the style has none), size, colour and shadow. */
	static void StyleText(UTextBlock* Text, const FSlateFontInfo& Face, float Size, const FLinearColor& Color, const UUIKitStyle& Style);

	/**
	 * Moves and scales a HUD element. Holder is a scale box wrapping the element, placed in a canvas panel: a scale box
	 * scales the layout, so text stays sharp and the element stays on its anchor.
	 */
	UFUNCTION(BlueprintCallable, Category = "UI Kit")
	static void ApplyElementLayout(UScaleBox* Holder, const FUIKitElementLayout& Layout);

	/**
	 * Triangles (3 points each, 0..1 box space) of a badge shape, for a UUIKitGlyph. Inset (0..0.4) shrinks the shape
	 * toward the box centre by that fraction of the box on each side: draw the full shape dark, then the inset one in
	 * colour, and the dark rim outlines it. An inset Gem splits into its facets with thin seams between them. None = empty.
	 */
	UFUNCTION(BlueprintPure, Category = "UI Kit")
	static TArray<FVector2D> MakeBadgeTriangles(EUIKitBadgeShape Shape, float Inset = 0.f);
};
