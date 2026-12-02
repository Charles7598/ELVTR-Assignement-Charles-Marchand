#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EffectWarmUpSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/Material.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

namespace EffectWarmUpTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEffectWarmUpCollectTest, "GameSystems.EffectWarmUp.FindsEffectsMeshesAndMaterials", EffectWarmUpTests::Flags)
bool FEffectWarmUpCollectTest::RunTest(const FString& Parameters)
{
	// A mesh component with a surface, a decal and a UI material, and a Niagara component: what a spell's Blueprint holds.
	UStaticMesh* Mesh = NewObject<UStaticMesh>();
	UMaterial* Surface = NewObject<UMaterial>();
	UMaterial* Decal = NewObject<UMaterial>();
	Decal->MaterialDomain = MD_DeferredDecal;
	UMaterial* Ui = NewObject<UMaterial>();
	Ui->MaterialDomain = MD_UI;
	UStaticMeshComponent* Shape = NewObject<UStaticMeshComponent>();
	Shape->SetStaticMesh(Mesh);
	Shape->SetMaterial(0, Surface);
	Shape->SetMaterial(1, Decal);
	Shape->SetMaterial(2, Ui);
	UNiagaraSystem* System = NewObject<UNiagaraSystem>();
	UNiagaraComponent* Effect = NewObject<UNiagaraComponent>();
	Effect->SetAsset(System);

	const FEffectWarmUpAssets Found = UEffectWarmUpSubsystem::CollectAssets({ Shape, Effect, Shape }, 4);
	TestEqual(TEXT("The mesh, once"), Found.Meshes.Num(), 1);
	TestTrue(TEXT("The surface material"), Found.SurfaceMaterials.Contains(Surface));
	TestTrue(TEXT("The decal material, apart"), Found.DecalMaterials.Contains(Decal) && !Found.SurfaceMaterials.Contains(Decal));
	TestFalse(TEXT("A UI material is not warmed up on a mesh"), Found.SurfaceMaterials.Contains(Ui) || Found.DecalMaterials.Contains(Ui));
	TestTrue(TEXT("The Niagara system"), Found.Systems.Contains(System));
	TestEqual(TEXT("Nothing from nothing"), UEffectWarmUpSubsystem::CollectAssets({ nullptr }, 4).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEffectWarmUpRunTest, "GameSystems.EffectWarmUp.HiddenCopiesAreRemovedWhenDone", EffectWarmUpTests::Flags)
bool FEffectWarmUpRunTest::RunTest(const FString& Parameters)
{
	if (!GEngine)
	{
		return false;
	}
	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	GameInstance->AddToRoot();
	GameInstance->InitializeStandalone();
	UWorld* World = GameInstance->GetWorld();
	UEffectWarmUpSubsystem* WarmUp = World ? World->GetSubsystem<UEffectWarmUpSubsystem>() : nullptr;
	if (TestNotNull(TEXT("The subsystem exists in a game world"), WarmUp))
	{
		UStaticMeshComponent* Shape = NewObject<UStaticMeshComponent>();
		Shape->SetStaticMesh(NewObject<UStaticMesh>());
		int32 Finished = 0;
		WarmUp->OnFinished.AddLambda([&Finished]() { ++Finished; });

		FEffectWarmUpSettings Settings;
		Settings.MinSeconds = 0.5f;
		Settings.MaxSeconds = 10.f;
		WarmUp->Start({ Shape }, Settings);
		TestTrue(TEXT("Running after Start"), WarmUp->IsWarmingUp());
		TestEqual(TEXT("It found the mesh"), WarmUp->GetAssetCount(), 1);
		WarmUp->Advance(0.1f);
		TestTrue(TEXT("Not before the minimum time"), WarmUp->IsWarmingUp());
		WarmUp->Advance(0.5f);
		// No compile queue in a test (no GPU precaching): done once the minimum time is over.
		TestFalse(TEXT("Done after the minimum time"), WarmUp->IsWarmingUp());
		TestEqual(TEXT("Finished once"), Finished, 1);
		int32 Hidden = 0;
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			Hidden += (IsValid(*It) && It->GetActorLocation().Z <= Settings.Location.Z + 1.f) ? 1 : 0;
		}
		TestEqual(TEXT("The hidden copies are gone"), Hidden, 0);
		WarmUp->Advance(1.f);
		TestEqual(TEXT("No second end"), Finished, 1);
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
