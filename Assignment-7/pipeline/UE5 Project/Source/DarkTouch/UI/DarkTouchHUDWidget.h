#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UIKitUserWidget.h"
#include "DarkTouchHUDWidget.generated.h"

class UCastingComponent;
class USpellDefinition;
class APawn;
class UAbilitySlotWidget;
class UActionBarComponent;
class UAimingComponent;
class UBorder;
class UCanvasPanel;
class UCastBarWidget;
class UCrosshairWidget;
class UHealthComponent;
class UHorizontalBox;
class UResourceBarWidget;
class UPipBarWidget;
class UResourcePoolComponent;
class UDTPlayerCombatComponent;
class UDTHUDLayout;
class UScaleBox;

/**
 * Dark Touch week 1 HUD (cast-bar-spec.md): crosshair, HP bar (v1), cast bar, action bar (v1, 12 slots).
 * Created by ADTHUD for the local player. Finds the pawn's casting and health components and passes them to its
 * children; children never search the world. Rebinds whenever the controlled pawn changes.
 */
UCLASS()
class DARKTOUCH_API UDarkTouchHUDWidget : public UUIKitUserWidget
{
	GENERATED_BODY()

public:
	/** Binds every child to this pawn's components (null = unbind). */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|HUD")
	void BindToPawn(APawn* Pawn);

	/** Re-reads the key labels of the action bar (after a key binding change). */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|HUD")
	void RefreshKeyLabels();

	// --- Child classes (the WBP sets its WBP_* versions) ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Classes")
	TSubclassOf<UCrosshairWidget> CrosshairClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Classes")
	TSubclassOf<UResourceBarWidget> ResourceBarClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Classes")
	TSubclassOf<UCastBarWidget> CastBarClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Classes")
	TSubclassOf<UAbilitySlotWidget> AbilitySlotClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Classes")
	TSubclassOf<UPipBarWidget> SoulsBarClass;

	// --- Layout (reference pixels at 1920x1080) ---

	/** Position and scale of each element and the size of each text. Null = the class defaults of UDTHUDLayout. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Layout")
	TObjectPtr<UDTHUDLayout> HUDLayout;

	/** Moves and scales the elements and sets the text sizes from HUDLayout. New text sizes show at the next ApplyStyle. */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|HUD")
	void ApplyLayout();

	/** The layout in use (never null). */
	const UDTHUDLayout& GetLayout() const;

	/** Action bar inner padding. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Layout", meta = (ClampMin = "0"))
	float ActionBarPadding = 8.f;

	/** Gap between action slots. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Layout", meta = (ClampMin = "0"))
	float ActionSlotGap = 6.f;

	/** Opacity of the action bar panel background. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Layout", meta = (ClampMin = "0", ClampMax = "1"))
	float ActionBarPanelOpacity = 0.85f;

	/**
	 * Action bar v1: which action-bar slot (0-based index in the player's ActionBarLayout and input SlotActions)
	 * each button shows, left to right. Default: keys 1 2 3 4 5, Q E R F, Shift+Q E R (Deathbolt, slot 7 on key 3,
	 * is the 3rd button). -1 = an empty button.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Action Bar")
	TArray<int32> ActionBarSlotIndices = { 4, 5, 6, 7, 8, 0, 1, 2, 3, 9, 10, 11 };

	// --- The order bar (W2-UI-11, "La Bascule"): a selected command group flips the whole bar ---

	/** Colour of each command group (the frame of the order bar and its banner). Same as the army screen's seals. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Order Bar")
	TArray<FLinearColor> GroupColors = { FLinearColor(0.25f, 0.88f, 0.82f), FLinearColor(0.88f, 0.48f, 0.25f), FLinearColor(0.42f, 0.61f, 0.94f) };

	/** Name of each command group on the banner. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Order Bar")
	TArray<FText> GroupNames = { NSLOCTEXT("DTHUD", "G1", "I"), NSLOCTEXT("DTHUD", "G2", "II"), NSLOCTEXT("DTHUD", "G3", "III") };

	/** The banner over the order bar. Format: {Name}, {Count} (its soldiers), {Key} (1-based group number). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Order Bar")
	FText OrderBannerFormat = NSLOCTEXT("DTHUD", "OrderBanner", "Groupe {Name} · {Count} soldat(s) · Ctrl+{Key} : annuler");

	/** Width of the order bar's frame, in the group colour. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Order Bar", meta = (ClampMin = "0"))
	float OrderBarFrameWidth = 3.f;

	/** The group whose order bar is shown, or INDEX_NONE (the spells). */
	UFUNCTION(BlueprintPure, Category = "Dark Touch|HUD")
	int32 GetShownOrderGroup() const { return ShownOrderGroup; }

