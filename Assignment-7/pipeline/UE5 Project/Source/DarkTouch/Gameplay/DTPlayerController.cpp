#include "DTPlayerController.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "DTCheatManager.h"
#include "DTGameUserSettings.h"
#include "DTArmyPanelWidget.h"
#include "DTArmyScreenWidget.h"
#include "DTPlayerConfig.h"
#include "DTPauseMenuWidget.h"
#include "DTPlayerCharacter.h"
#include "Engine/Console.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "TimerManager.h"
#include "EngineUtils.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/SViewport.h"

namespace DTPlayerControllerLocal
{
	/** Sees every key first, ahead of the editor's own shortcuts (in Play, Escape would stop the session). */
	class FKeyProcessor : public IInputProcessor
	{
	public:
		explicit FKeyProcessor(ADTPlayerController* InOwner) : Owner(InOwner) {}

		virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override {}

		virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override
		{
			ADTPlayerController* Controller = Owner.Get();
			return Controller && Controller->ProcessKeyBeforeEditor(InKeyEvent);
		}

		virtual const TCHAR* GetDebugName() const override { return TEXT("DTPlayerControllerKeys"); }

	private:
		TWeakObjectPtr<ADTPlayerController> Owner;
	};
}

ADTPlayerController::ADTPlayerController()
{
	CheatClass = UDTCheatManager::StaticClass();
	PauseMenuClass = UDTPauseMenuWidget::StaticClass();
	ArmyPanelClass = UDTArmyPanelWidget::StaticClass();
	ArmyScreenClass = UDTArmyScreenWidget::StaticClass();
	// The plane that carries the materials the warm-up finds on their own (a hard reference, so it is cooked).
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	EffectWarmUp.SurfaceMesh = Plane.Object;
}

void ADTPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (IsLocalController())
	{
		ApplyMouseMode();
		if (const UDTGameUserSettings* Settings = UDTGameUserSettings::Get())
		{
			Settings->ApplyMasterVolume(GetWorld());
		}
		if (FSlateApplication::IsInitialized())
		{
			KeyProcessor = MakeShared<DTPlayerControllerLocal::FKeyProcessor>(this);
			FSlateApplication::Get().RegisterInputPreProcessor(KeyProcessor);
		}
		// Next tick: the pawn (its config: the spells the warm-up searches, the keys the card reads) is possessed by then.
		GetWorldTimerManager().SetTimerForNextTick(this, &ADTPlayerController::HandleFirstFrame);
	}
}

void ADTPlayerController::HandleFirstFrame()
{
	if (bWarmUpEffects)
	{
		StartEffectWarmUp();
	}
	const UDTGameUserSettings* Settings = UDTGameUserSettings::Get();
	if (bShowControlsOnFirstPlay && PauseMenuClass && Settings && !Settings->GetControlsCardSeen())
	{
		OpenControlsCard();
	}
}

void ADTPlayerController::StartEffectWarmUp()
{
	UWorld* World = GetWorld();
	UEffectWarmUpSubsystem* WarmUp = World ? World->GetSubsystem<UEffectWarmUpSubsystem>() : nullptr;
	if (!WarmUp)
	{
		return;
	}
	TArray<UObject*> Roots;
	if (const ADTPlayerCharacter* Hero = Cast<ADTPlayerCharacter>(GetPawn()))
	{
		Roots.Add(Hero->PlayerConfig);
		Roots.Add(Hero->GetClass());
	}
	// The classes of the level's actors (enemies, dummies, rooms): what they spawn when they hit, die or rise.
	TSet<UClass*> Classes;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		if (IsValid(*It))
		{
			Classes.Add(It->GetClass());
		}
	}
	for (UClass* Class : Classes)
	{
		Roots.Add(Class);
	}
	for (const TSoftObjectPtr<UObject>& Extra : ExtraWarmUpRoots)
	{
		Roots.Add(Extra.LoadSynchronous());
	}
	const IAssetRegistry& Registry = IAssetRegistry::GetChecked();
	for (const FName Folder : WarmUpFolders)
	{
		TArray<FAssetData> Found;
		Registry.GetAssetsByPath(Folder, Found, /*bRecursive*/ true);
		for (const FAssetData& Asset : Found)
		{
			Roots.Add(Asset.GetAsset());
		}
	}
	WarmUp->Start(Roots, EffectWarmUp);
}

