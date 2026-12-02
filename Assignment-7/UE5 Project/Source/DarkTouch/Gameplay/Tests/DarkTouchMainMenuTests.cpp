#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "DTMainMenuConfig.h"
#include "DTMainMenuWidget.h"
#include "DTMenuHero.h"
#include "DTPauseMenuWidget.h"
#include "DTPlayerCharacter.h"
#include "Blueprint/UserWidget.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "NiagaraComponent.h"

namespace DTMainMenuTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** A game world to create the menu in. */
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTMainMenuEntriesTest, "DarkTouch.MainMenu.SevenEntriesInTheConceptOrder", DTMainMenuTests::Flags)
bool FDTMainMenuEntriesTest::RunTest(const FString& Parameters)
{
	DTMainMenuTests::FTestWorld Test;
	UDTMainMenuWidget* Menu = Test.World ? CreateWidget<UDTMainMenuWidget>(Test.World, UDTMainMenuWidget::StaticClass()) : nullptr;
	if (!TestNotNull(TEXT("Menu"), Menu))
	{
		return false;
	}
	const EDTMainMenuEntry Expected[] = {
		EDTMainMenuEntry::BeginRun, EDTMainMenuEntry::Builds, EDTMainMenuEntry::Collection, EDTMainMenuEntry::Talismans,
		EDTMainMenuEntry::Difficulty, EDTMainMenuEntry::Settings, EDTMainMenuEntry::Quit };
	TestEqual(TEXT("7 entries"), Menu->GetEntryCount(), 7);
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Expected); ++Index)
	{
		TestTrue(*FString::Printf(TEXT("Entry %d in the concept order"), Index), Menu->GetEntryAt(Index) == Expected[Index]);
	}
	TestTrue(TEXT("Begin Run is selected first"), Menu->GetSelectedEntry() == EDTMainMenuEntry::BeginRun);
	TestTrue(TEXT("Begin Run works"), UDTMainMenuWidget::IsEntryReady(EDTMainMenuEntry::BeginRun));
	TestTrue(TEXT("Settings works"), UDTMainMenuWidget::IsEntryReady(EDTMainMenuEntry::Settings));
	TestTrue(TEXT("Quit works"), UDTMainMenuWidget::IsEntryReady(EDTMainMenuEntry::Quit));
	TestTrue(TEXT("Builds works"), UDTMainMenuWidget::IsEntryReady(EDTMainMenuEntry::Builds));
	TestFalse(TEXT("Collection is not built yet"), UDTMainMenuWidget::IsEntryReady(EDTMainMenuEntry::Collection));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTMainMenuSelectionTest, "DarkTouch.MainMenu.ArrowsWrapAroundTheMenu", DTMainMenuTests::Flags)
bool FDTMainMenuSelectionTest::RunTest(const FString& Parameters)
{
	DTMainMenuTests::FTestWorld Test;
	UDTMainMenuWidget* Menu = Test.World ? CreateWidget<UDTMainMenuWidget>(Test.World, UDTMainMenuWidget::StaticClass()) : nullptr;
	if (!TestNotNull(TEXT("Menu"), Menu))
	{
		return false;
	}
	Menu->MoveSelection(-1);
	TestTrue(TEXT("Up from the top: Quit"), Menu->GetSelectedEntry() == EDTMainMenuEntry::Quit);
	Menu->MoveSelection(1);
	TestTrue(TEXT("Down from the bottom: Begin Run"), Menu->GetSelectedEntry() == EDTMainMenuEntry::BeginRun);
	Menu->MoveSelection(2);
	TestTrue(TEXT("Two down: Collection"), Menu->GetSelectedEntry() == EDTMainMenuEntry::Collection);
	Menu->SelectIndex(99);
	TestEqual(TEXT("Selecting past the end stops on the last entry"), Menu->GetSelectedIndex(), 6);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTMainMenuChoicesTest, "DarkTouch.MainMenu.ChoicesDoWhatTheySay", DTMainMenuTests::Flags)
