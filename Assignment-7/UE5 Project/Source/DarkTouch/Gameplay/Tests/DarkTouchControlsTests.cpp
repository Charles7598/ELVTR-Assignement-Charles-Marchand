#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "DTControlsCard.h"
#include "DTGameUserSettings.h"
#include "DTInputConfig.h"
#include "DTPauseMenuWidget.h"
#include "DTPlayerController.h"
#include "EffectWarmUpSubsystem.h"
#include "InputAction.h"
#include "Blueprint/UserWidget.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

namespace DTControlsTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	FDTKeyBinding Bind(UInputAction* Action, const FKey& Key, EDTBindingShape Shape = EDTBindingShape::None, bool bShift = false, bool bCtrl = false)
	{
		FDTKeyBinding Binding;
		Binding.Action = Action;
		Binding.Key = Key;
		Binding.Shape = Shape;
		Binding.bWithShift = bShift;
		Binding.bWithCtrl = bCtrl;
		return Binding;
	}

	/** An input config like the game's: WASD, a 9-key bar and the same 9 keys with Shift, Ctrl + 1/2/3. */
	UDTInputConfig* MakeConfig()
	{
		UDTInputConfig* Input = NewObject<UDTInputConfig>();
		Input->MoveAction = NewObject<UInputAction>(Input);
		// Written out of reading order on purpose: the card sorts them forward, left, back, right.
		Input->Bindings.Add(Bind(Input->MoveAction, EKeys::D));
		Input->Bindings.Add(Bind(Input->MoveAction, EKeys::S, EDTBindingShape::ToNegativeY));
		Input->Bindings.Add(Bind(Input->MoveAction, EKeys::W, EDTBindingShape::ToY));
		Input->Bindings.Add(Bind(Input->MoveAction, EKeys::A, EDTBindingShape::Negate));
		const FKey BarKeys[] = { EKeys::Q, EKeys::E, EKeys::R, EKeys::F, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five };
		for (const bool bShift : { false, true })
		{
			for (const FKey& Key : BarKeys)
			{
				UInputAction* Slot = NewObject<UInputAction>(Input);
				Input->SlotActions.Add(Slot);
				Input->Bindings.Add(Bind(Slot, Key, EDTBindingShape::None, bShift));
			}
		}
		for (const FKey& Key : { EKeys::One, EKeys::Two, EKeys::Three })
		{
			UInputAction* Group = NewObject<UInputAction>(Input);
			Input->SelectGroupActions.Add(Group);
			Input->Bindings.Add(Bind(Group, Key, EDTBindingShape::None, false, /*bCtrl*/ true));
		}
		return Input;
	}

	FString Keys(const UDTInputConfig* Input, EDTControlsSource Source, EDTKeyboardLayoutMode Mode)
	{
		return DTControlsCard::GetKeysText(Input, Source, Mode, EKeys::Escape).ToString();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTControlsLayoutTest, "DarkTouch.Controls.KeysFollowTheKeyboardLayout", DTControlsTests::Flags)
