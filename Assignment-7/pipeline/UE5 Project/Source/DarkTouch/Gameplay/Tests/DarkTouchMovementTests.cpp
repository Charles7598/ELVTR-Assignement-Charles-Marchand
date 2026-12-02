#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AIController.h"
#include "CastingComponent.h"
#include "ClassicCharacterMovementComponent.h"
#include "SpellDefinition.h"
#include "UObject/Package.h"
#include "DTPlayerCharacter.h"
#include "DTPlayerConfig.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"

/**
 * Movement copies World of Warcraft (designer, 2026-10-27). WoW client constants, 1 yard = 91.44 cm:
 * run 7.0 yd/s, gravity 19.29 yd/s^2, jump 7.955 yd/s, terminal fall 60.148 yd/s, no air control.
 * Backward = forward speed, and the character turns around to run backward (designer, 2026-10-27).
 */
namespace DTMovementTests
{
	constexpr EAutomationTestFlags DTMovementTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
	const TCHAR* MovementPlayerConfigPath = TEXT("/Game/DarkTouch/Data/DA_PlayerConfig.DA_PlayerConfig");
	const TCHAR* MovementPlayerClassPath = TEXT("/Game/DarkTouch/Blueprints/BP_DTPlayerCharacter.BP_DTPlayerCharacter_C");
	const TCHAR* MovementCubePath = TEXT("/Engine/BasicShapes/Cube.Cube");

	constexpr float WowRunSpeed = 640.f;
	constexpr float BackwardSpeed = 640.f;       // As fast backward as forward (designer, 2026-10-27; WoW: 411).
	constexpr float WowGravityScale = 1.8f;      // 1764 / 980.
	constexpr float WowGravity = 1764.f;         // cm/s^2.
	constexpr float WowJumpZVelocity = 727.f;
	constexpr float WowJumpHeight = 150.f;       // 727^2 / (2 * 1764) = 149.8 cm.
	constexpr float WowTerminalFallSpeed = 5500.f;
	constexpr float MovementFrameTime = 1.f / 60.f;

	/** A game world with a big floor and the real player Blueprint standing on it (no controller). */
	struct FMovementWorld
	{
		UGameInstance* GameInstance = nullptr;
		UWorld* World = nullptr;
		ADTPlayerCharacter* Player = nullptr;
		UClassicCharacterMovementComponent* Move = nullptr;

		bool Init(FAutomationTestBase& Test, const FVector& PlayerLocation, bool bWithFloor = true)
		{
			UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, MovementPlayerClassPath);
			UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, MovementCubePath);
			if (!Test.TestNotNull(TEXT("Player Blueprint"), PlayerClass) || !Test.TestNotNull(TEXT("Engine cube mesh"), Cube) || !GEngine)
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