bool FDTMainMenuChoicesTest::RunTest(const FString& Parameters)
{
	DTMainMenuTests::FTestWorld Test;
	UDTMainMenuWidget* Menu = Test.World ? CreateWidget<UDTMainMenuWidget>(Test.World, UDTMainMenuWidget::StaticClass()) : nullptr;
	if (!TestNotNull(TEXT("Menu"), Menu))
	{
		return false;
	}
	// A screen not built yet says so.
	Menu->Activate(EDTMainMenuEntry::Collection);
	TestTrue(TEXT("Collection: the status line names it"), Menu->GetStatus().ToString().Contains(TEXT("COLLECTION")));

	// Begin Run without a run level does not travel, and says why.
	AddExpectedError(TEXT("no RunLevel"), EAutomationExpectedErrorFlags::Contains, 1);
	Menu->Activate(EDTMainMenuEntry::BeginRun);
	TestFalse(TEXT("No run level: no travel"), Menu->HasRequestedRun());
	TestTrue(TEXT("No run level: the status says it"), Menu->GetStatus().EqualTo(Menu->NoRunLevelText));

	// Settings opens the settings page alone; Back closes it.
	Menu->Activate(EDTMainMenuEntry::Settings);
	UDTPauseMenuWidget* Settings = Menu->GetOpenSettings();
	if (TestNotNull(TEXT("Settings page"), Settings))
	{
		TestTrue(TEXT("Settings alone"), Settings->IsSettingsOnly());
		TestTrue(TEXT("On its settings page"), Settings->IsSettingsPageShown());
		TestTrue(TEXT("Escape closes it"), Menu->CloseSettings());
		TestNull(TEXT("Closed"), Menu->GetOpenSettings());
	}
	TestFalse(TEXT("Nothing left to close"), Menu->CloseSettings());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTMainMenuViewTest, "DarkTouch.MainMenu.ViewSwitchesBetween2DAnd3D", DTMainMenuTests::Flags)
bool FDTMainMenuViewTest::RunTest(const FString& Parameters)
{
	DTMainMenuTests::FTestWorld Test;
	UDTMainMenuWidget* Menu = Test.World ? CreateWidget<UDTMainMenuWidget>(Test.World, UDTMainMenuWidget::StaticClass()) : nullptr;
	if (!TestNotNull(TEXT("Menu"), Menu))
	{
		return false;
	}
	Menu->Set2DView(false, /*bRemember*/ false);
	TestFalse(TEXT("3D"), Menu->Is2DView());
	Menu->Set2DView(true, /*bRemember*/ false);
	TestTrue(TEXT("2D"), Menu->Is2DView());
	Menu->Set2DView(false, /*bRemember*/ false);
	TestFalse(TEXT("Back to 3D"), Menu->Is2DView());

	// With the real config: the painted concept covers the screen in 2D only.
	UDTMainMenuConfig* Config = LoadObject<UDTMainMenuConfig>(nullptr, TEXT("/Game/DarkTouch/Data/DA_MainMenu.DA_MainMenu"));
	if (TestNotNull(TEXT("DA_MainMenu"), Config))
	{
		TestNotNull(TEXT("It has the 2D backdrop"), Config->Backdrop2D.Get());
		TestFalse(TEXT("It opens a run level"), Config->RunLevel.IsNull());
		Menu->SetConfig(Config);
		if (Config->TitleFont)
		{
			TestTrue(TEXT("The logo uses the config's font (Cinzel)"), Menu->GetLogoFont().CompositeFont.IsValid());
		}
		TestNotNull(TEXT("DA_MainMenu has the title font"), Config->TitleFont.Get());
		TestNotNull(TEXT("DA_MainMenu has the text font"), Config->TextFont.Get());
		TestFalse(TEXT("3D: no backdrop"), Menu->IsBackdropShown());
		Menu->Set2DView(true, /*bRemember*/ false);
		TestTrue(TEXT("2D: the backdrop shows"), Menu->IsBackdropShown());
		Menu->Set2DView(false, /*bRemember*/ false);
		TestFalse(TEXT("3D again: hidden"), Menu->IsBackdropShown());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTMenuHeroTest, "DarkTouch.MainMenu.HeroWearsThePlayersLook", DTMainMenuTests::Flags)
bool FDTMenuHeroTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, TEXT("/Game/DarkTouch/Blueprints/BP_DTPlayerCharacter.BP_DTPlayerCharacter_C"));
	if (!TestNotNull(TEXT("BP_DTPlayerCharacter"), PlayerClass))
	{
		return false;
	}
	const ADTPlayerCharacter* Player = PlayerClass->GetDefaultObject<ADTPlayerCharacter>();
	DTMainMenuTests::FTestWorld Test;
	ADTMenuHero* Hero = Test.World ? Test.World->SpawnActorDeferred<ADTMenuHero>(ADTMenuHero::StaticClass(), FTransform::Identity) : nullptr;
	if (!TestNotNull(TEXT("Menu hero"), Hero))
	{
		return false;
	}
	Hero->HeroClass = PlayerClass;
	Hero->FinishSpawning(FTransform::Identity);
	TestTrue(TEXT("The hero has the player's body"), Hero->HasHeroLook() && Hero->GetBodyMesh()->GetSkeletalMeshAsset() == Player->BodyMesh);
	if (Player->VisualBodyMesh && Player->VisualRetargeter)
	{
		TestTrue(TEXT("It shows the player's visual mesh"), Hero->GetVisualMesh()->GetSkeletalMeshAsset() == Player->VisualBodyMesh);
	}
	if (Player->ArmAuraSystem)
	{
		TestTrue(TEXT("Its arm has the player's aura"), Hero->GetArmAura()->GetAsset() == Player->ArmAuraSystem);
	}
	Hero->Destroy();
	return true;
}

#endif
