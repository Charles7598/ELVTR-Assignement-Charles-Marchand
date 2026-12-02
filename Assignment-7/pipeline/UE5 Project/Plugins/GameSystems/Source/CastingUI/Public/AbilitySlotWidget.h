#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "InputCoreTypes.h"
#include "UIKitUserWidget.h"
#include "AbilitySlotWidget.generated.h"

class UCastingComponent;
class UEnhancedInputComponent;
class UImage;
class UInputAction;
class UOverlay;
class USpellDefinition;
class UTextBlock;
class UUIKitGlyph;
class UUIKitGradientBar;
class UUIKitRadialGradient;
class UUIKitRadialSwipe;
struct FInputActionValue;

class UAbilitySlotWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FAbilitySlotDroppedSignature, UAbilitySlotWidget*, Source, UAbilitySlotWidget*, Target);

/**
 * One action button (cast-bar-spec.md section 4): spell icon, clockwise GCD / cooldown swipe with a light hand,
 * cyan ring while its spell casts, pulsing gold ring while its spell is queued, red flash when a cast fails,
 * press feedback, and the key label read from the current binding.
 */
UCLASS()
class CASTINGUI_API UAbilitySlotWidget : public UUIKitUserWidget
{
	GENERATED_BODY()

public:
	/** Spell in this slot (null = empty slot). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot")
	TObjectPtr<USpellDefinition> Spell;

	/** Input action that fires this slot: key label and press feedback. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot")
	TObjectPtr<UInputAction> InputAction;

	UFUNCTION(BlueprintCallable, Category = "Ability Slot")
	void SetSpell(USpellDefinition* InSpell);

	UFUNCTION(BlueprintCallable, Category = "Ability Slot")
	void SetInputAction(UInputAction* InAction);

	/** Listens to this casting component (null = unbind). */
	UFUNCTION(BlueprintCallable, Category = "Ability Slot")
	void BindToCastingComponent(UCastingComponent* InCasting);

	/** Listens to presses of InputAction on this input component, for the press feedback (null = unbind). */
	void BindToInputComponent(UEnhancedInputComponent* InInput);

	/** Sets the key shown on the button (the game knows its chords). Overrides the Enhanced Input lookup. */
	UFUNCTION(BlueprintCallable, Category = "Ability Slot")
	void SetKeyBinding(FKey Key, bool bWithShift);

	/**
	 * Same, with the text the key's keycap shows, supplied by the game (it knows the keyboard layout: on AZERTY the
	 * number-row 3 sends Quote, the keycap says "3"). Empty KeycapText = the key's own name.
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability Slot")
	void SetKeyBindingWithLabel(FKey Key, bool bWithShift, FText KeycapText);

	/** The text the key label shows now (empty when no key is known). */
	UFUNCTION(BlueprintPure, Category = "Ability Slot")
	FText GetKeyLabelText() const { return CurrentKeyLabel; }

	/** Re-reads the key label: the explicit binding if set, else the first key mapped to InputAction. True if a key was found. */
	UFUNCTION(BlueprintCallable, Category = "Ability Slot")
	bool RefreshKeyLabel();

	/** Plays the press feedback (also called on each press of InputAction). */
	UFUNCTION(BlueprintCallable, Category = "Ability Slot")
	void PlayPressed();

	// --- Tuning ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot|Timing", meta = (ClampMin = "0.01", Units = "s"))
	float QueuedPulsePeriod = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot|Timing", meta = (ClampMin = "0", ClampMax = "1"))
	float QueuedPulseMinOpacity = 0.55f;

