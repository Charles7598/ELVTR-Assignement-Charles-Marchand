#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR // Reads editor-only mesh data (imported model, retarget preview): editor builds only.

#include "DTPlayerCharacter.h"
#include "DTEnemyCharacter.h"
#include "DTEnemyDefinition.h"
#include "Components/StaticMeshComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "ClassicCharacterMovementComponent.h"
#include "LayeredCharacterAnimInstance.h"
#include "RetargetFromParentAnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Retargeter/IKRetargeter.h"
#include "ClothingAssetBase.h"
#include "Rendering/SkeletalMeshModel.h"
#include "DTClothGaps.h"
#include "ClothingAsset.h"
#include "PointWeightMap.h"
#include "Rendering/SkeletalMeshLODModel.h"
#include "NiagaraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/Material.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/DamageType.h"
#include "DTRankStyle.h"
#include "NiagaraDataSetAccessor.h"
#include "NiagaraEmitterInstance.h"
#include "NiagaraSystemInstance.h"
#include "NiagaraSystemInstanceController.h"
#include "NiagaraSystem.h"
#include "NiagaraEmitter.h"
#include "NiagaraEmitterHandle.h"
#include "NiagaraScript.h"
#include "NiagaraDataInterfaceSkeletalMesh.h"

/**
 * The Hero rigged by AccuRIG has its own skeleton (2026-11-02): the player's Mesh runs the animation on the Manny
 * skeleton, hidden, and the visible VisualMesh copies its pose through RTG_Manny_to_Hero.
 */
namespace DTVisualMeshTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
	const TCHAR* PlayerClassPath = TEXT("/Game/DarkTouch/Blueprints/BP_DTPlayerCharacter.BP_DTPlayerCharacter_C");
	// The Hero's joints sit within this distance of Manny's in the same pose (different proportions, same motion).
	constexpr float MaxJointGap = 20.f;   // cm
	// The cast must visibly move the Hero's hand.
	constexpr float MinCastHandMove = 10.f; // cm
	// A quick turn must leave the free cloak fringes visibly behind the body (inertia), the pinned mantle must not move.
	constexpr float MinFringeLag = 2.f;      // cm: a free fringe particle leaves its skinned position by at least this after a quick turn
	constexpr float MaxPinnedGap = 1.f;      // cm: a pinned particle (max distance 0) stays on its skinned position
	constexpr float MinFringeMask = 10.f;    // cm: the fringe tips may move at least this far (max distance mask)
	constexpr float TurnDegreesPerFrame = 15.f;
	constexpr int32 TurnFrames = 8;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTVisualMeshSetupTest, "DarkTouch.Player.VisualMeshSetup", DTVisualMeshTests::Flags)
bool FDTVisualMeshSetupTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, DTVisualMeshTests::PlayerClassPath);
	if (!TestNotNull(TEXT("BP_DTPlayerCharacter"), PlayerClass))
	{
		return false;
	}
	const ADTPlayerCharacter* Defaults = GetDefault<ADTPlayerCharacter>(PlayerClass);
	if (!TestNotNull(TEXT("BodyMesh (animation driver)"), Defaults->BodyMesh.Get())
		|| !TestNotNull(TEXT("VisualBodyMesh"), Defaults->VisualBodyMesh.Get())
		|| !TestNotNull(TEXT("VisualRetargeter"), Defaults->VisualRetargeter.Get()))
	{
		return false;
	}
	const USkeletalMesh* Source = Defaults->VisualRetargeter->GetPreviewMesh(ERetargetSourceOrTarget::Source);
	const USkeletalMesh* Target = Defaults->VisualRetargeter->GetPreviewMesh(ERetargetSourceOrTarget::Target);
	TestTrue(TEXT("The retargeter source is on BodyMesh's skeleton"), Source && Source->GetSkeleton() == Defaults->BodyMesh->GetSkeleton());
	TestTrue(TEXT("The retargeter target is on VisualBodyMesh's skeleton"), Target && Target->GetSkeleton() == Defaults->VisualBodyMesh->GetSkeleton());
	return true;
}

