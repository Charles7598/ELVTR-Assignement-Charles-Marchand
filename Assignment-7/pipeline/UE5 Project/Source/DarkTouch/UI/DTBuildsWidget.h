#pragma once

#include "CoreMinimal.h"
#include "UIKitUserWidget.h"
#include "VariantLoadout.h"
#include "DTBuildsWidget.generated.h"

class UBorder;
class UButton;
class UDTMainMenuConfig;
class UDTProgressSubsystem;
class UHorizontalBox;
class UImage;
class USoundBase;
class USpellDefinition;
class UTextBlock;
class UUIKitGlyph;
class UUIKitGradientBar;
class UVariantCatalog;
struct FVariantInfo;

DECLARE_MULTICAST_DELEGATE(FDTBuildsClosedSignature);

/**
 * The Builds screen (designer, 2026-12-01, W2-UI-15, proposal B "the bar", Diablo IV-like): the action bar as in play
 * at the bottom, a small gem under each spell that has a variant equipped, a "NEW" badge on a spell whose variant was
 * just unlocked (it goes when the player hovers that spell). Clicking a spell opens its variants as large cards beside
 * the base spell; clicking a card equips it, replaces the spell's other variant, or removes it. The variant slots
 * opened by the player level are the gems at the top right. Opened by BUILDS on the main menu; Esc or Back closes it.
 * The rules are in the Variants module (UVariantLoadoutLibrary); the loadout is saved by UDTProgressSubsystem.
 */
UCLASS()
class DARKTOUCH_API UDTBuildsWidget : public UUIKitUserWidget
{
	GENERATED_BODY()

public:
	/** What the screen shows and plays (the main menu's config). Set before the widget is added. */
	void SetConfig(UDTMainMenuConfig* InConfig);

	/** The spells on the bar, in bar order (empty slots skipped). */
	const TArray<TObjectPtr<USpellDefinition>>& GetBarSpells() const { return BarSpells; }

	UFUNCTION(BlueprintPure, Category = "Dark Touch|Builds")
	USpellDefinition* GetSelectedSpell() const { return SelectedSpell; }

	/** Shows the spell's cards. */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Builds")
	void SelectSpell(USpellDefinition* Spell);

	/** The player hovers a spell on the bar: its "NEW" badge goes (saved). */
	void HoverSpell(USpellDefinition* Spell);

	/** Clicks a variant's card: equip, replace or remove (saved). */
	EVariantEquipResult ClickVariant(FName VariantId);

	/** Clicks the base spell's card: back to no variant (saved). */
	void ClickBaseSpell();

	/** True when the spell's slot shows the "NEW" badge. */
	bool ShowsNewBadge(const USpellDefinition* Spell) const;

	/** The message line (why a choice was refused), empty when none. */
	FText GetMessage() const { return Message; }

	/** Closes the screen (Esc, Back). */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Builds")
	void Close();

	FDTBuildsClosedSignature OnClosed;

	// --- Text ({0}, {1}... filled by the game) ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Text")
	FText TitleLabel = FText::FromString(TEXT("BUILDS"));