	/** The spell (or order) button ButtonIndex shows, left to right. Null = empty. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch|HUD")
	USpellDefinition* GetSpellOnButton(int32 ButtonIndex) const;

	/** The order bar's banner text (empty while the spells show). */
	UFUNCTION(BlueprintPure, Category = "Dark Touch|HUD")
	FText GetOrderBannerText() const;

	/** Seconds between retries while a key label could not be read yet (input mapping built after the HUD). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Action Bar", meta = (ClampMin = "0.05", Units = "s"))
	float KeyLabelRetryInterval = 0.5f;

	// --- The scale box around each element (ApplyLayout moves and scales these) ---

	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD")
	TObjectPtr<UScaleBox> CrosshairHolder;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD")
	TObjectPtr<UScaleBox> HealthHolder;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD")
	TObjectPtr<UScaleBox> SoulsHolder;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD")
	TObjectPtr<UScaleBox> SpiritHolder;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD")
	TObjectPtr<UScaleBox> MessageHolder;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD")
	TObjectPtr<UScaleBox> CastBarHolder;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD")
	TObjectPtr<UScaleBox> ActionBarHolder;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD")
	TObjectPtr<UScaleBox> OrderBannerHolder;

protected:
	virtual void BuildDefaultLayout() override;
	virtual void ApplyStyle() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidgetOptional))
	TObjectPtr<UCrosshairWidget> Crosshair;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidgetOptional))
	TObjectPtr<UResourceBarWidget> HealthBar;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidgetOptional))
	TObjectPtr<UCastBarWidget> CastBar;

	/** Frame of the action bar. */
	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidgetOptional))
	TObjectPtr<UBorder> ActionBarFrame;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidgetOptional))
	TObjectPtr<UHorizontalBox> ActionBar;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidgetOptional))
	TObjectPtr<UPipBarWidget> SoulsBar;

	/** Spirit (Raise costs it, Reap gives it). */
	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidgetOptional))
	TObjectPtr<UResourceBarWidget> SpiritBar;

	/** A short message: a refused Raise (red), the Reap prompt (white). */
	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidgetOptional))
	TObjectPtr<class UTextBlock> MessageText;

public:
	/** The message shown now (empty = none). For tests. */
	FText GetShownMessage() const;

private:
	UFUNCTION()
	void HandleSpiritChanged(int32 OldValue, int32 NewValue, int32 MaxValue);

	UFUNCTION()
	void HandlePlayerMessage(FText Message, bool bError);

	/** The Reap prompt stays while the choice waits; it goes when the choice ends. */
	UFUNCTION()
	void HandleChoiceChanged(USpellDefinition* ChoiceSpell);

	void ShowMessage(const FText& Message, bool bError, bool bStay);
	void TickMessage(float DeltaSeconds);

	UPROPERTY(Transient)
	TWeakObjectPtr<UResourcePoolComponent> BoundSpirit;

	float MessageTimeLeft = 0.f;
	bool bMessageStays = false;
	/** Wraps an element in a scale box and places it on the canvas at its anchor. */
	UScaleBox* MakeHolder(UCanvasPanel* Canvas, const TCHAR* Name, UWidget* Content, const FVector2D& Anchor);

