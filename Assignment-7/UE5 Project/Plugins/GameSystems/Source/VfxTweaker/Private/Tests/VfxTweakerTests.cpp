#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "VfxTweakerModel.h"
#include "NiagaraSystem.h"
#include "UObject/Package.h"

namespace VfxTweakerTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
	// Engine content, so the plugin's tests do not depend on a game.
	const TCHAR* TemplateFolder = TEXT("/Niagara/DefaultAssets/Templates/Systems");
	const TCHAR* TemplateSystem = TEXT("/Niagara/DefaultAssets/Templates/Systems/SimpleExplosion.SimpleExplosion");
	constexpr int32 MinTemplates = 5;
	constexpr double Change = 1.5;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVfxTweakerFindsEffectsTest, "GameSystems.VfxTweaker.FindsEffectsInFolders", VfxTweakerTests::Flags)
bool FVfxTweakerFindsEffectsTest::RunTest(const FString& Parameters)
{
	const TArray<FAssetData> Effects = FVfxTweakerModel::FindEffects({ VfxTweakerTests::TemplateFolder });
	TestTrue(FString::Printf(TEXT("At least %d Niagara systems in %s (%d)"), VfxTweakerTests::MinTemplates, VfxTweakerTests::TemplateFolder, Effects.Num()),
		Effects.Num() >= VfxTweakerTests::MinTemplates);
	for (const FAssetData& Effect : Effects)
	{
		TestTrue(FString::Printf(TEXT("%s is a Niagara system"), *Effect.AssetName.ToString()),
			Effect.AssetClassPath == UNiagaraSystem::StaticClass()->GetClassPathName());
	}
	TestEqual(TEXT("No folder, no effect"), FVfxTweakerModel::FindEffects({}).Num(), 0);
	return true;
}

/** Every number of an effect is listed, and writing one changes the effect (a copy of an engine template here). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVfxTweakerReadWriteTest, "GameSystems.VfxTweaker.ListsAndWritesNumbers", VfxTweakerTests::Flags)
bool FVfxTweakerReadWriteTest::RunTest(const FString& Parameters)
{
	UNiagaraSystem* Template = LoadObject<UNiagaraSystem>(nullptr, VfxTweakerTests::TemplateSystem);
	if (!TestNotNull(TEXT("Template system"), Template))
	{
		return false;
	}
	UNiagaraSystem* System = DuplicateObject<UNiagaraSystem>(Template, GetTransientPackage());
	if (!TestNotNull(TEXT("Copy"), System))
	{
		return false;
	}
	TArray<FText> Errors;
	const TArray<FVfxTweakable> Before = FVfxTweakerModel::CollectTweakables(System, &Errors);
	const FVfxTweakable* Float = Before.FindByPredicate([](const FVfxTweakable& T) { return T.Type == EVfxTweakableType::Float; });
	AddInfo(FString::Printf(TEXT("%d tweakable values, %d errors"), Before.Num(), Errors.Num()));
	if (!TestNotNull(TEXT("The effect has a float to tweak"), Float))
	{
		return false;
	}
	FVfxTweakable Changed = *Float;
	Changed.Value.X += VfxTweakerTests::Change;
	TestTrue(FString::Printf(TEXT("Writing %s succeeds"), *Changed.GetLabel()), FVfxTweakerModel::ApplyTweakable(System, Changed, &Errors));

	const TArray<FVfxTweakable> After = FVfxTweakerModel::CollectTweakables(System);
	const FVfxTweakable* Read = After.FindByPredicate([&Changed](const FVfxTweakable& T)
	{
		return T.Emitter == Changed.Emitter && T.Script == Changed.Script && T.Module == Changed.Module && T.Input == Changed.Input;
	});
	if (TestNotNull(TEXT("The value is still listed"), Read))
	{
		TestEqual(FString::Printf(TEXT("%s reads back the written value"), *Changed.GetLabel()), Read->Value.X, Changed.Value.X, 0.001);
	}
	TestEqual(TEXT("Same number of values after the write"), After.Num(), Before.Num());
	for (const FText& Error : Errors)
	{
		AddError(Error.ToString());
	}
	return true;
}

/**
 * Curves inside dynamic inputs (e.g. a sprite size over the particle's life) are listed with their keys, and writing
 * keys changes the effect (designer 2026-11-03: "tweak the size during lifetime so it can smoothly disappear").
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVfxTweakerCurveTest, "GameSystems.VfxTweaker.EditsCurves", VfxTweakerTests::Flags)
bool FVfxTweakerCurveTest::RunTest(const FString& Parameters)
{
	UNiagaraSystem* Template = LoadObject<UNiagaraSystem>(nullptr, VfxTweakerTests::TemplateSystem);
	UNiagaraSystem* System = Template ? DuplicateObject<UNiagaraSystem>(Template, GetTransientPackage()) : nullptr;
	if (!TestNotNull(TEXT("Copy of the template"), System))
	{
		return false;
	}
	TArray<FText> Errors;
	const TArray<FVfxTweakable> Before = FVfxTweakerModel::CollectTweakables(System, &Errors);
	const FVfxTweakable* Curve = Before.FindByPredicate([](const FVfxTweakable& T) { return T.Type == EVfxTweakableType::Curve && T.Keys.Num() > 0; });
	if (!TestNotNull(TEXT("The template lists a curve with keys"), Curve))
	{
		return false;
	}
	AddInfo(FString::Printf(TEXT("Curve %s: %d keys"), *Curve->GetLabel(), Curve->Keys.Num()));
	TestTrue(TEXT("A curve inside a dynamic input has a sub path"), Curve->SubPath.Num() > 0 || !Curve->Input.IsNone());

	// Fade to 0 at the end of the life: the last key goes to 0 and a key is added halfway.
	FVfxTweakable Changed = *Curve;
	Changed.Keys.Last().Value = 0.0;
	Changed.Keys.Add({ 0.5, 0.75 });
	TestTrue(TEXT("Writing the keys succeeds"), FVfxTweakerModel::ApplyTweakable(System, Changed, &Errors));

	const TArray<FVfxTweakable> After = FVfxTweakerModel::CollectTweakables(System);
	const FVfxTweakable* Read = After.FindByPredicate([&Changed](const FVfxTweakable& T)
	{
		return T.Emitter == Changed.Emitter && T.Module == Changed.Module && T.Input == Changed.Input && T.SubPath == Changed.SubPath;
	});
	if (TestNotNull(TEXT("The curve is still listed"), Read))
	{
		TestEqual(TEXT("Same number of keys as written"), Read->Keys.Num(), Changed.Keys.Num());
		TestEqual(TEXT("The last key reads back 0"), Read->Keys.Last().Value, 0.0, 0.001);
		TestEqual(TEXT("The added key reads back"), Read->EvaluateCurve(0.5), 0.75, 0.001);
	}
	for (const FText& Error : Errors)
	{
		AddError(Error.ToString());
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
