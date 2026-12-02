#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "DTGameUserSettings.h"
#include "DTPlayerController.h"
#include "DTPauseMenuWidget.h"
#include "Blueprint/UserWidget.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

namespace DTPauseMenuTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** A game world with a game mode (pausing needs one). */
	struct FTestWorld
	{
		UGameInstance* GameInstance = nullptr;
		UWorld* World = nullptr;

		FTestWorld()
		{
			if (!GEngine)
			{
				return;
			}
			GameInstance = NewObject<UGameInstance>(GEngine);
			GameInstance->AddToRoot();
			GameInstance->InitializeStandalone();
			World = GameInstance->GetWorld();
			if (World)
			{
				const FURL URL;
				World->SetGameMode(URL);
				World->InitializeActorsForPlay(URL);
				World->BeginPlay();
			}
		}

		~FTestWorld()
		{
			if (World)
			{
				World->EndPlay(EEndPlayReason::Quit);
			}
			if (GameInstance)
			{
				GameInstance->Shutdown();
			}
			if (World && GEngine)
			{
				GEngine->DestroyWorldContext(World);
				World->DestroyWorld(false);
			}
			if (GameInstance)
			{
				GameInstance->RemoveFromRoot();
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTSettingsTest, "DarkTouch.PauseMenu.SensitivityScalesTheCamera", DTPauseMenuTests::Flags)
bool FDTSettingsTest::RunTest(const FString& Parameters)
{
	UDTGameUserSettings* Settings = UDTGameUserSettings::Get();
	if (!TestNotNull(TEXT("The engine uses the Dark Touch settings class"), Settings))
	{
		return false;
	}
	const float OldSensitivity = Settings->GetMouseSensitivity();
	const float OldVolume = Settings->GetMasterVolume();

	Settings->SetMouseSensitivity(2.f);
	TestEqual(TEXT("Look input x2"), UDTGameUserSettings::ScaleLookInput(FVector2D(3.0, -1.0)), FVector2D(6.0, -2.0));
	Settings->SetMouseSensitivity(-1.f);
	TestEqual(TEXT("Never negative"), Settings->GetMouseSensitivity(), 0.f);

	Settings->SetMasterVolume(1.5f);
	TestEqual(TEXT("Volume stops at 100 %"), Settings->GetMasterVolume(), 1.f);
	Settings->SetMasterVolume(-0.5f);
	TestEqual(TEXT("Volume stops at 0"), Settings->GetMasterVolume(), 0.f);

	Settings->SetMouseSensitivity(OldSensitivity);
	Settings->SetMasterVolume(OldVolume);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTPauseTest, "DarkTouch.PauseMenu.PausesAndKeepsTheMouseMode", DTPauseMenuTests::Flags)
bool FDTPauseTest::RunTest(const FString& Parameters)
{
	DTPauseMenuTests::FTestWorld Test;
	if (!TestNotNull(TEXT("World"), Test.World))
	{
		return false;
	}
	ADTPlayerController* Controller = Test.World->SpawnActor<ADTPlayerController>();
	if (!TestNotNull(TEXT("Controller"), Controller))
	{
		return false;
	}
	Controller->PauseMenuClass = nullptr; // No viewport in a test: only the rules, not the page.

	Controller->HandlePauseKey();
	TestTrue(TEXT("First press opens"), Controller->IsPauseMenuOpen());
	TestTrue(TEXT("The game is frozen"), Controller->IsPaused());
	TestTrue(TEXT("The cursor shows"), Controller->ShouldShowMouseCursor());

	Controller->HandlePauseKey();
	TestFalse(TEXT("Second press closes"), Controller->IsPauseMenuOpen());
	TestFalse(TEXT("The game runs again"), Controller->IsPaused());
	TestFalse(TEXT("The camera has the mouse again"), Controller->ShouldShowMouseCursor());

	Controller->SetCursorModeActive(true);
	Controller->OpenPauseMenu();
	Controller->ClosePauseMenu();
	TestTrue(TEXT("Cursor mode survives the menu"), Controller->IsCursorModeActive() && Controller->ShouldShowMouseCursor());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTPauseDebugPageTest, "DarkTouch.PauseMenu.DebugPageOpensAndGoesBack", DTPauseMenuTests::Flags)
bool FDTPauseDebugPageTest::RunTest(const FString& Parameters)
{
	DTPauseMenuTests::FTestWorld Test;
	UDTPauseMenuWidget* Menu = Test.World ? CreateWidget<UDTPauseMenuWidget>(Test.World, UDTPauseMenuWidget::StaticClass()) : nullptr;
	if (!TestNotNull(TEXT("Menu"), Menu))
	{
		return false;
	}
	Menu->ShowMainPage();
	Menu->ShowDebugPage();
	TestTrue(TEXT("The Debug page shows"), Menu->IsDebugPageShown());
	TestTrue(TEXT("Back leaves it"), Menu->GoBack());
	TestFalse(TEXT("On the main page"), Menu->IsDebugPageShown() || Menu->IsSettingsPageShown());
	TestFalse(TEXT("Back on the main page does nothing"), Menu->GoBack());

	// The rank of the summoned soldier cycles through the four ranks.
	Menu->DebugRank = EDTRank::Shadow;
	for (const EDTRank Expected : { EDTRank::Asset, EDTRank::Ace, EDTRank::General, EDTRank::Shadow })
	{
		Menu->DebugCycleRank();
		TestTrue(TEXT("Next rank"), Menu->DebugRank == Expected);
	}

	// Without the debug page (a players' build) it does not open.
	Menu->bShowDebugPage = false;
	Menu->ShowDebugPage();
	TestFalse(TEXT("Hidden: never shown"), Menu->IsDebugPageShown());
	return true;
}

#endif
