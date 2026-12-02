#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DTMainMenuConfig.generated.h"

class UDTBuildsWidget;
class UDTMainMenuWidget;
class UDTPlayerConfig;
class UVariantCatalog;
class UDTPauseMenuWidget;
class UFontFace;
class USoundBase;
class UTexture2D;
class UWorld;

/**
 * The main menu between runs (designer, 2026-11-30, concept "Smoke Throne"): what it opens, what it shows, its sounds.
 * Set on BP_DTMainMenuGameMode (DA_MainMenu). The layout numbers are on the widget class.
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTMainMenuConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	/** The widget to show. None = UDTMainMenuWidget. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu")
	TSubclassOf<UDTMainMenuWidget> MenuClass;

	/** The level Begin Run opens. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu")
	TSoftObjectPtr<UWorld> RunLevel;

	/** The settings page Settings opens (the pause menu's, alone). None = UDTPauseMenuWidget. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu")
	TSubclassOf<UDTPauseMenuWidget> SettingsClass;

	/** Highest player level (canon: 15). The level itself is saved (UDTProgressSubsystem). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu", meta = (ClampMin = "1"))
	int32 MaxPlayerLevel = 15;

	// --- Builds (variants) ---

	/** The Builds screen BUILDS opens. None = UDTBuildsWidget. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Builds")
	TSubclassOf<UDTBuildsWidget> BuildsClass;

	/** Every spell variant, their unlock levels and the variant slots (DA_Variants). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Builds")
	TObjectPtr<UVariantCatalog> Variants;

	/** The player's config: the Builds bar shows its action bar with its keys (DA_PlayerConfig). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Builds")
	TObjectPtr<UDTPlayerConfig> PlayerConfig;

	/** Played when a variant is equipped (SND-039, Apply Variant in UI). Empty = ClickSound. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Audio")
	TObjectPtr<USoundBase> EquipSound;

	/** Played when a choice is refused (locked, no free slot). Empty = silent (SND-040). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Audio")
	TObjectPtr<USoundBase> ErrorSound;

	// --- Debug ---

	/** Debug: the menu opens straight on the Builds screen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Debug")
	bool bDebugOpenBuildsAtStart = false;

	/** Debug: sets the saved player level when the menu starts (0 = keep the saved level). The console command
	 *  DTSetPlayerLevel does the same while playing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Debug", meta = (ClampMin = "0"))
	int32 DebugPlayerLevelAtStart = 0;

	/** Font of the logo (Cinzel Bold, SIL Open Font License: UE5 Project/Fonts/Cinzel). None = the UI style's font. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Fonts")
	TObjectPtr<UFontFace> TitleFont;

	/** Font of the level, the entries, the status line and the view button (Cinzel Regular). None = the UI style's. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Fonts")
	TObjectPtr<UFontFace> TextFont;

	/** The 2D version: the painted concept, full screen, with the menu drawn over its left side. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|2D")
	TObjectPtr<UTexture2D> Backdrop2D;

	/** Played when an entry gets selected (mouse over or arrow keys). Empty = silent (SND-038). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Audio")
	TObjectPtr<USoundBase> HoverSound;

	/** Played when an entry is chosen. Empty = silent (SND-037). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Audio")
	TObjectPtr<USoundBase> ClickSound;

	/** Played when Begin Run is chosen, instead of ClickSound. Empty = ClickSound (SND-066). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Audio")
	TObjectPtr<USoundBase> BeginRunSound;

	/** Looping ambience of the menu (smoke and wind). Empty = silence (SND-065). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu|Audio")
	TObjectPtr<USoundBase> Ambience;
};
