#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "EffectWarmUpSubsystem.h"
#include "DTPlayerController.generated.h"

class IInputProcessor;
class UDTPauseMenuWidget;
class UDTArmyPanelWidget;
class UDTArmyScreenWidget;
class UInputAction;
struct FKeyEvent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDTCursorModeChangedSignature, bool, bCursorActive);

/**
 * Mouse modes and the Dark Touch debug commands. By default the mouse is captured and turns the camera; in cursor mode
 * it is free for the UI and the camera does not move. Input mappings are built by the player character from its config.
 */
UCLASS()
class DARKTOUCH_API ADTPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ADTPlayerController();

	/** Key bound to an input action for the button label, and whether it needs Shift. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch|Input")
	bool GetActionKeyBinding(const UInputAction* Action, FKey& OutKey, bool& bOutWithShift) const;

	/** True: the cursor shows and the mouse no longer turns the camera. */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Input")
	void SetCursorModeActive(bool bActive);

	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Input")
	void ToggleCursorMode();

	UFUNCTION(BlueprintPure, Category = "Dark Touch|Input")
	bool IsCursorModeActive() const { return bCursorMode; }

	UPROPERTY(BlueprintAssignable, Category = "Dark Touch|Events")
	FDTCursorModeChangedSignature OnCursorModeChanged;

	/** The pause menu to create. None = the game does not create one. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Pause")
	TSubclassOf<UDTPauseMenuWidget> PauseMenuClass;

	/** Z-order of the pause menu in the viewport (above the HUD). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Pause")
	int32 PauseMenuZOrder = 100;

	/** Opens or closes the pause menu. It is read before the editor, so in Play it no longer stops the session. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Pause")
	FKey PauseKey = EKeys::Escape;

	/** At the first game started on this machine, the pause menu opens by itself on its controls page (the controls
	 *  card); its Play button starts the game. Shown once, remembered in the player's settings. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Pause")
	bool bShowControlsOnFirstPlay = true;

	/** Pauses and shows the controls card (the controls page with a Play button), and remembers it was seen. */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Pause")
	void OpenControlsCard();

	/** At each level start, compiles every effect the player and the level's actors can show (hidden copies), so each
	 *  one is drawn the first time it plays in a packaged game. The controls card's Play button waits for it. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Effects")
	bool bWarmUpEffects = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Effects")
	FEffectWarmUpSettings EffectWarmUp;

	/** More starting points for the warm-up search (the player's config, its class and the level's actor classes are
	 *  always searched). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Effects")
	TArray<TSoftObjectPtr<UObject>> ExtraWarmUpRoots;

	/** Content folders whose every asset (cooked in the build) is warmed up too: effects spawned by code paths the
	 *  reference search cannot see. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Effects")
	TArray<FName> WarmUpFolders = { TEXT("/Game/DarkTouch/VFX") };

	/** Starts the effect warm-up with the player, its config, the level's actor classes and ExtraWarmUpRoots. */
	void StartEffectWarmUp();

	/** True while the effect warm-up runs. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch|Effects")
	bool IsWarmingUpEffects() const;

	/** Freezes the game and shows the menu. */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Pause")
	void OpenPauseMenu();

	/** Resumes the game, with the mouse mode it had before. */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Pause")
	void ClosePauseMenu();

	UFUNCTION(BlueprintPure, Category = "Dark Touch|Pause")
	bool IsPauseMenuOpen() const { return bPauseMenuOpen; }

	UDTPauseMenuWidget* GetPauseMenu() const { return PauseMenu; }

	/** The army panel on Tab (W2-UI-06, proposal C): a narrow panel on the left; the game keeps running. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Army")
	TSubclassOf<UDTArmyPanelWidget> ArmyPanelClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Army")
	int32 ArmyPanelZOrder = 10;

	/** Shows the army panel, or hides it. */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Army")
	void ToggleArmyPanel();

	UFUNCTION(BlueprintPure, Category = "Dark Touch|Army")
	bool IsArmyPanelOpen() const;

	UDTArmyPanelWidget* GetArmyPanel() const { return ArmyPanel; }

	/** The army screen on T (W2-UI-06, proposal B): full screen, cards, details; more categories come later. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Army")
	TSubclassOf<UDTArmyScreenWidget> ArmyScreenClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Army")
	int32 ArmyScreenZOrder = 50;

	/** The game pauses while the army screen is open. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Army")
	bool bPauseWithArmyScreen = true;

	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Army")
	void OpenArmyScreen();

	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Army")
	void CloseArmyScreen();

	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Army")
	void ToggleArmyScreen();

	UFUNCTION(BlueprintPure, Category = "Dark Touch|Army")
	bool IsArmyScreenOpen() const { return bArmyScreenOpen; }

	UDTArmyScreenWidget* GetArmyScreen() const { return ArmyScreen; }

	/** The key bound to the army screen (T by default): it also closes the screen while the screen has the keyboard. */
	bool IsArmyScreenKey(const FKey& Key) const;

	/** The pause key does one step: closes the settings page, closes the menu, or opens the menu. */
	void HandlePauseKey();

	/** Called for each key before anything else sees it. True = the key was used. */
	bool ProcessKeyBeforeEditor(const FKeyEvent& KeyEvent);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Sets the input mode and the cursor for the current state (menu, cursor mode or camera). */
	void ApplyMouseMode();

	/** First frame of the level (the pawn is possessed): starts the effect warm-up and, the first time, the controls card. */
	void HandleFirstFrame();

	UPROPERTY(Transient)
	TObjectPtr<UDTPauseMenuWidget> PauseMenu;

	UPROPERTY(Transient)
	TObjectPtr<UDTArmyPanelWidget> ArmyPanel;

	UPROPERTY(Transient)
	TObjectPtr<UDTArmyScreenWidget> ArmyScreen;

	bool bArmyScreenOpen = false;

	TSharedPtr<IInputProcessor> KeyProcessor;
	bool bCursorMode = false;
	bool bPauseMenuOpen = false;
};
