#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AIController.h"
#include "AnimNotify_CastRelease.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "SpellDefinition.h"
#include "Animation/Skeleton.h"
#include "CharacterAnimSet.h"
#include "DTPlayerCharacter.h"
#include "DTPlayerConfig.h"
#include "LayeredCharacterAnimInstance.h"
#include "ClassicCharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "UObject/Package.h"

/**
 * Player animations, week 1 (W1-ANIM-46). Movement is code-driven (640 cm/s), clips play in place, the run play
 * rate follows the speed, casts and hit reacts play on the upper body, hit reacts never move the character (canon).
 */
namespace DTAnimationTests
{
	constexpr EAutomationTestFlags DTAnimTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
	const TCHAR* AnimSetPath = TEXT("/Game/DarkTouch/Data/DA_PlayerAnimSet.DA_PlayerAnimSet");
	const TCHAR* AnimClassPath = TEXT("/Game/DarkTouch/Blueprints/ABP_DTPlayer.ABP_DTPlayer_C");
	const TCHAR* PlayerClassPath = TEXT("/Game/DarkTouch/Blueprints/BP_DTPlayerCharacter.BP_DTPlayerCharacter_C");
	const TCHAR* PlayerConfigPath = TEXT("/Game/DarkTouch/Data/DA_PlayerConfig.DA_PlayerConfig");
	const TCHAR* MannySkeletonPath = TEXT("/Game/Characters/Mannequins/Meshes/SK_Mannequin.SK_Mannequin");

	constexpr float RunSpeed = 640.f;           // canon: run, strafe and backward 640 cm/s.
	constexpr float RunFNativeSpeed = 600.f;    // MF_Unarmed_Jog_Fwd root motion speed (verify_anims.py; basic locomotion, 2026-11-02).
	constexpr float ExpectedRunFRate = 1.0667f; // 640 / 600.
	constexpr float MaxReactDrift = 1.f;        // cm: a hit react must not move the root.

	UCharacterAnimSet* LoadAnimSet(FAutomationTestBase& Test)
	{
		UCharacterAnimSet* Set = LoadObject<UCharacterAnimSet>(nullptr, AnimSetPath);
		Test.TestNotNull(TEXT("DA_PlayerAnimSet"), Set);
		return Set;
	}

	FString ClipName(const UAnimSequence* Sequence)
	{
		return Sequence ? Sequence->GetName() : TEXT("<none>");
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTAnimSetCompleteTest, "DarkTouch.Animation.AnimSetComplete", DTAnimationTests::DTAnimTestFlags)
bool FDTAnimSetCompleteTest::RunTest(const FString& Parameters)
{
	UCharacterAnimSet* Set = DTAnimationTests::LoadAnimSet(*this);
	const USkeleton* Manny = LoadObject<USkeleton>(nullptr, DTAnimationTests::MannySkeletonPath);
	if (!Set || !TestNotNull(TEXT("Manny skeleton"), Manny))
	{
		return false;
	}
	TArray<FString> Missing;
	Set->GetMissingEntries(Missing);
	TestEqual(FString::Printf(TEXT("Every required slot is assigned (missing: %s)"), *FString::Join(Missing, TEXT(", "))), Missing.Num(), 0);

	TArray<UAnimSequence*> Wrong;
	Set->GetSequencesNotOnSkeleton(Manny, Wrong);
	for (const UAnimSequence* Sequence : Wrong)
	{
		AddError(FString::Printf(TEXT("%s is not on Manny's skeleton"), *DTAnimationTests::ClipName(Sequence)));
	}
	TArray<UAnimSequence*> All;
	Set->GetAllSequences(All);
	TestTrue(TEXT("The set references clips"), All.Num() > 0);

	TestEqual(TEXT("Upper-body slot name"), Set->UpperBodySlot, FName(TEXT("UpperBody")));
	TestEqual(TEXT("Upper body starts at spine_01"), Set->UpperBodyRootBone, FName(TEXT("spine_01")));
	TestTrue(TEXT("Upper-body root bone exists on Manny"), Manny->GetReferenceSkeleton().FindBoneIndex(Set->UpperBodyRootBone) != INDEX_NONE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTAnimPlayRateTest, "DarkTouch.Animation.RunPlayRateFromSpeed", DTAnimationTests::DTAnimTestFlags)
bool FDTAnimPlayRateTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("640 cm/s on a 600 cm/s clip plays at x1.07"), ULayeredCharacterAnimInstance::ComputePlayRate(DTAnimationTests::RunSpeed, DTAnimationTests::RunFNativeSpeed, 0.1f, 5.f), DTAnimationTests::ExpectedRunFRate, 0.005f);
	TestEqual(TEXT("Clamped to the max"), ULayeredCharacterAnimInstance::ComputePlayRate(1000.f, 100.f, 0.5f, 2.f), 2.f, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("Clamped to the min"), ULayeredCharacterAnimInstance::ComputePlayRate(10.f, 100.f, 0.5f, 2.f), 0.5f, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("No native speed = rate 1"), ULayeredCharacterAnimInstance::ComputePlayRate(640.f, 0.f, 0.5f, 2.f), 1.f, KINDA_SMALL_NUMBER);

