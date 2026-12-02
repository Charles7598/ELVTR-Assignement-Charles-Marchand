#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "DTHUDLayout.h"
#include "DTInputConfig.h"
#include "DTKeyboardLayout.h"
#include "DTPlayerConfig.h"
#include "DTSpellEffect_Projectile.h"
#include "DTTrainingDummy.h"
#include "DarkTouchHUDWidget.h"
#include "OverheadBarComponent.h"
#include "ResourceBarWidget.h"
#include "DTProjectile.h"
#include "DTPlayerCharacter.h"
#include "AimingConfig.h"
#include "Engine/GameInstance.h"
#include "InputMappingContext.h"
#include "GameFramework/GameModeBase.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "ActionBarLayout.h"
#include "CameraRigConfig.h"
#include "CastingConfig.h"
#include "HealthComponent.h"
#include "HealthConfig.h"
#include "InputAction.h"
#include "SpellDefinition.h"
#include "UObject/Package.h"
#include "EngineUtils.h"
#include "Sound/SoundBase.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/App.h"
#include "NiagaraComponent.h"
#include "NiagaraEmitterInstance.h"
#include "NiagaraSystem.h"
#include "NiagaraSystemInstance.h"
#include "NiagaraSystemInstanceController.h"

namespace DTWeek1Tests
{
	constexpr EAutomationTestFlags DTWeek1TestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	const TCHAR* PlayerConfigPath = TEXT("/Game/DarkTouch/Data/DA_PlayerConfig.DA_PlayerConfig");
	const TCHAR* DeathboltPath = TEXT("/Game/DarkTouch/Data/DA_Spell_Deathbolt.DA_Spell_Deathbolt");
	const TCHAR* DummyConfigPath = TEXT("/Game/DarkTouch/Data/DA_TrainingDummyConfig.DA_TrainingDummyConfig");

	// Canon numbers (canon.md, validated 2026-10-27).
	constexpr float CanonGCD = 1.f;
	constexpr float CanonPushback = 1.5f;
	constexpr float CanonDeathboltCast = 1.5f;   // designer 2026-11-03 (was 1.75)
	constexpr float CanonDeathboltDamage = 60.f;
	constexpr int32 CanonPlayerHP = 1000;
	constexpr int32 CanonDummyHP = 400;
	constexpr float CanonArmLength = 200.f;
	constexpr float CanonArmMin = 50.f; // 50 since 2026-10-27 (no zoom to 0).
	constexpr float CanonArmMax = 600.f;
	constexpr float CanonWalkSpeed = 640.f; // WoW run speed 7.0 yd/s (designer, 2026-10-27; was the template's 500).
	constexpr float CanonJumpZVelocity = 727.f; // WoW jump take-off 7.955 yd/s (designer, 2026-10-27; was 500).
	constexpr float CanonBackwardSpeed = 640.f; // As fast backward as forward (designer, 2026-10-27; was WoW backpedal 411).
	const FVector CanonSocketOffset(20.f, 50.f, 70.f); // Y=50 since 2026-10-27 (W1-GP-19).
	constexpr int32 CanonSlotCount = 18;
	constexpr int32 DeathboltSlotIndex = 6; // Slot 7 = key 3 (A, E, R, F, 1, 2, 3...).
}

