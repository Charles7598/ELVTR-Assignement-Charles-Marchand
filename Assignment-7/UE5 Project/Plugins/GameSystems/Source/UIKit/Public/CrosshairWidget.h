#pragma once

#include "CoreMinimal.h"
#include "UIKitUserWidget.h"
#include "CrosshairWidget.generated.h"

class UImage;

/** Fixed crosshair: a ring and a dot, each with a thin dark outline so it reads over bright effects. No state. */
UCLASS()
class UIKIT_API UCrosshairWidget : public UUIKitUserWidget
{
	GENERATED_BODY()

public:
	/** Size of the whole widget, pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crosshair", meta = (ClampMin = "0"))
	float BoxSize = 32.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crosshair", meta = (ClampMin = "0"))
	float RingDiameter = 28.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crosshair", meta = (ClampMin = "0"))
	float RingThickness = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crosshair", meta = (ClampMin = "0"))
	float DotSize = 4.f;

	/** Width of the dark outline around ring and dot, pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crosshair", meta = (ClampMin = "0"))
	float OutlineWidth = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crosshair", meta = (ClampMin = "0", ClampMax = "1"))
	float RingOpacity = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crosshair", meta = (ClampMin = "0", ClampMax = "1"))
	float DotOpacity = 1.f;

protected:
	virtual void BuildDefaultLayout() override;
	virtual void ApplyStyle() override;

	UPROPERTY(BlueprintReadOnly, Category = "Crosshair", meta = (BindWidgetOptional))
	TObjectPtr<UImage> RingOutline;

	UPROPERTY(BlueprintReadOnly, Category = "Crosshair", meta = (BindWidgetOptional))
	TObjectPtr<UImage> Ring;

	UPROPERTY(BlueprintReadOnly, Category = "Crosshair", meta = (BindWidgetOptional))
	TObjectPtr<UImage> DotOutline;

	UPROPERTY(BlueprintReadOnly, Category = "Crosshair", meta = (BindWidgetOptional))
	TObjectPtr<UImage> Dot;
};