/** Only the mantle fringes are cloth (designer 2026-11-02): a "Cloak" clothing asset bound to one section of the Hero. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTHeroCloakClothTest, "DarkTouch.Player.HeroCloakCloth", DTVisualMeshTests::Flags)
bool FDTHeroCloakClothTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, DTVisualMeshTests::PlayerClassPath);
	const USkeletalMesh* Hero = PlayerClass ? GetDefault<ADTPlayerCharacter>(PlayerClass)->VisualBodyMesh.Get() : nullptr;
	if (!TestNotNull(TEXT("VisualBodyMesh"), Hero))
	{
		return false;
	}
	const TArray<UClothingAssetBase*> Cloths = Hero->GetMeshClothingAssets();
	const UClothingAssetBase* Cloak = nullptr;
	for (const UClothingAssetBase* Cloth : Cloths)
	{
		if (Cloth && Cloth->GetName() == TEXT("Cloak"))
		{
			Cloak = Cloth;
		}
	}
	TestEqual(TEXT("The Hero has exactly one clothing asset"), Cloths.Num(), 1);
	if (!TestNotNull(TEXT("Clothing asset \"Cloak\""), Cloak))
	{
		return false;
	}
	const FSkeletalMeshModel* Model = Hero->GetImportedModel();
	int32 BoundSections = 0;
	if (Model && Model->LODModels.Num() > 0)
	{
		for (const FSkelMeshSection& Section : Model->LODModels[0].Sections)
		{
			BoundSections += Section.ClothingData.AssetGuid == Cloak->GetAssetGuid() ? 1 : 0;
		}
	}
	TestEqual(TEXT("The cloak cloth is bound to one section of LOD 0 (the mantle)"), BoundSections, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTVisualMeshFollowsTest, "DarkTouch.Player.VisualMeshFollowsAnimation", DTVisualMeshTests::Flags)
bool FDTVisualMeshFollowsTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, DTVisualMeshTests::PlayerClassPath);
	if (!TestNotNull(TEXT("Player Blueprint"), PlayerClass) || !GEngine)
	{
		return false;
	}

	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	GameInstance->AddToRoot();
	GameInstance->InitializeStandalone();
	UWorld* World = GameInstance->GetWorld();
	ON_SCOPE_EXIT
	{
		if (World) { World->EndPlay(EEndPlayReason::Quit); }
		GameInstance->Shutdown();
		if (World && GEngine) { GEngine->DestroyWorldContext(World); World->DestroyWorld(false); }
		GameInstance->RemoveFromRoot();
	};
	if (!TestNotNull(TEXT("Test world"), World))
	{
		return false;
	}
	const FURL URL;
	World->SetGameMode(URL);
	World->InitializeActorsForPlay(URL);
	World->BeginPlay();

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADTPlayerCharacter* Player = World->SpawnActor<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 150.f), FRotator::ZeroRotator, Params);
	USkeletalMeshComponent* Mesh = Player ? Player->GetMesh() : nullptr;
	USkeletalMeshComponent* Visual = Player ? Player->GetVisualMesh() : nullptr;
	if (!TestNotNull(TEXT("Player"), Player) || !TestNotNull(TEXT("Mesh"), Mesh) || !TestNotNull(TEXT("VisualMesh"), Visual))
	{
		return false;
	}
	if (UClassicCharacterMovementComponent* Move = Cast<UClassicCharacterMovementComponent>(Player->GetCharacterMovement()))
	{
		Move->bRunPhysicsWithNoController = true;
		Move->SetDefaultMovementMode();
	}
	Visual->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	TestFalse(TEXT("The animation driver is hidden"), Mesh->IsVisible());
	TestTrue(TEXT("The Hero is shown"), Visual->IsVisible());
	TestTrue(TEXT("The Hero mesh is VisualBodyMesh"), Visual->GetSkeletalMeshAsset() == Player->VisualBodyMesh);
	const URetargetFromParentAnimInstance* Retarget = Cast<URetargetFromParentAnimInstance>(Visual->GetAnimInstance());
	if (!TestNotNull(TEXT("The Hero runs the retarget anim instance"), Retarget))
	{
		return false;
	}
	TestTrue(TEXT("The retarget instance uses VisualRetargeter"), Retarget->Retargeter == Player->VisualRetargeter);
	ULayeredCharacterAnimInstance* Anim = Cast<ULayeredCharacterAnimInstance>(Mesh->GetAnimInstance());
	if (!TestNotNull(TEXT("The driver runs the layered anim instance"), Anim))
	{
		return false;
	}

	auto Tick = [World](int32 Frames)
	{
		for (int32 Frame = 0; Frame < Frames; ++Frame)
		{
			++GFrameCounter;
			World->Tick(LEVELTICK_All, 1.f / 60.f);
		}
	};
	auto CheckJoints = [this, Mesh, Visual](const TCHAR* When)
	{
		for (const TCHAR* Bone : { TEXT("head"), TEXT("hand_r"), TEXT("hand_l"), TEXT("foot_l"), TEXT("foot_r") })
		{
			const FVector A = Mesh->GetBoneLocation(Bone, EBoneSpaces::WorldSpace);
			const FVector B = Visual->GetBoneLocation(Bone, EBoneSpaces::WorldSpace);
			const float Gap = static_cast<float>(FVector::Dist(A, B));
			AddInfo(FString::Printf(TEXT("%s %s Manny %s Hero %s"), When, Bone, *A.ToCompactString(), *B.ToCompactString()));
			TestTrue(FString::Printf(TEXT("%s: Hero %s within %.0f cm of Manny's (%.1f)"), When, Bone, DTVisualMeshTests::MaxJointGap, Gap),
				Gap < DTVisualMeshTests::MaxJointGap);
		}
	};

	Tick(60);
	TestTrue(TEXT("The retarget found the driver mesh"), Retarget->GetSourceMeshComponent() == Mesh);
	CheckJoints(TEXT("Idle"));
	const FVector IdleHand = Visual->GetBoneLocation(TEXT("hand_r"), EBoneSpaces::ComponentSpace);

	Anim->PlayCast(1.5f);
	Tick(40);
	CheckJoints(TEXT("Cast"));
	const FVector CastHand = Visual->GetBoneLocation(TEXT("hand_r"), EBoneSpaces::ComponentSpace);
	const float Moved = static_cast<float>(FVector::Dist(IdleHand, CastHand));
	TestTrue(FString::Printf(TEXT("The cast moves the Hero's hand at least %.0f cm (%.1f)"), DTVisualMeshTests::MinCastHandMove, Moved),
		Moved >= DTVisualMeshTests::MinCastHandMove);
	return true;
}

/**
 * The cloak fringes really simulate (designer 2026-11-02: "je ne vois rien bouger"): in a game world, the Hero's cloth
 * produces simulation data, the max distance mask frees the fringe tips, pinned particles stay on the skinned mesh and a
 * quick turn moves the free fringes off it.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTHeroCloakSimulatesTest, "DarkTouch.Player.HeroCloakSimulates", DTVisualMeshTests::Flags)
bool FDTHeroCloakSimulatesTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, DTVisualMeshTests::PlayerClassPath);
	if (!TestNotNull(TEXT("Player Blueprint"), PlayerClass) || !GEngine)
	{
		return false;
	}
	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	GameInstance->AddToRoot();
	GameInstance->InitializeStandalone();
	UWorld* World = GameInstance->GetWorld();
	ON_SCOPE_EXIT
	{
		if (World) { World->EndPlay(EEndPlayReason::Quit); }
		GameInstance->Shutdown();
		if (World && GEngine) { GEngine->DestroyWorldContext(World); World->DestroyWorld(false); }
		GameInstance->RemoveFromRoot();
	};
	if (!TestNotNull(TEXT("Test world"), World))
	{
		return false;
	}
	const FURL URL;
	World->SetGameMode(URL);
	World->InitializeActorsForPlay(URL);
	World->BeginPlay();
	World->bShouldSimulatePhysics = true; // as in a game (PIE, packaged): cloth is only created in a world that simulates physics

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADTPlayerCharacter* Player = World->SpawnActor<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 150.f), FRotator::ZeroRotator, Params);
	USkeletalMeshComponent* Visual = Player ? Player->GetVisualMesh() : nullptr;
	if (!TestNotNull(TEXT("Player"), Player) || !TestNotNull(TEXT("VisualMesh"), Visual))
	{
		return false;
	}
	if (UCharacterMovementComponent* Move = Player->GetCharacterMovement())
	{
		Move->GravityScale = 0.f; // no floor in this world: keep the player in place
	}
	Visual->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	auto Tick = [World](int32 Frames)
	{
		for (int32 Frame = 0; Frame < Frames; ++Frame)
		{
			++GFrameCounter;
			World->Tick(LEVELTICK_All, 1.f / 60.f);
		}
	};
	Visual->bWaitForParallelClothTask = true; // GetCurrentClothingData_GameThread needs it
	Tick(90); // settle
	AddInfo(FString::Printf(TEXT("Cloth state: active assets %d, can simulate %d, disabled %d, suspended %d, simulation instances %d"),
		Visual->GetSkeletalMeshAsset() && Visual->GetSkeletalMeshAsset()->HasActiveClothingAssets(), Visual->CanSimulateClothing(),
		Visual->bDisableClothSimulation, Visual->IsClothingSimulationSuspended(), Visual->GetClothingSimulationInstances().Num()));
	for (int32 Frame = 0; Frame < DTVisualMeshTests::TurnFrames; ++Frame)
	{
		Player->AddActorWorldRotation(FRotator(0.f, DTVisualMeshTests::TurnDegreesPerFrame, 0.f));
		Tick(1);
	}
	Visual->WaitForExistingParallelClothSimulation_GameThread();
	TArray<float> Gaps, MaxDistances;
	if (!TestTrue(TEXT("The cloak produces simulation data"), DTClothGaps::Compute(*Visual, Gaps, MaxDistances)))
	{
		return false;
	}
	float MaskMax = 0.f, PinnedMax = 0.f, FreeMax = 0.f;
	int32 Pinned = 0, Free = 0;
	for (int32 V = 0; V < Gaps.Num(); ++V)
	{
		MaskMax = FMath::Max(MaskMax, MaxDistances[V]);
		if (MaxDistances[V] <= 0.01f)
		{
			++Pinned;
			PinnedMax = FMath::Max(PinnedMax, Gaps[V]);
		}
		else
		{
			++Free;
			FreeMax = FMath::Max(FreeMax, Gaps[V]);
		}
	}
	AddInfo(FString::Printf(TEXT("Cloak: %d particles, mask max %.1f cm, pinned %d (max gap %.2f cm), free %d (max gap %.1f cm after the turn)"),
		Gaps.Num(), MaskMax, Pinned, PinnedMax, Free, FreeMax));
	TestTrue(FString::Printf(TEXT("The fringe tips may move at least %.0f cm (mask max %.1f cm)"), DTVisualMeshTests::MinFringeMask, MaskMax),
		MaskMax >= DTVisualMeshTests::MinFringeMask);
	TestTrue(FString::Printf(TEXT("Pinned particles stay on the skinned mesh (max gap %.2f cm)"), PinnedMax), PinnedMax <= DTVisualMeshTests::MaxPinnedGap);
	TestTrue(FString::Printf(TEXT("A quick turn moves the free fringes at least %.0f cm off the skinned mesh (max %.1f cm)"), DTVisualMeshTests::MinFringeLag, FreeMax),
		FreeMax >= DTVisualMeshTests::MinFringeLag);
	return true;
}

/**
 * The cloak/body seam is pinned (designer 2026-11-03: holes in the back). The cloak section shares its border vertices
 * with the body sections; in Unreal each one is split into a cloth copy and a skinned copy, so a cloth particle on the
 * seam that may move tears a hole between them. Every cloth particle at the position of a body vertex has max distance 0.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTHeroCloakSeamPinnedTest, "DarkTouch.Player.HeroCloakSeamPinned", DTVisualMeshTests::Flags)
bool FDTHeroCloakSeamPinnedTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, DTVisualMeshTests::PlayerClassPath);
	const ADTPlayerCharacter* Defaults = PlayerClass ? GetDefault<ADTPlayerCharacter>(PlayerClass) : nullptr;
	USkeletalMesh* Mesh = Defaults ? Defaults->VisualBodyMesh.Get() : nullptr;
	if (!TestNotNull(TEXT("VisualBodyMesh"), Mesh) || !TestNotNull(TEXT("Imported model"), Mesh->GetImportedModel()))
	{
		return false;
	}
	const UClothingAssetCommon* Cloth = Mesh->GetMeshClothingAssets().Num() > 0 ? Cast<UClothingAssetCommon>(Mesh->GetMeshClothingAssets()[0]) : nullptr;
	const FPointWeightMap* Mask = Cloth && Cloth->LodData.Num() > 0
		? Cloth->LodData[0].PhysicalMeshData.FindWeightMap(EWeightMapTargetCommon::MaxDistance) : nullptr;
	const FSkeletalMeshModel* Model = Mesh->GetImportedModel();
	if (!TestNotNull(TEXT("Cloak cloth with a max distance mask"), Mask) || !TestTrue(TEXT("LOD 0"), Model->LODModels.Num() > 0))
	{
		return false;
	}
	// Same 0.01 cm grid as ClothTools uses to match the cloth points to the section vertices.
	auto Quantize = [](const FVector3f& P)
	{
		return FIntVector(FMath::RoundToInt(P.X * 100.f), FMath::RoundToInt(P.Y * 100.f), FMath::RoundToInt(P.Z * 100.f));
	};
	TSet<FIntVector> BodyPositions;
	for (const FSkelMeshSection& Section : Model->LODModels[0].Sections)
	{
		if (!Section.HasClothingData())
		{
			for (const FSoftSkinVertex& V : Section.SoftVertices)
			{
				BodyPositions.Add(Quantize(V.Position));
			}
		}
	}
	const TArray<FVector3f>& Points = Cloth->LodData[0].PhysicalMeshData.Vertices;
	int32 Seam = 0, FreeOnSeam = 0;
	float WorstFree = 0.f;
	for (int32 V = 0; V < Points.Num() && V < Mask->Values.Num(); ++V)
	{
		if (BodyPositions.Contains(Quantize(Points[V])))
		{
			++Seam;
			if (Mask->Values[V] > 0.01f)
			{
				++FreeOnSeam;
				WorstFree = FMath::Max(WorstFree, Mask->Values[V]);
			}
		}
	}
	AddInfo(FString::Printf(TEXT("Cloak seam: %d particles shared with the body, %d may move (worst %.1f cm)"), Seam, FreeOnSeam, WorstFree));
	TestTrue(TEXT("The cloak section shares a seam with the body"), Seam > 0);
	TestEqual(TEXT("Seam particles that may move (they tear holes)"), FreeOnSeam, 0);
	return true;
}

namespace DTArmAuraTests
{
	// Designer 2026-11-03: a mystic aura rises from the Hero's (right) arm.
	constexpr float MaxDistanceFromArm = 50.f;   // cm: a wisp spawns on the arm and drifts up for at most ~1.3 s
	constexpr float MinShareNearArm = 0.9f;      // of the live particles, standing
	constexpr float OnArmDistance = 20.f;        // cm: a particle this close to the arm visibly sits on it
	constexpr float RunSpeed = 600.f;            // cm/s: the Hero's run
	constexpr int32 RunFrames = 60;
	constexpr int32 MinOnArmWhileRunning = 10;  // particles on the arm at every frame of the run
	constexpr int32 StopFrames = 12;            // 0.2 s after the run
	constexpr float MaxSpeedAfterStop = 150.f;  // cm/s: smoke drifts, it does not fly off (the run was 600)
	const TCHAR* ArmBones[] = { TEXT("upperarm_r"), TEXT("lowerarm_r"), TEXT("hand_r") };
}

/** The arm aura plays on the Hero in game, and its wisps rise from the right arm (not the rest of the body). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTArmAuraTest, "DarkTouch.Player.ArmAuraRisesFromTheArm", DTVisualMeshTests::Flags)
bool FDTArmAuraTest::RunTest(const FString& Parameters)
{
	using namespace DTArmAuraTests;
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, DTVisualMeshTests::PlayerClassPath);
	if (!TestNotNull(TEXT("Player Blueprint"), PlayerClass) || !GEngine)
	{
		return false;
	}
	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	GameInstance->AddToRoot();
	GameInstance->InitializeStandalone();
	UWorld* World = GameInstance->GetWorld();
	ON_SCOPE_EXIT
	{
		if (World) { World->EndPlay(EEndPlayReason::Quit); }
		GameInstance->Shutdown();
		if (World && GEngine) { GEngine->DestroyWorldContext(World); World->DestroyWorld(false); }
		GameInstance->RemoveFromRoot();
	};
	if (!TestNotNull(TEXT("Test world"), World))
	{
		return false;
	}
	const FURL URL;
	World->SetGameMode(URL);
	World->InitializeActorsForPlay(URL);
	World->BeginPlay();

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADTPlayerCharacter* Player = World->SpawnActor<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 150.f), FRotator::ZeroRotator, Params);
	USkeletalMeshComponent* Visual = Player ? Player->GetVisualMesh() : nullptr;
	UNiagaraComponent* Aura = Player ? Player->GetArmAura() : nullptr;
	if (!TestNotNull(TEXT("Player"), Player) || !TestNotNull(TEXT("VisualMesh"), Visual) || !TestNotNull(TEXT("ArmAura"), Aura))
	{
		return false;
	}
	if (UCharacterMovementComponent* Move = Player->GetCharacterMovement())
	{
		Move->GravityScale = 0.f; // no floor in this world: keep the player in place
	}
	Visual->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	TestNotNull(TEXT("BP_DTPlayerCharacter has an ArmAuraSystem"), Player->ArmAuraSystem.Get());
	TestTrue(TEXT("The aura plays the ArmAuraSystem"), Aura->GetAsset() == Player->ArmAuraSystem);
	TestTrue(TEXT("The aura is attached to the visible Hero mesh"), Aura->GetAttachParent() == Visual);
	TestTrue(FString::Printf(TEXT("The aura is attached to the arm bone (%s), so its clinging smoke follows the arm"), *Player->ArmAuraAttachBone.ToString()),
		!Player->ArmAuraAttachBone.IsNone() && Aura->GetAttachSocketName() == Player->ArmAuraAttachBone);
	if (!FApp::CanEverRender())
	{
		// Niagara never activates without rendering (-nullrhi): the wisps are checked by run-tests.ps1 -WithRendering.
		AddInfo(TEXT("No rendering: the aura's wisps are not simulated here (run-tests.ps1 -WithRendering checks them)."));
		return true;
	}

	for (int32 Frame = 0; Frame < 90; ++Frame)
	{
		++GFrameCounter;
		World->Tick(LEVELTICK_All, 1.f / 60.f);
	}
	TestTrue(TEXT("The aura is active"), Aura->IsActive());

	// Every live particle (smoke, clinging smoke, embers), against the nearest point of the right arm.
	struct FAuraSample { int32 Total = 0; int32 NearArm = 0; int32 OnArm = 0; float Farthest = 0.f; float MaxSpeed = 0.f; };
	auto Measure = [&]() -> FAuraSample
	{
		FAuraSample Out;
		const FVector Shoulder = Visual->GetBoneLocation(ArmBones[0], EBoneSpaces::WorldSpace);
		const FVector Elbow = Visual->GetBoneLocation(ArmBones[1], EBoneSpaces::WorldSpace);
		const FVector Hand = Visual->GetBoneLocation(ArmBones[2], EBoneSpaces::WorldSpace);
		const FNiagaraSystemInstanceControllerPtr Controller = Aura->GetSystemInstanceController();
		const FNiagaraSystemInstance* Instance = Controller.IsValid() ? Controller->GetSystemInstance_Unsafe() : nullptr;
		if (!Instance)
		{
			return Out;
		}
		for (const FNiagaraEmitterInstanceRef& Emitter : Instance->GetEmitters())
		{
			const int32 Count = Emitter->GetNumParticles();
			if (Count <= 0)
			{
				continue;
			}
			const auto Positions = FNiagaraDataSetAccessor<FNiagaraPosition>::CreateReader(Emitter->GetParticleData(), TEXT("Position"));
			const auto Velocities = FNiagaraDataSetAccessor<FVector3f>::CreateReader(Emitter->GetParticleData(), TEXT("Velocity"));
			for (int32 Index = 0; Index < Count; ++Index)
			{
				FVector P(Positions.Get(Index));
				if (Emitter->IsLocalSpace())
				{
					P = Aura->GetComponentTransform().TransformPosition(P);
				}
				const float Distance = static_cast<float>(FMath::Min(
					FMath::PointDistToSegment(P, Shoulder, Elbow), FMath::PointDistToSegment(P, Elbow, Hand)));
				Out.Farthest = FMath::Max(Out.Farthest, Distance);
				++Out.Total;
				Out.NearArm += Distance <= MaxDistanceFromArm ? 1 : 0;
				Out.OnArm += Distance <= OnArmDistance ? 1 : 0;
				if (Velocities.IsValid())
				{
					Out.MaxSpeed = FMath::Max(Out.MaxSpeed, Velocities.Get(Index).Size());
				}
			}
		}
		return Out;
	};

	const FAuraSample Idle = Measure();
	const float Share = Idle.Total > 0 ? static_cast<float>(Idle.NearArm) / Idle.Total : 0.f;
	AddInfo(FString::Printf(TEXT("Aura standing: %d live particles, %d within %.0f cm of the right arm (%.0f%%), %d within %.0f cm, farthest %.0f cm"),
		Idle.Total, Idle.NearArm, MaxDistanceFromArm, Share * 100.f, Idle.OnArm, OnArmDistance, Idle.Farthest));
	TestTrue(TEXT("The aura has live particles"), Idle.Total > 0);
	TestTrue(FString::Printf(TEXT("At least %.0f%% of the aura is on the right arm (%.0f%%)"), MinShareNearArm * 100.f, Share * 100.f), Share >= MinShareNearArm);

	// Running (designer 2026-11-03, W1-VFX-02: "lorsqu'on court la fumée ne suit pas le bras"): the arm keeps its aura.
	int32 FewestOnArm = TNumericLimits<int32>::Max();
	for (int32 Frame = 0; Frame < RunFrames; ++Frame)
	{
		Player->AddActorWorldOffset(FVector(RunSpeed / 60.f, 0.f, 0.f));
		++GFrameCounter;
		World->Tick(LEVELTICK_All, 1.f / 60.f);
		if (Frame >= RunFrames / 2)
		{
			FewestOnArm = FMath::Min(FewestOnArm, Measure().OnArm);
		}
	}
	const FAuraSample Running = Measure();
	AddInfo(FString::Printf(TEXT("Aura running at %.0f cm/s: %d live particles, %d within %.0f cm of the right arm (fewest over the last half: %d)"),
		RunSpeed, Running.Total, Running.OnArm, OnArmDistance, FewestOnArm));
	TestTrue(FString::Printf(TEXT("Running, at least %d particles stay within %.0f cm of the arm (fewest %d)"), MinOnArmWhileRunning, OnArmDistance, FewestOnArm),
		FewestOnArm >= MinOnArmWhileRunning);

	// Stopping (W1-VFX-03: "quand on s'arrête la fumée explose dans toutes les directions"): no particle keeps the run's speed.
	for (int32 Frame = 0; Frame < StopFrames; ++Frame)
	{
		++GFrameCounter;
		World->Tick(LEVELTICK_All, 1.f / 60.f);
	}
	const FAuraSample Stopped = Measure();
	AddInfo(FString::Printf(TEXT("Aura %.2f s after stopping: fastest particle %.0f cm/s (standing: %.0f)"), StopFrames / 60.f, Stopped.MaxSpeed, Idle.MaxSpeed));
	TestTrue(FString::Printf(TEXT("After stopping, no particle moves faster than %.0f cm/s (%.0f)"), MaxSpeedAfterStop, Stopped.MaxSpeed), Stopped.MaxSpeed <= MaxSpeedAfterStop);
	return true;
}

/** The Guard rigged by AccuRIG (designer 2026-11-10): like the Hero, the Mesh runs the Manny animations hidden and the
 *  visible VisualMesh copies its pose through RTG_Manny_to_Guard. */
