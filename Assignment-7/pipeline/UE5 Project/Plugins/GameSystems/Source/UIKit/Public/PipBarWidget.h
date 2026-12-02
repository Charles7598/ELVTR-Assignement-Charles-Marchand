#pragma once

#include "CoreMinimal.h"
#include "UIKitUserWidget.h"
#include "PipBarWidget.generated.h"

class UHorizontalBox;
class UImage;

/**
 * A row of pips for a small whole-number resource (souls, combo points, charges): N slots, the first
 * Value ones lit. A pip that just lit flashes. Colours from the UIKit style (Cyan lit, Panel empty, Gold when full).
 */
UCLASS()
class UIKIT_API UPipBarWidget : public UUIKitUserWidget
{
	GENERATED_BODY()

public:
	/** Size of one pip, pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pip Bar|Layout")
	FVector2D PipSize = FVector2D(30.0, 12.0);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pip Bar|Layout", meta = (ClampMin = "0"))
	float PipGap = 4.f;

	/** Seconds a pip that just lit stays bright. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pip Bar|Timing", meta = (ClampMin = "0", Units = "s"))
	float GainFlashTime = 0.25f;

	/** Size of a pip at the start of its flash (1 = no pulse); it shrinks back over GainFlashTime. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pip Bar|Timing", meta = (ClampMin = "1"))
	float GainFlashScale = 1.f;

	/** Colour a pip starts its flash with, fading to its normal colour over GainFlashTime. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pip Bar|Timing")
	FLinearColor GainFlashColor = FLinearColor::White;

	/** Lowest opacity of the lit pips about to be spent (see SetReservedCount). They start there. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pip Bar", meta = (ClampMin = "0", ClampMax = "1"))
	float ReservedOpacity = 0.5f;

	/** Highest opacity of a reserved pip while it pulses. Equal to ReservedOpacity = no pulse. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pip Bar", meta = (ClampMin = "0", ClampMax = "1"))
	float ReservedPulseOpacity = 0.5f;

	/** Pulses per second of the reserved pips. 0 = no pulse. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pip Bar", meta = (ClampMin = "0"))
	float ReservedPulsesPerSecond = 0.f;

	/** Lit pips turn gold when the bar is full (nothing more can be gained: spend it). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pip Bar")
	bool bHighlightWhenFull = true;

	/** Sets how many pips exist and how many are lit. */
	UFUNCTION(BlueprintCallable, Category = "Pip Bar")
	void SetValues(int32 InValue, int32 InMax);

	/** Opacity of a reserved pip Time seconds after the reservation began: starts at Low, rises to High, back to Low. */
	UFUNCTION(BlueprintPure, Category = "Pip Bar")
	static float ComputeReservedOpacity(float Time, float Low, float High, float PulsesPerSecond);

	/** Shows that the last Count lit pips are about to be spent: they pulse from ReservedOpacity to ReservedPulseOpacity. 0 = none. */
	UFUNCTION(BlueprintCallable, Category = "Pip Bar")
	void SetReservedCount(int32 Count);

	UFUNCTION(BlueprintPure, Category = "Pip Bar")
	int32 GetReservedCount() const { return ReservedCount; }

	/** Current drawn opacity of a pip (1 for an invalid index). */
	UFUNCTION(BlueprintPure, Category = "Pip Bar")
	float GetPipOpacity(int32 Index) const;

	/** Current drawn scale of a pip (1 for an invalid index). */
	UFUNCTION(BlueprintPure, Category = "Pip Bar")
	float GetPipScale(int32 Index) const;

	UFUNCTION(BlueprintPure, Category = "Pip Bar")
	int32 GetValue() const { return Value; }

	UFUNCTION(BlueprintPure, Category = "Pip Bar")
	int32 GetMaxValue() const { return MaxValue; }

protected:
	virtual void BuildDefaultLayout() override;
	virtual void ApplyStyle() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(BlueprintReadOnly, Category = "Pip Bar", meta = (BindWidgetOptional))
	TObjectPtr<UHorizontalBox> Row;

private:
	void RebuildPips();
	void RefreshPips();
	void RefreshPipOpacity();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> Pips;

	TArray<float> PipFlashAge;
	int32 Value = 0;
	int32 MaxValue = 0;
	int32 ReservedCount = 0;
	float ReservedTime = 0.f;
};
