#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "DataTweakerModel.h"
#include "DataTweakerSettings.h"

namespace DataTweakerTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	FDataTweakerGroup MakeGroup(const FString& Folder, const FString& Prefix)
	{
		FDataTweakerGroup Group;
		Group.Name = TEXT("Test");
		Group.Folder.Path = Folder;
		Group.NamePrefix = Prefix;
		return Group;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDataTweakerGroupMatchTest, "GameSystems.DataTweaker.GroupMatchesFolderAndPrefix", DataTweakerTests::Flags)
bool FDataTweakerGroupMatchTest::RunTest(const FString& Parameters)
{
	const FDataTweakerGroup Spells = DataTweakerTests::MakeGroup(TEXT("/Game/Data"), TEXT("DA_Spell_"));
	TestTrue(TEXT("Folder and prefix"), FDataTweakerModel::MatchesGroup(Spells, TEXT("/Game/Data"), TEXT("DA_Spell_Nova")));
	TestTrue(TEXT("Subfolder"), FDataTweakerModel::MatchesGroup(Spells, TEXT("/Game/Data/Fire"), TEXT("DA_Spell_Bolt")));
	TestFalse(TEXT("Other prefix (DA_SpellEffect_ is not DA_Spell_)"), FDataTweakerModel::MatchesGroup(Spells, TEXT("/Game/Data"), TEXT("DA_SpellEffect_Nova")));
	TestFalse(TEXT("Folder with the same start is another folder"), FDataTweakerModel::MatchesGroup(Spells, TEXT("/Game/DataOld"), TEXT("DA_Spell_Nova")));
	TestFalse(TEXT("Outside the folder"), FDataTweakerModel::MatchesGroup(Spells, TEXT("/Game/Other"), TEXT("DA_Spell_Nova")));

	const FDataTweakerGroup All = DataTweakerTests::MakeGroup(TEXT("/Game/Data/"), FString());
	TestTrue(TEXT("No prefix: every asset of the folder (trailing slash ignored)"), FDataTweakerModel::MatchesGroup(All, TEXT("/Game/Data"), TEXT("Anything")));

	const FDataTweakerGroup NoFolder = DataTweakerTests::MakeGroup(FString(), TEXT("DA_"));
	TestFalse(TEXT("No folder: only explicit assets"), FDataTweakerModel::MatchesGroup(NoFolder, TEXT("/Game/Data"), TEXT("DA_Thing")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDataTweakerDisplayNameTest, "GameSystems.DataTweaker.DisplayNameDropsPrefix", DataTweakerTests::Flags)
bool FDataTweakerDisplayNameTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Group prefix removed"), FDataTweakerModel::MakeDisplayName(TEXT("DA_Spell_RawNova"), TEXT("DA_Spell_")), FString(TEXT("RawNova")));
	TestEqual(TEXT("No prefix: DA_ removed"), FDataTweakerModel::MakeDisplayName(TEXT("DA_CombatConfig"), FString()), FString(TEXT("CombatConfig")));
	TestEqual(TEXT("Name equal to the prefix stays readable"), FDataTweakerModel::MakeDisplayName(TEXT("DA_Spell_"), TEXT("DA_Spell_")), FString(TEXT("Spell_")));
	TestEqual(TEXT("Other names unchanged"), FDataTweakerModel::MakeDisplayName(TEXT("Config"), TEXT("DA_X_")), FString(TEXT("Config")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDataTweakerNoLinksTest, "GameSystems.DataTweaker.NoAssetNoLinks", DataTweakerTests::Flags)
bool FDataTweakerNoLinksTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Null asset: nothing linked"), FDataTweakerModel::FindLinkedAssets(nullptr).Num(), 0);
	TestEqual(TEXT("Empty group: nothing listed"), FDataTweakerModel::FindGroupAssets(FDataTweakerGroup()).Num(), 0);
	return true;
}

#endif
