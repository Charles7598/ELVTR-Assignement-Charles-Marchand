#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "SpellDefinition.h"
#include "VariantCatalog.h"
#include "VariantLoadout.h"

namespace VariantTestUtils
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** Two spells: Bolt (open at once, variants A at level 2 and B at 5) and Grasp (spell at level 4, variant C at 4).
	 *  Slots open at levels 3, 5, 8. */
	struct FCatalog
	{
		USpellDefinition* Bolt = nullptr;
		USpellDefinition* Grasp = nullptr;
		UVariantCatalog* Catalog = nullptr;

		FCatalog()
		{
			Bolt = NewObject<USpellDefinition>();
			Grasp = NewObject<USpellDefinition>();
			Catalog = NewObject<UVariantCatalog>();
			auto Add = [this](FName Id, USpellDefinition* Spell, int32 Level)
			{
				FVariantInfo& Variant = Catalog->Variants.AddDefaulted_GetRef();
				Variant.Id = Id;
				Variant.Spell = Spell;
				Variant.UnlockLevel = Level;
			};
			Add("A", Bolt, 2);
			Add("B", Bolt, 5);
			Add("C", Grasp, 4);
			FVariantSpellInfo& GraspInfo = Catalog->Spells.AddDefaulted_GetRef();
			GraspInfo.Spell = Grasp;
			GraspInfo.UnlockLevel = 4;
			Catalog->SlotUnlockLevels = { 3, 5, 8 };
		}
	};
}

using namespace VariantTestUtils;

