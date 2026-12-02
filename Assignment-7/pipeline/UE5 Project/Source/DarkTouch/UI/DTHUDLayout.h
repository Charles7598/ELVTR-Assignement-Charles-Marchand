#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "UIKitTypes.h"
#include "DTHUDLayout.generated.h"

/**
 * Where the HUD elements sit, how big they are, and the size of every text. Edited in Tools > Data Tweaker > HUD; during
 * Play the HUD follows each change at once. Offsets are reference pixels (1920x1080) from the bottom-centre of the screen.
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTHUDLayout : public UDataAsset
{
	GENERATED_BODY()

public:
	// --- Health ---

	/** HP bar: below the action bar, 18 px gap (W1-UI-16). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health")
	FUIKitElementLayout Health = FUIKitElementLayout(FVector2D(0.0, -82.0));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health", meta = (ClampMin = "1", UIMin = "6", UIMax = "48", Delta = "0.5"))
	float HealthValueFontSize = 13.5f;

	// --- Spirit ---

	/** Spirit bar (Raise, Reap): under the Souls gauge. PLACEHOLDER placement (first version, no mockup yet). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spirit")
	FUIKitElementLayout Spirit = FUIKitElementLayout(FVector2D(0.0, -30.0));

	/** Size of the Spirit bar, reference pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spirit")
	FVector2D SpiritBarSize = FVector2D(330.0, 16.0);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spirit", meta = (ClampMin = "1", UIMin = "6", UIMax = "48", Delta = "0.5"))
	float SpiritValueFontSize = 10.5f;

	// --- Messages ---

	/** The message line (a refused Raise, the Reap prompt), from the screen centre. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Messages")
	FUIKitElementLayout Message = FUIKitElementLayout(FVector2D(0.0, -170.0));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Messages", meta = (ClampMin = "1", UIMin = "6", UIMax = "48", Delta = "0.5"))
	float MessageFontSize = 17.f;

	/** Seconds a message stays before it fades. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Messages", meta = (ClampMin = "0", Units = "s"))
	float MessageTime = 2.5f;

	/** Seconds of the fade. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Messages", meta = (ClampMin = "0", Units = "s"))
	float MessageFadeTime = 0.5f;

	// --- Souls ---

	/** Souls gauge (the 6 shards): under the HP bar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Souls")
	FUIKitElementLayout Souls = FUIKitElementLayout(FVector2D(0.0, -62.0));

	/** How long a shard that was just gained keeps flashing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Souls", meta = (ClampMin = "0", UIMin = "0", UIMax = "2", Delta = "0.05", Units = "s"))
	float SoulsGainFlashTime = 0.55f;

	/** Size of a shard at the start of its flash (1 = no pulse). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Souls", meta = (ClampMin = "1", UIMin = "1", UIMax = "3", Delta = "0.05"))
	float SoulsGainFlashScale = 1.7f;

	/** Lowest opacity of the shards a spender is about to use, during its cast (W2-GP-21: a flat 50% did not read). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Souls", meta = (ClampMin = "0", ClampMax = "1", Delta = "0.05"))
	float SoulsCostPreviewOpacity = 0.15f;

	/** Highest opacity of those shards while they pulse. Equal to the lowest = no pulse. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Souls", meta = (ClampMin = "0", ClampMax = "1", Delta = "0.05"))
	float SoulsCostPreviewPulseOpacity = 0.65f;

	/** Pulses per second of those shards. 0 = no pulse. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Souls", meta = (ClampMin = "0", Delta = "0.25"))
	float SoulsCostPreviewPulsesPerSecond = 2.f;

	// --- Action Bar ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action Bar")
	FUIKitElementLayout ActionBar = FUIKitElementLayout(FVector2D(0.0, -134.0));

	/** The key shown on each slot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action Bar", meta = (ClampMin = "1", UIMin = "6", UIMax = "48", Delta = "0.5"))
	float KeyLabelFontSize = 11.f;

	/** The charge count on a slot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action Bar", meta = (ClampMin = "1", UIMin = "6", UIMax = "48", Delta = "0.5"))
	float ChargeLabelFontSize = 15.f;

	/** The group banner over the order bar (W2-UI-11, "La Bascule"): the group's seal colour, its name and its soldiers. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action Bar")
	FUIKitElementLayout OrderBanner = FUIKitElementLayout(FVector2D(0.0, -222.0));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action Bar", meta = (ClampMin = "1", UIMin = "6", UIMax = "48", Delta = "0.5"))
	float OrderBannerFontSize = 16.f;

	// --- Cast Bar ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar")
	FUIKitElementLayout CastBar = FUIKitElementLayout(FVector2D(0.0, -236.0));

	/** Keeps the cast bar on screen with a sample cast while you place it. Never saved: it is off at the next start. */
	UPROPERTY(EditAnywhere, Transient, BlueprintReadOnly, Category = "Cast Bar")
	bool bPreviewCastBar = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar", meta = (ClampMin = "1", UIMin = "6", UIMax = "48", Delta = "0.5"))
	float SpellNameFontSize = 16.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar", meta = (ClampMin = "1", UIMin = "6", UIMax = "48", Delta = "0.5"))
	float CastTimeFontSize = 15.f;

	/** "Interrupted" and "Cancelled". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar", meta = (ClampMin = "1", UIMin = "6", UIMax = "48", Delta = "0.5"))
	float StatusFontSize = 16.5f;

	/** The "-1.5 s" shown on a pushback. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar", meta = (ClampMin = "1", UIMin = "6", UIMax = "48", Delta = "0.5"))
	float PushDeltaFontSize = 18.f;

	// --- Crosshair ---

	/** The crosshair's position comes from the aim, so only its size is set here. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crosshair", meta = (ClampMin = "0.1", ClampMax = "5", UIMin = "0.25", UIMax = "3", Delta = "0.05"))
	float CrosshairScale = 1.f;
};