	/** Icon brightness while queued (1.1 = +10 %). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot|Timing", meta = (ClampMin = "0"))
	float QueuedIconBrightness = 1.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot|Timing", meta = (ClampMin = "0"))
	float PressScale = 0.94f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot|Timing", meta = (ClampMin = "0", Units = "s"))
	float PressTime = 0.08f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot|Timing", meta = (ClampMin = "0", Units = "s"))
	float FailFlashTime = 0.15f;

	/** Opacity of the red tint at the start of the fail flash. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot|Timing", meta = (ClampMin = "0", ClampMax = "1"))
	float FailFlashOpacity = 0.4f;

	/** Opacity of the cyan glow inside the cast ring. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot|Timing", meta = (ClampMin = "0", ClampMax = "1"))
	float CastGlowOpacity = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot")
	bool bShowSwipeHand = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot")
	bool bShowKeyLabel = true;

	/** Opacity of a slot without a spell. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot", meta = (ClampMin = "0", ClampMax = "1"))
	float EmptyOpacity = 0.45f;

	// --- Layout (reference pixels at 1080p) ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot|Layout", meta = (ClampMin = "0"))
	float SlotSize = 64.f;

	/** Inset of the icon and swipe inside the slot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot|Layout", meta = (ClampMin = "0"))
	float IconInset = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot|Layout")
	FVector2D SwipeHandSize = FVector2D(2.0, 46.0);

	/** Width of the cyan glow inside the cast ring, pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot|Layout", meta = (ClampMin = "0"))
	float CastGlowWidth = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot|Layout")
	FMargin KeyLabelPadding = FMargin(0.f, 3.f, 6.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot|Layout", meta = (ClampMin = "1"))
	float KeyLabelFontSize = 11.f;

	/** Charges count (bottom right) of a charged spell. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot|Layout")
	FMargin ChargeLabelPadding = FMargin(0.f, 0.f, 6.f, 3.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot|Layout", meta = (ClampMin = "1"))
	float ChargeLabelFontSize = 15.f;

	/** Icon brightness when the caster cannot pay the spell's cost (not enough resource). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot|Timing", meta = (ClampMin = "0", ClampMax = "1"))
	float UnpayableIconBrightness = 0.35f;

	/** Pulse period of the proc highlight (a proc made this spell stronger or free). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot|Timing", meta = (ClampMin = "0.01", Units = "s"))
	float ProcPulsePeriod = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot|Layout", meta = (ClampMin = "0"))
	float ProcGlowWidth = 5.f;

	/** Lights the slot up: a proc made its spell stronger or free (the game decides when). */
	UFUNCTION(BlueprintCallable, Category = "Ability Slot")
	void SetProcHighlight(bool bOn);

	UFUNCTION(BlueprintPure, Category = "Ability Slot")
	bool IsProcHighlighted() const { return bProcHighlight; }

	/** Lets the mouse pick up this slot's spell and drop another one on it. The game decides what a drop does. */
	UFUNCTION(BlueprintCallable, Category = "Ability Slot|Drag")
	void SetDragEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Ability Slot|Drag")
	bool IsDragEnabled() const { return bDragEnabled; }

	/** A spell dragged from Source was dropped on this slot (Source is another slot). */
	UPROPERTY(BlueprintAssignable, Category = "Ability Slot|Drag")
	FAbilitySlotDroppedSignature OnSpellDropped;

	/** Opacity of the slot a spell is being dragged from. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot|Drag", meta = (ClampMin = "0", ClampMax = "1"))
	float DragSourceOpacity = 0.4f;

	/** Opacity of the icon following the mouse. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Slot|Drag", meta = (ClampMin = "0", ClampMax = "1"))
	float DragVisualOpacity = 0.8f;

protected:
	virtual void BuildDefaultLayout() override;
	virtual void ApplyStyle() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual void NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	/** Cosmetic hook on press. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Ability Slot")
	void OnSlotPressed();

	/** Cosmetic hook when a cast of this slot's spell fails. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Ability Slot")
	void OnSlotFailed(FGameplayTag Reason);

	UPROPERTY(BlueprintReadOnly, Category = "Ability Slot", meta = (BindWidgetOptional))
	TObjectPtr<UImage> SlotBackground;

	/** Holds the icon layers; scaled by the press feedback. */
	UPROPERTY(BlueprintReadOnly, Category = "Ability Slot", meta = (BindWidgetOptional))
	TObjectPtr<UOverlay> IconRoot;

