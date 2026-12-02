#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UIKitUserWidget.h"
#include "CastBarModel.h"
#include "Math/RandomStream.h"
#include "Styling/SlateBrush.h"
#include "CastBarWidget.generated.h"

class UCanvasPanel;
class UCastingComponent;
class UImage;
class USpellDefinition;
class UTextBlock;
class UUIKitGlyph;
class UUIKitGradientBar;
class UUIKitRadialGradient;

/**
 * Cast bar (cast-bar-spec.md): icon + bar, spell name and "0.6 / 1.75", spark at the fill head, success flash,
 * red Interrupted (stun) and grey Cancelled (move, jump), and one amber shard burst per pushback hit.
 * Driven by the casting component's events for state changes and polled each tick for the progress:
 * the component is the only source of truth. Every timing is in Timings (class defaults of the WBP).
 */
UCLASS()
class CASTINGUI_API UCastBarWidget : public UUIKitUserWidget
{
	GENERATED_BODY()

public:
	/** Listens to this casting component (null = unbind). Resyncs if a cast is already running. */
	UFUNCTION(BlueprintCallable, Category = "Cast Bar")
	void BindToCastingComponent(UCastingComponent* InCasting);

	UFUNCTION(BlueprintPure, Category = "Cast Bar")
	ECastBarState GetBarState() const { return Model.GetState(); }

	/** Layout tool: while no cast runs, keeps the bar on screen with a sample cast, so it can be placed and sized. */
	UFUNCTION(BlueprintCallable, Category = "Cast Bar")
	void SetLayoutPreview(bool bPreview);

	/** True while the sample cast is on screen (preview on and no real cast running). */
	UFUNCTION(BlueprintPure, Category = "Cast Bar")
	bool IsLayoutPreviewShown() const;

	/** Sample shown by SetLayoutPreview. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar|Layout Preview")
	FText LayoutPreviewSpellName = NSLOCTEXT("CastingUI", "LayoutPreviewSpell", "Spell name");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar|Layout Preview", meta = (ClampMin = "0", Units = "s"))
	float LayoutPreviewElapsed = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar|Layout Preview", meta = (ClampMin = "0.01", Units = "s"))
	float LayoutPreviewTotal = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar")
	FCastBarTimings Timings;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar")
	bool bShowCastTime = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar")
	ECastTimeFormat TimeFormat = ECastTimeFormat::ElapsedOfTotal;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar")
	FText StatusInterruptedText = NSLOCTEXT("CastingUI", "Interrupted", "Interrupted");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar")
	FText StatusCancelledText = NSLOCTEXT("CastingUI", "Cancelled", "Cancelled");

	/** Look of one shard. Empty (no resource, DrawAs None) = a flat shard in the style's Push colour with a PushDeep edge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar")
	FSlateBrush ShardBrush;

	// --- Layout (reference pixels at 1080p) ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar|Layout", meta = (ClampMin = "0"))
	float IconSize = 44.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar|Layout", meta = (ClampMin = "0"))
	float IconGap = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar|Layout", meta = (ClampMin = "0"))
	float BarWidth = 550.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar|Layout", meta = (ClampMin = "0"))
	float BarHeight = 44.f;

	/** Gap between the frame and the fill. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar|Layout", meta = (ClampMin = "0"))
	float FillPadding = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar|Layout", meta = (ClampMin = "0"))
	float TextPadding = 14.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar|Layout")
	FVector2D SparkSize = FVector2D(14.0, 56.0);

	/** Where the "-1.5 s" label starts, from the bar's right end. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar|Layout")
	FVector2D PushDeltaOffset = FVector2D(10.0, 6.0);

	/** Font sizes (UMG points = CSS px x 0.75). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar|Layout", meta = (ClampMin = "1"))
	float SpellNameFontSize = 16.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar|Layout", meta = (ClampMin = "1"))
	float CastTimeFontSize = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar|Layout", meta = (ClampMin = "1"))
	float StatusFontSize = 16.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cast Bar|Layout", meta = (ClampMin = "1"))
	float PushDeltaFontSize = 18.f;

protected:
	virtual void BuildDefaultLayout() override;
	virtual void ApplyStyle() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** Cosmetic hook (sound, UMG animation). No rules here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Cast Bar")
	void OnBarStateChanged(ECastBarState NewState);

	/** Cosmetic hook on each pushback hit (AmountLost can be 0). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Cast Bar")
	void OnPushbackBurst(float AmountLost);

	// --- Widgets (BindWidgetOptional: built by C++ when the WBP has no layout) ---

	UPROPERTY(BlueprintReadOnly, Category = "Cast Bar", meta = (BindWidgetOptional))
	TObjectPtr<UUIKitRadialGradient> IconBackground;

	UPROPERTY(BlueprintReadOnly, Category = "Cast Bar", meta = (BindWidgetOptional))
	TObjectPtr<UImage> SpellIcon;

	UPROPERTY(BlueprintReadOnly, Category = "Cast Bar", meta = (BindWidgetOptional))
	TObjectPtr<UUIKitGlyph> PlaceholderGlyph;

	UPROPERTY(BlueprintReadOnly, Category = "Cast Bar", meta = (BindWidgetOptional))
	TObjectPtr<UImage> IconFrame;

	UPROPERTY(BlueprintReadOnly, Category = "Cast Bar", meta = (BindWidgetOptional))
	TObjectPtr<UUIKitGradientBar> BarBackground;

	UPROPERTY(BlueprintReadOnly, Category = "Cast Bar", meta = (BindWidgetOptional))
	TObjectPtr<UUIKitGradientBar> Fill;

	UPROPERTY(BlueprintReadOnly, Category = "Cast Bar", meta = (BindWidgetOptional))
	TObjectPtr<UUIKitGradientBar> PushBlock;

	UPROPERTY(BlueprintReadOnly, Category = "Cast Bar", meta = (BindWidgetOptional))
	TObjectPtr<UUIKitRadialGradient> Spark;

	UPROPERTY(BlueprintReadOnly, Category = "Cast Bar", meta = (BindWidgetOptional))
	TObjectPtr<UImage> SuccessFlash;

	UPROPERTY(BlueprintReadOnly, Category = "Cast Bar", meta = (BindWidgetOptional))
	TObjectPtr<UImage> BarFrame;

	UPROPERTY(BlueprintReadOnly, Category = "Cast Bar", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SpellName;

	UPROPERTY(BlueprintReadOnly, Category = "Cast Bar", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CastTime;

	UPROPERTY(BlueprintReadOnly, Category = "Cast Bar", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StatusText;

	/** Not clipped, same origin as the bar; holds the shard pool and the delta label. */
	UPROPERTY(BlueprintReadOnly, Category = "Cast Bar", meta = (BindWidgetOptional))
	TObjectPtr<UCanvasPanel> ShardLayer;

