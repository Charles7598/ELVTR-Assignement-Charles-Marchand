#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "DTBuildsWidget.h"
#include "DTMainMenuConfig.h"
#include "DTMainMenuWidget.h"
#include "DTProgressSubsystem.h"
#include "SpellDefinition.h"
#include "VariantCatalog.h"
#include "Blueprint/UserWidget.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

namespace DTBuildsTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
	const TCHAR* ConfigPath = TEXT("/Game/DarkTouch/Data/DA_MainMenu.DA_MainMenu");

	/** A game world whose progress never touches the player's save (in memory, from level 1). */
	struct FTestWorld
	{
		UGameInstance* GameInstance = nullptr;
		UWorld* World = nullptr;
		UDTProgressSubsystem* Progress = nullptr;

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
			Progress = GameInstance->GetSubsystem<UDTProgressSubsystem>();
			if (Progress)
			{
				Progress->SetSaveToDisk(false);
				Progress->ResetProgress();
			}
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

/** Canon (2026-11-30): 26 variants on 11 spells, Raise has none; 6 variant slots, the last at level 15. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTBuildsCatalogTest, "DarkTouch.Builds.CatalogHasTheCanonVariants", DTBuildsTests::Flags)
bool FDTBuildsCatalogTest::RunTest(const FString& Parameters)
{
	const UDTMainMenuConfig* Config = LoadObject<UDTMainMenuConfig>(nullptr, DTBuildsTests::ConfigPath);
	const UVariantCatalog* Catalog = Config ? Config->Variants.Get() : nullptr;
	if (!TestNotNull(TEXT("DA_MainMenu has DA_Variants"), Catalog))
	{
		return false;
	}
	TestEqual(TEXT("26 variants"), Catalog->Variants.Num(), 26);
	TestEqual(TEXT("12 spells listed"), Catalog->Spells.Num(), 12);
	TestEqual(TEXT("6 variant slots"), Catalog->SlotUnlockLevels.Num(), 6);
	TestEqual(TEXT("All 6 open at level 15"), Catalog->GetOpenSlots(15), 6);
	TSet<FName> Ids;
	int32 SpellsWithVariants = 0;
	for (const FVariantSpellInfo& Spell : Catalog->Spells)
	{
		const int32 Count = Catalog->GetVariantsOf(Spell.Spell).Num();
		SpellsWithVariants += Count > 0 ? 1 : 0;
		TestTrue(*FString::Printf(TEXT("%s: 0, 2 or 3 variants"), *GetNameSafe(Spell.Spell)), Count == 0 || Count == 2 || Count == 3);
		TestFalse(*FString::Printf(TEXT("%s: base text"), *GetNameSafe(Spell.Spell)), Spell.BaseDescription.IsEmpty());
	}
	TestEqual(TEXT("11 spells have variants (Raise has none)"), SpellsWithVariants, 11);
	for (const FVariantInfo& Variant : Catalog->Variants)
	{
		TestFalse(TEXT("Unique id"), Ids.Contains(Variant.Id));
		Ids.Add(Variant.Id);
		TestNotNull(*FString::Printf(TEXT("%s has a spell"), *Variant.Id.ToString()), Variant.Spell.Get());
		TestTrue(*FString::Printf(TEXT("%s: name and text"), *Variant.Id.ToString()), !Variant.DisplayName.IsEmpty() && !Variant.Description.IsEmpty());
		TestTrue(*FString::Printf(TEXT("%s unlocks by level 15"), *Variant.Id.ToString()), Catalog->IsUnlocked(Variant, 15));
	}
	return true;
}

/** The screen: the player's bar, the "NEW" badge until the spell is hovered, equipping saved in the progress. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTBuildsScreenTest, "DarkTouch.Builds.ScreenEquipsAndShowsNew", DTBuildsTests::Flags)
bool FDTBuildsScreenTest::RunTest(const FString& Parameters)
{
	DTBuildsTests::FTestWorld Test;
	UDTMainMenuConfig* Config = LoadObject<UDTMainMenuConfig>(nullptr, DTBuildsTests::ConfigPath);
	if (!TestNotNull(TEXT("Progress"), Test.Progress) || !TestNotNull(TEXT("DA_MainMenu"), Config) || !Config->Variants)
	{
		return false;
	}
	const UVariantCatalog* Catalog = Config->Variants;
	Test.Progress->SetPlayerLevel(15);
	UDTBuildsWidget* Builds = CreateWidget<UDTBuildsWidget>(Test.World, UDTBuildsWidget::StaticClass());
	if (!TestNotNull(TEXT("Builds"), Builds))
	{
		return false;
	}
	Builds->SetConfig(Config);
	TestEqual(TEXT("The bar shows the 12 spells"), Builds->GetBarSpells().Num(), 12);

	// A spell with variants: new at level 15 until hovered.
	USpellDefinition* Spell = nullptr;
	for (USpellDefinition* BarSpell : Builds->GetBarSpells())
	{
		if (Catalog->GetVariantsOf(BarSpell).Num() >= 2)
		{
			Spell = BarSpell;
			break;
		}
	}
	if (!TestNotNull(TEXT("A spell with variants on the bar"), Spell))
	{
		return false;
	}
	TestTrue(TEXT("Its variants are new"), Builds->ShowsNewBadge(Spell));
	Builds->HoverSpell(Spell);
	TestFalse(TEXT("Hovered: the badge goes"), Builds->ShowsNewBadge(Spell));

	// Equip, replace, back to the base spell.
	const TArray<const FVariantInfo*> Variants = Catalog->GetVariantsOf(Spell);
	Builds->SelectSpell(Spell);
	TestTrue(TEXT("Equip the first"), Builds->ClickVariant(Variants[0]->Id) == EVariantEquipResult::Equipped);
	TestTrue(TEXT("The second replaces it"), Builds->ClickVariant(Variants[1]->Id) == EVariantEquipResult::Replaced);
	TestEqual(TEXT("Saved in the progress"), UVariantLoadoutLibrary::GetEquippedVariant(Test.Progress->GetVariants(), Catalog, Spell), Variants[1]->Id);
	Builds->ClickBaseSpell();
	TestTrue(TEXT("Base spell: no variant"), UVariantLoadoutLibrary::GetEquippedVariant(Test.Progress->GetVariants(), Catalog, Spell).IsNone());

	// Level 1: no slot, every variant locked; the screen says why.
	Test.Progress->SetPlayerLevel(1);
	Builds->SetConfig(Config);
	Builds->SelectSpell(Spell);
	TestTrue(TEXT("Level 1: refused"), Builds->ClickVariant(Variants[0]->Id) != EVariantEquipResult::Equipped);
	TestFalse(TEXT("The refusal is shown"), Builds->GetMessage().IsEmpty());
	return true;
}

/** BUILDS on the main menu opens the screen; Esc closes it. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTBuildsFromMenuTest, "DarkTouch.Builds.MainMenuOpensAndClosesIt", DTBuildsTests::Flags)
bool FDTBuildsFromMenuTest::RunTest(const FString& Parameters)
{
	DTBuildsTests::FTestWorld Test;
	UDTMainMenuConfig* Config = LoadObject<UDTMainMenuConfig>(nullptr, DTBuildsTests::ConfigPath);
	UDTMainMenuWidget* Menu = Test.World ? CreateWidget<UDTMainMenuWidget>(Test.World, UDTMainMenuWidget::StaticClass()) : nullptr;
	if (!TestNotNull(TEXT("Menu"), Menu) || !TestNotNull(TEXT("DA_MainMenu"), Config))
	{
		return false;
	}
	Menu->SetConfig(Config);
	Menu->Activate(EDTMainMenuEntry::Builds);
	TestNotNull(TEXT("BUILDS opens the screen"), Menu->GetOpenBuilds());
	TestTrue(TEXT("Esc closes it"), Menu->CloseBuilds());
	TestNull(TEXT("Closed"), Menu->GetOpenBuilds());
	return true;
}

#endif
