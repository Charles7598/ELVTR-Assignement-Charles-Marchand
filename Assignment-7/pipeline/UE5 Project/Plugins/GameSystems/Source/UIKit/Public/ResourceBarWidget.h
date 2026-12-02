#pragma once

#include "CoreMinimal.h"
#include "UIKitUserWidget.h"
#include "UIKitTypes.h"
#include "ResourceBarWidget.generated.h"

class UImage;
class UOverlay;
class USizeBox;
class UTextBlock;
class UUIKitGlyph;
class UUIKitGradientBar;

/**
 * Generic current / max bar (HP, Spirit...): gradient fill from the style (FillName), damage trail on a drop,
 * flash on a gain, "current / max" text. The owner calls SetValues; the bar never reads gameplay itself.
 */
UCLASS()
class UIKIT_API UResourceBarWidget : public UUIKitUserWidget
{
	GENERATED_BODY()

public:
	/** Which style gradient fills the bar (UUIKitStyle::BarFills), e.g. "Health". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource Bar")
	FName FillName = TEXT("Health");

	/** Size of the bar, reference pixels at 1080p. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource Bar|Layout")
	FVector2D BarSize = FVector2D(330.0, 34.0);

	/** Gap between the frame and the fill, pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource Bar|Layout", meta = (ClampMin = "0"))
	float FillPadding = 2.f;

	/** Value text size (UMG points; CSS px x 0.75). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource Bar|Layout", meta = (ClampMin = "1"))
	float ValueFontSize = 13.5f;

	/** Seconds the damage trail holds before draining. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource Bar|Timing", meta = (ClampMin = "0", Units = "s"))
	float TrailHoldTime = 0.35f;

	/** Seconds the damage trail takes to drain. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource Bar|Timing", meta = (ClampMin = "0", Units = "s"))
	float TrailDrainTime = 0.45f;

	/** Seconds of the flash on the gained part after a heal. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource Bar|Timing", meta = (ClampMin = "0", Units = "s"))
	float HealFlashTime = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource Bar")
	bool bShowValueText = true;

	/** Size of the badge left of the bar (SetBadge), reference pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource Bar|Badge", meta = (ClampMin = "1"))
	float BadgeSize = 16.f;

	/** Gap between the badge and the bar, pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource Bar|Badge", meta = (ClampMin = "0"))
	float BadgeGap = 3.f;

	/** Dark rim around the badge, so it reads on any background. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource Bar|Badge")
	FLinearColor BadgeOutlineColor = FLinearColor(0.f, 0.f, 0.f, 0.9f);

	/** Width of that rim, fraction of the badge size on each side. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource Bar|Badge", meta = (ClampMin = "0", ClampMax = "0.4"))
	float BadgeOutlineInset = 0.13f;

	/** A symbol left of the bar, in Color (lighter at the top). None hides it. */
	UFUNCTION(BlueprintCallable, Category = "Resource Bar")
	void SetBadge(EUIKitBadgeShape Shape, FLinearColor Color);

	UFUNCTION(BlueprintPure, Category = "Resource Bar")
	EUIKitBadgeShape GetBadgeShape() const { return BadgeShape; }

	/** New values. bInstant: no trail or flash (first bind, revive). */
	UFUNCTION(BlueprintCallable, Category = "Resource Bar")
	void SetValues(float Current, float Max, bool bInstant = false);

	/** Resizes the bar (reference pixels). Used by owners that set the size from data (overhead bars). */
	UFUNCTION(BlueprintCallable, Category = "Resource Bar")
	void SetBarSize(FVector2D InSize);

	/** Shows or hides the "current / max" text. */
	UFUNCTION(BlueprintCallable, Category = "Resource Bar")
	void SetShowValueText(bool bShow);

	/** Current fill, 0..1 (after the last SetValues). */
	UFUNCTION(BlueprintPure, Category = "Resource Bar")
	float GetFillFraction() const { return TrailState.Fill; }

	/** "1000 / 1000": whole numbers. */
	static FText FormatValueText(float Current, float Max);

protected:
	virtual void BuildDefaultLayout() override;
	virtual void ApplyStyle() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** Size box at the root of the default layout (BarSize). */
	UPROPERTY(BlueprintReadOnly, Category = "Resource Bar", meta = (BindWidgetOptional))
	TObjectPtr<USizeBox> BarRoot;

	UPROPERTY(BlueprintReadOnly, Category = "Resource Bar", meta = (BindWidgetOptional))
	TObjectPtr<UUIKitGradientBar> BarBackground;

	UPROPERTY(BlueprintReadOnly, Category = "Resource Bar", meta = (BindWidgetOptional))
	TObjectPtr<UUIKitGradientBar> Trail;

	UPROPERTY(BlueprintReadOnly, Category = "Resource Bar", meta = (BindWidgetOptional))
	TObjectPtr<UUIKitGradientBar> Fill;

	UPROPERTY(BlueprintReadOnly, Category = "Resource Bar", meta = (BindWidgetOptional))
	TObjectPtr<UUIKitGradientBar> GainFlash;

	UPROPERTY(BlueprintReadOnly, Category = "Resource Bar", meta = (BindWidgetOptional))
	TObjectPtr<UImage> BarFrame;

	UPROPERTY(BlueprintReadOnly, Category = "Resource Bar", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ValueText;

	/** Holds the badge (BadgeSize); collapsed while there is no badge. */
	UPROPERTY(BlueprintReadOnly, Category = "Resource Bar", meta = (BindWidgetOptional))
	TObjectPtr<USizeBox> BadgeRoot;

	UPROPERTY(BlueprintReadOnly, Category = "Resource Bar", meta = (BindWidgetOptional))
	TObjectPtr<UUIKitGlyph> BadgeOutline;

	UPROPERTY(BlueprintReadOnly, Category = "Resource Bar", meta = (BindWidgetOptional))
	TObjectPtr<UUIKitGlyph> BadgeFill;

private:
	void Refresh();
	void RefreshBadge();

	EUIKitBadgeShape BadgeShape = EUIKitBadgeShape::None;
	FLinearColor BadgeColor = FLinearColor::White;

	FUIKitDamageTrail TrailState;
	float GainFrom = 0.f;
	float GainTo = 0.f;
	float GainAge = 1000.f;
};
