#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "DataTweakerModel.h"
#include "DataTweakerSettings.h"
#include "CastingConfig.h"
#include "SpellDefinition.h"
#include "SpellEffect.h"

/**
 * The Data Tweaker (designer 2026-11-07: "tweak the spells' values and the fight's values, like the pushback") is set
 * up for Dark Touch: its groups list the spells (each with its effect), the combat configs and the enemies.
 */
namespace DTDataTweakerTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
	// Deathbolt, Unholy Impale, Raw Nova, Splinters, Grasp, Raise, Swap, Rot, Hunger, and Reap with its two clicks (ReapSpirit, ReapFlesh).
	constexpr int32 SpellCount = 14; // + Power of Below (2026-11-15)

	const FDataTweakerGroup* FindGroup(const TCHAR* Name)
	{
		return GetDefault<UDataTweakerSettings>()->Groups.FindByPredicate([Name](const FDataTweakerGroup& Group) { return Group.Name == Name; });
	}

	bool ListsAsset(const TArray<FAssetData>& Assets, const TCHAR* AssetName)
	{
		return Assets.ContainsByPredicate([AssetName](const FAssetData& Data) { return Data.AssetName == FName(AssetName); });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTDataTweakerSpellsTest, "DarkTouch.Tools.DataTweakerListsSpellsWithTheirEffect", DTDataTweakerTests::Flags)
bool FDTDataTweakerSpellsTest::RunTest(const FString& Parameters)
{
	const FDataTweakerGroup* Spells = DTDataTweakerTests::FindGroup(TEXT("Spells"));
	if (!TestNotNull(TEXT("A Spells group (DefaultEditor.ini)"), Spells))
	{
		return false;
	}
	const TArray<FAssetData> Assets = FDataTweakerModel::FindGroupAssets(*Spells);
	TestEqual(TEXT("The spells, not their effects"), Assets.Num(), DTDataTweakerTests::SpellCount);
	for (const TCHAR* Name : { TEXT("DA_Spell_Raise"), TEXT("DA_Spell_Reap"), TEXT("DA_Spell_ReapSpirit"), TEXT("DA_Spell_ReapFlesh") })
	{
		TestTrue(FString::Printf(TEXT("%s is listed"), Name), DTDataTweakerTests::ListsAsset(Assets, Name));
	}
	for (const FAssetData& Data : Assets)
	{
		const USpellDefinition* Spell = Cast<USpellDefinition>(Data.GetAsset());
		if (!TestNotNull(FString::Printf(TEXT("%s is a spell"), *Data.AssetName.ToString()), Spell))
		{
			continue;
		}
		const TArray<UObject*> Linked = FDataTweakerModel::FindLinkedAssets(Spell);
		TestTrue(FString::Printf(TEXT("%s shows its effect"), *Data.AssetName.ToString()),
			Spell->Effect != nullptr && Linked.Contains(Spell->Effect.Get()));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTDataTweakerCombatTest, "DarkTouch.Tools.DataTweakerListsCombatAndEnemies", DTDataTweakerTests::Flags)
bool FDTDataTweakerCombatTest::RunTest(const FString& Parameters)
{
	const FDataTweakerGroup* Combat = DTDataTweakerTests::FindGroup(TEXT("Combat"));
	const FDataTweakerGroup* Enemies = DTDataTweakerTests::FindGroup(TEXT("Enemies"));
	if (!TestNotNull(TEXT("A Combat group"), Combat) || !TestNotNull(TEXT("An Enemies group"), Enemies))
	{
		return false;
	}
	const TArray<FAssetData> CombatAssets = FDataTweakerModel::FindGroupAssets(*Combat);
	TestTrue(TEXT("Casting config (pushback, lockout, GCD)"), DTDataTweakerTests::ListsAsset(CombatAssets, TEXT("DA_CastingConfig")));
	TestTrue(TEXT("Combat config (Souls, procs)"), DTDataTweakerTests::ListsAsset(CombatAssets, TEXT("DA_CombatConfig")));
	TestTrue(TEXT("Player health"), DTDataTweakerTests::ListsAsset(CombatAssets, TEXT("DA_Health_Player")));
	TestTrue(TEXT("The casting config is first"), CombatAssets.Num() > 0 && CombatAssets[0].AssetName == FName(TEXT("DA_CastingConfig")));
	TestTrue(TEXT("The Guard"), DTDataTweakerTests::ListsAsset(FDataTweakerModel::FindGroupAssets(*Enemies), TEXT("DA_Enemy_Guard")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTDataTweakerHUDTest, "DarkTouch.Tools.DataTweakerListsHUDLayout", DTDataTweakerTests::Flags)
bool FDTDataTweakerHUDTest::RunTest(const FString& Parameters)
{
	const FDataTweakerGroup* HUD = DTDataTweakerTests::FindGroup(TEXT("HUD"));
	if (!TestNotNull(TEXT("A HUD group"), HUD))
	{
		return false;
	}
	TestTrue(TEXT("The HUD layout"), DTDataTweakerTests::ListsAsset(FDataTweakerModel::FindGroupAssets(*HUD), TEXT("DA_HUDLayout")));
	return true;
}

#endif
