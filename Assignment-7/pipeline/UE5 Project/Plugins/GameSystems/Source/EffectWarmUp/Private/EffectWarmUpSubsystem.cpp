#include "EffectWarmUpSubsystem.h"
#include "Animation/AnimationAsset.h"
#include "Animation/Skeleton.h"
#include "Components/DecalComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/Font.h"
#include "Engine/Level.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PipelineStateCache.h"
#include "Sound/SoundBase.h"
#include "UObject/UnrealType.h"

DEFINE_LOG_CATEGORY_STATIC(LogEffectWarmUp, Log, All);

namespace EffectWarmUpLocal
{
	/** Assets with nothing to warm up behind them: not followed (keeps the search short). */
	bool IsDeadEnd(const UObject* Object)
	{
		return Object->IsA<UTexture>() || Object->IsA<USoundBase>() || Object->IsA<UAnimationAsset>() || Object->IsA<USkeleton>()
			|| Object->IsA<USkeletalMesh>() || Object->IsA<UPhysicsAsset>() || Object->IsA<UFont>() || Object->IsA<UWorld>() || Object->IsA<ULevel>();
	}

	struct FSearch
	{
		FEffectWarmUpAssets& Out;
		int32 MaxDepth = 1;
		TSet<const UObject*> Seen;

		void Visit(UObject* Object, int32 Depth)
		{
			if (!Object || Seen.Contains(Object))
			{
				return;
			}
			Seen.Add(Object);
			if (UNiagaraSystem* System = Cast<UNiagaraSystem>(Object))
			{
				Out.Systems.Add(System);
				return;
			}
			if (UStaticMesh* Mesh = Cast<UStaticMesh>(Object))
			{
				Out.Meshes.Add(Mesh);
				return;
			}
			if (UMaterialInterface* Material = Cast<UMaterialInterface>(Object))
			{
				const UMaterial* Base = Material->GetMaterial();
				const EMaterialDomain Domain = Base ? Base->MaterialDomain.GetValue() : MD_Surface;
				if (Domain == MD_Surface)
				{
					Out.SurfaceMaterials.Add(Material);
				}
				else if (Domain == MD_DeferredDecal)
				{
					Out.DecalMaterials.Add(Material);
				}
				return; // UI and post-process materials are not drawn on meshes.
			}
			if (Depth >= MaxDepth || IsDeadEnd(Object))
			{
				return;
			}
			if (UClass* Class = Cast<UClass>(Object))
			{
				// A class: what its instances will show is in its defaults and, for a Blueprint, its component templates.
				Visit(Class->GetDefaultObject(), Depth + 1);
				if (const UBlueprintGeneratedClass* Blueprint = Cast<UBlueprintGeneratedClass>(Class))
				{
					if (Blueprint->SimpleConstructionScript)
					{
						for (const USCS_Node* Node : Blueprint->SimpleConstructionScript->GetAllNodes())
						{
							if (Node)
							{
								Visit(Node->ComponentTemplate, Depth + 1);
							}
						}
					}
				}
				Visit(Class->GetSuperClass(), Depth + 1);
				return;
			}
			// Any object: follow its object references, in structs and containers too (instanced spell effects included).
			for (TPropertyValueIterator<FObjectPropertyBase> It(Object->GetClass(), Object); It; ++It)
			{
				Visit(It.Key()->GetObjectPropertyValue(It.Value()), Depth + 1);
			}
		}
	};
}

FEffectWarmUpAssets UEffectWarmUpSubsystem::CollectAssets(const TArray<UObject*>& Roots, int32 MaxDepth)
{
	FEffectWarmUpAssets Found;
	EffectWarmUpLocal::FSearch Search{ Found, FMath::Max(1, MaxDepth) };
	for (UObject* Root : Roots)
	{
		Search.Visit(Root, 0);
	}
	return Found;
}

int32 UEffectWarmUpSubsystem::GetPendingCompiles()
{
	return static_cast<int32>(PipelineStateCache::NumActivePrecacheRequests());
}