/** Rule: the player level opens the variant slots (levels 3, 5, 8 here). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVariantSlotsTest, "GameSystems.Variants.LevelOpensTheSlots", Flags)
bool FVariantSlotsTest::RunTest(const FString& Parameters)
{
	const FCatalog Data;
	TestEqual(TEXT("Level 1: no slot"), Data.Catalog->GetOpenSlots(1), 0);
	TestEqual(TEXT("Level 3: 1 slot"), Data.Catalog->GetOpenSlots(3), 1);
	TestEqual(TEXT("Level 7: 2 slots"), Data.Catalog->GetOpenSlots(7), 2);
	TestEqual(TEXT("Level 15: 3 slots"), Data.Catalog->GetOpenSlots(15), 3);
	return true;
}

/** Rule: one variant per spell; another variant of the same spell replaces it without taking a slot. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVariantOnePerSpellTest, "GameSystems.Variants.OnePerSpellReplacesWithoutASlot", Flags)
bool FVariantOnePerSpellTest::RunTest(const FString& Parameters)
{
	const FCatalog Data;
	FVariantLoadout Loadout;
	TestTrue(TEXT("A equips"), UVariantLoadoutLibrary::ToggleVariant(Loadout, Data.Catalog, 5, "A") == EVariantEquipResult::Equipped);
	TestTrue(TEXT("B replaces A"), UVariantLoadoutLibrary::ToggleVariant(Loadout, Data.Catalog, 5, "B") == EVariantEquipResult::Replaced);
	TestEqual(TEXT("One variant for Bolt"), Loadout.Equipped.Num(), 1);
	TestEqual(TEXT("B is Bolt's"), UVariantLoadoutLibrary::GetEquippedVariant(Loadout, Data.Catalog, Data.Bolt), FName("B"));
	TestTrue(TEXT("Clicking B again removes it"), UVariantLoadoutLibrary::ToggleVariant(Loadout, Data.Catalog, 5, "B") == EVariantEquipResult::Removed);
	TestEqual(TEXT("Nothing equipped"), Loadout.Equipped.Num(), 0);
	return true;
}

/** Rule: locked variants (their level or their spell's) and a full loadout refuse a new variant. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVariantLimitsTest, "GameSystems.Variants.LockedAndFullAreRefused", Flags)
bool FVariantLimitsTest::RunTest(const FString& Parameters)
{
	const FCatalog Data;
	FVariantLoadout Loadout;
	TestTrue(TEXT("B is level 5: locked at 3"), UVariantLoadoutLibrary::ToggleVariant(Loadout, Data.Catalog, 3, "B") == EVariantEquipResult::Locked);
	TestTrue(TEXT("Level 2: A unlocked but no slot yet"), UVariantLoadoutLibrary::ToggleVariant(Loadout, Data.Catalog, 2, "A") == EVariantEquipResult::NoFreeSlot);
	TestTrue(TEXT("Level 3: A takes the slot"), UVariantLoadoutLibrary::ToggleVariant(Loadout, Data.Catalog, 3, "A") == EVariantEquipResult::Equipped);
	TestTrue(TEXT("Grasp (level 4) is locked at 3"), UVariantLoadoutLibrary::ToggleVariant(Loadout, Data.Catalog, 3, "C") == EVariantEquipResult::Locked);
	TestTrue(TEXT("Level 4: C unlocked, but the only slot is used"), UVariantLoadoutLibrary::ToggleVariant(Loadout, Data.Catalog, 4, "C") == EVariantEquipResult::NoFreeSlot);
	TestTrue(TEXT("Level 5: second slot, C equips"), UVariantLoadoutLibrary::ToggleVariant(Loadout, Data.Catalog, 5, "C") == EVariantEquipResult::Equipped);
	TestTrue(TEXT("Unknown id"), UVariantLoadoutLibrary::ToggleVariant(Loadout, Data.Catalog, 5, "Z") == EVariantEquipResult::Unknown);
	return true;
}

/** Rule: a variant is new from its unlock until the player sees it (per spell). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVariantNewTest, "GameSystems.Variants.NewUntilSeen", Flags)
bool FVariantNewTest::RunTest(const FString& Parameters)
{
	const FCatalog Data;
	FVariantLoadout Loadout;
	TestFalse(TEXT("Level 1: A still locked, not new"), UVariantLoadoutLibrary::IsNew(Loadout, Data.Catalog, 1, "A"));
	TestTrue(TEXT("Level 2: A is new"), UVariantLoadoutLibrary::HasNewVariant(Loadout, Data.Catalog, 2, Data.Bolt));
	TestFalse(TEXT("Grasp has nothing new at 2"), UVariantLoadoutLibrary::HasNewVariant(Loadout, Data.Catalog, 2, Data.Grasp));
	TestTrue(TEXT("Hovering Bolt marks it seen"), UVariantLoadoutLibrary::MarkSpellSeen(Loadout, Data.Catalog, 2, Data.Bolt));
	TestFalse(TEXT("Seen: no badge"), UVariantLoadoutLibrary::HasNewVariant(Loadout, Data.Catalog, 2, Data.Bolt));
	TestTrue(TEXT("Level 5: B is new on Bolt again"), UVariantLoadoutLibrary::HasNewVariant(Loadout, Data.Catalog, 5, Data.Bolt));
	UVariantLoadoutLibrary::MarkAllSeen(Loadout, Data.Catalog, 5);
	TestFalse(TEXT("All seen"), UVariantLoadoutLibrary::HasNewVariant(Loadout, Data.Catalog, 5, Data.Bolt) || UVariantLoadoutLibrary::HasNewVariant(Loadout, Data.Catalog, 5, Data.Grasp));
	return true;
}

/** Rule: a lower level (or a changed catalog) drops what is no longer allowed, the last equipped first. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVariantPruneTest, "GameSystems.Variants.PruneDropsWhatTheLevelNoLongerAllows", Flags)
bool FVariantPruneTest::RunTest(const FString& Parameters)
{
	const FCatalog Data;
	FVariantLoadout Loadout;
	Loadout.Equipped = { "A", "C", "Z" };
	TestEqual(TEXT("Level 5: the unknown Z goes"), UVariantLoadoutLibrary::Prune(Loadout, Data.Catalog, 5), 1);
	TestEqual(TEXT("Level 4: one slot, C (last) goes"), UVariantLoadoutLibrary::Prune(Loadout, Data.Catalog, 4), 1);
	TestEqual(TEXT("A stays"), Loadout.Equipped.Num() == 1 ? Loadout.Equipped[0] : FName(), FName("A"));
	Loadout.Equipped = { "A", "B" };
	UVariantLoadoutLibrary::Prune(Loadout, Data.Catalog, 15);
	TestEqual(TEXT("Two on one spell: the second goes"), Loadout.Equipped.Num(), 1);
	return true;
}

#endif
