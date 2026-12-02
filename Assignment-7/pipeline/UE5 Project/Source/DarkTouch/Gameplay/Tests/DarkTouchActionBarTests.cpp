#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ActionBarComponent.h"
#include "ActionBarLayout.h"
#include "DTInputConfig.h"
#include "DTPlayerCharacter.h"
#include "DTPlayerConfig.h"
#include "DTPlayerController.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"

namespace DTActionBarTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
	const TCHAR* PlayerConfigPath = TEXT("/Game/DarkTouch/Data/DA_PlayerConfig.DA_PlayerConfig");
	const TCHAR* PlayerClassPath = TEXT("/Game/DarkTouch/Blueprints/BP_DTPlayerCharacter.BP_DTPlayerCharacter_C");
	constexpr int32 SplintersSlot = 4;
	constexpr int32 DeathboltSlot = 6;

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTCursorBindingTest, "DarkTouch.ActionBar.RightClickTogglesCursor", DTActionBarTests::Flags)
bool FDTCursorBindingTest::RunTest(const FString& Parameters)
{
	const UDTPlayerConfig* Player = LoadObject<UDTPlayerConfig>(nullptr, DTActionBarTests::PlayerConfigPath);
	const UDTInputConfig* Input = Player ? Player->Input.Get() : nullptr;
	if (!TestNotNull(TEXT("Input config"), Input) || !TestNotNull(TEXT("ToggleCursorAction"), Input->ToggleCursorAction.Get()))
	{
		return false;
	}
	const FDTKeyBinding* Binding = Input->Bindings.FindByPredicate([Input](const FDTKeyBinding& Candidate)
	{
		return Candidate.Action == Input->ToggleCursorAction;
	});
	if (TestNotNull(TEXT("A key is bound to it"), Binding))
	{
		TestEqual(TEXT("It is the right mouse button"), Binding->Key, EKeys::RightMouseButton);
		TestFalse(TEXT("No Shift needed"), Binding->bWithShift);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTCursorModeTest, "DarkTouch.ActionBar.CursorStopsTheCamera", DTActionBarTests::Flags)
bool FDTCursorModeTest::RunTest(const FString& Parameters)
{
	DTActionBarTests::FTestWorld Test;
	if (!TestNotNull(TEXT("World"), Test.World))
	{
		return false;
	}
	ADTPlayerController* Controller = Test.World->SpawnActor<ADTPlayerController>();
	if (!TestNotNull(TEXT("Controller"), Controller))
	{
		return false;
	}
	TestFalse(TEXT("Starts without the cursor"), Controller->IsCursorModeActive());
	TestFalse(TEXT("The mouse turns the camera at the start"), Controller->IsLookInputIgnored());

	Controller->ToggleCursorMode();
	TestTrue(TEXT("First press: cursor mode"), Controller->IsCursorModeActive());
	TestTrue(TEXT("First press: cursor shown"), Controller->ShouldShowMouseCursor());
	TestTrue(TEXT("First press: the camera no longer follows the mouse"), Controller->IsLookInputIgnored());

	Controller->ToggleCursorMode();
	TestFalse(TEXT("Second press: back to the camera"), Controller->IsCursorModeActive());
	TestFalse(TEXT("Second press: cursor hidden"), Controller->ShouldShowMouseCursor());
	TestFalse(TEXT("Second press: the camera follows the mouse"), Controller->IsLookInputIgnored());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTPlayerBarTest, "DarkTouch.ActionBar.MovingSpellsKeepsTheAsset", DTActionBarTests::Flags)
bool FDTPlayerBarTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, DTActionBarTests::PlayerClassPath);
	const UDTPlayerConfig* Config = LoadObject<UDTPlayerConfig>(nullptr, DTActionBarTests::PlayerConfigPath);
	const UActionBarLayout* Layout = Config ? Config->ActionBar.Get() : nullptr;
	DTActionBarTests::FTestWorld Test;
	if (!TestNotNull(TEXT("Player Blueprint"), PlayerClass) || !TestNotNull(TEXT("Layout"), Layout) || !TestNotNull(TEXT("World"), Test.World))
	{
		return false;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADTPlayerCharacter* Player = Test.World->SpawnActor<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 150.f), FRotator::ZeroRotator, Params);
	UActionBarComponent* Bar = Player ? Player->GetActionBar() : nullptr;
	if (!TestNotNull(TEXT("Player action bar"), Bar))
	{
		return false;
	}
	const USpellDefinition* Splinters = Layout->GetSpellInSlot(DTActionBarTests::SplintersSlot);
	const USpellDefinition* Bolt = Layout->GetSpellInSlot(DTActionBarTests::DeathboltSlot);
	TestTrue(TEXT("The bar starts from the layout"), Bar->GetSpellInSlot(DTActionBarTests::DeathboltSlot) == Bolt);

	TestTrue(TEXT("Swap"), Bar->SwapSlots(DTActionBarTests::SplintersSlot, DTActionBarTests::DeathboltSlot));
	TestTrue(TEXT("Deathbolt moved"), Bar->GetSpellInSlot(DTActionBarTests::SplintersSlot) == Bolt);
	TestTrue(TEXT("Splinters moved"), Bar->GetSpellInSlot(DTActionBarTests::DeathboltSlot) == Splinters);
	TestTrue(TEXT("DA_ActionBar is not changed by playing"), Layout->GetSpellInSlot(DTActionBarTests::DeathboltSlot) == Bolt);
	Player->Destroy();
	return true;
}

#endif