	UPROPERTY(BlueprintReadOnly, Category = "Cast Bar", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PushDelta;

private:
	struct FShard
	{
		TObjectPtr<UImage> Image;
		FVector2D Origin = FVector2D::ZeroVector;
		FCastBarShardSeed Seed;
		float Age = 1000.f;
		bool bLive = false;
	};

	UFUNCTION()
	void HandleCastStarted(USpellDefinition* Spell, float InCastTime);

	UFUNCTION()
	void HandleCastPushedBack(USpellDefinition* Spell, float AmountLost, float OldElapsed, float NewElapsed);

	UFUNCTION()
	void HandleCastSucceeded(USpellDefinition* Spell);

	UFUNCTION()
	void HandleCastCancelled(USpellDefinition* Spell, FGameplayTag Reason);

	UFUNCTION()
	void HandleCastInterrupted(USpellDefinition* Spell, FGameplayTag Reason);

	void Unbind();
	void CreateShardPool();
	void SpawnBurst(float FromFraction, float ToFraction);
	void UpdateVisuals(float DeltaSeconds);
	void OnStateChanged();
	void SetSpellDisplay(USpellDefinition* Spell);
	float GetFillWidth() const;

	UPROPERTY(Transient)
	TWeakObjectPtr<UCastingComponent> Casting;

	UPROPERTY(Transient)
	TObjectPtr<USpellDefinition> DisplayedSpell;

	/** Image widgets of the pool, kept alive for GC (FShard holds the same pointers). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> ShardImages;

	TArray<FShard> Shards;
	FCastBarModel Model;
	FRandomStream Random;
	float DisplayedProgress = 0.f;
	float DisplayedElapsed = 0.f;
	float DisplayedTotal = 0.f;
	float PushFrom = 0.f;
	float PushTo = 0.f;
	bool bLayoutPreview = false;
	FVector2D BaseTranslation = FVector2D::ZeroVector;
	FLinearColor AppliedFrameColor = FLinearColor(0.f, 0.f, 0.f, -1.f);
};