bool ADTPlayerController::IsWarmingUpEffects() const
{
	const UWorld* World = GetWorld();
	const UEffectWarmUpSubsystem* WarmUp = World ? World->GetSubsystem<UEffectWarmUpSubsystem>() : nullptr;
	return WarmUp && WarmUp->IsWarmingUp();
}

void ADTPlayerController::OpenControlsCard()
{
	OpenPauseMenu();
	if (PauseMenu)
	{
		PauseMenu->ShowControlsPage(/*bFirstRunCard*/ true);
	}
	if (UDTGameUserSettings* Settings = UDTGameUserSettings::Get())
	{
		Settings->SetControlsCardSeen(true);
		Settings->SaveSettings();
	}
}

void ADTPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (KeyProcessor.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(KeyProcessor);
	}
	KeyProcessor.Reset();
	Super::EndPlay(EndPlayReason);
}

void ADTPlayerController::ApplyMouseMode()
{
	SetShowMouseCursor(bPauseMenuOpen || bArmyScreenOpen || bCursorMode);
	if (!IsLocalController())
	{
		return;
	}
	if (bArmyScreenOpen && !bPauseMenuOpen)
	{
		// The army screen has the keyboard (T and Escape close it) and the mouse (cards).
		FInputModeUIOnly Mode;
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		if (ArmyScreen)
		{
			Mode.SetWidgetToFocus(ArmyScreen->TakeWidget());
		}
		SetInputMode(Mode);
	}
	else if (bPauseMenuOpen)
	{
		FInputModeUIOnly Mode;
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		if (PauseMenu)
		{
			Mode.SetWidgetToFocus(PauseMenu->TakeWidget());
		}
		SetInputMode(Mode);
	}
	else if (bCursorMode)
	{
		// Keys and clicks outside the UI still reach the game (right click must be able to leave this mode).
		FInputModeGameAndUI Mode;
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		Mode.SetHideCursorDuringCapture(false);
		SetInputMode(Mode);
	}
	else
	{
		// By default the mouse controls the camera (TPS style, no button to hold).
		SetInputMode(FInputModeGameOnly());
	}
}

void ADTPlayerController::SetCursorModeActive(bool bActive)
{
	if (bCursorMode == bActive)
	{
		return;
	}
	bCursorMode = bActive;
	SetIgnoreLookInput(bActive);
	ApplyMouseMode();
	OnCursorModeChanged.Broadcast(bActive);
}

void ADTPlayerController::ToggleCursorMode()
{
	SetCursorModeActive(!bCursorMode);
}

void ADTPlayerController::OpenPauseMenu()
{
	if (bPauseMenuOpen)
	{
		return;
	}
	if (UWidgetBlueprintLibrary::IsDragDropping())
	{
		UWidgetBlueprintLibrary::CancelDragDrop();
	}
	if (!PauseMenu && PauseMenuClass)
	{
		PauseMenu = CreateWidget<UDTPauseMenuWidget>(this, PauseMenuClass);
	}
	if (PauseMenu)
	{
		PauseMenu->AddToViewport(PauseMenuZOrder);
	}
	bPauseMenuOpen = true;
	// The keys held now would never see their release while the menu has the keyboard.
	FlushPressedKeys();
	SetPause(true);
	ApplyMouseMode();
}

void ADTPlayerController::ClosePauseMenu()
{
	if (!bPauseMenuOpen)
	{
		return;
	}
	if (PauseMenu)
	{
		PauseMenu->GoBack();
		PauseMenu->RemoveFromParent();
	}
	bPauseMenuOpen = false;
	SetPause(false);
	ApplyMouseMode();
}

void ADTPlayerController::HandlePauseKey()
{
	// Escape first closes the army screen.
	if (bArmyScreenOpen && !bPauseMenuOpen)
	{
		CloseArmyScreen();
		return;
	}
	if (!bPauseMenuOpen)
	{
		OpenPauseMenu();
	}
	else if (PauseMenu && PauseMenu->IsFirstRunCard() && !PauseMenu->CanLeaveFirstRunCard())
	{
		// The first-run card waits for the effects to compile: Escape does nothing until Play unlocks.
	}
	else if (!PauseMenu || !PauseMenu->GoBack())
	{
		ClosePauseMenu();
	}
}

