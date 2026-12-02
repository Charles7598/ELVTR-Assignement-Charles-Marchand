#pragma once

#include "CoreMinimal.h"
#include "UIKitUserWidget.h"
#include "DTRankStyle.h"
#include "DTControlsCard.h"
#include "DTPauseMenuWidget.generated.h"

class UButton;
class UImage;
class UBorder;
class USlider;
class USoundBase;
class UTextBlock;
class UVerticalBox;
class UWidgetSwitcher;

/**
 * Pause menu v1: Continue, Settings, Debug, Quit; a settings page (mouse sensitivity, volume, graphics quality, display)
 * and a Debug page (heal, Spirit, Souls, summon a soldier of a chosen rank, cooldowns, kill or reset the enemies).
 * Opened and closed by ADTPlayerController. Settings apply at once and are written when the page is left.
 */
UCLASS()
class DARKTOUCH_API UDTPauseMenuWidget : public UUIKitUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Pause")
	void ShowMainPage();

	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Pause")
	void ShowSettingsPage();

	UFUNCTION(BlueprintPure, Category = "Dark Touch|Pause")
	bool IsSettingsPageShown() const;

	/** The Debug page: heal, Spirit, Souls, summon a soldier, cooldowns, enemies (for testing; bShowDebugPage). */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Pause")
	void ShowDebugPage();

	UFUNCTION(BlueprintPure, Category = "Dark Touch|Pause")
	bool IsDebugPageShown() const;

	/**
	 * The controls page: one row per action with its keys, read from the player's input config for the keyboard layout.
	 * bFirstRunCard: opened by itself at the first game (no main page behind it): its button reads PlayLabel and Back
	 * closes the whole menu (GoBack returns false so the controller closes it).
	 */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Pause")
	void ShowControlsPage(bool bFirstRunCard = false);

	UFUNCTION(BlueprintPure, Category = "Dark Touch|Pause")
	bool IsControlsPageShown() const;

	/** The keys text of each controls row, as shown (tests, and the page itself). */
	TArray<FText> GetControlsKeys() const;

	/** The first-run card can start the game: not while the effects are still being compiled (the button then reads
	 *  PreparingLabel and is locked, Escape too). */
	UFUNCTION(BlueprintPure, Category = "Dark Touch|Pause")
	bool CanLeaveFirstRunCard() const;

	UFUNCTION(BlueprintPure, Category = "Dark Touch|Pause")
	bool IsFirstRunCard() const { return bControlsFirstRun && IsControlsPageShown(); }

	/** Leaves the settings or the debug page if one is shown. False = already on the main page. */
	bool GoBack();

	/** Settings alone (the main menu's Settings): the widget shows only its settings page, and Back saves, removes it
	 *  and broadcasts OnSettingsOnlyClosed. Call before adding it to the viewport. */
	void SetSettingsOnly(bool bInSettingsOnly) { bSettingsOnly = bInSettingsOnly; }
	bool IsSettingsOnly() const { return bSettingsOnly; }
	FSimpleMulticastDelegate OnSettingsOnlyClosed;

	// --- Debug page actions (the buttons call these; tests too). Each writes what it did in the status line. ---

	void DebugHeal();
	void DebugGiveSpirit();
	void DebugFillSouls();
	/** Summons a soldier of the rank picked on the page (DebugRank). */
	void DebugSummonSoldier();
	/** Next rank for the summoned soldier (Shadow, Asset, Ace, General, Shadow...). */
	void DebugCycleRank();
	void DebugResetCooldowns();
	void DebugKillEnemies();
	void DebugResetEnemies();

	/** Rank of the next soldier the Debug page summons. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Debug")
	EDTRank DebugRank = EDTRank::Shadow;

	/** Shows the Debug button on the main page. Turn off for a build players get. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Debug")
	bool bShowDebugPage = true;

	/** The status line of the Debug page (what the last button did). */
	FText GetDebugStatus() const;

	// --- Text ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Text")
	FText TitleLabel = FText::FromString(TEXT("Paused"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Text")
	FText SettingsTitleLabel = FText::FromString(TEXT("Settings"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Text")
	FText ContinueLabel = FText::FromString(TEXT("Continue"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Text")
	FText SettingsLabel = FText::FromString(TEXT("Settings"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Text")
	FText QuitLabel = FText::FromString(TEXT("Quit"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Text")
	FText BackLabel = FText::FromString(TEXT("Back"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Text")
	FText SensitivityLabel = FText::FromString(TEXT("Mouse sensitivity"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Text")
	FText VolumeLabel = FText::FromString(TEXT("Volume"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Text")
	FText QualityLabel = FText::FromString(TEXT("Graphics quality"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Text")
	FText DisplayModeLabel =FText::FromString(TEXT("Display"));

	/** One name per engine quality level, lowest first. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Text")
	TArray<FText> QualityNames = { FText::FromString(TEXT("Low")), FText::FromString(TEXT("Medium")), FText::FromString(TEXT("High")), FText::FromString(TEXT("Epic")) };

	/** Shown when the quality levels were set one by one and match no single level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Text")
	FText CustomQualityName = FText::FromString(TEXT("Custom"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Text")
	FText FullscreenName = FText::FromString(TEXT("Fullscreen"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Text")
	FText WindowedName = FText::FromString(TEXT("Windowed"));

	// --- Controls page ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Controls")
	FText ControlsLabel = FText::FromString(TEXT("Controls"));

	/** The button that closes the card when it opened by itself at the first game. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Controls")
	FText PlayLabel = FText::FromString(TEXT("Play"));

	/** The Play button while the game compiles its effects (first launch of a level). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Controls")
	FText PreparingLabel = FText::FromString(TEXT("Preparing effects..."));

	/** One line above the rows (empty = none). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Controls")
	FText ControlsIntro = FText::FromString(TEXT("Kill your enemies, raise their corpses, lead your army. Escape opens this page again."));

	/** The rows, top to bottom. The keys come from the player's input config unless a row has its own KeysOverride. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Controls")
	TArray<FDTControlsRow> ControlsRows = {
		{ FText::FromString(TEXT("Move")), EDTControlsSource::Move, FText() },
		{ FText::FromString(TEXT("Camera and aim")), EDTControlsSource::Look, FText::FromString(TEXT("Mouse")) },
		{ FText::FromString(TEXT("Jump")), EDTControlsSource::Jump, FText() },
		{ FText::FromString(TEXT("Zoom")), EDTControlsSource::Zoom, FText::FromString(TEXT("Mouse wheel")) },
		{ FText::FromString(TEXT("Spells (action bar)")), EDTControlsSource::Spells, FText() },
		{ FText::FromString(TEXT("Place a ground spell")), EDTControlsSource::ConfirmPlacement, FText::FromString(TEXT("Left click")) },
		{ FText::FromString(TEXT("Show the cursor")), EDTControlsSource::Cursor, FText::FromString(TEXT("Right click")) },
		{ FText::FromString(TEXT("Army panel")), EDTControlsSource::ArmyPanel, FText() },
		{ FText::FromString(TEXT("Army screen")), EDTControlsSource::ArmyScreen, FText() },
		{ FText::FromString(TEXT("Command groups")), EDTControlsSource::CommandGroups, FText() },
		{ FText::FromString(TEXT("Pause")), EDTControlsSource::Pause, FText() } };

	// --- Debug page text ({0}, {1}... are filled by the game) ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Debug Text")
	FText DebugLabel = FText::FromString(TEXT("Debug"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Debug Text")
	FText DebugHealLabel = FText::FromString(TEXT("Heal"));

	/** {0} = Spirit given per click (DebugSpiritAmount on the player config). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Debug Text")
	FText DebugSpiritLabel = FText::FromString(TEXT("+{0} Spirit"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Debug Text")
	FText DebugSoulsLabel = FText::FromString(TEXT("Full Souls"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Debug Text")
	FText DebugRankLabel = FText::FromString(TEXT("Soldier rank"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Debug Text")
	FText DebugSummonLabel = FText::FromString(TEXT("Summon a soldier"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Debug Text")
	FText DebugCooldownsLabel = FText::FromString(TEXT("Reset cooldowns"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Debug Text")
	FText DebugKillLabel = FText::FromString(TEXT("Kill nearby enemies"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Debug Text")
	FText DebugResetEnemiesLabel = FText::FromString(TEXT("Reset enemies"));

	/** Status lines. Health {0}/{1}; Spirit {0}/{1}; Souls {0}/{1}; summoned: {0} rank, {1}/{2} soldiers. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Debug Text")
	FText DebugHealStatus = FText::FromString(TEXT("Health {0} / {1}"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Debug Text")
	FText DebugSpiritStatus = FText::FromString(TEXT("Spirit {0} / {1}"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Debug Text")
	FText DebugSoulsStatus = FText::FromString(TEXT("Souls {0} / {1}"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Debug Text")
	FText DebugSummonStatus = FText::FromString(TEXT("{0} soldier summoned ({1} / {2})"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Debug Text")
	FText DebugArmyFullStatus = FText::FromString(TEXT("No soldier: the army is full"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Debug Text")
	FText DebugCooldownsStatus = FText::FromString(TEXT("Every spell is ready"));

	/** {0} = enemies killed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Debug Text")
	FText DebugKillStatus = FText::FromString(TEXT("{0} enemies killed"));

	/** {0} = enemies reset. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Debug Text")
	FText DebugResetEnemiesStatus = FText::FromString(TEXT("{0} enemies back at their post"));

	// --- Ranges ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Ranges", meta = (ClampMin = "0.01"))
	float MinSensitivity = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Ranges", meta = (ClampMin = "0.01"))
	float MaxSensitivity = 3.f;

	// --- Audio ---

	/** Played on every button click. Empty = silent (the sound is on the tracker, review/sons.csv). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Audio")
	TObjectPtr<USoundBase> ClickSound;

	// --- Layout (reference pixels at 1080p) ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Layout", meta = (ClampMin = "0"))
	float PanelWidth = 560.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Layout")
	FMargin PanelPadding = FMargin(36.f, 30.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Layout", meta = (ClampMin = "0"))
	float ButtonHeight = 52.f;

	/** Height of the Debug page's buttons (more of them: smaller). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Layout", meta = (ClampMin = "0"))
	float DebugButtonHeight = 40.f;

	/** Space between buttons and rows. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Layout", meta = (ClampMin = "0"))
	float RowGap = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Layout", meta = (ClampMin = "0"))
	float ControlWidth = 230.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Layout", meta = (ClampMin = "0"))
	float ValueWidth = 62.f;

	/** Width of the keys column on the controls page. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Layout", meta = (ClampMin = "0"))
	float ControlsKeysWidth = 270.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Layout", meta = (ClampMin = "1"))
	float TitleFontSize = 34.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Layout", meta = (ClampMin = "1"))
	float ButtonFontSize = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Layout", meta = (ClampMin = "1"))
	float RowFontSize = 16.f;

	/** Opacity of the dark layer over the frozen game. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause|Layout", meta = (ClampMin = "0", ClampMax = "1"))
	float DimOpacity = 0.6f;

protected:
	virtual void BuildDefaultLayout() override;
	virtual void ApplyStyle() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(BlueprintReadOnly, Category = "Pause", meta = (BindWidgetOptional))
	TObjectPtr<UImage> Dim;

	UPROPERTY(BlueprintReadOnly, Category = "Pause", meta = (BindWidgetOptional))
	TObjectPtr<UBorder> Panel;

	UPROPERTY(BlueprintReadOnly, Category = "Pause", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Title;

	UPROPERTY(BlueprintReadOnly, Category = "Pause", meta = (BindWidgetOptional))
	TObjectPtr<UWidgetSwitcher> Pages;

	UPROPERTY(BlueprintReadOnly, Category = "Pause", meta = (BindWidgetOptional))
	TObjectPtr<USlider> SensitivitySlider;

	UPROPERTY(BlueprintReadOnly, Category = "Pause", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SensitivityValue;

	UPROPERTY(BlueprintReadOnly, Category = "Pause", meta = (BindWidgetOptional))
	TObjectPtr<USlider> VolumeSlider;

	UPROPERTY(BlueprintReadOnly, Category = "Pause", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> VolumeValue;

	UPROPERTY(BlueprintReadOnly, Category = "Pause", meta = (BindWidgetOptional))
	TObjectPtr<UButton> QualityButton;

	UPROPERTY(BlueprintReadOnly, Category = "Pause", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> QualityValue;

	UPROPERTY(BlueprintReadOnly, Category = "Pause", meta = (BindWidgetOptional))
	TObjectPtr<UButton> DisplayButton;

	UPROPERTY(BlueprintReadOnly, Category = "Pause", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DisplayValue;

	UPROPERTY(BlueprintReadOnly, Category = "Pause", meta = (BindWidgetOptional))
	TObjectPtr<UButton> DebugButton;

	UPROPERTY(BlueprintReadOnly, Category = "Pause", meta = (BindWidgetOptional))
	TObjectPtr<UButton> DebugRankButton;

	UPROPERTY(BlueprintReadOnly, Category = "Pause", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DebugRankValue;

	UPROPERTY(BlueprintReadOnly, Category = "Pause", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DebugStatusText;

private:
	bool bSettingsOnly = false;
	bool bControlsFirstRun = false;

	UFUNCTION()
	void HandleControlsClicked();

	/** Writes the keys of every controls row (the player and the layout are known only once the game runs). */
	void RefreshControlsPage();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> ControlsKeyTexts;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ControlsBackText;

	UPROPERTY(Transient)
	TObjectPtr<UButton> ControlsBackButton;

	/** Shows Play or "Preparing effects" on the first-run card, and locks the button while preparing. */
	void RefreshFirstRunButton();

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ControlsIntroText;

	/** Key texts styled in the accent colour. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> AccentTexts;

	UFUNCTION()
	void HandleDebugClicked();

	UFUNCTION()
	void HandleDebugHealClicked();

	UFUNCTION()
	void HandleDebugSpiritClicked();

	UFUNCTION()
	void HandleDebugSoulsClicked();

	UFUNCTION()
	void HandleDebugRankClicked();

	UFUNCTION()
	void HandleDebugSummonClicked();

	UFUNCTION()
	void HandleDebugCooldownsClicked();

	UFUNCTION()
	void HandleDebugKillClicked();

	UFUNCTION()
	void HandleDebugResetEnemiesClicked();

	class ADTPlayerCharacter* GetDebugPlayer() const;
	void SetDebugStatus(const FText& Status);
	/** The rank shown and the Spirit amount on its button. */
	void RefreshDebugPage();

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DebugSpiritText;

	UFUNCTION()
	void HandleContinueClicked();

	UFUNCTION()
	void HandleSettingsClicked();

	UFUNCTION()
	void HandleQuitClicked();

	UFUNCTION()
	void HandleBackClicked();

	UFUNCTION()
	void HandleSensitivityChanged(float Value);

	UFUNCTION()
	void HandleVolumeChanged(float Value);

	UFUNCTION()
	void HandleQualityClicked();

	UFUNCTION()
	void HandleDisplayClicked();

	/** Height 0 = ButtonHeight. */
	UButton* MakeMenuButton(UVerticalBox* Page, const TCHAR* Name, const FText& Label, float Height = 0.f);
	UTextBlock* MakeButtonText(UButton* Button, const TCHAR* Name, const FText& Label);
	void AddSliderRow(UVerticalBox* Page, const TCHAR* Name, const FText& Label, TObjectPtr<USlider>& OutSlider, TObjectPtr<UTextBlock>& OutValue);
	void AddCycleRow(UVerticalBox* Page, const TCHAR* Name, const FText& Label, TObjectPtr<UButton>& OutButton, TObjectPtr<UTextBlock>& OutValue);
	void RefreshSettingsDisplay();
	void SaveSettings() const;
	void PlayClick() const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UButton>> AllButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> ButtonTexts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> RowTexts;
};