bool FDTControlsLayoutTest::RunTest(const FString& Parameters)
{
	using namespace DTControlsTests;
	const UDTInputConfig* Input = MakeConfig();
	TestEqual(TEXT("QWERTY: WASD, forward-left-back-right"), Keys(Input, EDTControlsSource::Move, EDTKeyboardLayoutMode::ForceQwerty), FString(TEXT("W A S D")));
	TestEqual(TEXT("AZERTY: ZQSD on the same keys"), Keys(Input, EDTControlsSource::Move, EDTKeyboardLayoutMode::ForceAzerty), FString(TEXT("Z Q S D")));
	// The bar: 1-5 shown as a range, the Shift keys as "same"; on AZERTY the top-left letter is A and the digits stay digits.
	TestEqual(TEXT("QWERTY bar"), Keys(Input, EDTControlsSource::Spells, EDTKeyboardLayoutMode::ForceQwerty), FString(TEXT("Q E R F 1-5  ·  Shift + same")));
	TestEqual(TEXT("AZERTY bar"), Keys(Input, EDTControlsSource::Spells, EDTKeyboardLayoutMode::ForceAzerty), FString(TEXT("A E R F 1-5  ·  Shift + same")));
	TestEqual(TEXT("Command groups"), Keys(Input, EDTControlsSource::CommandGroups, EDTKeyboardLayoutMode::ForceAzerty), FString(TEXT("Ctrl + 1 / 2 / 3")));
	TestFalse(TEXT("Pause shows the pause key"), Keys(Input, EDTControlsSource::Pause, EDTKeyboardLayoutMode::ForceQwerty).IsEmpty());
	TestTrue(TEXT("An unbound action shows nothing"), Keys(Input, EDTControlsSource::Jump, EDTKeyboardLayoutMode::ForceQwerty).IsEmpty());

	FDTControlsRow Override(FText::FromString(TEXT("Camera")), EDTControlsSource::Look, FText::FromString(TEXT("Mouse")));
	TestEqual(TEXT("A row's own text wins"), DTControlsCard::GetRowKeys(Override, Input, EDTKeyboardLayoutMode::ForceQwerty, EKeys::Escape).ToString(), FString(TEXT("Mouse")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTControlsRealConfigTest, "DarkTouch.Controls.EveryRowHasKeysInTheGame", DTControlsTests::Flags)
bool FDTControlsRealConfigTest::RunTest(const FString& Parameters)
{
	const UDTInputConfig* Input = LoadObject<UDTInputConfig>(nullptr, TEXT("/Game/DarkTouch/Data/DA_InputConfig.DA_InputConfig"));
	if (!TestNotNull(TEXT("The game's input config"), Input))
	{
		return false;
	}
	const UDTPauseMenuWidget* Menu = GetDefault<UDTPauseMenuWidget>();
	TestTrue(TEXT("The card has rows"), Menu->ControlsRows.Num() > 0);
	for (const EDTKeyboardLayoutMode Mode : { EDTKeyboardLayoutMode::ForceQwerty, EDTKeyboardLayoutMode::ForceAzerty })
	{
		for (const FDTControlsRow& Row : Menu->ControlsRows)
		{
			const FText Keys = DTControlsCard::GetRowKeys(Row, Input, Mode, EKeys::Escape);
			TestFalse(FString::Printf(TEXT("'%s' has keys (%s)"), *Row.Label.ToString(), Mode == EDTKeyboardLayoutMode::ForceQwerty ? TEXT("QWERTY") : TEXT("AZERTY")), Keys.IsEmpty());
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTControlsCardTest, "DarkTouch.Controls.FirstRunCardPausesThenPlays", DTControlsTests::Flags)
bool FDTControlsCardTest::RunTest(const FString& Parameters)
{
	if (!GEngine)
	{
		return false;
	}
	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	GameInstance->AddToRoot();
	GameInstance->InitializeStandalone();
	UWorld* World = GameInstance->GetWorld();
	UDTGameUserSettings* Settings = UDTGameUserSettings::Get();
	const bool bOldSeen = Settings ? Settings->GetControlsCardSeen() : false;
	if (World)
	{
		const FURL URL;
		World->SetGameMode(URL);
		World->InitializeActorsForPlay(URL);
		World->BeginPlay();

		// The page: as the first-run card, its button plays (Back leaves the whole menu); from the menu, Back returns.
		if (UDTPauseMenuWidget* Menu = CreateWidget<UDTPauseMenuWidget>(World, UDTPauseMenuWidget::StaticClass()))
		{
			Menu->ShowControlsPage(/*bFirstRunCard*/ true);
			TestTrue(TEXT("The card shows the controls page"), Menu->IsControlsPageShown());
			TestFalse(TEXT("First-run card: Back closes the menu (the controller does it)"), Menu->GoBack());
			Menu->ShowMainPage();
			Menu->ShowControlsPage(/*bFirstRunCard*/ false);
			TestTrue(TEXT("From the menu: Back returns to the main page"), Menu->GoBack());
			TestFalse(TEXT("On the main page"), Menu->IsControlsPageShown());
			TestEqual(TEXT("One keys text per row"), Menu->GetControlsKeys().Num(), Menu->ControlsRows.Num());
		}
		else
		{
			AddError(TEXT("No pause menu widget"));
		}

		// The controller: the card pauses, is remembered, and Escape (or Play) starts the game.
		if (ADTPlayerController* Controller = World->SpawnActor<ADTPlayerController>())
		{
			Controller->PauseMenuClass = nullptr; // No viewport in a test: only the rules, not the page.
			if (Settings)
			{
				Settings->SetControlsCardSeen(false);
			}
			Controller->OpenControlsCard();
			TestTrue(TEXT("The card freezes the game"), Controller->IsPauseMenuOpen() && Controller->IsPaused());
			TestTrue(TEXT("Seen once: not shown again"), Settings && Settings->GetControlsCardSeen());
			Controller->HandlePauseKey();
			TestFalse(TEXT("Escape starts the game"), Controller->IsPauseMenuOpen() || Controller->IsPaused());

			// The card's Play button reads the controller: locked while the effects compile, free once they are ready.
			UEffectWarmUpSubsystem* WarmUp = World->GetSubsystem<UEffectWarmUpSubsystem>();
			if (TestNotNull(TEXT("Warm-up subsystem"), WarmUp))
			{
				FEffectWarmUpSettings WarmUpSettings;
				WarmUpSettings.MinSeconds = 1.f;
				WarmUp->Start({}, WarmUpSettings);
				TestTrue(TEXT("Effects compiling: Play is locked"), Controller->IsWarmingUpEffects());
				WarmUp->Advance(1.f);
				TestFalse(TEXT("Effects ready: Play unlocks"), Controller->IsWarmingUpEffects());
			}
		}
		else
		{
			AddError(TEXT("No controller"));
		}
		World->EndPlay(EEndPlayReason::Quit);
	}
	if (Settings)
	{
		Settings->SetControlsCardSeen(bOldSeen);
		Settings->SaveSettings();
	}
	GameInstance->Shutdown();
	if (World)
	{
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	}
	GameInstance->RemoveFromRoot();
	return true;
}

#endif