bool ADTPlayerController::ProcessKeyBeforeEditor(const FKeyEvent& KeyEvent)
{
	if (KeyEvent.GetKey() != PauseKey || KeyEvent.IsRepeat() || KeyEvent.GetModifierKeys().AreModifersDown(EModifierKey::Shift | EModifierKey::Control | EModifierKey::Alt))
	{
		return false;
	}
	const UWorld* World = GetWorld();
	const UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
	const TSharedPtr<SViewport> ViewportWidget = Viewport ? Viewport->GetGameViewportWidget() : nullptr;
	// Only when the game has the keyboard: Escape keeps its meaning in the editor panels and in the console.
	if (!ViewportWidget.IsValid() || !ViewportWidget->HasAnyUserFocusOrFocusedDescendants() || (Viewport->ViewportConsole && Viewport->ViewportConsole->ConsoleActive()))
	{
		return false;
	}
	HandlePauseKey();
	return true;
}

bool ADTPlayerController::GetActionKeyBinding(const UInputAction* Action, FKey& OutKey, bool& bOutWithShift) const
{
	OutKey = EKeys::Invalid;
	bOutWithShift = false;
	const ADTPlayerCharacter* PlayerCharacter = Cast<ADTPlayerCharacter>(GetPawn());
	return PlayerCharacter ? PlayerCharacter->GetActionKeyBinding(Action, OutKey, bOutWithShift) : false;
}

void ADTPlayerController::ToggleArmyPanel()
{
	if (!ArmyPanel && ArmyPanelClass && IsLocalController())
	{
		ArmyPanel = CreateWidget<UDTArmyPanelWidget>(this, ArmyPanelClass);
		if (ArmyPanel)
		{
			ArmyPanel->AddToViewport(ArmyPanelZOrder);
			ArmyPanel->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	if (!ArmyPanel)
	{
		return;
	}
	const bool bOpen = !IsArmyPanelOpen();
	if (bOpen)
	{
		// The game keeps running (proposal C); the panel only takes the clicks that land on it.
		ArmyPanel->SetCommander(GetPawn());
		ArmyPanel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
	else
	{
		ArmyPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
}

bool ADTPlayerController::IsArmyPanelOpen() const
{
	return ArmyPanel && ArmyPanel->GetVisibility() != ESlateVisibility::Collapsed && ArmyPanel->GetVisibility() != ESlateVisibility::Hidden;
}

void ADTPlayerController::OpenArmyScreen()
{
	if (bArmyScreenOpen || bPauseMenuOpen || !IsLocalController())
	{
		return;
	}
	if (!ArmyScreen && ArmyScreenClass)
	{
		ArmyScreen = CreateWidget<UDTArmyScreenWidget>(this, ArmyScreenClass);
	}
	if (!ArmyScreen)
	{
		return;
	}
	ArmyScreen->AddToViewport(ArmyScreenZOrder);
	ArmyScreen->SetCommander(GetPawn());
	bArmyScreenOpen = true;
	// The keys held now would never see their release while the screen has the keyboard.
	FlushPressedKeys();
	if (bPauseWithArmyScreen)
	{
		SetPause(true);
	}
	ApplyMouseMode();
}

void ADTPlayerController::CloseArmyScreen()
{
	if (!bArmyScreenOpen)
	{
		return;
	}
	if (ArmyScreen)
	{
		ArmyScreen->RemoveFromParent();
	}
	bArmyScreenOpen = false;
	if (bPauseWithArmyScreen && !bPauseMenuOpen)
	{
		SetPause(false);
	}
	ApplyMouseMode();
}

void ADTPlayerController::ToggleArmyScreen()
{
	if (bArmyScreenOpen)
	{
		CloseArmyScreen();
	}
	else
	{
		OpenArmyScreen();
	}
}

bool ADTPlayerController::IsArmyScreenKey(const FKey& Key) const
{
	if (Key == PauseKey)
	{
		return true;
	}
	const ADTPlayerCharacter* PlayerCharacter = Cast<ADTPlayerCharacter>(GetPawn());
	const UDTInputConfig* Input = PlayerCharacter && PlayerCharacter->PlayerConfig ? PlayerCharacter->PlayerConfig->Input.Get() : nullptr;
	FKey Bound;
	bool bWithShift = false;
	return Input && Input->ToggleArmyScreenAction && GetActionKeyBinding(Input->ToggleArmyScreenAction, Bound, bWithShift) && Bound == Key;
}