			if (bWithFloor)
			{
				// 200 m x 200 m slab, top at Z = 50.
				AStaticMeshActor* Floor = World->SpawnActor<AStaticMeshActor>(FVector::ZeroVector, FRotator::ZeroRotator);
				if (!Test.TestNotNull(TEXT("Floor spawned"), Floor) || !Test.TestNotNull(TEXT("Floor mesh component"), Floor->GetStaticMeshComponent()))
				{
					return false;
				}
				Floor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
				Floor->GetStaticMeshComponent()->SetStaticMesh(Cube);
				Floor->SetActorScale3D(FVector(200.f, 200.f, 1.f));
			}

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Player = World->SpawnActor<ADTPlayerCharacter>(PlayerClass, PlayerLocation, FRotator::ZeroRotator, Params);
			Move = Player ? Cast<UClassicCharacterMovementComponent>(Player->GetCharacterMovement()) : nullptr;
			if (!Test.TestNotNull(TEXT("Player spawned"), Player) || !Test.TestNotNull(TEXT("Player uses the classic movement component"), Move))
			{
				return false;
			}
			// No controller in a test world. ACharacter only sets the default movement mode at BeginPlay when this
			// flag is already on, so set it now too.
			Move->bRunPhysicsWithNoController = true;
			Move->SetDefaultMovementMode();
			return true;
		}

		void Tick(int32 Frames = 1)
		{
			for (int32 Frame = 0; Frame < Frames; ++Frame)
			{
				++GFrameCounter; // Tick functions run at most once per engine frame.
				World->Tick(LEVELTICK_All, MovementFrameTime);
			}
		}

		/** Gives the player a controller looking at ViewYaw (the camera direction), like the player's mouse. */
		AAIController* PossessWithView(FAutomationTestBase& Test, float ViewYaw)
		{
			AAIController* Controller = World->SpawnActor<AAIController>();
			if (!Test.TestNotNull(TEXT("Test controller"), Controller))
			{
				return nullptr;
			}
			Controller->bSetControlRotationFromPawnOrientation = false;
			Controller->Possess(Player);
			Controller->SetControlRotation(FRotator(0.f, ViewYaw, 0.f));
			Tick();
			return Controller;
		}

		float GetYaw() const { return static_cast<float>(Player->GetActorRotation().Yaw); }

		/** Holds a world-space movement input for N frames. */
		void HoldInput(const FVector& Direction, int32 Frames)
		{
			for (int32 Frame = 0; Frame < Frames; ++Frame)
			{
				Player->AddMovementInput(Direction, 1.f);
				Tick();
			}
		}

		bool WaitForGround(int32 MaxFrames = 300)
		{
			for (int32 Frame = 0; Frame < MaxFrames && !Move->IsMovingOnGround(); ++Frame)
			{
				Tick();
			}
			return Move->IsMovingOnGround();
		}

		~FMovementWorld()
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