	/** {0} = player level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Text")
	FText SubtitleFormat = FText::FromString(TEXT("Level {0}  ·  Variants are changed here, between runs"));

	/** {0} used, {1} open. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Text")
	FText SlotsFormat = FText::FromString(TEXT("VARIANT SLOTS  {0} / {1}"));

	/** {0} = key. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Text")
	FText SpellHintFormat = FText::FromString(TEXT("Key {0}  ·  choose how it works"));

	/** {0} = level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Text")
	FText SpellLockedFormat = FText::FromString(TEXT("Unlocks at level {0}"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Text")
	FText NoVariantText = FText::FromString(TEXT("This spell has no variant."));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Text")
	FText BaseSpellKind = FText::FromString(TEXT("Base spell"));

	/** {0} = spell. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Text")
	FText VariantKindFormat = FText::FromString(TEXT("{0} variant"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Text")
	FText BaseInUseText = FText::FromString(TEXT("IN USE"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Text")
	FText UseBaseText = FText::FromString(TEXT("USE THE BASE SPELL"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Text")
	FText EquippedText = FText::FromString(TEXT("EQUIPPED  ·  CLICK TO REMOVE"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Text")
	FText EquipText = FText::FromString(TEXT("EQUIP"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Text")
	FText ReplaceText = FText::FromString(TEXT("REPLACE"));

	/** {0} = level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Text")
	FText RequiresLevelFormat = FText::FromString(TEXT("REQUIRES LEVEL {0}"));

	/** {0} = open slots. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Text")
	FText NoFreeSlotFormat = FText::FromString(TEXT("All {0} variant slots are used: remove one first"));

	/** {0} = variant, {1} = level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Text")
	FText LockedFormat = FText::FromString(TEXT("{0} unlocks at level {1}"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Text")
	FText NewBadgeText = FText::FromString(TEXT("NEW"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Text")
	FText HelpText = FText::FromString(TEXT("Click a spell on your bar to choose its variant"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Text")
	FText BackLabel = FText::FromString(TEXT("ESC  BACK"));

	// --- Layout (reference pixels at 1080p) ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Layout", meta = (ClampMin = "0", ClampMax = "1"))
	float DimOpacity = 0.86f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Layout")
	FMargin ScreenPadding = FMargin(80.f, 46.f, 80.f, 40.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Layout", meta = (ClampMin = "1"))
	float TitleFontSize = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Layout", meta = (ClampMin = "1"))
	float SubtitleFontSize = 21.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Layout", meta = (ClampMin = "1"))
	float SlotsFontSize = 19.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Layout", meta = (ClampMin = "1"))
	float SlotGemSize = 30.f;

	/** The card panel in the middle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Layout")
	FVector2D PanelSize = FVector2D(1460.0, 600.0);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Layout", meta = (ClampMin = "1"))
	float SpellNameFontSize = 32.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Layout")
	FVector2D CardSize = FVector2D(320.0, 440.0);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Layout", meta = (ClampMin = "0"))
	float CardGap = 22.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Layout", meta = (ClampMin = "1"))
	float CardIconSize = 80.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Layout", meta = (ClampMin = "1"))
	float CardNameFontSize = 24.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Layout", meta = (ClampMin = "1"))
	float CardTextFontSize = 19.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Layout", meta = (ClampMin = "1"))
	float CardSmallFontSize = 16.f;

	/** A spell slot on the bar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Layout", meta = (ClampMin = "1"))
	float BarSlotSize = 104.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Layout", meta = (ClampMin = "0"))
	float BarSlotGap = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Layout", meta = (ClampMin = "1"))
	float KeyFontSize = 16.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Layout", meta = (ClampMin = "1"))
	float BadgeFontSize = 14.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Layout", meta = (ClampMin = "1"))
	float MessageFontSize = 21.f;

	/** Seconds the refusal message stays. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Layout", meta = (ClampMin = "0", Units = "s"))
	float MessageSeconds = 2.2f;

	/** Bronze of the frames (Diablo IV-like); the UI style's gold for titles. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Layout")
	FLinearColor Bronze = FLinearColor(0.15f, 0.093f, 0.034f, 1.f);

	/** Red of the refusals and the locked lines. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Builds|Layout")
	FLinearColor Refusal = FLinearColor(0.66f, 0.07f, 0.04f, 1.f);

protected:
	virtual void BuildDefaultLayout() override;
	virtual void ApplyStyle() override;
	virtual void NativeConstruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	/** One spell on the bar. */
	struct FBarSlot
	{
		TObjectPtr<USpellDefinition> Spell;
		TWeakObjectPtr<UButton> Button;
		TWeakObjectPtr<UBorder> Frame;
		TWeakObjectPtr<UImage> Icon;
		TWeakObjectPtr<UUIKitGlyph> Gem;
		TWeakObjectPtr<UBorder> Badge;
		TWeakObjectPtr<UTextBlock> Key;
	};

	/** One card in the panel: None = the base spell. */
	struct FCard
	{
		FName VariantId;
		TWeakObjectPtr<UButton> Button;
	};

	void BuildBar();
	void RebuildCards();
	void RefreshAll();
	void RefreshBar();
	void RefreshHeader();
	void SetMessage(const FText& InMessage, bool bRefusal);
	void PlaySound(USoundBase* Sound) const;
	UWidget* MakeCard(int32 Index, const FVariantInfo* Variant);
	FText GetKeyLabel(int32 BarIndex) const;
	/** Body: the UI style's font (readable text); Label: Cinzel Regular (short capitals); Title: Cinzel Bold. */
	enum class EFace : uint8 { Body, Label, Title };
	void StyleText(UTextBlock* Text, EFace Face, float Size, const FLinearColor& Color, int32 Spacing = 0) const;
	const UVariantCatalog* GetCatalog() const;
	UDTProgressSubsystem* GetProgress() const;
	int32 GetPlayerLevel() const;
	int32 FindBarIndex(const USpellDefinition* Spell) const;

	UFUNCTION()
	void HandleBarHovered();

	UFUNCTION()
	void HandleBarClicked();

	UFUNCTION()
	void HandleCardClicked();

	UFUNCTION()
	void HandleBackClicked();

	UPROPERTY(Transient)
	TObjectPtr<UDTMainMenuConfig> Config;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USpellDefinition>> BarSpells;

	/** The bar index (action bar layout slot) of each bar spell, for its key. */
	TArray<int32> BarIndices;

	UPROPERTY(Transient)
	TObjectPtr<USpellDefinition> SelectedSpell;

	TArray<FBarSlot> BarSlots;
	TArray<FCard> Cards;

	/** Keep the dynamic widgets alive (rows hold weak pointers): the bar, the cards, the slot gems. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UWidget>> BarWidgets;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UWidget>> CardWidgets;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UWidget>> GemWidgets;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SubtitleText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SlotsText;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> SlotGems;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Panel;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SpellNameText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SpellHintText;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> CardBox;

	UPROPERTY(Transient)
	TObjectPtr<UUIKitGradientBar> RuleBar;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> BarFrame;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> BarBox;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MessageText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HelpTextBlock;

	UPROPERTY(Transient)
	TObjectPtr<UButton> BackButton;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> BackText;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Dim;

	TSharedPtr<const struct FCompositeFont> TitleComposite;
	TSharedPtr<const struct FCompositeFont> TextComposite;

	FText Message;
	FTimerHandle MessageTimer;
};