using namespace DTWeek1Tests;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTDataMatchesCanonTest, "DarkTouch.Data.MatchesCanon", DTWeek1TestFlags)
bool FDTDataMatchesCanonTest::RunTest(const FString& Parameters)
{
	const UDTPlayerConfig* Player = LoadObject<UDTPlayerConfig>(nullptr, PlayerConfigPath);
	if (!TestNotNull(TEXT("DA_PlayerConfig exists"), Player))
	{
		return false;
	}

	if (TestNotNull(TEXT("Casting config"), Player->Casting.Get()))
	{
		TestEqual(TEXT("GCD 1 s"), Player->Casting->GlobalCooldown, CanonGCD, KINDA_SMALL_NUMBER);
		TestEqual(TEXT("Pushback 1.5 s"), Player->Casting->PushbackPerHit, CanonPushback, KINDA_SMALL_NUMBER);
		TestEqual(TEXT("Pushback lockout 0.5 s (designer, 2026-11-07)"), Player->Casting->PushbackLockout, 0.5f, KINDA_SMALL_NUMBER);
	}
	if (TestNotNull(TEXT("Player health config"), Player->Health.Get()))
	{
		TestEqual(TEXT("Player HP 1000"), Player->Health->MaxHealth, CanonPlayerHP);
	}
	if (TestNotNull(TEXT("Camera config"), Player->Camera.Get()))
	{
		TestTrue(TEXT("Socket offset (20, 50, 70)"), Player->Camera->SocketOffset.Equals(CanonSocketOffset));
		TestEqual(TEXT("Arm length 200"), Player->Camera->DefaultArmLength, CanonArmLength, KINDA_SMALL_NUMBER);
		TestEqual(TEXT("Wheel min 50"), Player->Camera->MinArmLength, CanonArmMin, KINDA_SMALL_NUMBER);
		TestEqual(TEXT("Wheel max 600"), Player->Camera->MaxArmLength, CanonArmMax, KINDA_SMALL_NUMBER);
	}
	if (TestNotNull(TEXT("Aiming config"), Player->Aiming.Get()))
	{
		// Canon (2026-10-27): the crosshair is at the screen centre (0.5, 0.5).
		TestEqual(TEXT("Crosshair centred horizontally (X = 0.5)"), Player->Aiming->CrosshairScreenPosition.X, 0.5, static_cast<double>(KINDA_SMALL_NUMBER));
		TestEqual(TEXT("Crosshair centred vertically (Y = 0.5)"), Player->Aiming->CrosshairScreenPosition.Y, 0.5, static_cast<double>(KINDA_SMALL_NUMBER));
	}
	TestEqual(TEXT("Run speed 640 (WoW)"), Player->MaxWalkSpeed, CanonWalkSpeed, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("Jump take-off 727 (WoW)"), Player->JumpZVelocity, CanonJumpZVelocity, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("Backward speed 640 = run speed"), Player->BackpedalSpeed, CanonBackwardSpeed, KINDA_SMALL_NUMBER);
	TestTrue(TEXT("Turns around to run backward"), Player->bTurnToRunBackward);

	const USpellDefinition* Bolt = LoadObject<USpellDefinition>(nullptr, DeathboltPath);
	if (TestNotNull(TEXT("DA_Spell_Deathbolt exists"), Bolt))
	{
		TestEqual(TEXT("Deathbolt cast 1.5 s"), Bolt->CastTime, CanonDeathboltCast, KINDA_SMALL_NUMBER);
		TestTrue(TEXT("Deathbolt is on the GCD"), Bolt->bTriggersGlobalCooldown && !Bolt->bCastableDuringGlobalCooldown);
		TestFalse(TEXT("Deathbolt is not castable while moving"), Bolt->bCastableWhileMoving);
		const UDTSpellEffect_Projectile* Effect = Cast<UDTSpellEffect_Projectile>(Bolt->Effect);
		if (TestNotNull(TEXT("Deathbolt fires a projectile"), Effect))
		{
			TestEqual(TEXT("Deathbolt 60 damage"), Effect->Damage, CanonDeathboltDamage, KINDA_SMALL_NUMBER);
			TestTrue(TEXT("Projectile class set"), Effect->ProjectileClass != nullptr);
			TestTrue(TEXT("Projectile speed set"), Effect->ProjectileSpeed > 0.f);
		}
	}

	if (TestNotNull(TEXT("Action bar"), Player->ActionBar.Get()))
	{
		TestEqual(TEXT("18 slots"), Player->ActionBar->Slots.Num(), CanonSlotCount);
		TestTrue(TEXT("Deathbolt in slot 7 (key 3)"), Player->ActionBar->GetSpellInSlot(DeathboltSlotIndex) == Bolt);
	}

	if (TestNotNull(TEXT("Input config"), Player->Input.Get()))
	{
		TestEqual(TEXT("18 slot actions"), Player->Input->SlotActions.Num(), CanonSlotCount);
		bool bFoundKey3 = false;
		const UInputAction* Slot7 = Player->Input->SlotActions.IsValidIndex(DeathboltSlotIndex) ? Player->Input->SlotActions[DeathboltSlotIndex].Get() : nullptr;
		for (const FDTKeyBinding& Binding : Player->Input->Bindings)
		{
			if (Binding.Action == Slot7 && Binding.Key == EKeys::Three && !Binding.bWithShift)
			{
				bFoundKey3 = true;
			}
		}
		TestTrue(TEXT("Slot 7 bound to key 3"), bFoundKey3);
	}

	const UDTTrainingDummyConfig* Dummy = LoadObject<UDTTrainingDummyConfig>(nullptr, DummyConfigPath);
	if (TestNotNull(TEXT("DA_TrainingDummyConfig exists"), Dummy) && TestNotNull(TEXT("Dummy health"), Dummy->Health.Get()))
	{
		TestEqual(TEXT("Dummy HP 400"), Dummy->Health->MaxHealth, CanonDummyHP);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTDummyDiesAfter7BoltsTest, "DarkTouch.Deathbolt.DummyDiesAfterSevenBolts", DTWeek1TestFlags)
bool FDTDummyDiesAfter7BoltsTest::RunTest(const FString& Parameters)
{
	const USpellDefinition* Bolt = LoadObject<USpellDefinition>(nullptr, DeathboltPath);
	const UDTTrainingDummyConfig* Dummy = LoadObject<UDTTrainingDummyConfig>(nullptr, DummyConfigPath);
	const UDTSpellEffect_Projectile* Effect = Bolt ? Cast<UDTSpellEffect_Projectile>(Bolt->Effect) : nullptr;
	if (!TestNotNull(TEXT("Deathbolt effect"), Effect) || !TestNotNull(TEXT("Dummy config"), Dummy) || !TestNotNull(TEXT("Dummy health config"), Dummy->Health.Get()))
	{
		return false;
	}

	UHealthComponent* Health = NewObject<UHealthComponent>(GetTransientPackage());
	Health->Config = Dummy->Health;
	Health->ResetToMax();
	for (int32 Hit = 1; Hit <= 6; ++Hit)
	{
		Health->ApplyDamage(Effect->Damage, nullptr);
	}
	TestFalse(TEXT("Alive after 6 bolts (400 - 360 = 40)"), Health->IsDead());
	TestEqual(TEXT("40 HP left"), Health->GetHealth(), 40);
	Health->ApplyDamage(Effect->Damage, nullptr);
	TestTrue(TEXT("Dead after the 7th bolt"), Health->IsDead());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTProjectileHitsDummyTest, "DarkTouch.Deathbolt.ProjectileDamagesDummyInWorld", DTWeek1TestFlags)
bool FDTProjectileHitsDummyTest::RunTest(const FString& Parameters)
{
	UClass* DummyClass = LoadClass<ADTTrainingDummy>(nullptr, TEXT("/Game/DarkTouch/Blueprints/BP_DTTrainingDummy.BP_DTTrainingDummy_C"));
	const USpellDefinition* Bolt = LoadObject<USpellDefinition>(nullptr, DeathboltPath);
	const UDTSpellEffect_Projectile* Effect = Bolt ? Cast<UDTSpellEffect_Projectile>(Bolt->Effect) : nullptr;
	if (!TestNotNull(TEXT("Dummy Blueprint"), DummyClass) || !TestNotNull(TEXT("Deathbolt effect"), Effect) || !TestNotNull(TEXT("Projectile class"), Effect->ProjectileClass.Get()) || !GEngine)
	{
		return false;
	}

	// A real game setup: a game instance owns the world, and the world has a game mode (APawn::ShouldTakeDamage
	// refuses all damage in a world without one, as the engine does in a real game too).
	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	GameInstance->AddToRoot();
	GameInstance->InitializeStandalone();
	UWorld* World = GameInstance->GetWorld();
	if (!TestNotNull(TEXT("Test world"), World))
	{
		GameInstance->Shutdown();
		GameInstance->RemoveFromRoot();
		return false;
	}
	const FURL URL;
	TestTrue(TEXT("Game mode created"), World->SetGameMode(URL));
	World->InitializeActorsForPlay(URL);
	World->BeginPlay();
	TestNotNull(TEXT("World has a game mode"), World->GetAuthGameMode());
	TestTrue(TEXT("World has begun play"), World->HasBegunPlay());

	ADTTrainingDummy* Dummy = World->SpawnActor<ADTTrainingDummy>(DummyClass, FVector(600.f, 0.f, 0.f), FRotator::ZeroRotator);
	ADTProjectile* Projectile = World->SpawnActor<ADTProjectile>(Effect->ProjectileClass, FVector::ZeroVector, FRotator::ZeroRotator);
	if (TestNotNull(TEXT("Dummy spawned"), Dummy) && TestNotNull(TEXT("Projectile spawned"), Projectile) && TestNotNull(TEXT("Dummy health"), Dummy->GetHealth()))
	{
		const int32 StartHealth = Dummy->GetHealth()->GetHealth();
		TestTrue(TEXT("Dummy began play at full health"), Dummy->HasActorBegunPlay() && StartHealth > 0);
		Projectile->InitProjectile(Effect->Damage, Effect->ProjectileSpeed, Effect->ProjectileLifetime, FVector::ForwardVector);
		for (int32 Frame = 0; Frame < 60; ++Frame)
		{
			++GFrameCounter; // Tick functions run at most once per engine frame.
			World->Tick(LEVELTICK_All, 1.f / 60.f);
		}
		TestEqual(TEXT("The projectile hit the dummy for 60"), StartHealth - Dummy->GetHealth()->GetHealth(), 60);
	}

	World->EndPlay(EEndPlayReason::Quit);
	GameInstance->Shutdown();
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	GameInstance->RemoveFromRoot();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTDeathboltSoundsTest, "DarkTouch.Deathbolt.SoundsOnCastAndImpact", DTWeek1TestFlags)
bool FDTDeathboltSoundsTest::RunTest(const FString& Parameters)
{
	const USpellDefinition* Bolt = LoadObject<USpellDefinition>(nullptr, DeathboltPath);
	const UDTSpellEffect_Projectile* Effect = Bolt ? Cast<UDTSpellEffect_Projectile>(Bolt->Effect) : nullptr;
	if (!TestNotNull(TEXT("Deathbolt effect"), Effect) || !TestNotNull(TEXT("Projectile class"), Effect->ProjectileClass.Get()) || !GEngine)
	{
		return false;
	}

	// The 1 cast and 1 impact sound kept by the designer (W1-SND-03, 2026-11-07) are assigned, none empty.
	TestEqual(TEXT("1 cast sound"), Effect->CastSounds.Num(), 1);
	TestEqual(TEXT("1 impact sound"), Effect->ImpactSounds.Num(), 1);
	TestFalse(TEXT("No empty cast sound"), Effect->CastSounds.Contains(nullptr));
	TestFalse(TEXT("No empty impact sound"), Effect->ImpactSounds.Contains(nullptr));

	// Deathbolt has a cast time: its cast sound plays at cast start, not when it fires (W1-SND-01).
	TestFalse(TEXT("Deathbolt cast sound is not played on fire"), UDTSpellEffect_Projectile::PlaysCastSoundOnFire(Bolt));
	USpellDefinition* Instant = NewObject<USpellDefinition>();
	Instant->CastTime = 0.f;
	TestTrue(TEXT("An instant spell plays its cast sound on fire"), UDTSpellEffect_Projectile::PlaysCastSoundOnFire(Instant));

	// The random pick always returns one of the list, and nothing for an empty list.
	for (int32 Try = 0; Try < 20; ++Try)
	{
		TestTrue(TEXT("Picked cast sound is in the list"), Effect->CastSounds.Contains(ADTProjectile::PickRandomSound(Effect->CastSounds)));
	}
	TestNull(TEXT("Empty list picks nothing"), ADTProjectile::PickRandomSound(TArray<TObjectPtr<USoundBase>>()));
	TArray<TObjectPtr<USoundBase>> OnlyEmpty;
	OnlyEmpty.Add(nullptr);
	TestNull(TEXT("List of empty entries picks nothing"), ADTProjectile::PickRandomSound(OnlyEmpty));

	// Firing the spell hands the impact sounds to the projectile it spawns.
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("Test world"), World))
	{
		return false;
	}
	FWorldContext& WorldContext = GEngine->CreateNewWorldContext(EWorldType::Game);
	WorldContext.SetCurrentWorld(World);
	AActor* Caster = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity);
	if (TestNotNull(TEXT("Caster spawned"), Caster))
	{
		FSpellExecutionContext Context;
		Context.Caster = Caster;
		Context.Spell = Bolt;
		Effect->Execute(Context);
		ADTProjectile* Fired = nullptr;
		for (TActorIterator<ADTProjectile> It(World); It; ++It)
		{
			Fired = *It;
		}
		if (TestNotNull(TEXT("Deathbolt spawned a projectile"), Fired))
		{
			TestTrue(TEXT("The projectile carries the impact sounds"), Fired->GetImpactSounds() == Effect->ImpactSounds);
			TestTrue(TEXT("The projectile carries the flight sound (or none)"), Effect->FlightSounds.Num() == 0 ? Fired->GetFlightSound() == nullptr : Effect->FlightSounds.Contains(Fired->GetFlightSound()));
		}

		// With a flight sound set (stand-in sound until the designer's loop arrives), the bolt carries it.
		UDTSpellEffect_Projectile* WithFlight = DuplicateObject<UDTSpellEffect_Projectile>(Effect, GetTransientPackage());
		WithFlight->FlightSounds = { Effect->CastSounds.Num() > 0 ? Effect->CastSounds[0] : nullptr };
		if (TestNotNull(TEXT("Stand-in flight sound"), WithFlight->FlightSounds[0].Get()))
		{
			WithFlight->Execute(Context);
			ADTProjectile* Second = nullptr;
			for (TActorIterator<ADTProjectile> It(World); It; ++It)
			{
				if (*It != Fired)
				{
					Second = *It;
				}
			}
			if (TestNotNull(TEXT("Second projectile"), Second))
			{
				TestTrue(TEXT("The projectile carries the flight sound"), Second->GetFlightSound() == WithFlight->FlightSounds[0]);
			}
		}
	}
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