namespace DTVisualMeshTests
{
	const TCHAR* GuardClassPath = TEXT("/Game/DarkTouch/Blueprints/BP_DTEnemy_Guard.BP_DTEnemy_Guard_C");
	constexpr float MinDeathHeadDrop = 50.f; // cm: a death animation brings the Guard's head down at least this far
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTGuardVisualMeshSetupTest, "DarkTouch.Enemy.GuardVisualMeshSetup", DTVisualMeshTests::Flags)
bool FDTGuardVisualMeshSetupTest::RunTest(const FString& Parameters)
{
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, DTVisualMeshTests::GuardClassPath);
	if (!TestNotNull(TEXT("BP_DTEnemy_Guard"), GuardClass))
	{
		return false;
	}
	const ADTEnemyCharacter* Defaults = GetDefault<ADTEnemyCharacter>(GuardClass);
	if (!TestNotNull(TEXT("BodyMesh (animation driver)"), Defaults->BodyMesh.Get())
		|| !TestNotNull(TEXT("VisualBodyMesh"), Defaults->VisualBodyMesh.Get())
		|| !TestNotNull(TEXT("VisualRetargeter"), Defaults->VisualRetargeter.Get()))
	{
		return false;
	}
	const USkeletalMesh* Source = Defaults->VisualRetargeter->GetPreviewMesh(ERetargetSourceOrTarget::Source);
	const USkeletalMesh* Target = Defaults->VisualRetargeter->GetPreviewMesh(ERetargetSourceOrTarget::Target);
	TestTrue(TEXT("The retargeter source is on BodyMesh's skeleton"), Source && Source->GetSkeleton() == Defaults->BodyMesh->GetSkeleton());
	TestTrue(TEXT("The retargeter target is on VisualBodyMesh's skeleton"), Target && Target->GetSkeleton() == Defaults->VisualBodyMesh->GetSkeleton());
	TestTrue(TEXT("The Guard has its own skeleton"), Defaults->VisualBodyMesh->GetSkeleton() != Defaults->BodyMesh->GetSkeleton());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTGuardVisualMeshFollowsTest, "DarkTouch.Enemy.GuardVisualMeshFollowsAnimation", DTVisualMeshTests::Flags)
