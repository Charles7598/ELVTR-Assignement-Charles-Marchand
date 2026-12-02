#pragma once

#include "CoreMinimal.h"
#include "UIKitUserWidget.h"
#include "DTMainMenuWidget.generated.h"

class UButton;
class UDTMainMenuConfig;
class UDTBuildsWidget;
class UDTPauseMenuWidget;
class UImage;
class UTextBlock;
class UUIKitGlyph;
class UUIKitGradientBar;
class UUIKitRadialGradient;
class UVerticalBox;

/** The entries of the main menu, top to bottom. */
UENUM(BlueprintType)
enum class EDTMainMenuEntry : uint8
{
	BeginRun,
	Builds,
	Collection,
	Talismans,
	Difficulty,
	Settings,
	Quit
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDTMainMenuEntrySignature, EDTMainMenuEntry, Entry);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDTMainMenuViewSignature, bool, b2DView);

/**
 * The main menu between runs (designer, 2026-11-30, concept "Smoke Throne"): the logo, the player level and the menu
 * as plain text over the smoke on the left; the selected entry glows cyan with a thin line and a diamond. The hero
 * stands on the right in 3D (the menu map), or, in the 2D version, the painted concept fills the screen. A small
 * button at the bottom right switches between the two, at once, in the same scene; the choice is kept in the player's
 * settings. Mouse over or arrow keys select, click or Enter chooses.
 */
UCLASS()
class DARKTOUCH_API UDTMainMenuWidget : public UUIKitUserWidget
{
	GENERATED_BODY()

public:
	/** What the menu opens and shows. Set by the controller before the widget is added. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu")
	TObjectPtr<UDTMainMenuConfig> Config;

	void SetConfig(UDTMainMenuConfig* InConfig);

	UFUNCTION(BlueprintPure, Category = "Dark Touch|Main Menu")
	int32 GetEntryCount() const { return Entries.Num(); }

	UFUNCTION(BlueprintPure, Category = "Dark Touch|Main Menu")
	EDTMainMenuEntry GetEntryAt(int32 Index) const;

	UFUNCTION(BlueprintPure, Category = "Dark Touch|Main Menu")
	int32 GetSelectedIndex() const { return SelectedIndex; }

	UFUNCTION(BlueprintPure, Category = "Dark Touch|Main Menu")
	EDTMainMenuEntry GetSelectedEntry() const { return GetEntryAt(SelectedIndex); }

	/** Selects an entry (clamped). Plays the hover sound when the selection changes. */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Main Menu")
	void SelectIndex(int32 Index);

	/** Moves the selection up (-1) or down (+1), wrapping around. */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Main Menu")
	void MoveSelection(int32 Delta);

	/** Chooses the selected entry. */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Main Menu")
	void ActivateSelected();

	/** Chooses an entry: Begin Run opens the run level, Settings the settings page, Quit quits; the screens not built
	 *  yet (Builds, Collection, Talismans, Difficulty) say so in the status line. */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Main Menu")
	void Activate(EDTMainMenuEntry Entry);

	/** True for the entries whose screen exists. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch|Main Menu")
	static bool IsEntryReady(EDTMainMenuEntry Entry);

	UFUNCTION(BlueprintPure, Category = "Dark Touch|Main Menu")
	bool Is2DView() const { return b2DView; }

	/** Shows the 2D version (true) or the 3D hero (false). bRemember: saves it in the player's settings. */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Main Menu")
	void Set2DView(bool bIn2DView, bool bRemember = true);

	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Main Menu")
	void ToggleView();

	/** The font of the logo as it is drawn (the config's TitleFont when set). */
	FSlateFontInfo GetLogoFont() const;

	/** True when the 2D backdrop covers the screen (2D view and a Backdrop2D on the config). */
	bool IsBackdropShown() const;

	/** The status line under the menu (what the last choice did), empty at first. */
	FText GetStatus() const;

	/** The settings page opened by Settings, while it is open. */
	UDTPauseMenuWidget* GetOpenSettings() const { return OpenSettings; }

