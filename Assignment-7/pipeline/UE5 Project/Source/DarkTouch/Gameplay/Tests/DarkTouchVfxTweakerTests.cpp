#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "VfxTweakerModel.h"
#include "VfxTweakerSettings.h"
#include "NiagaraSystem.h"

/**
 * The VFX Tweaker (designer 2026-11-03: "a tool in Unreal I can interact with to tweak every effect") is set up for
 * Dark Touch: it lists the game's effects, opens the lab scene and previews them on the Hero, and shows the arm aura's
 * numbers.
 */
namespace DTVfxTweakerTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
	const TCHAR* ArmAuraName = TEXT("NS_Hero_ArmAura");
	const FName SmokeEmitter(TEXT("Smoke"));
	const FName SpawnRateModule(TEXT("SpawnRate"));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTVfxTweakerSetupTest, "DarkTouch.Vfx.TweakerListsTheGameEffects", DTVfxTweakerTests::Flags)
bool FDTVfxTweakerSetupTest::RunTest(const FString& Parameters)
{
	using namespace DTVfxTweakerTests;
	const UVfxTweakerSettings* Settings = GetDefault<UVfxTweakerSettings>();
	if (!TestNotNull(TEXT("VFX Tweaker settings"), Settings))
	{
		return false;
	}
	TestTrue(TEXT("The lab map is set and exists"), !Settings->LabMap.IsNull() && Settings->LabMap.TryLoad() != nullptr);
	TestNotNull(TEXT("The preview character (the Hero) is set"), Settings->PreviewMesh.LoadSynchronous());

	TArray<FString> Folders;
	for (const FDirectoryPath& Folder : Settings->EffectFolders)
	{
		Folders.Add(Folder.Path);
	}
	const TArray<FAssetData> Effects = FVfxTweakerModel::FindEffects(Folders);
	const FAssetData* ArmAura = Effects.FindByPredicate([](const FAssetData& A) { return A.AssetName.ToString() == ArmAuraName; });
	if (!TestNotNull(TEXT("The arm aura is listed"), ArmAura))
	{
		return false;
	}
	UNiagaraSystem* System = Cast<UNiagaraSystem>(ArmAura->GetAsset());
	TArray<FText> Errors;
	const TArray<FVfxTweakable> Values = FVfxTweakerModel::CollectTweakables(System, &Errors);
	AddInfo(FString::Printf(TEXT("%s: %d tweakable values"), ArmAuraName, Values.Num()));
	TestEqual(TEXT("Reading the arm aura gives no error"), Errors.Num(), 0);
	TestTrue(TEXT("The smoke's spawn rate is one of the numbers"), Values.ContainsByPredicate([](const FVfxTweakable& V)
	{
		return V.Emitter == SmokeEmitter && V.Module == SpawnRateModule && V.Type == EVfxTweakableType::Float;
	}));
	TestTrue(TEXT("Colours are listed (the smoke colour)"), Values.ContainsByPredicate([](const FVfxTweakable& V)
	{
		return V.Emitter == SmokeEmitter && V.Type == EVfxTweakableType::Color;
	}));
	TestTrue(TEXT("The smoke size over its life is listed as a curve"), Values.ContainsByPredicate([](const FVfxTweakable& V)
	{
		return V.Emitter == SmokeEmitter && V.Module == FName(TEXT("ScaleSpriteSize")) && V.Type == EVfxTweakableType::Curve && V.Keys.Num() > 1;
	}));
	return true;
}

#endif