// The Deathbolt look (designer, 2026-11-03, W1-VFX-07): barbed spike mesh, a trail that follows it, and on impact
// the trail fades out for TrailFadeTime instead of popping with the bolt. Niagara needs -WithRendering (run-tests.ps1).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTDeathboltTrailFadesTest, "DarkTouch.Deathbolt.TrailFadesAfterImpact", DTWeek1TestFlags)
bool FDTDeathboltTrailFadesTest::RunTest(const FString& Parameters)
{
	UClass* DummyClass = LoadClass<ADTTrainingDummy>(nullptr, TEXT("/Game/DarkTouch/Blueprints/BP_DTTrainingDummy.BP_DTTrainingDummy_C"));
	const USpellDefinition* Bolt = LoadObject<USpellDefinition>(nullptr, DeathboltPath);
	const UDTSpellEffect_Projectile* Effect = Bolt ? Cast<UDTSpellEffect_Projectile>(Bolt->Effect) : nullptr;
	if (!TestNotNull(TEXT("Dummy Blueprint"), DummyClass) || !TestNotNull(TEXT("Deathbolt effect"), Effect) || !TestNotNull(TEXT("Projectile class"), Effect->ProjectileClass.Get()) || !GEngine)
	{
		return false;
	}
	const ADTProjectile* Defaults = Effect->ProjectileClass->GetDefaultObject<ADTProjectile>();
	TestTrue(TEXT("Deathbolt uses the barbed spike mesh"), Defaults->VisualMesh && Defaults->VisualMesh->GetName() == TEXT("SM_Deathbolt"));
	if (Defaults->VisualMesh)
	{
		// One slot only: the projectile applies VisualMaterial to slot 0.
		const TArray<FStaticMaterial>& Slots = Defaults->VisualMesh->GetStaticMaterials();
		TestEqual(TEXT("Spike mesh has one material slot"), Slots.Num(), 1);
		TestTrue(TEXT("Spike mesh uses its material instance"), Slots.Num() > 0 && Slots[0].MaterialInterface == Defaults->VisualMaterial);
	}
	TestNotNull(TEXT("Deathbolt has a trail"), Defaults->TrailSystem.Get());
	TestNotNull(TEXT("Deathbolt has an impact effect"), Defaults->ImpactSystem.Get());
	TestTrue(TEXT("Trail fade time is set"), Defaults->TrailFadeTime > 0.f);

	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	GameInstance->AddToRoot();
	GameInstance->InitializeStandalone();
	UWorld* World = GameInstance->GetWorld();
	if (!TestNotNull(TEXT("Test world"), World))
	{
		GameInstance->Shutdown();
		GameInstance->RemoveFromRoot();
		return false;
	}
	const FURL URL;
	World->SetGameMode(URL);
	World->InitializeActorsForPlay(URL);
	World->BeginPlay();

	ADTTrainingDummy* Dummy = World->SpawnActor<ADTTrainingDummy>(DummyClass, FVector(600.f, 0.f, 0.f), FRotator::ZeroRotator);
	ADTProjectile* Projectile = World->SpawnActor<ADTProjectile>(Effect->ProjectileClass, FVector::ZeroVector, FRotator::ZeroRotator);
	if (TestNotNull(TEXT("Dummy spawned"), Dummy) && TestNotNull(TEXT("Projectile spawned"), Projectile) && TestNotNull(TEXT("Trail component"), Projectile->GetTrail()))
	{
		TWeakObjectPtr<ADTProjectile> WeakProjectile = Projectile;
		const float Step = 1.f / 60.f;
		auto TickFrames = [World, Step](int32 Frames)
		{
			for (int32 Frame = 0; Frame < Frames; ++Frame)
			{
				++GFrameCounter; // Tick functions run at most once per engine frame.
				World->Tick(LEVELTICK_All, Step);
			}
		};
		auto LiveTrailParticles = [Projectile]() -> int32
		{
			const FNiagaraSystemInstanceControllerPtr Controller = Projectile->GetTrail()->GetSystemInstanceController();
			const FNiagaraSystemInstance* Instance = Controller.IsValid() ? Controller->GetSystemInstance_Unsafe() : nullptr;
			int32 Count = 0;
			if (Instance)
			{
				for (const FNiagaraEmitterInstanceRef& Emitter : Instance->GetEmitters())
				{
					Count += Emitter->GetNumParticles();
				}
			}
			return Count;
		};
		const bool bCanRender = FApp::CanEverRender();
		if (bCanRender)
		{
			TickFrames(30); // Niagara activates once the system is ready; the bolt is not launched yet.
			TestTrue(TEXT("Trail plays before the impact"), Projectile->GetTrail()->IsActive());
		}
		else
		{
			AddInfo(TEXT("No rendering: Niagara is not simulated (run-tests.ps1 -WithRendering checks the trail particles)."));
		}
		Projectile->InitProjectile(Effect->Damage, Effect->ProjectileSpeed, Effect->ProjectileLifetime, FVector::ForwardVector);
		for (int32 Frame = 0; Frame < 60 && WeakProjectile.IsValid() && !Projectile->HasHit(); ++Frame)
		{
			TickFrames(1);
		}
		if (TestTrue(TEXT("Still there right after the impact (trail fading)"), WeakProjectile.IsValid() && Projectile->HasHit()))
		{
			TestFalse(TEXT("Bolt mesh hidden on impact"), Projectile->GetVisual()->IsVisible());
			TestEqual(TEXT("Gone after TrailFadeTime"), Projectile->GetLifeSpan(), Defaults->TrailFadeTime, 0.05f);
			if (bCanRender)
			{
				TickFrames(3);
				TestTrue(TEXT("Trail particles still alive just after the impact (no pop)"), LiveTrailParticles() > 0);
			}
			TickFrames(FMath::CeilToInt(Defaults->TrailFadeTime / Step) + 5);
			TestTrue(TEXT("Removed once the trail has faded"), !WeakProjectile.IsValid() || !IsValid(WeakProjectile.Get()));
		}
	}

	World->EndPlay(EEndPlayReason::Quit);
	GameInstance->Shutdown();
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	GameInstance->RemoveFromRoot();
	return true;
}