	/** Closes the settings page if it is open. False = it was not. */
	bool CloseSettings();

	/** The Builds screen opened by BUILDS, while it is open. */
	UDTBuildsWidget* GetOpenBuilds() const { return OpenBuilds; }

	/** Closes the Builds screen if it is open. False = it was not. */
	bool CloseBuilds();

	/** Shows the player level again (after it changed). */
	void RefreshLevel() { RefreshTexts(); }

	/** True when Begin Run asked for the run level (set before the level opens). */
	bool HasRequestedRun() const { return bRunRequested; }

	UPROPERTY(BlueprintAssignable, Category = "Dark Touch|Main Menu")
	FDTMainMenuEntrySignature OnEntryActivated;

	UPROPERTY(BlueprintAssignable, Category = "Dark Touch|Main Menu")
	FDTMainMenuViewSignature OnViewChanged;

	// --- Text ---

	/** The logo, on two lines. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Text")
	FText LogoTop = FText::FromString(TEXT("DARK"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Text")
	FText LogoBottom = FText::FromString(TEXT("TOUCH"));

	/** {0} = the player level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Text")
	FText LevelFormat = FText::FromString(TEXT("Level {0}"));

	/** One label per entry, in EDTMainMenuEntry order. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Text")
	TArray<FText> EntryLabels = {
		FText::FromString(TEXT("BEGIN RUN")), FText::FromString(TEXT("BUILDS")), FText::FromString(TEXT("COLLECTION")),
		FText::FromString(TEXT("TALISMANS")), FText::FromString(TEXT("DIFFICULTY")), FText::FromString(TEXT("SETTINGS")),
		FText::FromString(TEXT("QUIT")) };

	/** {0} = the entry. Shown for the screens not built yet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Text")
	FText NotReadyFormat = FText::FromString(TEXT("{0}: coming in a later version"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Text")
	FText NoRunLevelText = FText::FromString(TEXT("No run level is set (DA_MainMenu)"));

	/** The view button shows the view it switches to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Text")
	FText Switch2DLabel = FText::FromString(TEXT("2D"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Text")
	FText Switch3DLabel = FText::FromString(TEXT("3D"));

	// --- Layout (reference pixels at 1080p) ---

	/** Left margin of the logo and the menu. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Layout", meta = (ClampMin = "0"))
	float MenuLeft = 74.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Layout", meta = (ClampMin = "0"))
	float MenuTop = 48.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Layout", meta = (ClampMin = "1"))
	float LogoFontSize = 82.f;

	/** Vertical overlap of the two logo lines (negative padding), pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Layout")
	float LogoLineOverlap = 22.f;

	/** Extra space between the logo letters (font units, 1000 = 1 em). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Layout")
	int32 LogoLetterSpacing = 60;

	/** Extra space between the letters of the entries. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Layout")
	int32 EntryLetterSpacing = 90;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Layout", meta = (ClampMin = "1"))
	float LevelFontSize = 24.f;

	/** Indent of the level line and the divider under the logo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Layout", meta = (ClampMin = "0"))
	float LevelIndent = 44.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Layout", meta = (ClampMin = "0"))
	float DividerWidth = 300.f;

	/** Space between the divider and the first entry. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Layout", meta = (ClampMin = "0"))
	float EntriesTopGap = 56.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Layout", meta = (ClampMin = "1"))
	float EntryFontSize = 29.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Layout", meta = (ClampMin = "1"))
	float EntryHeight = 54.f;

	/** Width of an entry (its glow and its line). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Layout", meta = (ClampMin = "1"))
	float EntryWidth = 420.f;

	/** Text indent of the entries (room for the diamond of the selected one). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Layout", meta = (ClampMin = "0"))
	float EntryTextIndent = 44.f;

	/** Size of the diamond of the selected entry. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Layout", meta = (ClampMin = "1"))
	float MarkerSize = 16.f;

	/** Opacity of the cyan glow behind the selected entry, at its centre. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Layout", meta = (ClampMin = "0", ClampMax = "1"))
	float GlowOpacity = 0.32f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Layout", meta = (ClampMin = "1"))
	float StatusFontSize = 20.f;

	/** The 2D / 3D button, bottom right. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Layout")
	FVector2D ViewButtonSize = FVector2D(72.0, 40.0);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Layout", meta = (ClampMin = "0"))
	float ViewButtonMargin = 24.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Layout", meta = (ClampMin = "1"))
	float ViewButtonFontSize = 19.f;

	/** Z-order of the settings page above the menu. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Layout")
	int32 SettingsZOrder = 50;

protected:
	virtual void BuildDefaultLayout() override;
	virtual void ApplyStyle() override;
	virtual void NativeConstruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	UPROPERTY(BlueprintReadOnly, Category = "Main Menu", meta = (BindWidgetOptional))
	TObjectPtr<UImage> Backdrop;

	UPROPERTY(BlueprintReadOnly, Category = "Main Menu", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LogoTopText;

	UPROPERTY(BlueprintReadOnly, Category = "Main Menu", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LogoBottomText;

	UPROPERTY(BlueprintReadOnly, Category = "Main Menu", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LevelText;

	UPROPERTY(BlueprintReadOnly, Category = "Main Menu", meta = (BindWidgetOptional))
	TObjectPtr<UUIKitGradientBar> DividerLine;

	UPROPERTY(BlueprintReadOnly, Category = "Main Menu", meta = (BindWidgetOptional))
	TObjectPtr<UUIKitGlyph> DividerDiamond;

	UPROPERTY(BlueprintReadOnly, Category = "Main Menu", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StatusText;

	UPROPERTY(BlueprintReadOnly, Category = "Main Menu", meta = (BindWidgetOptional))
	TObjectPtr<UButton> ViewButton;

	UPROPERTY(BlueprintReadOnly, Category = "Main Menu", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ViewButtonText;

private:
	/** One row of the menu. */
	struct FEntryRow
	{
		EDTMainMenuEntry Entry = EDTMainMenuEntry::BeginRun;
		TWeakObjectPtr<UButton> Button;
		TWeakObjectPtr<UTextBlock> Text;
		TWeakObjectPtr<UUIKitRadialGradient> Glow;
		TWeakObjectPtr<UUIKitRadialGradient> Line;
		TWeakObjectPtr<UUIKitGlyph> Marker;
	};