#if WITH_EDITOR
	/** Data Tweaker: the layout asset was edited, the HUD follows at once. */
	void HandleObjectPropertyChanged(UObject* Object, FPropertyChangedEvent& Event);

	FDelegateHandle ObjectPropertyChangedHandle;
#endif

	UFUNCTION()
	void HandleSoulsChanged(int32 OldValue, int32 NewValue, int32 MaxValue);

	/** While a spender is cast, the shards it will use pulse at low opacity (designer 2026-11-09, W2-GP-21). */
	UFUNCTION()
	void HandleCastStartedForSouls(USpellDefinition* Spell, float CastTime);

	UFUNCTION()
	void HandleCastSucceededForSouls(USpellDefinition* Spell);

	UFUNCTION()
	void HandleCastEndedForSouls(USpellDefinition* Spell, FGameplayTag Reason);

	/** Shows the Soul cost of the spell being cast on the gauge; a stored free spender costs nothing. */
	void RefreshSoulsCostPreview();

	/** Splinters lights up while it holds an empowered charge; spenders light up while a free spender is stored. */
	UFUNCTION()
	void HandleEmpoweredChanged(int32 EmpoweredCharges);

	UFUNCTION()
	void HandleFreeSpenderChanged(bool bHasFreeSpender);

	void RefreshProcHighlights();

	UFUNCTION()
	void HandleHealthChanged(int32 OldHealth, int32 NewHealth, int32 MaxHealth, AActor* InstigatorActor);

	/** Places the crosshair where the pawn's AimingComponent aims (single source of truth). */
	UFUNCTION()
	void HandleCrosshairScreenPositionChanged(FVector2D NormalizedScreenPosition);

	/** The player's controls were rebuilt (keyboard layout change): re-read the key labels. */
	UFUNCTION()
	void HandleControlsRebuilt();

	/** A command group was selected (the order bar) or unselected (the spells). */
	UFUNCTION()
	void HandleGroupSelected(int32 Group);

	/** Shows the order bar of ShownOrderGroup, or the spells: buttons, frame colour and banner. */
	void RefreshOrderBar();

	UPROPERTY(Transient)
	TWeakObjectPtr<class UArmyComponent> BoundArmy;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> OrderBanner;

	UPROPERTY(Transient)
	TObjectPtr<class UTextBlock> OrderBannerText;

	int32 ShownOrderGroup = INDEX_NONE;

	/** Cursor shown: the spells can be picked up. Cursor hidden: any drag under way is cancelled. */
	UFUNCTION()
	void HandleCursorModeChanged(bool bCursorActive);

	/** A spell was dragged from one button to another: the two action bar slots swap. */
	UFUNCTION()
	void HandleSpellDropped(UAbilitySlotWidget* Source, UAbilitySlotWidget* Target);

	UFUNCTION()
	void HandleActionBarChanged();

	void CollectSlots();
	/** Shows on each button the spell of its action bar slot. */
	void RefreshSlotSpells();
	int32 GetBarIndexOfButton(const UAbilitySlotWidget* Button) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UAbilitySlotWidget>> Slots;

	UPROPERTY(Transient)
	TWeakObjectPtr<UActionBarComponent> BoundActionBar;

	UPROPERTY(Transient)
	TWeakObjectPtr<APawn> BoundPawn;

	UPROPERTY(Transient)
	TWeakObjectPtr<UHealthComponent> BoundHealth;

	UPROPERTY(Transient)
	TWeakObjectPtr<UAimingComponent> BoundAiming;

	UPROPERTY(Transient)
	TWeakObjectPtr<UResourcePoolComponent> BoundSouls;

	UPROPERTY(Transient)
	TWeakObjectPtr<UDTPlayerCombatComponent> BoundCombat;

	UPROPERTY(Transient)
	TWeakObjectPtr<UCastingComponent> BoundCastingForSouls;

	/** The spell being cast, for the Souls cost preview. */
	UPROPERTY(Transient)
	TWeakObjectPtr<USpellDefinition> SoulsCostSpell;

	bool bKeyLabelsMissing = false;
	float KeyLabelRetryTimer = 0.f;
};
