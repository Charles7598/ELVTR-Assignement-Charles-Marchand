#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DTHUD.generated.h"

class UDarkTouchHUDWidget;

/**
 * Dark Touch HUD actor: creates the UMG HUD (UDarkTouchHUDWidget, class set on the Blueprint subclass BP_DTHUD)
 * for the local player. The canvas debug text (aimed target HP, aim mode, cast state, GCD, queue) is shown only
 * with DA_PlayerConfig.bShowDebugHUD; players read enemy HP on the overhead bars (UOverheadBarComponent).
 */
UCLASS()
class DARKTOUCH_API ADTHUD : public AHUD
{
	GENERATED_BODY()

public:
	/** The UMG HUD to create (WBP_HUD). None = the C++ default layout. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UDarkTouchHUDWidget> HUDWidgetClass;

	/** Z-order of the HUD in the viewport. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	int32 HUDZOrder = 0;

	UPROPERTY(EditDefaultsOnly, Category = "Text")
	FLinearColor TextColor = FLinearColor::White;

	/** Debug text position from the top-left corner, in pixels (screen margin; the HP bar is now at the bottom). */
	UPROPERTY(EditDefaultsOnly, Category = "Text")
	FVector2D TextOrigin = FVector2D(40.f, 40.f);

	UPROPERTY(EditDefaultsOnly, Category = "Text")
	float LineHeight = 16.f;

	virtual void DrawHUD() override;

	UDarkTouchHUDWidget* GetHUDWidget() const { return HUDWidget; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void DrawTextLine(const FString& Text, float& Y);

	UPROPERTY(Transient)
	TObjectPtr<UDarkTouchHUDWidget> HUDWidget;
};