	// With the real data: the forward run at the player's run speed.
	UCharacterAnimSet* Set = DTAnimationTests::LoadAnimSet(*this);
	const UDTPlayerConfig* Config = LoadObject<UDTPlayerConfig>(nullptr, DTAnimationTests::PlayerConfigPath);
	if (!Set || !TestNotNull(TEXT("DA_PlayerConfig"), Config))
	{
		return false;
	}
	const int32 Forward = ULayeredCharacterAnimInstance::SelectRunDirection(0.f, Set->RunDirections);
	if (!TestTrue(TEXT("A forward run clip"), Set->RunDirections.IsValidIndex(Forward)))
	{
		return false;
	}
	const FCharacterRunDirection& Run = Set->RunDirections[Forward];
	TestEqual(TEXT("Forward run native speed is Jog_Fwd's 600 cm/s"), Run.NativeSpeed, DTAnimationTests::RunFNativeSpeed, 0.5f);
	TestEqual(TEXT("Player run speed 640 -> forward run x1.07"),
		ULayeredCharacterAnimInstance::ComputePlayRate(Config->MaxWalkSpeed, Run.NativeSpeed, Set->MinRunPlayRate, Set->MaxRunPlayRate), DTAnimationTests::ExpectedRunFRate, 0.005f);
	// Forward and strafe clips (the backward ones only play when the turn-around is off) keep the real ratio.
	for (const FCharacterRunDirection& Direction : Set->RunDirections)
	{
		if (FMath::Abs(Direction.Angle) > 90.f)
		{
			continue;
		}
		const float Rate = ULayeredCharacterAnimInstance::ComputePlayRate(Config->MaxWalkSpeed, Direction.NativeSpeed, Set->MinRunPlayRate, Set->MaxRunPlayRate);
		TestEqual(FString::Printf(TEXT("%s is not clamped at 640 cm/s (rate %.2f)"), *DTAnimationTests::ClipName(Direction.Sequence), Rate), Rate, Config->MaxWalkSpeed / Direction.NativeSpeed, 0.005f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTAnimDirectionTest, "DarkTouch.Animation.RunDirectionSelectsClip", DTAnimationTests::DTAnimTestFlags)
bool FDTAnimDirectionTest::RunTest(const FString& Parameters)
{
	// Movement angle relative to the facing.
	const FRotator FacingNorth(0.f, 0.f, 0.f);
	TestEqual(TEXT("Moving forward = 0"), ULayeredCharacterAnimInstance::ComputeLocalMoveAngle(FVector(640.f, 0.f, 0.f), FacingNorth), 0.f, 0.01f);
	TestEqual(TEXT("Moving right = 90"), ULayeredCharacterAnimInstance::ComputeLocalMoveAngle(FVector(0.f, 640.f, 0.f), FacingNorth), 90.f, 0.01f);
	TestEqual(TEXT("Moving left = -90"), ULayeredCharacterAnimInstance::ComputeLocalMoveAngle(FVector(0.f, -640.f, 0.f), FacingNorth), -90.f, 0.01f);
	TestEqual(TEXT("Facing 90, moving +Y = forward"), ULayeredCharacterAnimInstance::ComputeLocalMoveAngle(FVector(0.f, 640.f, 0.f), FRotator(0.f, 90.f, 0.f)), 0.f, 0.01f);

	UCharacterAnimSet* Set = DTAnimationTests::LoadAnimSet(*this);
	if (!Set)
	{
		return false;
	}
	struct FCase { float Angle; const TCHAR* Expected; };
	const FCase Cases[] = {
		{ 0.f, TEXT("MF_Unarmed_Jog_Fwd") },
		{ 10.f, TEXT("MF_Unarmed_Jog_Fwd") },
		{ 45.f, TEXT("MF_Unarmed_Jog_Fwd_Right") },
		{ -45.f, TEXT("MF_Unarmed_Jog_Fwd_Left") },
		{ 90.f, TEXT("MF_Unarmed_Jog_Right") },
		{ -90.f, TEXT("MF_Unarmed_Jog_Left") },
		{ 135.f, TEXT("MF_Unarmed_Jog_Bwd_Right") },
		{ -135.f, TEXT("MF_Unarmed_Jog_Bwd_Left") },
		{ 180.f, TEXT("MF_Unarmed_Jog_Bwd") },
		{ -179.f, TEXT("MF_Unarmed_Jog_Bwd") },
	};
	for (const FCase& Case : Cases)
	{
		const int32 Index = ULayeredCharacterAnimInstance::SelectRunDirection(Case.Angle, Set->RunDirections);
		const FString Got = Set->RunDirections.IsValidIndex(Index) ? DTAnimationTests::ClipName(Set->RunDirections[Index].Sequence) : TEXT("<none>");
		TestEqual(FString::Printf(TEXT("Angle %.0f plays %s"), Case.Angle, Case.Expected), Got, FString(Case.Expected));
	}
	TestEqual(TEXT("No directions = none"), ULayeredCharacterAnimInstance::SelectRunDirection(0.f, TArray<FCharacterRunDirection>()), static_cast<int32>(INDEX_NONE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTAnimHitDirectionTest, "DarkTouch.Animation.HitReactFromHitDirection", DTAnimationTests::DTAnimTestFlags)
bool FDTAnimHitDirectionTest::RunTest(const FString& Parameters)
{
	const FRotator Facing(0.f, 90.f, 0.f); // facing +Y
	TestEqual(TEXT("Hit from ahead = Front"), ULayeredCharacterAnimInstance::ClassifyHitDirection(FVector(0.f, 100.f, 0.f), Facing), ECharacterHitDirection::Front);
	TestEqual(TEXT("Hit from behind = Back"), ULayeredCharacterAnimInstance::ClassifyHitDirection(FVector(0.f, -100.f, 0.f), Facing), ECharacterHitDirection::Back);
	TestEqual(TEXT("Hit from the right = Right"), ULayeredCharacterAnimInstance::ClassifyHitDirection(FVector(-100.f, 0.f, 0.f), Facing), ECharacterHitDirection::Right);
	TestEqual(TEXT("Hit from the left = Left"), ULayeredCharacterAnimInstance::ClassifyHitDirection(FVector(100.f, 0.f, 0.f), Facing), ECharacterHitDirection::Left);
	TestEqual(TEXT("Unknown source = Front"), ULayeredCharacterAnimInstance::ClassifyHitDirection(FVector::ZeroVector, Facing), ECharacterHitDirection::Front);
	TestEqual(TEXT("Height is ignored"), ULayeredCharacterAnimInstance::ClassifyHitDirection(FVector(0.f, 10.f, 500.f), Facing), ECharacterHitDirection::Front);

	UCharacterAnimSet* Set = DTAnimationTests::LoadAnimSet(*this);
	if (!Set)
	{
		return false;
	}
	struct FCase { ECharacterHitDirection Direction; const TCHAR* Expected; };
	const FCase Cases[] = {
		{ ECharacterHitDirection::Front, TEXT("A_Player_HitReact_Small_Front") },
		{ ECharacterHitDirection::Right, TEXT("A_Player_HitReact_Small_Right") },
		{ ECharacterHitDirection::Back, TEXT("A_Player_HitReact_Small_Back") },
		{ ECharacterHitDirection::Left, TEXT("A_Player_HitReact_Small_Left") },
	};
	for (const FCase& Case : Cases)
	{
		const FCharacterSlotAction& React = Set->GetHitReact(Case.Direction);
		const FString Got = React.Variants.Num() > 0 ? DTAnimationTests::ClipName(React.Variants[0]) : TEXT("<none>");
		TestEqual(FString::Printf(TEXT("%s react"), Case.Expected), Got, FString(Case.Expected));
		for (const TObjectPtr<UAnimSequence>& Variant : React.Variants)
		{
			TestFalse(FString::Printf(TEXT("%s is a Small react, never Large (canon)"), *DTAnimationTests::ClipName(Variant)), DTAnimationTests::ClipName(Variant).Contains(TEXT("Large")));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTAnimReactNoRootMotionTest, "DarkTouch.Animation.HitReactNeverMovesCharacter", DTAnimationTests::DTAnimTestFlags)
bool FDTAnimReactNoRootMotionTest::RunTest(const FString& Parameters)
{
	UClass* AnimClass = LoadClass<ULayeredCharacterAnimInstance>(nullptr, DTAnimationTests::AnimClassPath);
	UCharacterAnimSet* Set = DTAnimationTests::LoadAnimSet(*this);
	if (!TestNotNull(TEXT("ABP_DTPlayer"), AnimClass) || !Set)
	{
		return false;
	}
	const ULayeredCharacterAnimInstance* AnimDefaults = GetDefault<ULayeredCharacterAnimInstance>(AnimClass);
	TestEqual(TEXT("The anim Blueprint ignores root motion"), AnimDefaults->RootMotionMode.GetValue(), ERootMotionMode::IgnoreRootMotion);
	TestTrue(TEXT("The anim Blueprint uses DA_PlayerAnimSet"), AnimDefaults->AnimSet == Set);
	TestTrue(TEXT("The root bone is locked (no clip moves the mesh)"), Set->bLockRootBone);

	const FCharacterSlotAction* Reacts[] = { &Set->HitReactFront, &Set->HitReactRight, &Set->HitReactBack, &Set->HitReactLeft, &Set->HitReactHead };
	for (const FCharacterSlotAction* React : Reacts)
	{
		for (const TObjectPtr<UAnimSequence>& Variant : React->Variants)
		{
			if (!Variant)
			{
				continue;
			}
			TestFalse(FString::Printf(TEXT("%s has root motion disabled"), *DTAnimationTests::ClipName(Variant)), Variant->bEnableRootMotion);
			const FAnimExtractContext Extract(0.0, true);
			const FVector Drift = Variant->ExtractRootMotionFromRange(0.0, Variant->GetPlayLength(), Extract).GetTranslation();
			TestTrue(FString::Printf(TEXT("%s root moves less than %.0f cm (%.2f)"), *DTAnimationTests::ClipName(Variant), DTAnimationTests::MaxReactDrift, Drift.Size()), Drift.Size() < DTAnimationTests::MaxReactDrift);
		}
	}

	// Reacts play on the upper body only.
	TestEqual(TEXT("Reacts and casts share the upper-body slot"), Set->UpperBodySlot, FName(TEXT("UpperBody")));
	TestNotEqual(TEXT("The stun uses its own full-body slot"), Set->FullBodySlot, Set->UpperBodySlot);

	// The player uses this anim Blueprint.
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, DTAnimationTests::PlayerClassPath);
	if (TestNotNull(TEXT("BP_DTPlayerCharacter"), PlayerClass))
	{
		TestTrue(TEXT("BP_DTPlayerCharacter uses ABP_DTPlayer"), GetDefault<ADTPlayerCharacter>(PlayerClass)->BodyAnimClass == AnimClass);
	}
	return true;
}

/**
 * The real player Blueprint in a game world, its anim Blueprint evaluated every frame: the layers and slots
 * produce a pose (no crash), the cast shows on the arm, a hit react never moves the character, the stun blocks reacts.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTAnimRuntimeTest, "DarkTouch.Animation.RuntimeLayersAndSlots", DTAnimationTests::DTAnimTestFlags)
bool FDTAnimRuntimeTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, DTAnimationTests::PlayerClassPath);
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UCharacterAnimSet* Set = DTAnimationTests::LoadAnimSet(*this);
	if (!TestNotNull(TEXT("Player Blueprint"), PlayerClass) || !TestNotNull(TEXT("Cube"), Cube) || !Set || !GEngine)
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

	AStaticMeshActor* Floor = World->SpawnActor<AStaticMeshActor>(FVector::ZeroVector, FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Floor"), Floor) || !Floor->GetStaticMeshComponent())
	{
		return false;
	}
	Floor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
	Floor->GetStaticMeshComponent()->SetStaticMesh(Cube);
	Floor->SetActorScale3D(FVector(200.f, 200.f, 1.f));

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADTPlayerCharacter* Player = World->SpawnActor<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 150.f), FRotator::ZeroRotator, Params);
	UClassicCharacterMovementComponent* Move = Player ? Cast<UClassicCharacterMovementComponent>(Player->GetCharacterMovement()) : nullptr;
	USkeletalMeshComponent* Mesh = Player ? Player->GetMesh() : nullptr;
	if (!TestNotNull(TEXT("Player"), Player) || !TestNotNull(TEXT("Movement"), Move) || !TestNotNull(TEXT("Mesh"), Mesh))
	{
		return false;
	}
	Move->bRunPhysicsWithNoController = true;
	Move->SetDefaultMovementMode();
	Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	ULayeredCharacterAnimInstance* Anim = Cast<ULayeredCharacterAnimInstance>(Mesh->GetAnimInstance());
	if (!TestNotNull(TEXT("The player runs the layered anim instance"), Anim))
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
	const FName HandBone(TEXT("hand_r"));
	const FName RootBone(TEXT("root"));

	// Idle on the ground.
	Tick(60);
	TestEqual(TEXT("Grounded"), Anim->GetLocomotionState(), ECharacterLocomotionState::Ground);
	TestTrue(TEXT("Standing still plays the idle"), Anim->GetCurrentLocomotionClip() == Set->Idle.Sequence);
	const FVector IdleHand = Mesh->GetBoneLocation(HandBone, EBoneSpaces::ComponentSpace);
	TestFalse(TEXT("The pose is evaluated (hand not at the origin)"), IdleHand.IsNearlyZero());

	// Cast loop on the upper body.
	Anim->PlayCast(1.5f);
	Tick(30);
	const FVector CastHand = Mesh->GetBoneLocation(HandBone, EBoneSpaces::ComponentSpace);
	TestTrue(FString::Printf(TEXT("The cast loop moves the right hand (%.1f cm)"), FVector::Dist(IdleHand, CastHand)), FVector::Dist(IdleHand, CastHand) > 1.f);
	Anim->PlayCastRelease();
	Tick(30);
	Anim->StopUpperBody();
	Tick(30);

	// Hit reacts: the character and its root never move.
	const FVector Location = Player->GetActorLocation();
	const FVector Directions[] = { FVector(100.f, 0.f, 0.f), FVector(0.f, 100.f, 0.f), FVector(-100.f, 0.f, 0.f), FVector(0.f, -100.f, 0.f) };
	for (const FVector& From : Directions)
	{
		TestTrue(TEXT("A hit react starts"), Anim->PlayHitReact(From));
		for (int32 Frame = 0; Frame < 40; ++Frame)
		{
			Tick(1);
			const FVector Root = Mesh->GetBoneLocation(RootBone, EBoneSpaces::ComponentSpace);
			if (!Root.IsNearlyZero(0.01f))
			{
				AddError(FString::Printf(TEXT("Root bone moved during a hit react: %s"), *Root.ToString()));
				break;
			}
		}
	}
	TestTrue(TEXT("Hit reacts never move the character"), FVector::Dist2D(Location, Player->GetActorLocation()) < 0.1f);

	// Stun: full-body loop, reacts skipped meanwhile.
	Anim->PlayStun();
	Tick(10);
	TestTrue(TEXT("Stun playing"), Anim->IsStunPlaying());
	TestFalse(TEXT("No hit react during the stun"), Anim->PlayHitReact(FVector(100.f, 0.f, 0.f)));
	Anim->StopStun();
	Tick(30);
	TestFalse(TEXT("Stun over"), Anim->IsStunPlaying());

	// Running forward plays the forward run.
	for (int32 Frame = 0; Frame < 30; ++Frame)
	{
		Player->AddMovementInput(FVector::ForwardVector, 1.f);
		Tick(1);
	}
	TestTrue(FString::Printf(TEXT("Running forward plays Jog_Fwd (got %s)"), *DTAnimationTests::ClipName(Anim->GetCurrentLocomotionClip())),
		DTAnimationTests::ClipName(Anim->GetCurrentLocomotionClip()) == TEXT("MF_Unarmed_Jog_Fwd"));
	return true;
}


// ---------------------------------------------------------------------------------------------------------------
// What the player sees (bug report 2026-10-28): the body's visible facing (root bone in world space), not only the
// actor rotation. Locomotion clip really playing, half-turn visible, full facing of the crosshair after a stop, no
// fall pose on the ground after a landing.
// ---------------------------------------------------------------------------------------------------------------

namespace DTAnimationTests
{
	constexpr float AnimFrameTime = 1.f / 60.f;
	constexpr float AnimCameraYaw = 90.f;          // A view that does not look along the spawn facing.
	constexpr float BodyYawTolerance = 2.f;        // deg: the visible body faces the target.
	constexpr int32 SettleFrames = 6;              // 0.1 s at 60 fps: blends and catch-up after the movement turn.
	constexpr float MaxLandRootDrop = 2.f;         // cm: a land clip must not show the character above the ground.

	float AnimYawGap(float A, float B) { return FMath::Abs(FMath::FindDeltaAngleDegrees(A, B)); }
	FVector AnimViewForward(float ViewYaw) { return FRotator(0.f, ViewYaw, 0.f).Vector(); }

	/** A game world with a floor, the real player Blueprint (anim Blueprint ticking every frame) and a controller. */
	struct FAnimWorld
	{
		UGameInstance* GameInstance = nullptr;
		UWorld* World = nullptr;
		ADTPlayerCharacter* Player = nullptr;
		UClassicCharacterMovementComponent* Move = nullptr;
		ULayeredCharacterAnimInstance* Anim = nullptr;
		AAIController* Controller = nullptr;

		bool Init(FAutomationTestBase& Test, float ViewYaw)
		{
			UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, PlayerClassPath);
			UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
			if (!Test.TestNotNull(TEXT("Player Blueprint"), PlayerClass) || !Test.TestNotNull(TEXT("Cube"), Cube) || !GEngine)
			{
				return false;
			}
			GameInstance = NewObject<UGameInstance>(GEngine);
			GameInstance->AddToRoot();
			GameInstance->InitializeStandalone();
			World = GameInstance->GetWorld();
			if (!Test.TestNotNull(TEXT("Test world"), World))
			{
				return false;
			}
			const FURL URL;
			World->SetGameMode(URL);
			World->InitializeActorsForPlay(URL);
			World->BeginPlay();

			AStaticMeshActor* Floor = World->SpawnActor<AStaticMeshActor>(FVector::ZeroVector, FRotator::ZeroRotator);
			if (!Test.TestNotNull(TEXT("Floor"), Floor) || !Floor->GetStaticMeshComponent())
			{
				return false;
			}
			Floor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Floor->GetStaticMeshComponent()->SetStaticMesh(Cube);
			Floor->SetActorScale3D(FVector(200.f, 200.f, 1.f));

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Player = World->SpawnActor<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 150.f), FRotator::ZeroRotator, Params);
			Move = Player ? Cast<UClassicCharacterMovementComponent>(Player->GetCharacterMovement()) : nullptr;
			USkeletalMeshComponent* Mesh = Player ? Player->GetMesh() : nullptr;
			if (!Test.TestNotNull(TEXT("Player"), Player) || !Test.TestNotNull(TEXT("Movement"), Move) || !Test.TestNotNull(TEXT("Mesh"), Mesh))
			{
				return false;
			}
			Move->bRunPhysicsWithNoController = true;
			Move->SetDefaultMovementMode();
			Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
			Anim = Cast<ULayeredCharacterAnimInstance>(Mesh->GetAnimInstance());
			if (!Test.TestNotNull(TEXT("The player runs the layered anim instance"), Anim))
			{
				return false;
			}
			Controller = World->SpawnActor<AAIController>();
			if (!Test.TestNotNull(TEXT("Test controller"), Controller))
			{
				return false;
			}
			Controller->bSetControlRotationFromPawnOrientation = false;
			Controller->Possess(Player);
			Controller->SetControlRotation(FRotator(0.f, ViewYaw, 0.f));
			// Land, face the view, let every blend settle.
			for (int32 Frame = 0; Frame < 300 && !Move->IsMovingOnGround(); ++Frame)
			{
				Tick();
			}
			Tick(60);
			return Test.TestTrue(TEXT("Standing on the floor"), Move->IsMovingOnGround());
		}

		void Tick(int32 Frames = 1)
		{
			for (int32 Frame = 0; Frame < Frames; ++Frame)
			{
				++GFrameCounter;
				World->Tick(LEVELTICK_All, AnimFrameTime);
			}
		}

		void HoldInput(const FVector& Direction, int32 Frames)
		{
			for (int32 Frame = 0; Frame < Frames; ++Frame)
			{
				Player->AddMovementInput(Direction, 1.f);
				Tick();
			}
		}

		float ActorYaw() const { return static_cast<float>(Player->GetActorRotation().Yaw); }
		float BodyYaw() const { return Player->GetBodyWorldYaw(); }
		FString CurrentClipName() const { return ClipName(Anim->GetCurrentLocomotionClip()); }

		/** Frames the movement component needs for a half-turn at its rate, plus 2 frames of margin. */
		int32 HalfTurnFrames() const
		{
			const float PerFrame = Move->TurnAroundRotationRate * AnimFrameTime;
			return PerFrame > 0.f ? FMath::CeilToInt(180.f / PerFrame) + 2 : 2;
		}

		~FAnimWorld()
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTAnimRunClipPlaysTest, "DarkTouch.Animation.RunClipPlaysWhenMoving", DTAnimationTests::DTAnimTestFlags)
bool FDTAnimRunClipPlaysTest::RunTest(const FString& Parameters)
{
	DTAnimationTests::FAnimWorld W;
	UCharacterAnimSet* Set = DTAnimationTests::LoadAnimSet(*this);
	if (!Set || !W.Init(*this, DTAnimationTests::AnimCameraYaw))
	{
		return false;
	}
	TestTrue(TEXT("Run speed is far above the move threshold"), Set->MoveSpeedThreshold < DTAnimationTests::RunSpeed * 0.5f);
	TestTrue(FString::Printf(TEXT("Standing: idle (got %s)"), *W.CurrentClipName()), W.Anim->GetCurrentLocomotionClip() == Set->Idle.Sequence);

	struct FCase { float Angle; const TCHAR* Expected; };
	const FCase Cases[] = { { 0.f, TEXT("MF_Unarmed_Jog_Fwd") }, { 90.f, TEXT("MF_Unarmed_Jog_Right") }, { -90.f, TEXT("MF_Unarmed_Jog_Left") } };
	const FName Foot(TEXT("foot_l"));
	for (const FCase& Case : Cases)
	{
		const FVector Direction = DTAnimationTests::AnimViewForward(DTAnimationTests::AnimCameraYaw + Case.Angle);
		W.HoldInput(Direction, 20);
		const UAnimSequence* Clip = W.Anim->GetCurrentLocomotionClip();
		TestEqual(FString::Printf(TEXT("Moving %.0f deg plays %s"), Case.Angle, Case.Expected), W.CurrentClipName(), FString(Case.Expected));
		TestTrue(FString::Printf(TEXT("%s fully blended in (weight %.2f)"), Case.Expected, W.Anim->GetLocomotionClipWeight(Clip)), W.Anim->GetLocomotionClipWeight(Clip) > 0.99f);

		// The clip advances at speed / native speed, and the legs really move.
		const int32 Index = ULayeredCharacterAnimInstance::SelectRunDirection(Case.Angle, Set->RunDirections);
		const float ExpectedRate = Set->RunDirections.IsValidIndex(Index)
			? ULayeredCharacterAnimInstance::ComputePlayRate(static_cast<float>(W.Move->Velocity.Size2D()), Set->RunDirections[Index].NativeSpeed, Set->MinRunPlayRate, Set->MaxRunPlayRate) : 1.f;
		const float TimeBefore = W.Anim->GetLocomotionClipTime(Clip);
		float MinFootZ = TNumericLimits<float>::Max();
		float MaxFootZ = -TNumericLimits<float>::Max();
		const int32 RateFrames = 6;
		for (int32 Frame = 0; Frame < 40; ++Frame)
		{
			W.HoldInput(Direction, 1);
			if (Frame == RateFrames - 1)
			{
				const float Length = Clip ? Clip->GetPlayLength() : 1.f;
				const float Advanced = FMath::Fmod(W.Anim->GetLocomotionClipTime(Clip) - TimeBefore + Length, Length);
				TestEqual(FString::Printf(TEXT("%s plays at x%.2f"), Case.Expected, ExpectedRate), Advanced, RateFrames * DTAnimationTests::AnimFrameTime * ExpectedRate, 0.01f);
			}
			const float FootZ = static_cast<float>(W.Player->GetMesh()->GetBoneLocation(Foot, EBoneSpaces::ComponentSpace).Z);
			MinFootZ = FMath::Min(MinFootZ, FootZ);
			MaxFootZ = FMath::Max(MaxFootZ, FootZ);
		}
		TestTrue(FString::Printf(TEXT("%s: the left foot lifts while running (%.1f cm)"), Case.Expected, MaxFootZ - MinFootZ), MaxFootZ - MinFootZ > 10.f);
	}

	// Stop: back to the idle.
	W.Tick(DTAnimationTests::SettleFrames + W.HalfTurnFrames());
	TestTrue(FString::Printf(TEXT("Stopped: idle (got %s)"), *W.CurrentClipName()), W.Anim->GetCurrentLocomotionClip() == Set->Idle.Sequence);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTAnimBackwardTurnTest, "DarkTouch.Animation.BackwardRunVisuallyTurnsAround", DTAnimationTests::DTAnimTestFlags)
bool FDTAnimBackwardTurnTest::RunTest(const FString& Parameters)
{
	DTAnimationTests::FAnimWorld W;
	if (!W.Init(*this, DTAnimationTests::AnimCameraYaw))
	{
		return false;
	}
	TestTrue(FString::Printf(TEXT("Standing: the body faces the view (body %.1f, view %.1f)"), W.BodyYaw(), DTAnimationTests::AnimCameraYaw),
		DTAnimationTests::AnimYawGap(W.BodyYaw(), DTAnimationTests::AnimCameraYaw) < DTAnimationTests::BodyYawTolerance);

	const FVector Back = -DTAnimationTests::AnimViewForward(DTAnimationTests::AnimCameraYaw);
	const float MoveYaw = static_cast<float>(Back.Rotation().Yaw);
	const int32 Frames = W.HalfTurnFrames() + DTAnimationTests::SettleFrames;
	float HalfwayBodyGap = 0.f;
	for (int32 Frame = 0; Frame < Frames; ++Frame)
	{
		W.HoldInput(Back, 1);
		if (Frame == W.HalfTurnFrames() / 2)
		{
			HalfwayBodyGap = DTAnimationTests::AnimYawGap(W.BodyYaw(), DTAnimationTests::AnimCameraYaw);
		}
		AddInfo(FString::Printf(TEXT("Frame %d: actor %.1f, body %.1f, offset %.1f, clip %s"), Frame, W.ActorYaw(), W.BodyYaw(), W.Anim->GetBodyYawOffset(), *W.CurrentClipName()));
	}
	TestTrue(FString::Printf(TEXT("Halfway through the turn the body has visibly turned (%.1f deg away from the view)"), HalfwayBodyGap), HalfwayBodyGap > 45.f);
	TestTrue(FString::Printf(TEXT("After %d frames the visible body faces the movement (body %.1f, movement %.1f)"), Frames, W.BodyYaw(), MoveYaw),
		DTAnimationTests::AnimYawGap(W.BodyYaw(), MoveYaw) < DTAnimationTests::BodyYawTolerance);
	TestEqual(TEXT("Turned around, it runs forward (Jog_Fwd, not the backward run)"), W.CurrentClipName(), FString(TEXT("MF_Unarmed_Jog_Fwd")));

	// Keeps facing the movement while the key is held.
	W.HoldInput(Back, 60);
	TestTrue(FString::Printf(TEXT("1 s later: still faces the movement (body %.1f)"), W.BodyYaw()), DTAnimationTests::AnimYawGap(W.BodyYaw(), MoveYaw) < DTAnimationTests::BodyYawTolerance);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTAnimStopFacesCrosshairTest, "DarkTouch.Animation.StopFacesCrosshairFully", DTAnimationTests::DTAnimTestFlags)
bool FDTAnimStopFacesCrosshairTest::RunTest(const FString& Parameters)
{
	DTAnimationTests::FAnimWorld W;
	UCharacterAnimSet* Set = DTAnimationTests::LoadAnimSet(*this);
	if (!Set || !W.Init(*this, DTAnimationTests::AnimCameraYaw))
	{
		return false;
	}
	const float AimYaw = DTAnimationTests::AnimCameraYaw;
	const int32 Frames = W.HalfTurnFrames() + DTAnimationTests::SettleFrames;

	// 1. Run backward (turned around), stop: the whole body turns back to the crosshair.
	W.HoldInput(-DTAnimationTests::AnimViewForward(AimYaw), 60);
	W.Tick(Frames);
	TestTrue(FString::Printf(TEXT("Backward run then stop: within %d frames the body faces the crosshair (body %.1f, aim %.1f, offset %.1f)"), Frames, W.BodyYaw(), AimYaw, W.Anim->GetBodyYawOffset()),
		DTAnimationTests::AnimYawGap(W.BodyYaw(), AimYaw) < DTAnimationTests::BodyYawTolerance);
	W.Tick(120);
	TestTrue(FString::Printf(TEXT("2 s later: still facing the crosshair (body %.1f)"), W.BodyYaw()), DTAnimationTests::AnimYawGap(W.BodyYaw(), AimYaw) < DTAnimationTests::BodyYawTolerance);

	// 2. Strafe, forward, backward diagonal, then stop.
	const float Angles[] = { 90.f, -90.f, 0.f, 135.f };
	for (const float Angle : Angles)
	{
		W.HoldInput(DTAnimationTests::AnimViewForward(AimYaw + Angle), 30);
		W.Tick(Frames);
		TestTrue(FString::Printf(TEXT("Run %.0f deg then stop: the body faces the crosshair (body %.1f)"), Angle, W.BodyYaw()), DTAnimationTests::AnimYawGap(W.BodyYaw(), AimYaw) < DTAnimationTests::BodyYawTolerance);
	}

	// 3. Standing, the crosshair turns (mouse flicks): with the player's data the body follows fully.
	const float Flicks[] = { 40.f, 120.f, -170.f };
	float Aim = AimYaw;
	for (const float Flick : Flicks)
	{
		Aim = FRotator::NormalizeAxis(Aim + Flick);
		W.Controller->SetControlRotation(FRotator(0.f, Aim, 0.f));
		W.Tick(DTAnimationTests::SettleFrames);
		TestTrue(FString::Printf(TEXT("Standing, view flicked %.0f deg: the body faces the crosshair within 0.1 s (body %.1f, aim %.1f)"), Flick, W.BodyYaw(), Aim),
			DTAnimationTests::AnimYawGap(W.BodyYaw(), Aim) < DTAnimationTests::BodyYawTolerance);
	}

	// 4. Turn in place switched on (the option in the data): the feet may lag while the view turns, but once it stops
	//    the body always ends up fully facing the crosshair (never left partially turned).
	UCharacterAnimSet* WithTurnInPlace = DuplicateObject<UCharacterAnimSet>(Set, GetTransientPackage());
	if (!TestNotNull(TEXT("Anim set copy"), WithTurnInPlace))
	{
		return false;
	}
	WithTurnInPlace->bEnableTurnInPlace = true;
	W.Anim->AnimSet = WithTurnInPlace;
	float LongestTurnClip = 0.f;
	for (const FCharacterAnimClip* Clip : { &Set->TurnLeft90, &Set->TurnRight90, &Set->TurnLeft180, &Set->TurnRight180 })
	{
		LongestTurnClip = FMath::Max(LongestTurnClip, Clip->Sequence ? Clip->Sequence->GetPlayLength() - Clip->StartTime : 0.f);
	}
	const int32 TurnInPlaceFrames = FMath::CeilToInt((LongestTurnClip + 180.f / FMath::Max(1.f, Set->TurnInPlaceRecoveryRate)) / DTAnimationTests::AnimFrameTime) + DTAnimationTests::SettleFrames;
	for (const float Flick : Flicks)
	{
		// A mouse turn over 0.25 s.
		const int32 MouseFrames = 15;
		for (int32 Frame = 0; Frame < MouseFrames; ++Frame)
		{
			Aim = FRotator::NormalizeAxis(Aim + Flick / MouseFrames);
			W.Controller->SetControlRotation(FRotator(0.f, Aim, 0.f));
			W.Tick();
		}
		W.Tick(TurnInPlaceFrames);
		TestTrue(FString::Printf(TEXT("Turn in place on, view turned %.0f deg: after %d frames the body faces the crosshair (body %.1f, aim %.1f, offset %.1f)"), Flick, TurnInPlaceFrames, W.BodyYaw(), Aim, W.Anim->GetBodyYawOffset()),
			DTAnimationTests::AnimYawGap(W.BodyYaw(), Aim) < DTAnimationTests::BodyYawTolerance);
	}
	// Running backward then stopping never feeds the turn in place (the movement turns the whole body).
	W.HoldInput(-DTAnimationTests::AnimViewForward(Aim), 60);
	W.Tick(Frames);
	TestTrue(FString::Printf(TEXT("Turn in place on, backward run then stop: body faces the crosshair within %d frames (body %.1f, aim %.1f)"), Frames, W.BodyYaw(), Aim),
		DTAnimationTests::AnimYawGap(W.BodyYaw(), Aim) < DTAnimationTests::BodyYawTolerance);
	W.Anim->AnimSet = Set;
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTAnimLandingTest, "DarkTouch.Animation.LandingShowsNoFallOnGround", DTAnimationTests::DTAnimTestFlags)
bool FDTAnimLandingTest::RunTest(const FString& Parameters)
{
	UCharacterAnimSet* Set = DTAnimationTests::LoadAnimSet(*this);
	if (!Set)
	{
		return false;
	}
	// Data: the land clips start at the impact. The GASP land clips begin ~0.5 s in the air (root ~490 cm up, falling);
	// with the root locked that part plays as a fall pose on the ground.
	TestNotNull(TEXT("LandStand clip"), Set->LandStand.Sequence.Get());
	for (const FCharacterAnimClip* Land : { &Set->LandStand, &Set->LandRun })
	{
		if (!Land->IsSet())
		{
			continue; // LandRun is optional: empty = straight back to the run loop
		}
		const FAnimExtractContext Extract(0.0, true);
		const float Length = Land->Sequence->GetPlayLength();
		const float End = Land->MaxDuration > 0.f ? FMath::Min(Length, Land->StartTime + Land->MaxDuration) : Length;
		const float Drop = -static_cast<float>(Land->Sequence->ExtractRootMotionFromRange(Land->StartTime, End, Extract).GetTranslation().Z);
		TestTrue(FString::Printf(TEXT("%s starts on the ground at %.2f s: its root drops %.1f cm afterwards (max %.0f)"), *DTAnimationTests::ClipName(Land->Sequence), Land->StartTime, Drop, DTAnimationTests::MaxLandRootDrop),
			FMath::Abs(Drop) < DTAnimationTests::MaxLandRootDrop);
	}

	// Runtime: jump in place and while running; 0.1 s after touching the ground no fall pose plays.
	DTAnimationTests::FAnimWorld W;
	if (!W.Init(*this, DTAnimationTests::AnimCameraYaw))
	{
		return false;
	}
	const FVector Forward = DTAnimationTests::AnimViewForward(DTAnimationTests::AnimCameraYaw);
	for (const bool bRunning : { false, true })
	{
		auto Step = [&W, &Forward, bRunning](int32 Frames)
		{
			if (bRunning)
			{
				W.HoldInput(Forward, Frames);
			}
			else
			{
				W.Tick(Frames);
			}
		};
		Step(20);
		W.Player->Jump();
		Step(1);
		W.Player->StopJumping();
		TestTrue(TEXT("Airborne"), W.Move->IsFalling());
		for (int32 Frame = 0; Frame < 180 && W.Move->IsFalling(); ++Frame)
		{
			Step(1);
		}
		TestTrue(TEXT("Landed"), W.Move->IsMovingOnGround());
		Step(DTAnimationTests::SettleFrames);
		const ECharacterLocomotionState State = W.Anim->GetLocomotionState();
		const UAnimSequence* Clip = W.Anim->GetCurrentLocomotionClip();
		const TCHAR* Label = bRunning ? TEXT("Running jump") : TEXT("Standing jump");
		TestTrue(FString::Printf(TEXT("%s: 0.1 s after landing the state is Land or Ground (got %d)"), Label, static_cast<int32>(State)),
			State == ECharacterLocomotionState::Land || State == ECharacterLocomotionState::Ground);
		TestTrue(FString::Printf(TEXT("%s: 0.1 s after landing the fall loop is gone (clip %s)"), Label, *W.CurrentClipName()), Clip != Set->FallLoop.Sequence);
		TestTrue(FString::Printf(TEXT("%s: the fall loop weighs nothing 0.1 s after landing (%.2f)"), Label, W.Anim->GetLocomotionClipWeight(Set->FallLoop.Sequence)), W.Anim->GetLocomotionClipWeight(Set->FallLoop.Sequence) < 0.01f);
		for (const FCharacterAnimClip* Land : { &Set->LandStand, &Set->LandRun })
		{
			if (Clip && Clip == Land->Sequence)
			{
				TestTrue(FString::Printf(TEXT("%s: the land clip plays from its impact (time %.2f >= start %.2f)"), Label, W.Anim->GetLocomotionClipTime(Clip), Land->StartTime),
					W.Anim->GetLocomotionClipTime(Clip) >= Land->StartTime - KINDA_SMALL_NUMBER);
			}
		}
		W.Tick(60);
	}
	return true;
}

/**
 * Landing while the move key is held goes straight back to running (designer 2026-11-03: "après avoir atterri le
 * personnage reste en idle au lieu de passer direct en course"): from the touch-down on, no idle or standing land plays.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTAnimRunningLandTest, "DarkTouch.Animation.RunningLandKeepsRunning", DTAnimationTests::DTAnimTestFlags)
bool FDTAnimRunningLandTest::RunTest(const FString& Parameters)
{
	UCharacterAnimSet* Set = DTAnimationTests::LoadAnimSet(*this);
	DTAnimationTests::FAnimWorld W;
	if (!Set || !W.Init(*this, DTAnimationTests::AnimCameraYaw))
	{
		return false;
	}
	const FVector Forward = DTAnimationTests::AnimViewForward(DTAnimationTests::AnimCameraYaw);
	W.HoldInput(Forward, 40);
	W.Player->Jump();
	W.HoldInput(Forward, 1);
	W.Player->StopJumping();
	for (int32 Frame = 0; Frame < 180 && W.Move->IsFalling(); ++Frame)
	{
		W.HoldInput(Forward, 1);
	}
	TestTrue(TEXT("Landed"), W.Move->IsMovingOnGround());
	FString Trace;
	int32 StandingFrames = 0;
	for (int32 Frame = 0; Frame < 30; ++Frame)
	{
		W.HoldInput(Forward, 1);
		const UAnimSequence* Clip = W.Anim->GetCurrentLocomotionClip();
		const float Speed = W.Player->GetVelocity().Size2D();
		Trace += FString::Printf(TEXT(" [%d %s %d %.0f]"), Frame, *W.CurrentClipName(), static_cast<int32>(W.Anim->GetLocomotionState()), Speed);
		if (Clip && (Clip == Set->Idle.Sequence || Clip == Set->LandStand.Sequence))
		{
			++StandingFrames;
		}
	}
	AddInfo(TEXT("After the touch-down (frame clip state speed):") + Trace);
	TestEqual(TEXT("Frames of idle or standing land while the move key is held after landing"), StandingFrames, 0);
	return true;
}

namespace DTCastMontageTests
{
	const TCHAR* DeathboltPath = TEXT("/Game/DarkTouch/Data/DA_Spell_Deathbolt.DA_Spell_Deathbolt");
	// The Cast Release notify is the designer's to move in the montage (frame 32 at first, 2026-11-03): the tests follow
	// wherever it is.
	constexpr float PushbackSeconds = 1.5f;      // one hit's pushback (canon)
	constexpr float Tolerance = 1.f / 30.f;      // s of montage: one clip frame
}

/**
 * The cast is one montage (designer 2026-11-03: "use montage for our spell cast so I can tweak the timings"): its wind-up
 * is slowed so the Cast Release notify (wherever the designer puts it) lands exactly when the spell fires, also after a pushback; then the
 * release plays at its own speed and the montage ends.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTAnimCastMontageTest, "DarkTouch.Animation.CastReleaseLandsWhenSpellFires", DTAnimationTests::DTAnimTestFlags)
bool FDTAnimCastMontageTest::RunTest(const FString& Parameters)
{
	using namespace DTCastMontageTests;
	UCharacterAnimSet* Set = DTAnimationTests::LoadAnimSet(*this);
	const USpellDefinition* Bolt = LoadObject<USpellDefinition>(nullptr, DeathboltPath);
	UAnimMontage* Montage = Set ? Set->CastMontage.Get() : nullptr;
	if (!TestNotNull(TEXT("DA_PlayerAnimSet CastMontage"), Montage) || !TestNotNull(TEXT("DA_Spell_Deathbolt"), Bolt))
	{
		return false;
	}
	const float Release = UAnimNotify_CastRelease::FindReleaseTime(Montage);
	TestTrue(FString::Printf(TEXT("The montage has a Cast Release notify inside it (%.3f s of %.3f s)"), Release, Montage->GetPlayLength()),
		Release > 0.f && Release < Montage->GetPlayLength());
	TestTrue(TEXT("The cast montage plays on the full-body slot (no per-bone blend, designer 2026-11-03)"), Montage->IsValidSlot(Set->FullBodySlot));

	DTAnimationTests::FAnimWorld W;
	if (!W.Init(*this, DTAnimationTests::AnimCameraYaw))
	{
		return false;
	}
	const float CastTime = Bolt->CastTime;
	auto FramesFor = [](float Seconds) { return FMath::RoundToInt(Seconds / DTAnimationTests::AnimFrameTime); };
	auto Position = [&W, Montage]() { return W.Anim->Montage_GetPosition(Montage); };

	// Plain cast: halfway through the cast, halfway to the release; at the end of the cast, on the release.
	W.Anim->PlayCast(CastTime);
	W.Tick(FramesFor(CastTime * 0.5f));
	TestTrue(FString::Printf(TEXT("Halfway through the %.2f s cast the montage is halfway to the release (%.3f, expected %.3f)"), CastTime, Position(), Release * 0.5f),
		FMath::IsNearlyEqual(Position(), Release * 0.5f, Tolerance));
	W.Tick(FramesFor(CastTime * 0.5f));
	TestTrue(FString::Printf(TEXT("When the cast completes the montage is on the release (%.3f, expected %.3f)"), Position(), Release),
		FMath::IsNearlyEqual(Position(), Release, Tolerance));

	// Pushback halfway: the wind-up stretches so the release still lands when the spell fires.
	W.Anim->PlayCast(CastTime);
	W.Tick(FramesFor(CastTime * 0.5f));
	const float Remaining = CastTime * 0.5f + PushbackSeconds;
	W.Anim->SyncCastRemaining(Remaining);
	W.Tick(FramesFor(Remaining));
	TestTrue(FString::Printf(TEXT("After a %.1f s pushback the release still lands when the cast completes (%.3f, expected %.3f)"), PushbackSeconds, Position(), Release),
		FMath::IsNearlyEqual(Position(), Release, Tolerance));

	// The spell fires: the rest plays at the montage's own speed, then the upper body is free.
	W.Anim->PlayCastRelease();
	W.Tick(1);
	TestEqual(TEXT("After the release the montage plays at its own speed"), W.Anim->Montage_GetPlayRate(Montage), 1.f);
	TestTrue(TEXT("After the release the montage is past the release"), Position() >= Release - KINDA_SMALL_NUMBER);
	W.Tick(FramesFor(Montage->GetPlayLength() - Release + Montage->BlendOut.GetBlendTime()) + 10);
	TestFalse(TEXT("The cast montage is over"), W.Anim->Montage_IsPlaying(Montage));
	return true;
}

namespace DTCastMontageTests
{
	// Designer 2026-11-03 (W1-ANIM-67): the caster never faced the target, it looked left then cast to the right.
	// The throw turns the chest a lot (the clip's own body twist); what must face the target is the throw and the gaze.
	constexpr float MaxArmYawAtRelease = 15.f;   // deg: the casting arm points at the target when the spell leaves the hand
	constexpr float MaxHeadYaw = 35.f;           // deg: the head never turns further than this from the target during the cast

	/** Yaw of the chest (shoulder line) relative to the actor's facing, degrees. */
	float ChestYaw(const ACharacter& Character, const USkeletalMeshComponent& Mesh)
	{
		const FVector Right = Mesh.GetBoneLocation(TEXT("clavicle_r"), EBoneSpaces::WorldSpace) - Mesh.GetBoneLocation(TEXT("clavicle_l"), EBoneSpaces::WorldSpace);
		const FVector Forward = FVector::CrossProduct(Right, FVector::UpVector);
		return FMath::FindDeltaAngleDegrees(static_cast<float>(Character.GetActorRotation().Yaw), static_cast<float>(Forward.Rotation().Yaw));
	}

	/** Yaw of the casting arm (right shoulder to right hand) relative to the actor's facing, degrees. */
	float ArmYaw(const ACharacter& Character, const USkeletalMeshComponent& Mesh)
	{
		const FVector Arm = Mesh.GetBoneLocation(TEXT("hand_r"), EBoneSpaces::WorldSpace) - Mesh.GetBoneLocation(TEXT("upperarm_r"), EBoneSpaces::WorldSpace);
		return FMath::FindDeltaAngleDegrees(static_cast<float>(Character.GetActorRotation().Yaw), static_cast<float>(Arm.Rotation().Yaw));
	}
}

/** The caster faces its target (the character faces the aim): the casting arm points at it when the spell leaves the
 *  hand, and the head stays on it during the cast. Logs chest/arm/head yaw over the montage. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTAnimCastFacesTargetTest, "DarkTouch.Animation.CastFacesTheTarget", DTAnimationTests::DTAnimTestFlags)
bool FDTAnimCastFacesTargetTest::RunTest(const FString& Parameters)
{
	using namespace DTCastMontageTests;
	UCharacterAnimSet* Set = DTAnimationTests::LoadAnimSet(*this);
	const USpellDefinition* Bolt = LoadObject<USpellDefinition>(nullptr, DeathboltPath);
	UAnimMontage* Montage = Set ? Set->CastMontage.Get() : nullptr;
	DTAnimationTests::FAnimWorld W;
	if (!TestNotNull(TEXT("CastMontage"), Montage) || !TestNotNull(TEXT("Deathbolt"), Bolt) || !W.Init(*this, DTAnimationTests::AnimCameraYaw))
	{
		return false;
	}
	USkeletalMeshComponent* Mesh = W.Player->GetMesh();
	const FVector HeadLocalForward = Mesh->GetBoneQuaternion(TEXT("head"), EBoneSpaces::WorldSpace).UnrotateVector(W.Player->GetActorForwardVector());
	auto HeadYaw = [&]() { const FVector F = Mesh->GetBoneQuaternion(TEXT("head"), EBoneSpaces::WorldSpace).RotateVector(HeadLocalForward); return FMath::FindDeltaAngleDegrees(static_cast<float>(W.Player->GetActorRotation().Yaw), static_cast<float>(F.Rotation().Yaw)); };
	FString Trace;
	float WorstHead = 0.f;
	auto Sample = [&](int32 Frame)
	{
		const float Head = HeadYaw();
		WorstHead = FMath::Abs(Head) > FMath::Abs(WorstHead) ? Head : WorstHead;
		if (Frame % 9 == 0)
		{
			Trace += FString::Printf(TEXT(" %.2fs %.0f/%.0f/%.0f"), W.Anim->Montage_GetPosition(Montage), ChestYaw(*W.Player, *Mesh), ArmYaw(*W.Player, *Mesh), Head);
		}
	};
	const int32 Frames = FMath::RoundToInt(Bolt->CastTime / DTAnimationTests::AnimFrameTime);
	W.Anim->PlayCast(Bolt->CastTime);
	for (int32 Frame = 1; Frame <= Frames; ++Frame)
	{
		W.Tick(1);
		Sample(Frame);
	}
	const float ArmAtRelease = ArmYaw(*W.Player, *Mesh);
	W.Anim->PlayCastRelease();
	for (int32 Frame = 1; Frame <= 30; ++Frame)
	{
		W.Tick(1);
		Sample(Frame);
	}
	AddInfo(FString::Printf(TEXT("Yaw vs facing (deg) chest/arm/head by montage time:%s | arm at the release %.0f, worst head %.0f"), *Trace, ArmAtRelease, WorstHead));
	TestTrue(FString::Printf(TEXT("At the release the casting arm points at the target within %.0f deg (%.0f)"), MaxArmYawAtRelease, ArmAtRelease),
		FMath::Abs(ArmAtRelease) <= MaxArmYawAtRelease);
	TestTrue(FString::Printf(TEXT("The head stays within %.0f deg of the target during the cast (worst %.0f)"), MaxHeadYaw, WorstHead),
		FMath::Abs(WorstHead) <= MaxHeadYaw);
	return true;
}

/**
 * The idle (Mixamo Standing Idle, designer 2026-11-03) keeps its root still: the game locks the root bone, so a root
 * that sways would make the planted feet slide. The sway lives in the pelvis (import_player_idle.py bakes it there).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTAnimIdleRootStillTest, "DarkTouch.Animation.IdleRootStill", DTAnimationTests::DTAnimTestFlags)
bool FDTAnimIdleRootStillTest::RunTest(const FString& Parameters)
{
	constexpr float MaxIdleRootDrift = 0.5f;   // cm
	constexpr int32 Samples = 60;
	UCharacterAnimSet* Set = DTAnimationTests::LoadAnimSet(*this);
	const UAnimSequence* Idle = Set ? Set->Idle.Sequence.Get() : nullptr;
	if (!TestNotNull(TEXT("Idle clip"), Idle))
	{
		return false;
	}
	const FVector Start = Idle->ExtractRootTrackTransform(FAnimExtractContext(0.0), nullptr).GetTranslation();
	float Worst = 0.f;
	for (int32 Sample = 1; Sample <= Samples; ++Sample)
	{
		const double Time = Idle->GetPlayLength() * Sample / Samples;
		const FVector Root = Idle->ExtractRootTrackTransform(FAnimExtractContext(Time), nullptr).GetTranslation();
		Worst = FMath::Max(Worst, static_cast<float>(FVector::Dist2D(Start, Root)));
	}
	TestTrue(FString::Printf(TEXT("%s: the root drifts at most %.1f cm (%.2f)"), *DTAnimationTests::ClipName(Idle), MaxIdleRootDrift, Worst),
		Worst <= MaxIdleRootDrift);
	return true;
}

/**
 * A standing landing goes back to the idle quickly (designer 2026-11-03: "passer sur le nouvel idle bien plus rapidement
 * après qu'on atterrisse"): only the impact of the land clip plays, then the idle.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTAnimLandBackToIdleTest, "DarkTouch.Animation.StandingLandBackToIdleFast", DTAnimationTests::DTAnimTestFlags)
bool FDTAnimLandBackToIdleTest::RunTest(const FString& Parameters)
{
	constexpr float MaxLandToIdle = 0.3f;   // s from the touch-down to the idle being the locomotion clip
	UCharacterAnimSet* Set = DTAnimationTests::LoadAnimSet(*this);
	DTAnimationTests::FAnimWorld W;
	if (!Set || !W.Init(*this, DTAnimationTests::AnimCameraYaw))
	{
		return false;
	}
	W.Player->Jump();
	W.Tick(1);
	W.Player->StopJumping();
	for (int32 Frame = 0; Frame < 180 && W.Move->IsFalling(); ++Frame)
	{
		W.Tick(1);
	}
	if (!TestTrue(TEXT("Landed"), W.Move->IsMovingOnGround()))
	{
		return false;
	}
	int32 Frames = 0;
	FString Trace;
	while (Frames < 120 && W.Anim->GetCurrentLocomotionClip() != Set->Idle.Sequence)
	{
		Trace += FString::Printf(TEXT(" %s"), *W.CurrentClipName());
		W.Tick(1);
		++Frames;
	}
	const float Seconds = Frames * DTAnimationTests::AnimFrameTime;
	AddInfo(FString::Printf(TEXT("Clips after the touch-down until the idle:%s"), *Trace));
	TestTrue(FString::Printf(TEXT("The idle is back within %.2f s of the touch-down (%.2f s)"), MaxLandToIdle, Seconds), Seconds <= MaxLandToIdle);
	return true;
}

/**
 * The land blends smoothly into the idle (designer 2026-11-03, W1-ANIM-70: "la transition entre l'impact et le nouvel
 * idle est très brusque", "l'impact est trop sec"): the impact compresses over several frames (it was 20 cm in 2 frames),
 * then the pelvis rises into the idle without a jump.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTAnimLandSmoothTest, "DarkTouch.Animation.StandingLandBlendsSmoothly", DTAnimationTests::DTAnimTestFlags)
bool FDTAnimLandSmoothTest::RunTest(const FString& Parameters)
{
	constexpr float MaxImpactStep = 4.f;   // cm per 1/60 s frame during the impact (it was 10)
	constexpr float MaxSettleStep = 1.f;   // cm per frame once the land hands over to the idle
	constexpr int32 SettleFromFrame = 15;  // 0.25 s: the land's MaxDuration
	DTAnimationTests::FAnimWorld W;
	if (!W.Init(*this, DTAnimationTests::AnimCameraYaw))
	{
		return false;
	}
	USkeletalMeshComponent* Mesh = W.Player->GetMesh();
	W.Player->Jump();
	W.Tick(1);
	W.Player->StopJumping();
	for (int32 Frame = 0; Frame < 180 && W.Move->IsFalling(); ++Frame)
	{
		W.Tick(1);
	}
	if (!TestTrue(TEXT("Landed"), W.Move->IsMovingOnGround()))
	{
		return false;
	}
	float Previous = static_cast<float>(Mesh->GetBoneLocation(TEXT("pelvis"), EBoneSpaces::ComponentSpace).Z);
	float WorstImpact = 0.f, WorstSettle = 0.f;
	FString Trace = FString::Printf(TEXT(" 0:%.1f"), Previous);
	for (int32 Frame = 1; Frame <= 45; ++Frame)
	{
		W.Tick(1);
		const float Z = static_cast<float>(Mesh->GetBoneLocation(TEXT("pelvis"), EBoneSpaces::ComponentSpace).Z);
		float& Worst = Frame <= SettleFromFrame ? WorstImpact : WorstSettle;
		Worst = FMath::Max(Worst, FMath::Abs(Z - Previous));
		Previous = Z;
		if (Frame <= 10 || Frame % 3 == 0)
		{
			Trace += FString::Printf(TEXT(" %d:%.1f"), Frame, Z);
		}
	}
	AddInfo(FString::Printf(TEXT("Pelvis height (frame:cm) after the touch-down:%s | worst step impact %.2f, settle %.2f cm/frame"), *Trace, WorstImpact, WorstSettle));
	TestTrue(FString::Printf(TEXT("The impact moves the pelvis at most %.1f cm per frame (%.2f)"), MaxImpactStep, WorstImpact), WorstImpact <= MaxImpactStep);
	TestTrue(FString::Printf(TEXT("Into the idle the pelvis moves at most %.1f cm per frame (%.2f)"), MaxSettleStep, WorstSettle), WorstSettle <= MaxSettleStep);
	return true;
}

/**
 * Moving after the spell left the hand cuts the end of the cast montage and blends into the run (designer 2026-11-03,
 * W1-ANIM-70: "on est bloqué dans l'animation de la deathbolt"), like moving cancels a cast in progress.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTAnimCastRecoveryCutTest, "DarkTouch.Animation.MovingCutsCastRecovery", DTAnimationTests::DTAnimTestFlags)
bool FDTAnimCastRecoveryCutTest::RunTest(const FString& Parameters)
{
	UCharacterAnimSet* Set = DTAnimationTests::LoadAnimSet(*this);
	UAnimMontage* Montage = Set ? Set->CastMontage.Get() : nullptr;
	DTAnimationTests::FAnimWorld W;
	if (!TestNotNull(TEXT("CastMontage"), Montage) || !W.Init(*this, DTAnimationTests::AnimCameraYaw))
	{
		return false;
	}
	constexpr float CastTime = 1.5f;
	W.Anim->PlayCast(CastTime);
	W.Tick(FMath::RoundToInt(CastTime / DTAnimationTests::AnimFrameTime));
	W.Anim->PlayCastRelease();
	W.Tick(3);
	TestTrue(TEXT("The recovery plays while standing"), W.Anim->Montage_IsPlaying(Montage));
	const FVector Forward = DTAnimationTests::AnimViewForward(DTAnimationTests::AnimCameraYaw);
	W.HoldInput(Forward, 3);
	const FAnimMontageInstance* Instance = W.Anim->GetActiveInstanceForMontage(Montage);
	TestTrue(TEXT("Moving starts the montage's blend out"), !Instance || Instance->IsStopped());
	W.HoldInput(Forward, FMath::CeilToInt(Montage->BlendOut.GetBlendTime() / DTAnimationTests::AnimFrameTime) + 5);
	TestNull(TEXT("After its blend out the cast montage is gone"), W.Anim->GetActiveInstanceForMontage(Montage));
	TestTrue(FString::Printf(TEXT("The run plays (got %s)"), *W.CurrentClipName()), W.CurrentClipName().StartsWith(TEXT("MF_Unarmed_Jog")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