void UEffectWarmUpSubsystem::Start(const TArray<UObject*>& Roots, const FEffectWarmUpSettings& InSettings)
{
	if (bWarmingUp)
	{
		Finish();
	}
	Settings = InSettings;
	Assets = CollectAssets(Roots, Settings.MaxDepth);
	Elapsed = 0.f;
	bWarmingUp = true;

	UWorld* World = GetWorld();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.ObjectFlags |= RF_Transient;
	Holder = World ? World->SpawnActor<AActor>(AActor::StaticClass(), FTransform(Settings.Location), Params) : nullptr;
	if (!Holder)
	{
		UE_LOG(LogEffectWarmUp, Warning, TEXT("No world to warm up in: %d assets skipped."), Assets.Num());
		Finish();
		return;
	}
	USceneComponent* Root = NewObject<USceneComponent>(Holder, TEXT("WarmUpRoot"));
	Holder->SetRootComponent(Root);
	Root->RegisterComponent();
	Holder->SetActorLocation(Settings.Location);

	Copies.Reset();
	auto Prepare = [this, Root](UPrimitiveComponent* Component)
	{
		Component->SetupAttachment(Root);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCastShadow(false);
		Component->RegisterComponent(); // Registering is what makes the engine request the component's PSOs.
		Component->CheckPSOPrecachingAndBoostPriority(EPSOPrecachePriority::High);
		Copies.Add(Component);
	};
	for (UNiagaraSystem* System : Assets.Systems)
	{
		UNiagaraComponent* Effect = NewObject<UNiagaraComponent>(Holder);
		Effect->SetAsset(System);
		Effect->SetAutoActivate(true);
		Prepare(Effect);
	}
	for (UStaticMesh* Mesh : Assets.Meshes)
	{
		UStaticMeshComponent* Shape = NewObject<UStaticMeshComponent>(Holder);
		Shape->SetStaticMesh(Mesh);
		Prepare(Shape);
	}
	if (Settings.SurfaceMesh)
	{
		for (UMaterialInterface* Material : Assets.SurfaceMaterials)
		{
			UStaticMeshComponent* Shape = NewObject<UStaticMeshComponent>(Holder);
			Shape->SetStaticMesh(Settings.SurfaceMesh);
			Shape->SetMaterial(0, Material);
			Prepare(Shape);
		}
	}
	for (UMaterialInterface* Material : Assets.DecalMaterials)
	{
		UDecalComponent* Decal = NewObject<UDecalComponent>(Holder);
		Decal->SetDecalMaterial(Material);
		Decal->SetupAttachment(Root);
		Decal->RegisterComponent();
	}
	UE_LOG(LogEffectWarmUp, Log, TEXT("Warm-up started: %d Niagara systems, %d meshes, %d surface and %d decal materials; %d copies compiling, %d compiles queued in the engine."),
		Assets.Systems.Num(), Assets.Meshes.Num(), Assets.SurfaceMaterials.Num(), Assets.DecalMaterials.Num(), GetPendingCopies(), GetPendingCompiles());
}

int32 UEffectWarmUpSubsystem::GetPendingCopies() const
{
	int32 Pending = 0;
	for (const UPrimitiveComponent* Copy : Copies)
	{
		Pending += (Copy && Copy->IsPSOPrecaching()) ? 1 : 0;
	}
	return Pending;
}

void UEffectWarmUpSubsystem::Advance(float DeltaSeconds)
{
	if (!bWarmingUp)
	{
		return;
	}
	Elapsed += DeltaSeconds;
	const int32 Pending = GetPendingCopies();
	if ((Elapsed >= Settings.MinSeconds && Pending == 0) || Elapsed >= Settings.MaxSeconds)
	{
		if (Pending > 0)
		{
			UE_LOG(LogEffectWarmUp, Warning, TEXT("Warm-up stopped after %.1f s with %d of %d copies still compiling."), Elapsed, Pending, Copies.Num());
		}
		Finish();
	}
}

void UEffectWarmUpSubsystem::Finish()
{
	if (Holder)
	{
		Holder->Destroy();
	}
	Holder = nullptr;
	Copies.Reset();
	const bool bWasRunning = bWarmingUp;
	bWarmingUp = false;
	if (bWasRunning)
	{
		UE_LOG(LogEffectWarmUp, Log, TEXT("Warm-up done in %.1f s (%d assets; %d compiles still queued in the engine, at their own pace)."), Elapsed, Assets.Num(), GetPendingCompiles());
		OnFinished.Broadcast();
	}
}

void UEffectWarmUpSubsystem::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Advance(DeltaSeconds);
}

TStatId UEffectWarmUpSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UEffectWarmUpSubsystem, STATGROUP_Tickables);
}

void UEffectWarmUpSubsystem::Deinitialize()
{
	Finish();
	Super::Deinitialize();
}