using namespace DTMovementTests;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTMovementDataTest, "DarkTouch.Movement.DataMatchesWoW", DTMovementTestFlags)
bool FDTMovementDataTest::RunTest(const FString& Parameters)
{
	const UDTPlayerConfig* Config = LoadObject<UDTPlayerConfig>(nullptr, MovementPlayerConfigPath);
	if (!TestNotNull(TEXT("DA_PlayerConfig"), Config))
	{
		return false;
	}
	TestEqual(TEXT("Run speed 640 cm/s (7.0 yd/s)"), Config->MaxWalkSpeed, WowRunSpeed, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("Backward speed 640 cm/s = run speed (designer, 2026-10-27)"), Config->BackpedalSpeed, BackwardSpeed, KINDA_SMALL_NUMBER);
	TestTrue(TEXT("Backward speed is not capped below run speed"), Config->BackpedalSpeed >= Config->MaxWalkSpeed);
	TestTrue(TEXT("Turns around to run backward"), Config->bTurnToRunBackward);
	TestTrue(TEXT("Turn-around angle above 90 (a pure strafe never turns)"), Config->TurnAroundAngle > 90.f && Config->TurnAroundAngle < 135.f);
	TestTrue(TEXT("Turn-around rotation rate set"), Config->TurnAroundRotationRate > 0.f);
	TestEqual(TEXT("Gravity scale 1.8 (19.29 yd/s^2)"), Config->GravityScale, WowGravityScale, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("Jump take-off 727 cm/s (7.955 yd/s)"), Config->JumpZVelocity, WowJumpZVelocity, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("Terminal fall 5500 cm/s (60.148 yd/s)"), Config->TerminalFallSpeed, WowTerminalFallSpeed, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("Air control 0"), Config->AirControl, 0.f);
	TestEqual(TEXT("Air control boost 0"), Config->AirControlBoostMultiplier, 0.f);
	TestEqual(TEXT("Falling lateral friction 0"), Config->FallingLateralFriction, 0.f);
	TestEqual(TEXT("Falling braking 0"), Config->BrakingDecelerationFalling, 0.f);

	// The spawned player really uses these numbers.
	FMovementWorld W;
	if (W.Init(*this, FVector(0.f, 0.f, 200.f)))
	{
		TestEqual(TEXT("Applied: run speed"), W.Move->MaxWalkSpeed, Config->MaxWalkSpeed);
		TestEqual(TEXT("Applied: backpedal"), W.Move->BackpedalSpeed, Config->BackpedalSpeed);
		TestEqual(TEXT("Applied: turn to run backward"), W.Move->bTurnToRunBackward, Config->bTurnToRunBackward);
		TestEqual(TEXT("Applied: turn-around angle"), W.Move->TurnAroundAngle, Config->TurnAroundAngle);
		TestEqual(TEXT("Applied: turn-around rate"), W.Move->TurnAroundRotationRate, Config->TurnAroundRotationRate);
		TestEqual(TEXT("Applied: jump"), W.Move->JumpZVelocity, Config->JumpZVelocity);
		TestEqual(TEXT("Applied: gravity scale"), W.Move->GravityScale, Config->GravityScale);
		TestEqual(TEXT("Applied: terminal fall"), W.Move->GetTerminalFallSpeed(), Config->TerminalFallSpeed);
		TestEqual(TEXT("Applied: air control"), W.Move->AirControl, Config->AirControl);
		TestEqual(TEXT("Gravity = 1764 cm/s^2"), FMath::Abs(W.Move->GetGravityZ()), WowGravity, 1.f);
		TestFalse(TEXT("No separate braking friction (it would brake in the air)"), W.Move->bUseSeparateBrakingFriction);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTMovementJumpHeightTest, "DarkTouch.Movement.JumpApex150cm", DTMovementTestFlags)
bool FDTMovementJumpHeightTest::RunTest(const FString& Parameters)
{
	FMovementWorld W;
	if (!W.Init(*this, FVector(0.f, 0.f, 200.f)) || !TestTrue(TEXT("Player lands on the floor"), W.WaitForGround()))
	{
		return false;
	}

	// v^2 / 2g from the movement component's own settings.
	const float Gravity = FMath::Abs(W.Move->GetGravityZ());
	const float Computed = FMath::Square(W.Move->JumpZVelocity) / (2.f * Gravity);
	TestEqual(TEXT("Computed apex v^2/2g ~ 150 cm"), Computed, WowJumpHeight, 1.f);

	// Simulated jump.
	const float StartZ = W.Player->GetActorLocation().Z;
	W.Player->Jump();
	W.Tick();
	W.Player->StopJumping();
	TestTrue(TEXT("Airborne after the jump"), W.Move->IsFalling());
	float ApexZ = StartZ;
	for (int32 Frame = 0; Frame < 180 && W.Move->IsFalling(); ++Frame)
	{
		ApexZ = FMath::Max(ApexZ, static_cast<float>(W.Player->GetActorLocation().Z));
		W.Tick();
	}
	TestTrue(TEXT("Landed again"), W.Move->IsMovingOnGround());
	const float Simulated = ApexZ - StartZ;
	AddInfo(FString::Printf(TEXT("Jump apex: computed %.1f cm, simulated %.1f cm."), Computed, Simulated));
	TestEqual(TEXT("Simulated apex ~ 150 cm"), Simulated, WowJumpHeight, 3.f);
	return true;
}

namespace DTMovementTests
{
	constexpr float CameraYaw = 90.f; // A camera that does not look along the spawn facing.

	FVector ViewForward(float ViewYaw) { return FRotationMatrix(FRotator(0.f, ViewYaw, 0.f)).GetUnitAxis(EAxis::X); }
	FVector ViewRight(float ViewYaw) { return FRotationMatrix(FRotator(0.f, ViewYaw, 0.f)).GetUnitAxis(EAxis::Y); }
	float YawOf(const FVector& Direction) { return static_cast<float>(Direction.Rotation().Yaw); }
	float YawGap(float A, float B) { return FMath::Abs(FMath::FindDeltaAngleDegrees(A, B)); }

	/** Frames a half-turn takes at the configured rate, plus 2 frames of margin. */
	int32 HalfTurnFrames(const UClassicCharacterMovementComponent* Move)
	{
		const float PerFrame = Move->TurnAroundRotationRate * MovementFrameTime;
		return PerFrame > 0.f ? FMath::CeilToInt(180.f / PerFrame) + 2 : 2;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTMovementBackwardSpeedTest, "DarkTouch.Movement.BackwardSpeed640", DTMovementTestFlags)
bool FDTMovementBackwardSpeedTest::RunTest(const FString& Parameters)
{
	FMovementWorld W;
	if (!W.Init(*this, FVector(0.f, 0.f, 200.f)) || !TestTrue(TEXT("Player lands on the floor"), W.WaitForGround()) || !W.PossessWithView(*this, CameraYaw))
	{
		return false;
	}
	const FVector Forward = ViewForward(CameraYaw);
	const FVector Right = ViewRight(CameraYaw);

	W.HoldInput(-Forward, 20);
	TestEqual(TEXT("Backward: 640"), static_cast<float>(W.Move->Velocity.Size2D()), BackwardSpeed, 1.f);
	TestFalse(TEXT("Backward: no backpedal"), W.Move->IsBackpedaling());

	W.HoldInput(-Forward + Right, 20);
	TestEqual(TEXT("Backward diagonal: 640"), static_cast<float>(W.Move->Velocity.Size2D()), BackwardSpeed, 1.f);

	W.HoldInput(Right, 20);
	TestEqual(TEXT("Strafe: 640"), static_cast<float>(W.Move->Velocity.Size2D()), WowRunSpeed, 1.f);

	W.HoldInput(Forward, 20);
	TestEqual(TEXT("Forward: 640"), static_cast<float>(W.Move->Velocity.Size2D()), WowRunSpeed, 1.f);

	// Straight from full run forward to backward: full speed at once, no slow-down while turning.
	for (int32 Frame = 0; Frame < 20; ++Frame)
	{
		W.HoldInput(-Forward, 1);
		TestEqual(FString::Printf(TEXT("Run -> back, frame %d: 640"), Frame), static_cast<float>(W.Move->Velocity.Size2D()), BackwardSpeed, 1.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTMovementTurnAroundTest, "DarkTouch.Movement.BackwardTurnsToFaceMovement", DTMovementTestFlags)
bool FDTMovementTurnAroundTest::RunTest(const FString& Parameters)
{
	FMovementWorld W;
	if (!W.Init(*this, FVector(0.f, 0.f, 200.f)) || !TestTrue(TEXT("Player lands on the floor"), W.WaitForGround()) || !W.PossessWithView(*this, CameraYaw))
	{
		return false;
	}
	TestTrue(TEXT("Standing: faces the camera"), YawGap(W.GetYaw(), CameraYaw) < 0.5f);
	const FVector Back = -ViewForward(CameraYaw);
	const float RatePerFrame = W.Move->TurnAroundRotationRate * MovementFrameTime;
	const int32 TurnFrames = HalfTurnFrames(W.Move);
	AddInfo(FString::Printf(TEXT("Turn rate %.0f deg/s: a half-turn takes %d frames at 60 fps (2 frames margin)."), W.Move->TurnAroundRotationRate, TurnFrames));

	// First frame: turning, at the configured rate (not a snap).
	W.HoldInput(Back, 1);
	TestTrue(TEXT("Backward: turned around"), W.Move->IsRunningBackwardTurned());
	TestTrue(TEXT("Backward: turning (pivot hook for animation)"), W.Move->IsTurningAround());
	TestEqual(TEXT("First frame: turned by rate x frame time"), YawGap(W.GetYaw(), CameraYaw), RatePerFrame, 0.5f);
	TestTrue(TEXT("Facing delta reported for animation"), FMath::Abs(W.Move->GetFacingDeltaYaw()) > 90.f);

	// Within the expected time: faces its movement (toward the camera).
	W.HoldInput(Back, TurnFrames);
	TestTrue(FString::Printf(TEXT("After %d frames: faces the movement (yaw %.1f, movement %.1f)"), TurnFrames + 1, W.GetYaw(), YawOf(Back)), YawGap(W.GetYaw(), YawOf(Back)) < 0.5f);
	TestFalse(TEXT("Turn finished"), W.Move->IsTurningAround());
	TestTrue(TEXT("Still turned around while the key is held"), W.Move->IsRunningBackwardTurned());

	// Backward diagonal: faces that diagonal.
	const FVector BackRight = (Back + ViewRight(CameraYaw)).GetSafeNormal();
	W.HoldInput(BackRight, TurnFrames);
	TestTrue(TEXT("Backward diagonal: faces the movement"), YawGap(W.GetYaw(), YawOf(BackRight)) < 0.5f);

	// Release: turns back toward the camera, then the camera drives the facing again.
	W.Tick(TurnFrames);
	TestTrue(FString::Printf(TEXT("Released: faces the camera again (yaw %.1f)"), W.GetYaw()), YawGap(W.GetYaw(), CameraYaw) < 0.5f);
	TestTrue(TEXT("Released: facing state back to FaceView"), W.Move->GetFacingState() == EClassicFacingState::FaceView);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTMovementForwardStrafeFaceCameraTest, "DarkTouch.Movement.ForwardAndStrafeFaceCamera", DTMovementTestFlags)
bool FDTMovementForwardStrafeFaceCameraTest::RunTest(const FString& Parameters)
{
	FMovementWorld W;
	if (!W.Init(*this, FVector(0.f, 0.f, 200.f)) || !TestTrue(TEXT("Player lands on the floor"), W.WaitForGround()))
	{
		return false;
	}
	AAIController* Controller = W.PossessWithView(*this, CameraYaw);
	if (!Controller)
	{
		return false;
	}
	const FVector Forward = ViewForward(CameraYaw);
	const FVector Right = ViewRight(CameraYaw);
	struct FCase { const TCHAR* Name; FVector Input; };
	const FCase Cases[] = {
		{ TEXT("Forward"), Forward },
		{ TEXT("Strafe right"), Right },
		{ TEXT("Strafe left"), -Right },
		{ TEXT("Forward diagonal"), Forward + Right },
	};
	for (const FCase& Case : Cases)
	{
		W.HoldInput(Case.Input, 20);
		TestTrue(FString::Printf(TEXT("%s: faces the camera (yaw %.1f)"), Case.Name, W.GetYaw()), YawGap(W.GetYaw(), CameraYaw) < 0.5f);
		TestFalse(FString::Printf(TEXT("%s: not turned around"), Case.Name), W.Move->IsOverridingViewFacing());
		TestEqual(FString::Printf(TEXT("%s: 640"), Case.Name), static_cast<float>(W.Move->Velocity.Size2D()), WowRunSpeed, 1.f);
	}

	// The mouse still turns the character while strafing.
	constexpr float NewCameraYaw = 30.f;
	Controller->SetControlRotation(FRotator(0.f, NewCameraYaw, 0.f));
	W.HoldInput(ViewRight(NewCameraYaw), 2);
	TestTrue(FString::Printf(TEXT("Mouse turn while strafing: faces the new camera direction (yaw %.1f)"), W.GetYaw()), YawGap(W.GetYaw(), NewCameraYaw) < 0.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTMovementInstantCastFacesAimTest, "DarkTouch.Movement.InstantCastWhileRunningBackwardFacesAim", DTMovementTestFlags)
bool FDTMovementInstantCastFacesAimTest::RunTest(const FString& Parameters)
{
	FMovementWorld W;
	if (!W.Init(*this, FVector(0.f, 0.f, 200.f)) || !TestTrue(TEXT("Player lands on the floor"), W.WaitForGround()) || !W.PossessWithView(*this, CameraYaw))
	{
		return false;
	}
	UCastingComponent* Casting = W.Player->GetCasting();
	if (!TestNotNull(TEXT("Casting component"), Casting))
	{
		return false;
	}
	// A test instant spell (no effect, no GCD): only the facing at release matters here.
	USpellDefinition* Instant = NewObject<USpellDefinition>(GetTransientPackage());
	Instant->CastTime = 0.f;
	Instant->bTriggersGlobalCooldown = false;

	const FVector Back = -ViewForward(CameraYaw);
	const int32 TurnFrames = HalfTurnFrames(W.Move);
	W.HoldInput(Back, TurnFrames + 1);
	TestTrue(TEXT("Running backward: faces the movement"), YawGap(W.GetYaw(), YawOf(Back)) < 0.5f);

	// Cast while the backward key is held: faces the crosshair (camera yaw) when the spell is released.
	W.Player->AddMovementInput(Back, 1.f);
	const int32 FiredBefore = Casting->GetFiredSpellCount();
	FGameplayTag FailReason;
	const ECastAttemptResult Result = Casting->TryCast(Instant, FailReason);
	TestTrue(TEXT("Instant spell fired while running backward"), Result == ECastAttemptResult::Fired);
	TestEqual(TEXT("One spell fired"), Casting->GetFiredSpellCount(), FiredBefore + 1);
	TestTrue(FString::Printf(TEXT("At release: faces the aim (yaw %.1f, aim %.1f)"), W.GetYaw(), CameraYaw), YawGap(W.GetYaw(), CameraYaw) < 0.5f);

	// Key still held: turns back toward the movement.
	W.Tick();
	W.HoldInput(Back, TurnFrames);
	TestTrue(FString::Printf(TEXT("After the cast: faces the movement again (yaw %.1f)"), W.GetYaw()), YawGap(W.GetYaw(), YawOf(Back)) < 0.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTMovementInstantTest, "DarkTouch.Movement.InstantStartStop", DTMovementTestFlags)
bool FDTMovementInstantTest::RunTest(const FString& Parameters)
{
	FMovementWorld W;
	if (!W.Init(*this, FVector(0.f, 0.f, 200.f)) || !TestTrue(TEXT("Player lands on the floor"), W.WaitForGround()))
	{
		return false;
	}
	const FVector Forward = W.Player->GetActorForwardVector().GetSafeNormal2D();
	TestTrue(TEXT("Standing still"), W.Move->Velocity.Size2D() < 1.f);
	W.HoldInput(Forward, 1);
	TestEqual(TEXT("Full speed after one frame (no acceleration ramp)"), static_cast<float>(W.Move->Velocity.Size2D()), WowRunSpeed, 1.f);
	W.HoldInput(Forward, 10);
	W.Tick();
	TestTrue(TEXT("Stopped after one frame without input (no sliding)"), W.Move->Velocity.Size2D() < 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTMovementNoAirControlTest, "DarkTouch.Movement.NoAirControl", DTMovementTestFlags)
bool FDTMovementNoAirControlTest::RunTest(const FString& Parameters)
{
	FMovementWorld W;
	if (!W.Init(*this, FVector(0.f, 0.f, 200.f)) || !TestTrue(TEXT("Player lands on the floor"), W.WaitForGround()))
	{
		return false;
	}
	const FVector Forward = W.Player->GetActorForwardVector().GetSafeNormal2D();
	const FVector Right = W.Player->GetActorRightVector().GetSafeNormal2D();

	// 1. Running jump: the take-off velocity is kept whatever the input does in the air.
	W.HoldInput(Forward, 20);
	W.Player->Jump();
	W.HoldInput(Forward, 1);
	W.Player->StopJumping();
	TestTrue(TEXT("Running jump: airborne"), W.Move->IsFalling());
	const FVector TakeOff = FVector(W.Move->Velocity.X, W.Move->Velocity.Y, 0.f);
	TestEqual(TEXT("Running jump: take-off at run speed"), static_cast<float>(TakeOff.Size()), WowRunSpeed, 1.f);
	float MaxDrift = 0.f;
	int32 AirFrames = 0;
	for (; AirFrames < 120 && W.Move->IsFalling(); ++AirFrames)
	{
		// Alternate sideways, backward and no input mid-air.
		const FVector Input = AirFrames % 3 == 0 ? Right : (AirFrames % 3 == 1 ? -Forward : FVector::ZeroVector);
		if (!Input.IsZero())
		{
			W.Player->AddMovementInput(Input, 1.f);
		}
		W.Tick();
		if (W.Move->IsFalling())
		{
			MaxDrift = FMath::Max(MaxDrift, static_cast<float>((FVector(W.Move->Velocity.X, W.Move->Velocity.Y, 0.f) - TakeOff).Size()));
		}
	}
	TestTrue(TEXT("Running jump: some frames in the air"), AirFrames > 10);
	TestTrue(FString::Printf(TEXT("Running jump: horizontal velocity unchanged in the air (max drift %.3f cm/s)"), MaxDrift), MaxDrift < 0.5f);

	// 2. Standing jump: straight up and stays straight up, even with input.
	W.Tick(5); // Stop on the ground (instant).
	TestTrue(TEXT("Standing still before the standing jump"), W.Move->Velocity.Size2D() < 1.f);
	const FVector Start = W.Player->GetActorLocation();
	W.Player->Jump();
	W.Tick();
	W.Player->StopJumping();
	// Input is held in the air; only airborne frames count (on the landing frame the held key moves the player on
	// the ground again, as in WoW).
	FVector LastAirLocation = W.Player->GetActorLocation();
	float MaxAirSpeed = 0.f;
	for (int32 Frame = 0; Frame < 120 && W.Move->IsFalling(); ++Frame)
	{
		W.Player->AddMovementInput(Forward + Right, 1.f);
		W.Tick();
		if (W.Move->IsFalling())
		{
			LastAirLocation = W.Player->GetActorLocation();
			MaxAirSpeed = FMath::Max(MaxAirSpeed, static_cast<float>(W.Move->Velocity.Size2D()));
		}
	}
	const float HorizontalMove = static_cast<float>(FVector::Dist2D(Start, LastAirLocation));
	TestTrue(FString::Printf(TEXT("Standing jump: no horizontal speed in the air (max %.3f cm/s)"), MaxAirSpeed), MaxAirSpeed < 0.5f);
	TestTrue(FString::Printf(TEXT("Standing jump: straight up, no drift in the air (moved %.2f cm)"), HorizontalMove), HorizontalMove < 0.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTMovementTerminalFallTest, "DarkTouch.Movement.TerminalFallSpeed5500", DTMovementTestFlags)
bool FDTMovementTerminalFallTest::RunTest(const FString& Parameters)
{
	FMovementWorld W;
	if (!W.Init(*this, FVector(0.f, 0.f, 0.f), false))
	{
		return false;
	}
	// 5500 / 1764 = 3.1 s to reach it; fall for 5 s.
	float FastestFall = 0.f;
	for (int32 Frame = 0; Frame < 300; ++Frame)
	{
		W.Tick();
		FastestFall = FMath::Max(FastestFall, static_cast<float>(-W.Move->Velocity.Z));
	}
	TestTrue(TEXT("Still falling"), W.Move->IsFalling());
	TestEqual(TEXT("Falling at 5500 cm/s after 5 s"), static_cast<float>(-W.Move->Velocity.Z), WowTerminalFallSpeed, 1.f);
	TestTrue(FString::Printf(TEXT("Never faster than 5500 (fastest %.1f)"), FastestFall), FastestFall <= WowTerminalFallSpeed + 0.5f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
