#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "DTMainMenuGameMode.generated.h"

class UAudioComponent;
class UDTMainMenuConfig;
class UDTMainMenuWidget;

/**
 * The main menu map's game mode (L_MainMenu, through BP_DTMainMenuGameMode): no pawn, the menu controller. The view
 * is the map's camera (a CameraActor set to auto-activate for player 0).
 */
UCLASS()
class DARKTOUCH_API ADTMainMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ADTMainMenuGameMode();

	/** What the menu opens and shows (DA_MainMenu). Required. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu")
	TObjectPtr<UDTMainMenuConfig> Config;
};

/** Shows the main menu with the mouse free, and plays its ambience. */
UCLASS()
class DARKTOUCH_API ADTMainMenuPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ADTMainMenuPlayerController();

	UFUNCTION(BlueprintPure, Category = "Dark Touch|Main Menu")
	UDTMainMenuWidget* GetMainMenu() const { return MainMenu; }

	/** Debug: sets the saved player level (1 to MaxPlayerLevel of DA_MainMenu), e.g. "DTSetPlayerLevel 9", and shows it
	 *  on the menu and the Builds screen. Variants and slots unlock with it; the "NEW" badges appear. */
	UFUNCTION(Exec)
	void DTSetPlayerLevel(int32 Level = 15);

	/** Debug: back to level 1 with no variant equipped (the save is rewritten). */
	UFUNCTION(Exec)
	void DTResetProgress();

	/** Z-order of the menu in the viewport. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Main Menu")
	int32 MenuZOrder = 10;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UDTMainMenuWidget> MainMenu;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> AmbienceAudio;
};
