#include "DTMainMenuGameMode.h"
#include "DTGameUserSettings.h"
#include "DTMainMenuConfig.h"
#include "DTMainMenuWidget.h"
#include "DTBuildsWidget.h"
#include "DTProgressSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTMainMenuMode, Log, All);

ADTMainMenuGameMode::ADTMainMenuGameMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = ADTMainMenuPlayerController::StaticClass();
}

ADTMainMenuPlayerController::ADTMainMenuPlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
}

void ADTMainMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController())
	{
		return;
	}
	if (const UDTGameUserSettings* Settings = UDTGameUserSettings::Get())
	{
		Settings->ApplyMasterVolume(GetWorld());
	}

	const ADTMainMenuGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ADTMainMenuGameMode>() : nullptr;
	UDTMainMenuConfig* Config = Mode ? Mode->Config.Get() : nullptr;
	if (!Config)
	{
		UE_LOG(LogDTMainMenuMode, Error, TEXT("The main menu has no config: set DA_MainMenu on BP_DTMainMenuGameMode."));
	}
	const TSubclassOf<UDTMainMenuWidget> MenuClass = Config && Config->MenuClass ? Config->MenuClass : TSubclassOf<UDTMainMenuWidget>(UDTMainMenuWidget::StaticClass());
	MainMenu = CreateWidget<UDTMainMenuWidget>(this, MenuClass);
	if (!MainMenu)
	{
		UE_LOG(LogDTMainMenuMode, Error, TEXT("Could not create the main menu widget."));
		return;
	}
	MainMenu->SetConfig(Config);
	MainMenu->AddToViewport(MenuZOrder);

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(MainMenu->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	SetShowMouseCursor(true);

	if (Config && Config->DebugPlayerLevelAtStart > 0)
	{
		DTSetPlayerLevel(Config->DebugPlayerLevelAtStart);
	}
	if (Config && Config->bDebugOpenBuildsAtStart)
	{
		MainMenu->Activate(EDTMainMenuEntry::Builds);
	}

	if (Config && Config->Ambience)
	{
		AmbienceAudio = UGameplayStatics::SpawnSound2D(this, Config->Ambience);
	}
}

void ADTMainMenuPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AmbienceAudio)
	{
		AmbienceAudio->Stop();
		AmbienceAudio = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void ADTMainMenuPlayerController::DTSetPlayerLevel(int32 Level)
{
	UDTProgressSubsystem* Progress = UDTProgressSubsystem::Get(this);
	if (!Progress)
	{
		UE_LOG(LogDTMainMenuMode, Error, TEXT("DTSetPlayerLevel: no progress subsystem."));
		return;
	}
	const ADTMainMenuGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ADTMainMenuGameMode>() : nullptr;
	const int32 MaxLevel = Mode && Mode->Config ? Mode->Config->MaxPlayerLevel : Level;
	Progress->SetPlayerLevel(FMath::Clamp(Level, 1, FMath::Max(1, MaxLevel)));
	UE_LOG(LogDTMainMenuMode, Log, TEXT("DTSetPlayerLevel: player level %d"), Progress->GetPlayerLevel());
	if (MainMenu)
	{
		MainMenu->RefreshLevel();
		if (UDTBuildsWidget* Builds = MainMenu->GetOpenBuilds())
		{
			Builds->SetConfig(Mode ? Mode->Config.Get() : nullptr);
		}
	}
}

void ADTMainMenuPlayerController::DTResetProgress()
{
	if (UDTProgressSubsystem* Progress = UDTProgressSubsystem::Get(this))
	{
		Progress->ResetProgress();
		Progress->Save();
		UE_LOG(LogDTMainMenuMode, Log, TEXT("DTResetProgress: level 1, no variant."));
		DTSetPlayerLevel(1);
	}
}