bool FDTGuardVisualMeshFollowsTest::RunTest(const FString& Parameters)
{
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, DTVisualMeshTests::GuardClassPath);
	if (!TestNotNull(TEXT("BP_DTEnemy_Guard"), GuardClass) || !GEngine)
	{
		return false;
	}
	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	GameInstance->AddToRoot();
	GameInstance->InitializeStandalone();
	UWorld* World = GameInstance->GetWorld();
	ON_SCOPE_EXIT
	{
		if (World) { World->EndPlay(EEndPlayReason::Quit); }
		GameInstance->Shutdown();
		if (World && GEngine) { GEngine->DestroyWorldContext(World); World->DestroyWorld(false); }
		GameInstance->RemoveFromRoot();
	};
	if (!TestNotNull(TEXT("Test world"), World))
	{
		return false;
	}
	const FURL URL;
	World->SetGameMode(URL);
	World->InitializeActorsForPlay(URL);
	World->BeginPlay();

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADTEnemyCharacter* Guard = World->SpawnActor<ADTEnemyCharacter>(GuardClass, FVector(0.f, 0.f, 150.f), FRotator::ZeroRotator, Params);
	USkeletalMeshComponent* Mesh = Guard ? Guard->GetMesh() : nullptr;
	USkeletalMeshComponent* Visual = Guard ? Guard->GetVisualMesh() : nullptr;
	if (!TestNotNull(TEXT("Guard"), Guard) || !TestNotNull(TEXT("Mesh"), Mesh) || !TestNotNull(TEXT("VisualMesh"), Visual))
	{
		return false;
	}
	Visual->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	TestFalse(TEXT("The animation driver is hidden"), Mesh->IsVisible());
	TestTrue(TEXT("The Guard is shown"), Visual->IsVisible());
	TestTrue(TEXT("The Guard mesh is VisualBodyMesh"), Visual->GetSkeletalMeshAsset() == Guard->VisualBodyMesh);
	const URetargetFromParentAnimInstance* Retarget = Cast<URetargetFromParentAnimInstance>(Visual->GetAnimInstance());
	if (!TestNotNull(TEXT("The Guard runs the retarget anim instance"), Retarget))
	{
		return false;
	}
	TestTrue(TEXT("The retarget instance uses VisualRetargeter"), Retarget->Retargeter == Guard->VisualRetargeter);

	auto Tick = [World](int32 Frames)
	{
		for (int32 Frame = 0; Frame < Frames; ++Frame)
		{
			++GFrameCounter;
			World->Tick(LEVELTICK_All, 1.f / 60.f);
		}
	};
	auto CheckJoints = [this, Mesh, Visual](const TCHAR* When)
	{
		for (const TCHAR* Bone : { TEXT("head"), TEXT("hand_r"), TEXT("hand_l"), TEXT("foot_l"), TEXT("foot_r") })
		{
			const float Gap = static_cast<float>(FVector::Dist(Mesh->GetBoneLocation(Bone, EBoneSpaces::WorldSpace), Visual->GetBoneLocation(Bone, EBoneSpaces::WorldSpace)));
			TestTrue(FString::Printf(TEXT("%s: Guard %s within %.0f cm of Manny's (%.1f)"), When, Bone, DTVisualMeshTests::MaxJointGap, Gap),
				Gap < DTVisualMeshTests::MaxJointGap);
		}
	};

	Tick(60);
	TestTrue(TEXT("The retarget found the driver mesh"), Retarget->GetSourceMeshComponent() == Mesh);
	CheckJoints(TEXT("Idle"));
	const float StandingHead = static_cast<float>(Visual->GetBoneLocation(TEXT("head"), EBoneSpaces::WorldSpace).Z);
	const float Ground = static_cast<float>(FMath::Min(Visual->GetBoneLocation(TEXT("foot_l"), EBoneSpaces::WorldSpace).Z,
		Visual->GetBoneLocation(TEXT("foot_r"), EBoneSpaces::WorldSpace).Z));

	// Death: each of its clips plays on the hidden driver, the visible Guard falls with it and ends lying down.
	constexpr float MaxLyingHeadHeight = 40.f; // cm above the standing feet at the end of a death
	if (!TestTrue(TEXT("The Guard has death animations"), Guard->DeathAnimations.Num() > 0))
	{
		return false;
	}
	for (UAnimSequenceBase* Death : Guard->DeathAnimations)
	{
		if (!TestNotNull(TEXT("Death clip"), Death))
		{
			continue;
		}
		Mesh->PlayAnimation(Death, /*bLooping*/ false);
		Tick(FMath::CeilToInt32((Death->GetPlayLength() + 0.5f) * 60.f));
		const FString When = FString::Printf(TEXT("Dead (%s)"), *Death->GetName());
		CheckJoints(*When);
		const float Head = static_cast<float>(Visual->GetBoneLocation(TEXT("head"), EBoneSpaces::WorldSpace).Z);
		TestTrue(FString::Printf(TEXT("%s: the head falls at least %.0f cm (%.1f)"), *When, DTVisualMeshTests::MinDeathHeadDrop, StandingHead - Head),
			StandingHead - Head >= DTVisualMeshTests::MinDeathHeadDrop);
		TestTrue(FString::Printf(TEXT("%s: it ends lying down (head %.1f cm above the feet, max %.0f)"), *When, Head - Ground, MaxLyingHeadHeight),
			Head - Ground <= MaxLyingHeadHeight);
	}
	return true;
}