namespace DTInputTestUtils
{
	/** Keys the runtime mapping context built from DA_InputConfig gives to an action, on a forced layout. */
	TArray<FKey> KeysForAction(const UDTInputConfig* Input, EDTKeyboardLayoutMode Mode, const UInputAction* Action, bool bOnlyUnshifted)
	{
		TArray<FKey> Keys;
		TSet<TObjectPtr<UInputAction>> Shifted;
		const UInputMappingContext* Context = ADTPlayerCharacter::BuildMappingContextForLayout(GetTransientPackage(), Input, Mode, Shifted);
		if (!Context || !Action)
		{
			return Keys;
		}
		for (const FEnhancedActionKeyMapping& Mapping : Context->GetMappings())
		{
			if (Mapping.Action == Action && (!bOnlyUnshifted || Mapping.Triggers.Num() == 0))
			{
				Keys.Add(Mapping.Key);
			}
		}
		return Keys;
	}

	// What a French AZERTY keyboard really sends for the unshifted number row 1..0 (engine: unshifted character wins).
	const FKey AzertyNumberRow[] = { EKeys::Ampersand, EKeys::E_AccentAigu, EKeys::Quote, EKeys::Apostrophe, EKeys::LeftParantheses,
		EKeys::Hyphen, EKeys::E_AccentGrave, EKeys::Underscore, EKeys::C_Cedille, EKeys::A_AccentGrave };
	const FKey QwertyNumberRow[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine, EKeys::Zero };
	constexpr uint16 FrenchFranceLanguageId = 0x040C;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTAzertyNumberRowTest, "DarkTouch.Input.AzertyNumberRowCastsSlots", DTWeek1TestFlags)