	void AddEntryRow(UVerticalBox* Box, EDTMainMenuEntry Entry);
	/** Builds the fonts of the config's font faces (empty when none). */
	void RebuildFonts();
	/** Styles a text: the config's font when set (bTitle: TitleFont, else TextFont), else Fallback. */
	void StyleMenuText(UTextBlock* Text, bool bTitle, const FSlateFontInfo& Fallback, float Size, const FLinearColor& Color, int32 Spacing = 0) const;
	void RefreshSelection();
	void RefreshView();
	void RefreshTexts();
	void SetStatus(const FText& InStatus);
	void PlaySound(class USoundBase* Sound) const;
	void OpenSettingsPage();
	void OpenBuildsPage();
	void HandleBuildsClosed();
	void HandleSettingsClosed();
	int32 FindHoveredEntry() const;

	UFUNCTION()
	void HandleEntryHovered();

	UFUNCTION()
	void HandleEntryClicked();

	UFUNCTION()
	void HandleViewClicked();

	TArray<FEntryRow> Entries;

	/** Keeps the row widgets alive (Entries holds weak pointers). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UWidget>> EntryWidgets;

	UPROPERTY(Transient)
	TObjectPtr<UDTPauseMenuWidget> OpenSettings;

	UPROPERTY(Transient)
	TObjectPtr<UDTBuildsWidget> OpenBuilds;

	TSharedPtr<const FCompositeFont> TitleComposite;
	TSharedPtr<const FCompositeFont> TextComposite;

	int32 SelectedIndex = 0;
	bool b2DView = false;
	bool bRunRequested = false;
	FText Status;
};