/** The Guard holds its sword in the right hand and its shield on the left forearm (designer 2026-11-11). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTGuardHoldsWeaponsTest, "DarkTouch.Enemy.GuardHoldsSwordAndShield", DTVisualMeshTests::Flags)
bool FDTGuardHoldsWeaponsTest::RunTest(const FString& Parameters)
{
	constexpr float SwordGripHeight = 87.5f; // cm up the sword: the middle of its grip
	constexpr float MaxGripToHand = 15.f;    // cm from the hand bone
	constexpr float MaxStrapToForearm = 25.f; // cm from the middle of the forearm
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, DTVisualMeshTests::GuardClassPath);
	if (!TestNotNull(TEXT("BP_DTEnemy_Guard"), GuardClass) || !GEngine)
	{
		return false;
	}
	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	GameInstance->AddToRoot();
	GameInstance->InitializeStandalone();
	UWorld* World = GameInstance->GetWorld();
	ON_SCOPE_EXIT
	{
		if (World) { World->EndPlay(EEndPlayReason::Quit); }
		GameInstance->Shutdown();
		if (World && GEngine) { GEngine->DestroyWorldContext(World); World->DestroyWorld(false); }
		GameInstance->RemoveFromRoot();
	};
	if (!TestNotNull(TEXT("Test world"), World))
	{
		return false;
	}
	const FURL URL;
	World->SetGameMode(URL);
	World->InitializeActorsForPlay(URL);
	World->BeginPlay();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADTEnemyCharacter* Guard = World->SpawnActor<ADTEnemyCharacter>(GuardClass, FVector(0.f, 0.f, 150.f), FRotator::ZeroRotator, Params);
	USkeletalMeshComponent* Visual = Guard ? Guard->GetVisualMesh() : nullptr;
	if (!TestNotNull(TEXT("Guard"), Guard) || !TestNotNull(TEXT("VisualMesh"), Visual))
	{
		return false;
	}
	for (int32 Frame = 0; Frame < 10; ++Frame)
	{
		++GFrameCounter;
		World->Tick(LEVELTICK_All, 1.f / 60.f);
	}
	const TArray<TObjectPtr<UStaticMeshComponent>>& Items = Guard->GetHeldItemComponents();
	if (!TestEqual(TEXT("Two held items (sword, shield)"), Items.Num(), 2) || !Items[0] || !Items[1])
	{
		return false;
	}
	const UStaticMeshComponent* Sword = Items[0];
	const UStaticMeshComponent* Shield = Items[1];
	TestTrue(TEXT("The sword follows the visible Guard's right hand"), Sword->GetAttachParent() == Visual && Sword->GetAttachSocketName() == TEXT("hand_r"));
	TestTrue(TEXT("The shield follows the visible Guard's left forearm"), Shield->GetAttachParent() == Visual && Shield->GetAttachSocketName() == TEXT("lowerarm_l"));
	TestTrue(TEXT("The weapons do not collide"), Sword->GetCollisionEnabled() == ECollisionEnabled::NoCollision && Shield->GetCollisionEnabled() == ECollisionEnabled::NoCollision);

	const FVector Grip = Sword->GetComponentTransform().TransformPosition(FVector(0.f, 0.f, SwordGripHeight));
	const float GripGap = static_cast<float>(FVector::Dist(Grip, Visual->GetBoneLocation(TEXT("hand_r"))));
	TestTrue(FString::Printf(TEXT("The sword's grip is in the right hand (%.1f cm, max %.0f)"), GripGap, MaxGripToHand), GripGap <= MaxGripToHand);
	// The blade (toward the tip, local Z 0) leaves the fist on the thumb side, the pommel on the little-finger side.
	const FVector BladeDir = (Sword->GetComponentTransform().TransformPosition(FVector::ZeroVector) - Grip).GetSafeNormal();
	const FVector ThumbSide = (Visual->GetBoneLocation(TEXT("index_01_r")) - Visual->GetBoneLocation(TEXT("pinky_01_r"))).GetSafeNormal();
	const float BladeAlongThumb = static_cast<float>(FVector::DotProduct(BladeDir, ThumbSide));
	TestTrue(FString::Printf(TEXT("The blade points out of the thumb side (cos %.2f)"), BladeAlongThumb), BladeAlongThumb > 0.5f);
	const FVector Forearm = (Visual->GetBoneLocation(TEXT("lowerarm_l")) + Visual->GetBoneLocation(TEXT("hand_l"))) * 0.5;
	const float StrapGap = static_cast<float>(FVector::Dist(Shield->Bounds.Origin, Forearm));
	TestTrue(FString::Printf(TEXT("The shield sits on the left forearm (%.1f cm, max %.0f)"), StrapGap, MaxStrapToForearm), StrapGap <= MaxStrapToForearm);
	// The boss (the shield mesh's +Y, its front) faces away from the Guard's body, the strap side against the arm
	// (designer, 2026-11-11: the first version showed the strap side).
	const FVector Front = Shield->GetComponentTransform().GetUnitAxis(EAxis::Y);
	const FVector Outward = (Shield->Bounds.Origin - Visual->GetBoneLocation(TEXT("spine_03"))).GetSafeNormal();
	const float FrontOut = static_cast<float>(FVector::DotProduct(Front, Outward));
	TestTrue(FString::Printf(TEXT("The shield's boss faces away from the body (cos %.2f)"), FrontOut), FrontOut > 0.3f);
	return true;
}

/** The Guard stands in its sword-and-shield idle (designer, 2026-11-11) through the code-driven anim instance, and its
 *  swings play in one of that instance's slots (otherwise they would never show). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTGuardIdleTest, "DarkTouch.Enemy.GuardIdlesWithSwordAndShield", DTVisualMeshTests::Flags)
bool FDTGuardIdleTest::RunTest(const FString& Parameters)
{
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, DTVisualMeshTests::GuardClassPath);
	const ADTEnemyCharacter* Guard = GuardClass ? GetDefault<ADTEnemyCharacter>(GuardClass) : nullptr;
	if (!TestNotNull(TEXT("BP_DTEnemy_Guard"), Guard) || !TestNotNull(TEXT("BodyMesh"), Guard->BodyMesh.Get()))
	{
		return false;
	}
	UClass* AnimClass = Guard->BodyAnimClass.Get();
	if (!TestTrue(TEXT("BodyAnimClass is a ULayeredCharacterAnimInstance"), AnimClass && AnimClass->IsChildOf(ULayeredCharacterAnimInstance::StaticClass())))
	{
		return false;
	}
	const UCharacterAnimSet* Set = GetDefault<ULayeredCharacterAnimInstance>(AnimClass)->AnimSet.Get();
	if (!TestNotNull(TEXT("AnimSet"), Set) || !TestNotNull(TEXT("Idle"), Set->Idle.Sequence.Get()))
	{
		return false;
	}
	TestEqual(TEXT("The idle is the sword-and-shield idle"), Set->Idle.Sequence->GetName(), FString(TEXT("A_Guard_Idle")));
	// Running forward (and on the front diagonals) is the sword-and-shield run (designer, 2026-11-11).
	for (const FCharacterRunDirection& Direction : Set->RunDirections)
	{
		if (FMath::Abs(Direction.Angle) <= 45.f)
		{
			TestEqual(FString::Printf(TEXT("Run at %.0f deg is the sword-and-shield run"), Direction.Angle),
				Direction.Sequence ? Direction.Sequence->GetName() : FString(TEXT("none")), FString(TEXT("A_Guard_Run")));
		}
	}
	TestTrue(TEXT("The swings play in a slot of the anim instance"), Guard->AnimSlot == Set->FullBodySlot || Guard->AnimSlot == Set->UpperBodySlot);
	TArray<UAnimSequence*> Wrong;
	Set->GetSequencesNotOnSkeleton(Guard->BodyMesh->GetSkeleton(), Wrong);
	TestEqual(TEXT("Every clip is on the Guard's animation skeleton"), Wrong.Num(), 0);

	// In a world, standing still, the Guard really plays it: its right hand leaves the reference pose (A-pose).
	constexpr float MinHandOffRefPose = 10.f; // cm
	if (!GEngine)
	{
		return false;
	}
	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	GameInstance->AddToRoot();
	GameInstance->InitializeStandalone();
	UWorld* World = GameInstance->GetWorld();
	ON_SCOPE_EXIT
	{
		if (World) { World->EndPlay(EEndPlayReason::Quit); }
		GameInstance->Shutdown();
		if (World && GEngine) { GEngine->DestroyWorldContext(World); World->DestroyWorld(false); }
		GameInstance->RemoveFromRoot();
	};
	if (!TestNotNull(TEXT("Test world"), World))
	{
		return false;
	}
	const FURL URL;
	World->SetGameMode(URL);
	World->InitializeActorsForPlay(URL);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	AStaticMeshActor* Floor = World->SpawnActor<AStaticMeshActor>(FVector::ZeroVector, FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Cube"), Cube) || !TestNotNull(TEXT("Floor"), Floor) || !Floor->GetStaticMeshComponent())
	{
		return false;
	}
	Floor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
	Floor->GetStaticMeshComponent()->SetStaticMesh(Cube);
	Floor->SetActorScale3D(FVector(200.f, 200.f, 1.f));
	ADTEnemyCharacter* Spawned = World->SpawnActor<ADTEnemyCharacter>(GuardClass, FVector(0.f, 0.f, 150.f), FRotator::ZeroRotator, Params);
	USkeletalMeshComponent* Mesh = Spawned ? Spawned->GetMesh() : nullptr;
	USkeletalMeshComponent* Visual = Spawned ? Spawned->GetVisualMesh() : nullptr;
	if (!TestNotNull(TEXT("Guard"), Spawned) || !TestNotNull(TEXT("Mesh"), Mesh) || !TestNotNull(TEXT("VisualMesh"), Visual))
	{
		return false;
	}
	// A Guard placed in the level reaches play like this: built before play starts, then its visible mesh gets a fresh
	// retarget anim instance (no retargeter) when the level is copied into the play world, without OnConstruction.
	Visual->SetAnimInstanceClass(nullptr);
	Visual->SetAnimInstanceClass(URetargetFromParentAnimInstance::StaticClass());
	World->BeginPlay();
	for (int32 Frame = 0; Frame < 60; ++Frame)
	{
		++GFrameCounter;
		World->Tick(LEVELTICK_All, 1.f / 60.f);
	}
	const ULayeredCharacterAnimInstance* Anim = Cast<ULayeredCharacterAnimInstance>(Mesh->GetAnimInstance());
	if (!TestNotNull(TEXT("The Guard runs the layered anim instance"), Anim))
	{
		return false;
	}
	const UAnimSequence* Playing = Anim->GetCurrentLocomotionClip();
	TestEqual(TEXT("Standing still, the Guard plays A_Guard_Idle"), Playing ? Playing->GetName() : FString(TEXT("none")), FString(TEXT("A_Guard_Idle")));
	const int32 Hand = Mesh->GetBoneIndex(TEXT("hand_r"));
	if (!TestTrue(TEXT("hand_r exists"), Hand != INDEX_NONE))
	{
		return false;
	}
	const FVector Posed = Mesh->GetBoneTransform(Hand, FTransform::Identity).GetLocation();
	const FVector Ref = FAnimationRuntime::GetComponentSpaceTransformRefPose(Mesh->GetSkeletalMeshAsset()->GetRefSkeleton(), Hand).GetLocation();
	const float Off = static_cast<float>(FVector::Dist(Posed, Ref));
	TestTrue(FString::Printf(TEXT("The right hand is posed by the idle (%.1f cm from the A-pose, min %.0f)"), Off, MinHandOffRefPose), Off >= MinHandOffRefPose);
	// The player sees the visible mesh: it must copy that pose, not stay in its own A-pose.
	const int32 VisualHand = Visual->GetBoneIndex(TEXT("hand_r"));
	if (!TestTrue(TEXT("Visible hand_r exists"), VisualHand != INDEX_NONE))
	{
		return false;
	}
	const FVector VisualPosed = Visual->GetBoneTransform(VisualHand, FTransform::Identity).GetLocation();
	const FVector VisualRef = FAnimationRuntime::GetComponentSpaceTransformRefPose(Visual->GetSkeletalMeshAsset()->GetRefSkeleton(), VisualHand).GetLocation();
	const float VisualOff = static_cast<float>(FVector::Dist(VisualPosed, VisualRef));
	TestTrue(FString::Printf(TEXT("The visible Guard copies the idle (%.1f cm from its A-pose, min %.0f)"), VisualOff, MinHandOffRefPose), VisualOff >= MinHandOffRefPose);
	return true;
}

/** Rule: the blade meets the target when the damage lands (after the Guard's AttackWindup). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTGuardAttackTimingTest, "DarkTouch.Enemy.GuardSwingHitsWhenTheDamageLands", DTVisualMeshTests::Flags)
bool FDTGuardAttackTimingTest::RunTest(const FString& Parameters)
{
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, DTVisualMeshTests::GuardClassPath);
	const ADTEnemyCharacter* Guard = GuardClass ? GetDefault<ADTEnemyCharacter>(GuardClass) : nullptr;
	if (!TestNotNull(TEXT("BP_DTEnemy_Guard"), Guard) || !TestNotNull(TEXT("Definition"), Guard->Definition.Get()))
	{
		return false;
	}
	const float Windup = Guard->Definition->AttackWindup;
	TestEqual(TEXT("Two sword-and-shield swings"), Guard->AttackAnimations.Num(), 2);
	for (const FDTEnemyAttackAnimation& Attack : Guard->AttackAnimations)
	{
		if (!TestNotNull(TEXT("Swing clip"), Attack.Animation.Get()))
		{
			continue;
		}
		const FString Name = Attack.Animation->GetName();
		TestTrue(FString::Printf(TEXT("%s: the hit is inside the clip"), *Name), Attack.HitTime > 0.f && Attack.HitTime < Attack.Animation->GetPlayLength());
		const float Rate = Guard->GetAttackPlayRate(Attack);
		const bool bClamped = FMath::IsNearlyEqual(Rate, Guard->MinAttackPlayRate) || FMath::IsNearlyEqual(Rate, Guard->MaxAttackPlayRate);
		TestTrue(FString::Printf(TEXT("%s: blade hits at %.2f s, damage at %.2f s (rate %.2f)"), *Name, Attack.HitTime / Rate, Windup, Rate),
			bClamped || FMath::IsNearlyEqual(Attack.HitTime / Rate, Windup, 0.01f));
	}
	return true;
}

/** Rule (art direction, designer 2026-11-11): a living enemy shows no rank on its body; once its corpse lies still, a
 *  faint aura in its rank's colours lights up on it (outline + mist) and fades in; it goes when the enemy is reset. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTCorpseRankAuraTest, "DarkTouch.Enemy.CorpseShowsItsRankAura", DTVisualMeshTests::Flags)
bool FDTCorpseRankAuraTest::RunTest(const FString& Parameters)
{
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, DTVisualMeshTests::GuardClassPath);
	const ADTEnemyCharacter* Defaults = GuardClass ? GetDefault<ADTEnemyCharacter>(GuardClass) : nullptr;
	if (!TestNotNull(TEXT("BP_DTEnemy_Guard"), Defaults) || !TestNotNull(TEXT("RankStyle"), Defaults->RankStyle.Get()) || !GEngine)
	{
		return false;
	}
	const UDTRankStyle* Style = Defaults->RankStyle;
	TestNotNull(TEXT("Corpse outline material"), Style->CorpseRimMaterial.Get());
	TestNotNull(TEXT("Corpse mist system"), Style->CorpseMistSystem.Get());
	// Rank colours (art direction): Ace is a dark aura with a bright (silver) edge, General a red one with a dark edge.
	TestTrue(TEXT("Ace: dark aura, bright edge"), Style->Ace.AuraColor.GetLuminance() < 0.1f && Style->Ace.EdgeColor.GetLuminance() > 0.4f);
	TestTrue(TEXT("General: red aura, dark edge"), Style->General.AuraColor.R > 2.f * Style->General.AuraColor.G && Style->General.EdgeColor.GetLuminance() < 0.1f);
	TestTrue(TEXT("Shadow: green aura"), Style->Shadow.AuraColor.G > Style->Shadow.AuraColor.R && Style->Shadow.AuraColor.G > Style->Shadow.AuraColor.B);
	TestTrue(TEXT("Shadow's green is not the arm's cyan (little blue)"), Style->Shadow.AuraColor.B < 0.5f * Style->Shadow.AuraColor.G);
	// Without this flag the engine draws its default material instead of the outline on a skeletal mesh.
	const UMaterial* RimBase = Style->CorpseRimMaterial ? Style->CorpseRimMaterial->GetMaterial() : nullptr;
	TestTrue(TEXT("The outline material is usable on skeletal meshes"), RimBase && RimBase->GetUsageByFlag(MATUSAGE_SkeletalMesh));
	TestTrue(TEXT("Asset: purple aura"), Style->Asset.AuraColor.R > Style->Asset.AuraColor.G && Style->Asset.AuraColor.B > Style->Asset.AuraColor.G);

	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	GameInstance->AddToRoot();
	GameInstance->InitializeStandalone();
	UWorld* World = GameInstance->GetWorld();
	ON_SCOPE_EXIT
	{
		if (World) { World->EndPlay(EEndPlayReason::Quit); }
		GameInstance->Shutdown();
		if (World && GEngine) { GEngine->DestroyWorldContext(World); World->DestroyWorld(false); }
		GameInstance->RemoveFromRoot();
	};
	if (!TestNotNull(TEXT("Test world"), World))
	{
		return false;
	}
	const FURL URL;
	World->SetGameMode(URL);
	World->InitializeActorsForPlay(URL);
	World->BeginPlay();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.bDeferConstruction = true;
	ADTEnemyCharacter* Guard = World->SpawnActor<ADTEnemyCharacter>(GuardClass, FVector(0.f, 0.f, 150.f), FRotator::ZeroRotator, Params);
	if (!TestNotNull(TEXT("Guard"), Guard))
	{
		return false;
	}
	Guard->Rank = EDTRank::Ace;
	Guard->FinishSpawning(FTransform(FVector(0.f, 0.f, 150.f)));
	USkeletalMeshComponent* Visual = Guard->GetVisualMesh();
	auto Tick = [World](float Seconds)
	{
		for (float Time = 0.f; Time < Seconds; Time += 1.f / 30.f)
		{
			++GFrameCounter;
			World->Tick(LEVELTICK_All, 1.f / 30.f);
		}
	};
	Tick(0.5f);
	TestFalse(TEXT("Alive: no aura"), Guard->IsCorpseAuraShown());
	TestTrue(TEXT("Alive: no overlay on the body"), Visual && Visual->GetOverlayMaterial() == nullptr);

	UGameplayStatics::ApplyDamage(Guard, 100000.f, nullptr, nullptr, UDamageType::StaticClass());
	TestTrue(TEXT("Dead"), Guard->IsDead());
	TestFalse(TEXT("Still falling: no aura yet"), Guard->IsCorpseAuraShown());
	Tick(4.1f + Style->AuraDelay + Style->AuraFadeInTime + 0.5f); // The longest death clip is 3.9 s.
	TestTrue(TEXT("Lying: the aura shows"), Guard->IsCorpseAuraShown());
	TestEqual(TEXT("Faded in"), Guard->GetCorpseAuraFade(), 1.f);
	const UMaterialInstanceDynamic* Rim = Visual ? Cast<UMaterialInstanceDynamic>(Visual->GetOverlayMaterial()) : nullptr;
	if (TestNotNull(TEXT("Outline overlay on the visible corpse"), Rim))
	{
		FLinearColor Color, Edge;
		Rim->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("AuraColor")), Color);
		Rim->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("EdgeColor")), Edge);
		TestTrue(TEXT("Outline in the Ace colours"), Color.Equals(Style->Ace.AuraColor) && Edge.Equals(Style->Ace.EdgeColor));
	}
	const UNiagaraComponent* Mist = Guard->GetCorpseMist();
	if (TestNotNull(TEXT("Mist component"), Mist))
	{
		TestTrue(TEXT("The mist is attached to the visible corpse"), Mist->GetAttachParent() == Visual);
		TestTrue(TEXT("The mist runs the corpse mist system"), Mist->GetAsset() == Style->CorpseMistSystem);
		if (FApp::CanEverRender())
		{
			TestTrue(TEXT("The mist is active"), Mist->IsActive());
		}
		else
		{
			// Niagara never activates without rendering (-nullrhi): run-tests.ps1 -WithRendering checks it.
			AddInfo(TEXT("No rendering: the corpse mist is not simulated here (run-tests.ps1 -WithRendering checks it)."));
		}
	}
	// The tongues are born only on the body's bones (designer, 2026-11-11: one now and then spawned metres away). Every
	// mist emitter samples a filtered bone list; each bone exists on the visible corpse and lies on the body, near its
	// pelvis. root and ik_* would fail: the retarget never moves them, they stay standing where the Guard died.
	const USkeletalMesh* CorpseMesh = Visual ? Visual->GetSkeletalMeshAsset() : nullptr;
	const FVector Pelvis = Visual ? Visual->GetBoneLocation(TEXT("pelvis")) : FVector::ZeroVector;
	if (Style->CorpseMistSystem && TestNotNull(TEXT("Visible corpse mesh"), CorpseMesh))
	{
		for (const FNiagaraEmitterHandle& Handle : Style->CorpseMistSystem->GetEmitterHandles())
		{
			const FVersionedNiagaraEmitterData* Emitter = Handle.GetEmitterData();
			if (!Handle.GetIsEnabled() || !Emitter)
			{
				continue;
			}
			TArray<UNiagaraScript*> Scripts;
			Emitter->GetScripts(Scripts, false);
			TArray<FName> Bones;
			for (const UNiagaraScript* Script : Scripts)
			{
				for (const FNiagaraScriptDataInterfaceInfo& Info : Script ? Script->GetCachedDefaultDataInterfaces() : TConstArrayView<FNiagaraScriptDataInterfaceInfo>())
				{
					if (const UNiagaraDataInterfaceSkeletalMesh* Skin = Cast<UNiagaraDataInterfaceSkeletalMesh>(Info.DataInterface))
					{
						Bones.Append(Skin->FilteredBones);
					}
				}
			}
			const FString Name = Handle.GetName().ToString();
			TestTrue(FString::Printf(TEXT("%s samples a filtered list of body bones"), *Name), Bones.Num() > 0);
			for (const FName Bone : Bones)
			{
				const FString BoneName = Bone.ToString();
				TestFalse(FString::Printf(TEXT("%s: %s is not root or an ik bone"), *Name, *BoneName), BoneName == TEXT("root") || BoneName.StartsWith(TEXT("ik_")));
				if (TestTrue(FString::Printf(TEXT("%s: %s exists on the corpse"), *Name, *BoneName), CorpseMesh->GetRefSkeleton().FindBoneIndex(Bone) != INDEX_NONE))
				{
					const float Distance = FVector::Dist(Visual->GetBoneLocation(Bone), Pelvis);
					TestTrue(FString::Printf(TEXT("%s: %s lies on the body (%.0f cm from the pelvis)"), *Name, *BoneName, Distance), Distance < 120.f);
				}
			}
		}
	}

	Guard->ResetEnemy();
	TestFalse(TEXT("Reset: the aura is gone"), Guard->IsCorpseAuraShown());
	TestTrue(TEXT("Reset: no overlay"), Visual && Visual->GetOverlayMaterial() == nullptr);
	TestNull(TEXT("Reset: no mist"), Guard->GetCorpseMist());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