bool FDTAzertyNumberRowTest::RunTest(const FString& Parameters)
{
	using namespace DTKeyboardLayout;
	using namespace DTInputTestUtils;

	// 1. The engine itself: on AZERTY the key labelled 3 sends VK '3' with the character '"' -> EKeys::Quote.
	TestTrue(TEXT("Engine: VK 3 + char '\"' arrives as Quote"), KeyFromCodes({ '3', '"' }) == EKeys::Quote);
	TestTrue(TEXT("Engine: VK 3 + char '3' arrives as Three (QWERTY)"), KeyFromCodes({ '3', '3' }) == EKeys::Three);

	// 2. The translation gives exactly those keys for the whole number row.
	for (int32 Index = 0; Index < 10; ++Index)
	{
		const FKey Azerty = TranslatePhysicalKey(QwertyNumberRow[Index], EDTKeyboardLayoutMode::ForceAzerty);
		TestTrue(FString::Printf(TEXT("AZERTY number row %d -> %s (got %s)"), (Index + 1) % 10, *AzertyNumberRow[Index].ToString(), *Azerty.ToString()), Azerty == AzertyNumberRow[Index]);
		TestTrue(FString::Printf(TEXT("QWERTY number row %d stays a digit"), (Index + 1) % 10), TranslatePhysicalKey(QwertyNumberRow[Index], EDTKeyboardLayoutMode::ForceQwerty) == QwertyNumberRow[Index]);
	}

	// 3. The real input config: slot 7 (Deathbolt) is on the key labelled 3 on both layouts.
	const UDTPlayerConfig* Player = LoadObject<UDTPlayerConfig>(nullptr, PlayerConfigPath);
	const UDTInputConfig* Input = Player ? Player->Input.Get() : nullptr;
	if (TestNotNull(TEXT("Input config"), Input))
	{
		const UInputAction* Slot7 = Input->SlotActions.IsValidIndex(DeathboltSlotIndex) ? Input->SlotActions[DeathboltSlotIndex].Get() : nullptr;
		TestTrue(TEXT("AZERTY: slot 7 (Deathbolt) mapped to Quote, the key labelled 3"), KeysForAction(Input, EDTKeyboardLayoutMode::ForceAzerty, Slot7, true).Contains(EKeys::Quote));
		TestTrue(TEXT("QWERTY: slot 7 (Deathbolt) mapped to Three"), KeysForAction(Input, EDTKeyboardLayoutMode::ForceQwerty, Slot7, true).Contains(EKeys::Three));
		TestTrue(TEXT("Keycap label of AZERTY Quote is 3"), GetKeycapLabel(EKeys::Quote, EDTKeyboardLayoutMode::ForceAzerty).ToString() == TEXT("3"));
		TestTrue(TEXT("Keycap label of QWERTY Three is 3"), GetKeycapLabel(EKeys::Three, EDTKeyboardLayoutMode::ForceQwerty).ToString() == TEXT("3"));
	}

	// 4. The OS itself, when a French keyboard layout is installed (no layout is activated or installed by the test).
	const uint64 French = FindInstalledLayout(FrenchFranceLanguageId);
	if (French != 0)
	{
		for (int32 Index = 0; Index < 10; ++Index)
		{
			const FKey FromOS = TranslatePhysicalKeyForLayout(QwertyNumberRow[Index], French);
			TestTrue(FString::Printf(TEXT("Windows French layout: number row %d -> %s (got %s)"), (Index + 1) % 10, *AzertyNumberRow[Index].ToString(), *FromOS.ToString()), FromOS == AzertyNumberRow[Index]);
		}
	}
	else
	{
		AddInfo(TEXT("No French (France) keyboard layout installed: OS check skipped, reference table checked."));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTAzertyZQSDTest, "DarkTouch.Input.AzertyZQSDMoves", DTWeek1TestFlags)
bool FDTAzertyZQSDTest::RunTest(const FString& Parameters)
{
	using namespace DTKeyboardLayout;
	using namespace DTInputTestUtils;

	TestTrue(TEXT("Engine: VK Z + char Z arrives as Z"), KeyFromCodes({ 'Z', 'Z' }) == EKeys::Z);

	const UDTPlayerConfig* Player = LoadObject<UDTPlayerConfig>(nullptr, PlayerConfigPath);
	const UDTInputConfig* Input = Player ? Player->Input.Get() : nullptr;
	if (!TestNotNull(TEXT("Input config"), Input) || !TestNotNull(TEXT("Move action"), Input->MoveAction.Get()))
	{
		return false;
	}

	const TArray<FKey> Azerty = KeysForAction(Input, EDTKeyboardLayoutMode::ForceAzerty, Input->MoveAction, false);
	for (const FKey& Key : { EKeys::Z, EKeys::Q, EKeys::S, EKeys::D })
	{
		TestTrue(FString::Printf(TEXT("AZERTY: move on %s"), *Key.ToString()), Azerty.Contains(Key));
	}
	TestFalse(TEXT("AZERTY: W does not move"), Azerty.Contains(EKeys::W));
	TestFalse(TEXT("AZERTY: A does not move"), Azerty.Contains(EKeys::A));

	const TArray<FKey> Qwerty = KeysForAction(Input, EDTKeyboardLayoutMode::ForceQwerty, Input->MoveAction, false);
	for (const FKey& Key : { EKeys::W, EKeys::A, EKeys::S, EKeys::D })
	{
		TestTrue(FString::Printf(TEXT("QWERTY: move on %s"), *Key.ToString()), Qwerty.Contains(Key));
	}

	// AZERTY A (QWERTY Q position) stays a spell slot, not a strafe.
	const UInputAction* Slot1 = Input->SlotActions.IsValidIndex(0) ? Input->SlotActions[0].Get() : nullptr;
	TestTrue(TEXT("AZERTY: slot 1 on A"), KeysForAction(Input, EDTKeyboardLayoutMode::ForceAzerty, Slot1, true).Contains(EKeys::A));

	const uint64 French = FindInstalledLayout(FrenchFranceLanguageId);
	if (French != 0)
	{
		TestTrue(TEXT("Windows French layout: W position -> Z"), TranslatePhysicalKeyForLayout(EKeys::W, French) == EKeys::Z);
		TestTrue(TEXT("Windows French layout: A position -> Q"), TranslatePhysicalKeyForLayout(EKeys::A, French) == EKeys::Q);
		TestTrue(TEXT("Windows French layout: S position -> S"), TranslatePhysicalKeyForLayout(EKeys::S, French) == EKeys::S);
		TestTrue(TEXT("Windows French layout: D position -> D"), TranslatePhysicalKeyForLayout(EKeys::D, French) == EKeys::D);
		TestTrue(TEXT("Windows French layout: Q position -> A"), TranslatePhysicalKeyForLayout(EKeys::Q, French) == EKeys::A);
	}
	else
	{
		AddInfo(TEXT("No French (France) keyboard layout installed: OS check skipped, reference table checked."));
	}
	TestTrue(TEXT("Space is never translated"), TranslatePhysicalKey(EKeys::SpaceBar, EDTKeyboardLayoutMode::Auto) == EKeys::SpaceBar);
	AddInfo(FString::Printf(TEXT("Active layout on this machine: %s"), *DescribeLayout(EDTKeyboardLayoutMode::Auto)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTHUDHealthBarBelowActionBarTest, "DarkTouch.HUD.PlayerHealthBarBelowActionBar", DTWeek1TestFlags)
bool FDTHUDHealthBarBelowActionBarTest::RunTest(const FString& Parameters)
{
	// W1-UI-16: the player HP bar sits below the action bar, both bottom-centre anchored (18 px gap in the spec).
	UClass* HUDClass = LoadClass<UDarkTouchHUDWidget>(nullptr, TEXT("/Game/DarkTouch/UI/Widgets/WBP_HUD.WBP_HUD_C"));
	UClass* BarClass = LoadClass<UResourceBarWidget>(nullptr, TEXT("/Game/DarkTouch/UI/Widgets/WBP_ResourceBar.WBP_ResourceBar_C"));
	if (!TestNotNull(TEXT("WBP_HUD"), HUDClass) || !TestNotNull(TEXT("WBP_ResourceBar"), BarClass))
	{
		return false;
	}
	const UDarkTouchHUDWidget* HUD = GetDefault<UDarkTouchHUDWidget>(HUDClass);
	const UResourceBarWidget* Bar = GetDefault<UResourceBarWidget>(BarClass);
	if (!TestNotNull(TEXT("WBP_HUD uses a layout asset"), HUD->HUDLayout.Get()))
	{
		return false;
	}
	const UDTHUDLayout& Layout = HUD->GetLayout();
	const double HealthBarTop = Layout.Health.Offset.Y - Bar->BarSize.Y * Layout.Health.Scale; // Offsets are the bottom edges, from the screen bottom.
	TestTrue(TEXT("HP bar top is below the action bar bottom"), HealthBarTop >= Layout.ActionBar.Offset.Y);
	TestTrue(TEXT("HP bar stays on screen"), Layout.Health.Offset.Y <= 0.0);
	TestEqual(TEXT("HP bar centred under the action bar"), Layout.Health.Offset.X, Layout.ActionBar.Offset.X);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTDummyOverheadBarTest, "DarkTouch.HUD.DummyOverheadBarFollowsHealth", DTWeek1TestFlags)
bool FDTDummyOverheadBarTest::RunTest(const FString& Parameters)
{
	UClass* DummyClass = LoadClass<ADTTrainingDummy>(nullptr, TEXT("/Game/DarkTouch/Blueprints/BP_DTTrainingDummy.BP_DTTrainingDummy_C"));
	const UDTTrainingDummyConfig* DummyConfig = LoadObject<UDTTrainingDummyConfig>(nullptr, DummyConfigPath);
	if (!TestNotNull(TEXT("Dummy Blueprint"), DummyClass) || !TestNotNull(TEXT("Dummy config"), DummyConfig) || !GEngine)
	{
		return false;
	}
	const UOverheadBarConfig* BarConfig = DummyConfig->OverheadBar.Get();
	if (!TestNotNull(TEXT("DA_TrainingDummyConfig has an overhead bar config"), BarConfig))
	{
		return false;
	}
	TestTrue(TEXT("Bar above the head (height > 0)"), BarConfig->HeightOffset > 0.f);
	TestTrue(TEXT("Bar has a size"), BarConfig->BarSize.X > 0.0 && BarConfig->BarSize.Y > 0.0);
	TestTrue(TEXT("Bar hides when dead"), BarConfig->bHideWhenDead);

	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	GameInstance->AddToRoot();
	GameInstance->InitializeStandalone();
	UWorld* World = GameInstance->GetWorld();
	if (!TestNotNull(TEXT("Test world"), World))
	{
		GameInstance->Shutdown();
		GameInstance->RemoveFromRoot();
		return false;
	}
	const FURL URL;
	World->SetGameMode(URL);
	World->InitializeActorsForPlay(URL);
	World->BeginPlay();

	ADTTrainingDummy* Dummy = World->SpawnActor<ADTTrainingDummy>(DummyClass, FVector(600.f, 0.f, 0.f), FRotator::ZeroRotator);
	UHealthComponent* Health = Dummy ? Dummy->GetHealth() : nullptr;
	UOverheadBarComponent* Bar = Dummy ? Dummy->GetOverheadBar() : nullptr;
	if (TestNotNull(TEXT("Dummy spawned"), Dummy) && TestNotNull(TEXT("Dummy health"), Health) && TestNotNull(TEXT("Dummy overhead bar"), Bar))
	{
		TestTrue(TEXT("Bar uses the dummy config's bar"), Bar->Config.Get() == BarConfig);
		TestEqual(TEXT("Bar height from data"), static_cast<float>(Bar->GetRelativeLocation().Z), BarConfig->HeightOffset);
		TestTrue(TEXT("Full and shown at spawn"), Bar->IsBarShown() && FMath::IsNearlyEqual(Bar->GetFraction(), 1.f));

		Health->ApplyDamage(100, nullptr); // 400 -> 300
		TestTrue(TEXT("Bar follows damage (300 / 400)"), FMath::IsNearlyEqual(Bar->GetFraction(), 0.75f));

		Health->ApplyDamage(Health->GetHealth(), nullptr);
		TestTrue(TEXT("Dummy dead"), Health->IsDead());
		TestFalse(TEXT("Bar hidden when dead"), Bar->IsBarShown());

		Health->Revive();
		TestTrue(TEXT("Bar shown again on revive"), Bar->IsBarShown());
		TestTrue(TEXT("Bar full on revive"), FMath::IsNearlyEqual(Bar->GetFraction(), 1.f));
	}

	World->EndPlay(EEndPlayReason::Quit);
	GameInstance->Shutdown();
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	GameInstance->RemoveFromRoot();
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