	UPROPERTY(BlueprintReadOnly, Category = "Ability Slot", meta = (BindWidgetOptional))
	TObjectPtr<UUIKitRadialGradient> IconBackground;

	UPROPERTY(BlueprintReadOnly, Category = "Ability Slot", meta = (BindWidgetOptional))
	TObjectPtr<UImage> Icon;

	UPROPERTY(BlueprintReadOnly, Category = "Ability Slot", meta = (BindWidgetOptional))
	TObjectPtr<UUIKitGlyph> PlaceholderGlyph;

	UPROPERTY(BlueprintReadOnly, Category = "Ability Slot", meta = (BindWidgetOptional))
	TObjectPtr<UImage> FailTint;

	UPROPERTY(BlueprintReadOnly, Category = "Ability Slot", meta = (BindWidgetOptional))
	TObjectPtr<UUIKitRadialSwipe> CooldownSwipe;

	UPROPERTY(BlueprintReadOnly, Category = "Ability Slot", meta = (BindWidgetOptional))
	TObjectPtr<UUIKitGradientBar> SwipeHand;

	UPROPERTY(BlueprintReadOnly, Category = "Ability Slot", meta = (BindWidgetOptional))
	TObjectPtr<UImage> CastGlow;

	UPROPERTY(BlueprintReadOnly, Category = "Ability Slot", meta = (BindWidgetOptional))
	TObjectPtr<UImage> CastRing;

	UPROPERTY(BlueprintReadOnly, Category = "Ability Slot", meta = (BindWidgetOptional))
	TObjectPtr<UImage> QueuedRing;

	UPROPERTY(BlueprintReadOnly, Category = "Ability Slot", meta = (BindWidgetOptional))
	TObjectPtr<UImage> SlotFrame;

	UPROPERTY(BlueprintReadOnly, Category = "Ability Slot", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> KeyLabel;

	UPROPERTY(BlueprintReadOnly, Category = "Ability Slot", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ChargeLabel;

	UPROPERTY(BlueprintReadOnly, Category = "Ability Slot", meta = (BindWidgetOptional))
	TObjectPtr<UImage> ProcGlow;

private:
	UFUNCTION()
	void HandleCastStarted(USpellDefinition* InSpell, float CastTime);

	UFUNCTION()
	void HandleCastSucceeded(USpellDefinition* InSpell);

	UFUNCTION()
	void HandleCastEnded(USpellDefinition* InSpell, FGameplayTag Reason);

	UFUNCTION()
	void HandleCastFailed(USpellDefinition* InSpell, FGameplayTag Reason);

	UFUNCTION()
	void HandleQueuedSpellChanged(USpellDefinition* QueuedSpell);

	void HandlePressed(const FInputActionValue& Value);
	void UnbindCasting();
	void UnbindInput();
	void RefreshSpellDisplay();
	void RefreshRings();
	void UpdateSwipe();
	void SetBeingDragged(bool bDragged);
	void RefreshOpacity();

	UPROPERTY(Transient)
	TWeakObjectPtr<UCastingComponent> Casting;

	UPROPERTY(Transient)
	TWeakObjectPtr<UEnhancedInputComponent> BoundInputComponent;

	uint32 PressBindingHandle = 0;
	FKey ExplicitKey;
	FText ExplicitKeycapText;
	FText CurrentKeyLabel;
	bool bExplicitShift = false;
	bool bHasExplicitKey = false;
	bool bCasting = false;
	bool bQueued = false;
	bool bProcHighlight = false;
	bool bDragEnabled = false;
	bool bBeingDragged = false;
	/** This widget is the copy following the mouse during a drag. */
	bool bIsDragVisual = false;
	float Clock = 0.f;
	float PressAge = 1000.f;
	float FailAge = 1000.f;
};
