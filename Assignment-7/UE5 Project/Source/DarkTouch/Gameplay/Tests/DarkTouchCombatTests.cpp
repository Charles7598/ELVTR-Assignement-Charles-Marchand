#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ActionBarLayout.h"
#include "CastingComponent.h"
#include "CastingConfig.h"
#include "CastingTags.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DTCombatConfig.h"
#include "DTPlayerCharacter.h"
#include "DTCombatLibrary.h"
#include "DTEnemyAIController.h"
#include "DTEnemyCharacter.h"
#include "DTEnemyDefinition.h"
#include "DTGameplayTags.h"
#include "DTPlayerCombatComponent.h"
#include "DTPlayerConfig.h"
#include "DTProjectile.h"
#include "DTSpellEffect_Cone.h"
#include "DTGraspHands.h"
#include "DTInputConfig.h"
#include "DTSpellEffect_GroundBurst.h"
#include "DTSpellEffect_GroundRoot.h"
#include "DTSpellEffect_Projectile.h"
#include "DTSpellEffect_Rot.h"
#include "DTRotCurseComponent.h"
#include "DTTrainingDummy.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EngagementSubsystem.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/DamageType.h"
#include "NiagaraSystem.h"
#include "HealthComponent.h"
#include "HealthConfig.h"
#include "Kismet/GameplayStatics.h"
#include "OverheadBarComponent.h"
#include "ResourcePoolComponent.h"
#include "SpellDefinition.h"
#include "UObject/Package.h"
#include "Blueprint/WidgetTree.h"
#include "DarkTouchHUDWidget.h"
#include "PipBarWidget.h"

namespace DTCombatTests
{
	constexpr EAutomationTestFlags DTCombatTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	// Canon numbers (canon.md) and the first numbers of the Combat block (designer, 2026-11-07, W2-GP-01).
	constexpr int32 CanonSoulsMax = 6;
	constexpr int32 CanonSpenderCost = 3;
	constexpr int32 CanonDeathboltSouls = 1;
	constexpr int32 CanonSplintersSouls = 1;
	constexpr int32 CanonSplintersCharges = 2;
	constexpr float CanonSplintersRecharge = 5.f;
	constexpr float CanonSplintersAngle = 30.f;
	constexpr float CanonSplintersLength = 4000.f;
	constexpr float CanonSplintersProcChance = 0.1f;
	constexpr float CanonFreeSpenderChance = 0.05f;
	constexpr float CanonSpenderCastTime = 2.f;
	constexpr float W2ImpaleDamage = 300.f;
	constexpr float W2NovaDamage = 150.f;
	constexpr float W2NovaRadius = 600.f;
	constexpr float W2SplintersDamage = 30.f;
	constexpr int32 W2GuardHP = 500;
	constexpr float W2GuardDamage = 40.f;
	constexpr float W2GuardInterval = 2.5f; // designer, 2026-11-07 (was 2 s)
	constexpr float W2GuardRange = 200.f;
	constexpr float W2GuardAggro = 2000.f;
	constexpr float W2GuardSpeed = 640.f;
	// Action bar slots in key order (A, E, R, F, 1, 2, 3, 4, 5, then Shift + the same). Default layout from the designer
	// (2026-11-15): Splinters on E, Raw Nova on 2, Deathbolt on 3 (canon), Unholy Impale on 4.
	constexpr int32 SplintersSlot = 1;
	constexpr int32 ImpaleSlot = 7;
	constexpr int32 DeathboltSlot = 6;
	constexpr int32 NovaSlot = 5;

	const TCHAR* CombatPlayerConfigPath = TEXT("/Game/DarkTouch/Data/DA_PlayerConfig.DA_PlayerConfig");
	const TCHAR* GuardDefinitionPath = TEXT("/Game/DarkTouch/Data/DA_Enemy_Guard.DA_Enemy_Guard");
	const TCHAR* GuardClassPath = TEXT("/Game/DarkTouch/Blueprints/BP_DTEnemy_Guard.BP_DTEnemy_Guard_C");
	const TCHAR* DummyClassPath = TEXT("/Game/DarkTouch/Blueprints/BP_DTTrainingDummy.BP_DTTrainingDummy_C");

	/** A game world with a game mode (damage needs one), ticked by hand. */
	struct FTestWorld
	{
		UGameInstance* GameInstance = nullptr;
		UWorld* World = nullptr;

		FTestWorld()
		{
			if (!GEngine)
			{
				return;
			}
			GameInstance = NewObject<UGameInstance>(GEngine);
			GameInstance->AddToRoot();
			GameInstance->InitializeStandalone();
			World = GameInstance->GetWorld();
			if (World)
			{
				const FURL URL;
				World->SetGameMode(URL);
				World->InitializeActorsForPlay(URL);
				World->BeginPlay();
			}
		}

		void Tick(float Seconds, float Step = 1.f / 60.f)
		{
			for (float Time = 0.f; World && Time < Seconds - KINDA_SMALL_NUMBER; Time += Step)
			{
				++GFrameCounter;
				World->Tick(LEVELTICK_All, Step);
			}
		}

		~FTestWorld()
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

	/** A caster with Souls, casting and the combat rules, built from test numbers (not the game's data). */
	struct FCasterRig
	{
		AActor* Actor = nullptr;
		UCastingComponent* Casting = nullptr;
		UResourcePoolComponent* Souls = nullptr;
		UDTPlayerCombatComponent* Combat = nullptr;
		UDTCombatConfig* Config = nullptr;
		USpellDefinition* Splinters = nullptr;

		explicit FCasterRig(UWorld* World)
		{
			Actor = World ? World->SpawnActor<AActor>() : nullptr;
			if (!Actor)
			{
				return;
			}
			UCastingConfig* CastConfig = NewObject<UCastingConfig>(Actor);
			CastConfig->GlobalCooldown = 0.f;
			CastConfig->SpellQueueWindow = 0.f;
			Casting = NewObject<UCastingComponent>(Actor, TEXT("Casting"));
			Casting->Config = CastConfig;
			Souls = NewObject<UResourcePoolComponent>(Actor, TEXT("Souls"));
			Souls->ResourceTag = DTGameplayTags::Resource_Souls;
			Splinters = MakeSpell(0.f, 0, CanonSplintersSouls);
			Splinters->MaxCharges = CanonSplintersCharges;
			Splinters->Cooldown = CanonSplintersRecharge;
			// A cone of length 0: hits nothing, but uses the empowered charge like the real one.
			Splinters->Effect = NewObject<UDTSpellEffect_Cone>(Actor);
			Config = NewObject<UDTCombatConfig>(Actor);
			Config->SoulsMax = CanonSoulsMax;
			Config->SplintersSpell = Splinters;
			Combat = NewObject<UDTPlayerCombatComponent>(Actor, TEXT("Combat"));
			Combat->Config = Config;
			Combat->Setup(Souls, Casting);
			Combat->SetRandomSeed(1);
			Casting->RegisterComponent();
			Souls->RegisterComponent();
			Combat->RegisterComponent();
		}

		USpellDefinition* MakeSpell(float CastTime, int32 Cost, int32 Gain) const
		{
			USpellDefinition* Spell = NewObject<USpellDefinition>(Actor);
			Spell->CastTime = CastTime;
			Spell->bTriggersGlobalCooldown = false;
			Spell->ResourceTag = DTGameplayTags::Resource_Souls;
			Spell->ResourceCost = Cost;
			Spell->ResourceGain = Gain;
			return Spell;
		}
	};

	ADTEnemyCharacter* SpawnGuard(UWorld* World, UClass* GuardClass, const FVector& Location)
	{
		if (!World || !GuardClass)
		{
			return nullptr;
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return World->SpawnActor<ADTEnemyCharacter>(GuardClass, Location, FRotator::ZeroRotator, Params);
	}
}

using namespace DTCombatTests;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTSpenderCostsSoulsTest, "DarkTouch.Combat.SpenderCosts3Souls", DTCombatTestFlags)
bool FDTSpenderCostsSoulsTest::RunTest(const FString& Parameters)
{
	FTestWorld TW;
	FCasterRig Rig(TW.World);
	if (!TestNotNull(TEXT("Caster"), Rig.Combat))
	{
		return false;
	}
	USpellDefinition* Spender = Rig.MakeSpell(CanonSpenderCastTime, CanonSpenderCost, 0);
	FGameplayTag Reason;
	Rig.Souls->SetValue(2);
	TestTrue(TEXT("2 Souls cannot start a spender"), Rig.Casting->TryCast(Spender, Reason) == ECastAttemptResult::Failed);
	TestTrue(TEXT("Fail reason is cost"), Reason == CastingTags::Fail_Cost);
	Rig.Souls->SetValue(3);
	TestTrue(TEXT("3 Souls start it"), Rig.Casting->TryCast(Spender, Reason) == ECastAttemptResult::Started);
	TestEqual(TEXT("Nothing paid during the cast"), Rig.Souls->GetValue(), 3);
	Rig.Casting->AdvanceTime(CanonSpenderCastTime);
	TestEqual(TEXT("Fired"), Rig.Casting->GetFiredSpellCount(), 1);
	TestEqual(TEXT("3 Souls paid when it fires"), Rig.Souls->GetValue(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTFillerBuildsSoulsTest, "DarkTouch.Combat.DeathboltGives1SoulMax6", DTCombatTestFlags)
bool FDTFillerBuildsSoulsTest::RunTest(const FString& Parameters)
{
	FTestWorld TW;
	FCasterRig Rig(TW.World);
	if (!TestNotNull(TEXT("Caster"), Rig.Combat))
	{
		return false;
	}
	USpellDefinition* Filler = Rig.MakeSpell(0.f, 0, CanonDeathboltSouls);
	FGameplayTag Reason;
	Rig.Casting->TryCast(Filler, Reason);
	TestEqual(TEXT("Firing alone gives nothing"), Rig.Souls->GetValue(), 0);
	for (int32 Hit = 0; Hit < 8; ++Hit)
	{
		Rig.Combat->GainSoulsOnHit(Filler);
	}
	TestEqual(TEXT("8 hits: capped at 6 (no overcap)"), Rig.Souls->GetValue(), CanonSoulsMax);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTFreeSpenderTest, "DarkTouch.Combat.FreeSpenderPaysTheNextSpender", DTCombatTestFlags)
bool FDTFreeSpenderTest::RunTest(const FString& Parameters)
{
	FTestWorld TW;
	FCasterRig Rig(TW.World);
	if (!TestNotNull(TEXT("Caster"), Rig.Combat))
	{
		return false;
	}
	Rig.Config->FreeSpenderChancePerTarget = 1.f; // Force the roll; the real chance is checked in the data test.
	Rig.Config->SplintersProcChance = 0.f;
	USpellDefinition* Spender = Rig.MakeSpell(0.f, CanonSpenderCost, 0);
	Rig.Combat->NotifySpellHit(Rig.Splinters, nullptr);
	TestTrue(TEXT("A Splinters hit stored a free spender"), Rig.Combat->HasFreeSpender());
	Rig.Combat->NotifySpellHit(Rig.Splinters, nullptr);
	FGameplayTag Reason;
	TestTrue(TEXT("0 Souls: the free spender pays"), Rig.Casting->TryCast(Spender, Reason) == ECastAttemptResult::Fired);
	TestFalse(TEXT("Only one was stored, now used"), Rig.Combat->HasFreeSpender());
	TestTrue(TEXT("The next spender needs Souls again"), Rig.Casting->TryCast(Spender, Reason) == ECastAttemptResult::Failed);
	Rig.Souls->SetValue(4);
	Rig.Combat->NotifySpellHit(Rig.Splinters, nullptr);
	Rig.Casting->TryCast(Spender, Reason);
	TestEqual(TEXT("A free spender keeps the Souls"), Rig.Souls->GetValue(), 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTSplintersProcTest, "DarkTouch.Combat.SplintersProcGrantsEmpoweredCharge", DTCombatTestFlags)
bool FDTSplintersProcTest::RunTest(const FString& Parameters)
{
	FTestWorld TW;
	FCasterRig Rig(TW.World);
	if (!TestNotNull(TEXT("Caster"), Rig.Combat))
	{
		return false;
	}
	Rig.Config->SplintersProcChance = 1.f; // Force the roll.
	Rig.Config->FreeSpenderChancePerTarget = 0.f;
	USpellDefinition* Bolt = Rig.MakeSpell(0.f, 0, CanonDeathboltSouls);
	FGameplayTag Reason;
	Rig.Casting->TryCast(Rig.Splinters, Reason);
	Rig.Casting->TryCast(Rig.Splinters, Reason);
	TestEqual(TEXT("Both charges used"), Rig.Casting->GetCharges(Rig.Splinters), 0);
	TestEqual(TEXT("2 Splinters that hit nobody give no Soul"), Rig.Souls->GetValue(), 0);

	Rig.Combat->NotifySpellHit(Rig.Splinters, nullptr);
	TestEqual(TEXT("Splinters' own hits never proc"), Rig.Combat->GetEmpoweredSplinters(), 0);
	Rig.Combat->NotifySpellHit(Bolt, nullptr);
	TestEqual(TEXT("A Deathbolt hit grants a charge"), Rig.Casting->GetCharges(Rig.Splinters), 1);
	TestEqual(TEXT("and empowers it"), Rig.Combat->GetEmpoweredSplinters(), 1);

	Rig.Souls->SetValue(0);
	TestTrue(TEXT("The granted charge fires at once"), Rig.Casting->TryCast(Rig.Splinters, Reason) == ECastAttemptResult::Fired);
	Rig.Combat->GainSoulsOnHit(Rig.Splinters); // The test cone hits nothing: as if it had.
	TestEqual(TEXT("Empowered Splinters that hits gives 2 Souls"), Rig.Souls->GetValue(), 2);
	TestEqual(TEXT("The empowered charge is used"), Rig.Combat->GetEmpoweredSplinters(), 0);

	// At most 2 procs held: a third is lost.
	Rig.Combat->NotifySpellHit(Bolt, nullptr);
	Rig.Combat->NotifySpellHit(Bolt, nullptr);
	Rig.Combat->NotifySpellHit(Bolt, nullptr);
	TestEqual(TEXT("Never more than 2 empowered"), Rig.Combat->GetEmpoweredSplinters(), 2);
	TestEqual(TEXT("Never more than 2 charges"), Rig.Casting->GetCharges(Rig.Splinters), CanonSplintersCharges);
	TestEqual(TEXT("Double damage, not more"), Rig.Combat->ConsumeSplintersEmpower(), 2.f, KINDA_SMALL_NUMBER);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTSplintersConeShapeTest, "DarkTouch.Splinters.Cone30DegFlatBase40m", DTCombatTestFlags)
bool FDTSplintersConeShapeTest::RunTest(const FString& Parameters)
{
	const FVector Origin = FVector::ZeroVector;
	const FVector Forward = FVector::ForwardVector;
	const float BaseWidth = 2.f * 68.f; // About twice the player's width (capsule diameter 68 cm).
	auto In = [&](const FVector& Point) { return UDTCombatLibrary::IsInCone(Origin, Forward, CanonSplintersLength, CanonSplintersAngle * 0.5f, BaseWidth, 400.f, Point, 0.f); };
	TestTrue(TEXT("Right next to the player, to the side (flat base)"), In(FVector(5.f, 60.f, 0.f)));
	TestFalse(TEXT("Beside the base, outside"), In(FVector(5.f, 90.f, 0.f)));
	TestTrue(TEXT("30 m out, 8 m to the side (inside the 15 deg side)"), In(FVector(3000.f, 800.f, 0.f)));
	TestFalse(TEXT("30 m out, 10 m to the side"), In(FVector(3000.f, 1000.f, 0.f)));
	TestTrue(TEXT("39 m straight ahead"), In(FVector(3900.f, 0.f, 0.f)));
	TestFalse(TEXT("41 m straight ahead"), In(FVector(4100.f, 0.f, 0.f)));
	TestFalse(TEXT("Rounded far edge: 39.5 m ahead and 8 m aside is beyond 40 m"), In(FVector(3950.f, 800.f, 0.f)));
	TestFalse(TEXT("Behind"), In(FVector(-300.f, 0.f, 0.f)));
	return true;
}

// Designer 2026-11-10 (W2-GP-30): each shard flies away from the tip of the cone, so the leftmost shard goes to the left edge.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTSplintersShardsFanFromTheTipTest, "DarkTouch.Splinters.ShardsFanOutFromTheConeTip", DTCombatTestFlags)
bool FDTSplintersShardsFanFromTheTipTest::RunTest(const FString& Parameters)
{
	const float BaseHalfWidth = 68.f; // Two player widths across the base.
	const float Apex = UDTSpellEffect_Cone::ComputeApexDistance(BaseHalfWidth, CanonSplintersAngle);
	TestNearlyEqual(TEXT("Tip of the 30 deg cone: 68 / tan(15 deg) behind the base"), Apex, 253.78f, 0.1f);

	// A shard born on the left edge of the base flies along the left edge of the cone (15 deg), one in the middle straight.
	const FVector Tip(-Apex, 0.f, 0.f);
	const FVector LeftEdgeDir = (FVector(0.f, -BaseHalfWidth, 0.f) - Tip).GetSafeNormal();
	TestNearlyEqual(TEXT("Leftmost shard goes 15 deg to the left"), static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(LeftEdgeDir.Y, LeftEdgeDir.X))), -CanonSplintersAngle * 0.5f, 0.01f);
	const FVector MiddleDir = (FVector::ZeroVector - Tip).GetSafeNormal();
	TestNearlyEqual(TEXT("Middle shard goes straight"), static_cast<float>(MiddleDir.Y), 0.f, 0.0001f);

	// That edge ray stays on the edge of the area that hits: 30 m out, just inside and just outside.
	const float EdgeAt30m = BaseHalfWidth + 3000.f * (-LeftEdgeDir.Y / LeftEdgeDir.X);
	auto In = [&](const FVector& Point) { return UDTCombatLibrary::IsInCone(FVector::ZeroVector, FVector::ForwardVector, CanonSplintersLength, CanonSplintersAngle * 0.5f, 2.f * BaseHalfWidth, 400.f, Point, 0.f); };
	TestTrue(TEXT("Just inside the left edge at 30 m"), In(FVector(3000.f, -(EdgeAt30m - 5.f), 0.f)));
	TestFalse(TEXT("Just outside the left edge at 30 m"), In(FVector(3000.f, -(EdgeAt30m + 5.f), 0.f)));

	TestEqual(TEXT("A 180 deg cone has its tip on the base"), UDTSpellEffect_Cone::ComputeApexDistance(BaseHalfWidth, 180.f), 0.f);
	TestEqual(TEXT("A cone that does not open has no tip"), UDTSpellEffect_Cone::ComputeApexDistance(BaseHalfWidth, 0.f), UDTSpellEffect_Cone::MaxApexDistance);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTSplintersVisualHeightTest, "DarkTouch.Splinters.VisualStartsAtTheTorso", DTCombatTests::DTCombatTestFlags)
bool FDTSplintersVisualHeightTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, TEXT("/Game/DarkTouch/Blueprints/BP_DTPlayerCharacter.BP_DTPlayerCharacter_C"));
	const UDTPlayerConfig* Config = LoadObject<UDTPlayerConfig>(nullptr, DTCombatTests::CombatPlayerConfigPath);
	const USpellDefinition* Splinters = Config && Config->ActionBar ? Config->ActionBar->GetSpellInSlot(DTCombatTests::SplintersSlot) : nullptr;
	const UDTSpellEffect_Cone* Effect = Splinters ? Cast<UDTSpellEffect_Cone>(Splinters->Effect) : nullptr;
	DTCombatTests::FTestWorld Test;
	if (!TestNotNull(TEXT("Player Blueprint"), PlayerClass) || !TestNotNull(TEXT("Splinters effect"), Effect) || !TestNotNull(TEXT("World"), Test.World))
	{
		return false;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADTPlayerCharacter* Player = Test.World->SpawnActor<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 150.f), FRotator::ZeroRotator, Params);
	const UCapsuleComponent* Capsule = Player ? Player->GetCapsuleComponent() : nullptr;
	if (!TestNotNull(TEXT("Capsule"), Capsule))
	{
		return false;
	}
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const FVector Visual = Effect->GetVisualOrigin(Player);
	const double Feet = Player->GetActorLocation().Z - HalfHeight;
	TestEqual(TEXT("Raised from the feet by the asset's value"), Visual.Z - Feet, (double)Effect->VisualHeightAboveFeet, 0.01);
	TestTrue(TEXT("Above the waist, not at the feet"), Effect->VisualHeightAboveFeet > HalfHeight);
	TestTrue(TEXT("Below the top of the head"), Effect->VisualHeightAboveFeet < 2.f * HalfHeight);
	Player->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTSplintersShardsBurstFromOnePointTest, "DarkTouch.Splinters.ShardsBurstFromOnePoint", DTCombatTests::DTCombatTestFlags)
bool FDTSplintersShardsBurstFromOnePointTest::RunTest(const FString& Parameters)
{
	const UDTPlayerConfig* Config = LoadObject<UDTPlayerConfig>(nullptr, DTCombatTests::CombatPlayerConfigPath);
	const USpellDefinition* Splinters = Config && Config->ActionBar ? Config->ActionBar->GetSpellInSlot(DTCombatTests::SplintersSlot) : nullptr;
	const UDTSpellEffect_Cone* Effect = Splinters ? Cast<UDTSpellEffect_Cone>(Splinters->Effect) : nullptr;
	if (!TestNotNull(TEXT("Splinters effect"), Effect))
	{
		return false;
	}
	// W2-GP-31: the shards start from almost one point, much narrower than the base of the area that hits (2 player widths).
	const float HitBaseHalfWidth = 68.f;
	const float StartHalfWidth = Effect->VisualStartHalfWidth;
	TestTrue(TEXT("Shards are born on a spot under a quarter of the hit base"), StartHalfWidth > 0.f && StartHalfWidth < HitBaseHalfWidth * 0.25f);

	// They still open at the cone's angle: the leftmost shard leaves 15 deg to the left...
	const float AngleDeg = Effect->AngleDeg;
	const FVector Tip(-UDTSpellEffect_Cone::ComputeApexDistance(StartHalfWidth, AngleDeg), 0.f, 0.f);
	const FVector LeftDir = (FVector(0.f, -StartHalfWidth, 0.f) - Tip).GetSafeNormal();
	TestNearlyEqual(TEXT("Leftmost shard goes at half the cone's angle"), static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(LeftDir.Y, LeftDir.X))), -AngleDeg * 0.5f, 0.01f);

	// ...and the hitbox is unchanged: the leftmost shard's path stays inside the area that hits, all the way out.
	for (const float Distance : { 200.f, 1500.f, Effect->Length * 0.75f })
	{
		const FVector OnPath = FVector(0.f, -StartHalfWidth, 0.f) + LeftDir * (Distance / LeftDir.X);
		TestTrue(FString::Printf(TEXT("Leftmost shard inside the area that hits at %.0f cm"), Distance),
			UDTCombatLibrary::IsInCone(FVector::ZeroVector, FVector::ForwardVector, Effect->Length, AngleDeg * 0.5f, 2.f * HitBaseHalfWidth, 400.f, OnPath, 0.f));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTCombatDataMatchesTest, "DarkTouch.Data.CombatMatchesCanon", DTCombatTestFlags)
bool FDTCombatDataMatchesTest::RunTest(const FString& Parameters)
{
	const UDTPlayerConfig* Player = LoadObject<UDTPlayerConfig>(nullptr, CombatPlayerConfigPath);
	if (!TestNotNull(TEXT("DA_PlayerConfig"), Player) || !TestNotNull(TEXT("Combat config"), Player->Combat.Get()) || !TestNotNull(TEXT("Action bar"), Player->ActionBar.Get()))
	{
		return false;
	}
	const UDTCombatConfig* Combat = Player->Combat;
	TestEqual(TEXT("Souls max 6"), Combat->SoulsMax, CanonSoulsMax);
	TestEqual(TEXT("Splinters proc 10%"), Combat->SplintersProcChance, CanonSplintersProcChance, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("Free spender 5% per target"), Combat->FreeSpenderChancePerTarget, CanonFreeSpenderChance, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("2 procs held"), Combat->MaxHeldSplintersProcs, 2);
	TestEqual(TEXT("Empowered = double"), Combat->EmpoweredDamageMultiplier, 2.f, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("Empowered gives 2 Souls"), CanonSplintersSouls + Combat->EmpoweredSoulsBonus, 2);

	const UActionBarLayout* Bar = Player->ActionBar;
	const USpellDefinition* Splinters = Bar->GetSpellInSlot(SplintersSlot);
	const USpellDefinition* Impale = Bar->GetSpellInSlot(ImpaleSlot);
	const USpellDefinition* Bolt = Bar->GetSpellInSlot(DeathboltSlot);
	const USpellDefinition* Nova = Bar->GetSpellInSlot(NovaSlot);
	TestTrue(TEXT("Splinters (on E) is the proc spell"), Splinters && Splinters == Combat->SplintersSpell);

	if (TestNotNull(TEXT("Deathbolt on key 3"), Bolt))
	{
		TestEqual(TEXT("Deathbolt gives 1 Soul"), Bolt->ResourceGain, CanonDeathboltSouls);
		TestTrue(TEXT("Deathbolt Souls tag"), Bolt->ResourceTag == DTGameplayTags::Resource_Souls);
	}
	if (TestNotNull(TEXT("Splinters on E"), Splinters))
	{
		TestTrue(TEXT("Splinters is instant"), Splinters->IsInstant());
		TestEqual(TEXT("Splinters 2 charges"), Splinters->MaxCharges, CanonSplintersCharges);
		TestEqual(TEXT("Splinters 5 s per charge"), Splinters->Cooldown, CanonSplintersRecharge, KINDA_SMALL_NUMBER);
		TestEqual(TEXT("Splinters gives 1 Soul"), Splinters->ResourceGain, CanonSplintersSouls);
		const UDTSpellEffect_Cone* Cone = Cast<UDTSpellEffect_Cone>(Splinters->Effect);
		if (TestNotNull(TEXT("Splinters cone effect"), Cone))
		{
			TestEqual(TEXT("Splinters 30 damage"), Cone->Damage, W2SplintersDamage, KINDA_SMALL_NUMBER);
			TestEqual(TEXT("Cone 30 deg"), Cone->AngleDeg, CanonSplintersAngle, KINDA_SMALL_NUMBER);
			TestEqual(TEXT("Cone 40 m"), Cone->Length, CanonSplintersLength, KINDA_SMALL_NUMBER);
			TestEqual(TEXT("Base 2 player widths"), Cone->BaseWidthInCasterWidths, 2.f, KINDA_SMALL_NUMBER);
		}
	}
	if (TestNotNull(TEXT("Unholy Impale on key 4"), Impale))
	{
		TestEqual(TEXT("Impale cast 2 s"), Impale->CastTime, CanonSpenderCastTime, KINDA_SMALL_NUMBER);
		TestEqual(TEXT("Impale costs 3 Souls"), Impale->ResourceCost, CanonSpenderCost);
		TestTrue(TEXT("Impale Souls tag"), Impale->ResourceTag == DTGameplayTags::Resource_Souls);
		const UDTSpellEffect_Projectile* Effect = Cast<UDTSpellEffect_Projectile>(Impale->Effect);
		if (TestNotNull(TEXT("Impale projectile effect"), Effect))
		{
			TestEqual(TEXT("Impale 300 damage"), Effect->Damage, W2ImpaleDamage, KINDA_SMALL_NUMBER);
			TestNotNull(TEXT("Impale projectile"), Effect->ProjectileClass.Get());
		}
	}
	if (TestNotNull(TEXT("Raw Nova on key 2"), Nova))
	{
		TestEqual(TEXT("Nova cast 2 s"), Nova->CastTime, CanonSpenderCastTime, KINDA_SMALL_NUMBER);
		TestEqual(TEXT("Nova costs 3 Souls"), Nova->ResourceCost, CanonSpenderCost);
		const UDTSpellEffect_GroundBurst* Burst = Cast<UDTSpellEffect_GroundBurst>(Nova->Effect);
		if (TestNotNull(TEXT("Nova burst effect"), Burst))
		{
			TestEqual(TEXT("Nova 150 damage"), Burst->Damage, W2NovaDamage, KINDA_SMALL_NUMBER);
			TestEqual(TEXT("Nova radius 6 m"), Burst->Radius, W2NovaRadius, KINDA_SMALL_NUMBER);
		}
	}

	const UDTEnemyDefinition* Guard = LoadObject<UDTEnemyDefinition>(nullptr, GuardDefinitionPath);
	if (TestNotNull(TEXT("DA_Enemy_Guard"), Guard) && TestNotNull(TEXT("Guard health"), Guard->Health.Get()))
	{
		TestEqual(TEXT("Guard 500 HP"), Guard->Health->MaxHealth, W2GuardHP);
		TestEqual(TEXT("Guard 40 damage"), Guard->AttackDamage, W2GuardDamage, KINDA_SMALL_NUMBER);
		TestEqual(TEXT("Guard every 2.5 s"), Guard->AttackInterval, W2GuardInterval, KINDA_SMALL_NUMBER);
		TestEqual(TEXT("Guard reach 2 m"), Guard->AttackRange, W2GuardRange, KINDA_SMALL_NUMBER);
		TestEqual(TEXT("Guard notices at 20 m"), Guard->AggroRange, W2GuardAggro, KINDA_SMALL_NUMBER);
		TestEqual(TEXT("Guard runs at the player's speed"), Guard->MoveSpeed, W2GuardSpeed, KINDA_SMALL_NUMBER);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTGuardAttacksTest, "DarkTouch.Guard.Hits40Every2_5s", DTCombatTestFlags)
bool FDTGuardAttacksTest::RunTest(const FString& Parameters)
{
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, GuardClassPath);
	UClass* DummyClass = LoadClass<ADTTrainingDummy>(nullptr, DummyClassPath);
	if (!TestNotNull(TEXT("Guard Blueprint"), GuardClass) || !TestNotNull(TEXT("Dummy Blueprint"), DummyClass))
	{
		return false;
	}
	FTestWorld TW;
	ADTEnemyCharacter* Guard = SpawnGuard(TW.World, GuardClass, FVector(0.f, 0.f, 100.f));
	ADTTrainingDummy* Dummy = TW.World ? TW.World->SpawnActor<ADTTrainingDummy>(DummyClass, FVector(150.f, 0.f, 100.f), FRotator::ZeroRotator) : nullptr;
	if (!TestNotNull(TEXT("Guard spawned"), Guard) || !TestNotNull(TEXT("Dummy spawned"), Dummy) || !TestNotNull(TEXT("Guard has its AI"), Cast<ADTEnemyAIController>(Guard->GetController())))
	{
		return false;
	}
	const int32 Start = Dummy->GetHealth()->GetHealth();
	// The dummy hits the guard: the guard notices its attacker and fights back.
	UGameplayStatics::ApplyDamage(Guard, 1.f, nullptr, Dummy, UDamageType::StaticClass());
	TW.Tick(0.3f);
	TestTrue(TEXT("The swing has started"), Guard->IsAttacking());
	TestEqual(TEXT("No damage before the windup ends"), Dummy->GetHealth()->GetHealth(), Start);
	TW.Tick(0.5f); // 0.8 s: the first hit landed (windup 0.6 s).
	TestEqual(TEXT("First hit: 40"), Start - Dummy->GetHealth()->GetHealth(), static_cast<int32>(W2GuardDamage));
	TW.Tick(2.f); // 2.8 s: the second swing (at 2.5 s) has not landed yet.
	TestEqual(TEXT("Still one hit at 2.8 s"), Start - Dummy->GetHealth()->GetHealth(), static_cast<int32>(W2GuardDamage));
	TW.Tick(0.5f); // 3.3 s: second hit (swing at 2.5 s + 0.6 s windup).
	TestEqual(TEXT("Second hit 2.5 s after the first"), Start - Dummy->GetHealth()->GetHealth(), static_cast<int32>(2 * W2GuardDamage));
	return true;
}

/** W2-GP-33: Guards attacking the same target take different places around it instead of stacking on one spot. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTGuardsSpreadTest, "DarkTouch.Guard.GuardsSpreadAroundTheirTarget", DTCombatTestFlags)
bool FDTGuardsSpreadTest::RunTest(const FString& Parameters)
{
	constexpr float MinGap = 100.f; // cm between two Guards once spread (their bodies and shields no longer overlap)
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, GuardClassPath);
	UClass* DummyClass = LoadClass<ADTTrainingDummy>(nullptr, DummyClassPath);
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!TestNotNull(TEXT("Guard Blueprint"), GuardClass) || !TestNotNull(TEXT("Dummy Blueprint"), DummyClass) || !TestNotNull(TEXT("Cube"), Cube))
	{
		return false;
	}
	FTestWorld TW;
	AStaticMeshActor* Floor = TW.World ? TW.World->SpawnActor<AStaticMeshActor>(FVector(0.f, 0.f, -50.f), FRotator::ZeroRotator) : nullptr;
	if (!TestNotNull(TEXT("Floor"), Floor) || !Floor->GetStaticMeshComponent())
	{
		return false;
	}
	Floor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
	Floor->GetStaticMeshComponent()->SetStaticMesh(Cube);
	Floor->SetActorScale3D(FVector(100.f, 100.f, 1.f));
	ADTTrainingDummy* Dummy = TW.World->SpawnActor<ADTTrainingDummy>(DummyClass, FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator);
	// Three Guards bunched on one side of the target.
	TArray<ADTEnemyCharacter*> Guards;
	for (int32 Index = 0; Index < 3; ++Index)
	{
		Guards.Add(SpawnGuard(TW.World, GuardClass, FVector(600.f, -60.f + 60.f * Index, 100.f)));
	}
	if (!TestNotNull(TEXT("Dummy"), Dummy) || Guards.Contains(nullptr))
	{
		return false;
	}
	UEngagementSubsystem* Engagement = TW.World->GetSubsystem<UEngagementSubsystem>();
	if (!TestNotNull(TEXT("Engagement subsystem"), Engagement))
	{
		return false;
	}
	for (ADTEnemyCharacter* Guard : Guards)
	{
		UGameplayStatics::ApplyDamage(Guard, 1.f, nullptr, Dummy, UDamageType::StaticClass()); // They target the dummy.
	}
	TW.Tick(8.f);
	TestEqual(TEXT("Three places taken around the target"), Engagement->GetNumEngaged(Dummy), 3);
	for (int32 A = 0; A < Guards.Num(); ++A)
	{
		TestTrue(FString::Printf(TEXT("Guard %d holds a place"), A), Engagement->GetSlotIndex(Guards[A]) != INDEX_NONE);
		TestTrue(FString::Printf(TEXT("Guard %d is in reach of the target"), A), Guards[A]->IsInAttackRange(Dummy, 1.f));
		for (int32 B = A + 1; B < Guards.Num(); ++B)
		{
			const float Gap = static_cast<float>(FVector::Dist2D(Guards[A]->GetActorLocation(), Guards[B]->GetActorLocation()));
			TestTrue(FString::Printf(TEXT("Guards %d and %d spread apart (%.0f cm, min %.0f)"), A, B, Gap, MinGap), Gap >= MinGap);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTGuardCorpseTest, "DarkTouch.Guard.CorpseStaysAfterDeath", DTCombatTestFlags)
bool FDTGuardCorpseTest::RunTest(const FString& Parameters)
{
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, GuardClassPath);
	if (!TestNotNull(TEXT("Guard Blueprint"), GuardClass))
	{
		return false;
	}
	FTestWorld TW;
	ADTEnemyCharacter* Guard = SpawnGuard(TW.World, GuardClass, FVector(0.f, 0.f, 100.f));
	if (!TestNotNull(TEXT("Guard spawned"), Guard) || !TestNotNull(TEXT("Guard health"), Guard->GetHealth()))
	{
		return false;
	}
	TestEqual(TEXT("Guard starts at 500"), Guard->GetHealth()->GetHealth(), W2GuardHP);
	UGameplayStatics::ApplyDamage(Guard, static_cast<float>(W2GuardHP), nullptr, nullptr, UDamageType::StaticClass());
	TW.Tick(5.f);
	TestTrue(TEXT("Dead"), Guard->IsDead());
	TestTrue(TEXT("Its corpse is still there"), IsValid(Guard) && Guard->IsCorpse());
	TestFalse(TEXT("The corpse blocks nothing"), Guard->GetCapsuleComponent()->IsCollisionEnabled());
	TestFalse(TEXT("No aim lock on a corpse"), Guard->IsAimTargetable());
	TestTrue(TEXT("HP bar hidden"), Guard->GetOverheadBar() && Guard->GetOverheadBar()->IsOwnerDead());
	Guard->ResetEnemy();
	TestFalse(TEXT("Reset: alive again"), Guard->IsDead());
	TestEqual(TEXT("Reset: full health"), Guard->GetHealth()->GetHealth(), W2GuardHP);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTSpellEffectsHitEnemiesTest, "DarkTouch.Combat.NovaAndSplintersHitEnemiesInTheirArea", DTCombatTestFlags)
bool FDTSpellEffectsHitEnemiesTest::RunTest(const FString& Parameters)
{
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, GuardClassPath);
	UClass* DummyClass = LoadClass<ADTTrainingDummy>(nullptr, DummyClassPath);
	const UDTPlayerConfig* Player = LoadObject<UDTPlayerConfig>(nullptr, CombatPlayerConfigPath);
	const USpellDefinition* Nova = Player && Player->ActionBar ? Player->ActionBar->GetSpellInSlot(NovaSlot) : nullptr;
	const USpellDefinition* Splinters = Player && Player->ActionBar ? Player->ActionBar->GetSpellInSlot(SplintersSlot) : nullptr;
	const UDTSpellEffect_GroundBurst* Burst = Nova ? Cast<UDTSpellEffect_GroundBurst>(Nova->Effect) : nullptr;
	const UDTSpellEffect_Cone* Cone = Splinters ? Cast<UDTSpellEffect_Cone>(Splinters->Effect) : nullptr;
	if (!TestNotNull(TEXT("Guard"), GuardClass) || !TestNotNull(TEXT("Dummy"), DummyClass) || !TestNotNull(TEXT("Nova effect"), Burst) || !TestNotNull(TEXT("Splinters effect"), Cone))
	{
		return false;
	}
	FTestWorld TW;
	// The dummy is the caster (no team: hostile to the guards). It faces +X; without aiming the burst lands MaxRange ahead.
	ADTTrainingDummy* Caster = TW.World->SpawnActor<ADTTrainingDummy>(DummyClass, FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator);
	const FVector Center(Burst->MaxRange, 0.f, 100.f);
	ADTEnemyCharacter* InA = SpawnGuard(TW.World, GuardClass, Center + FVector(0.f, 500.f, 0.f));
	ADTEnemyCharacter* InB = SpawnGuard(TW.World, GuardClass, Center + FVector(0.f, -300.f, 0.f));
	ADTEnemyCharacter* Out = SpawnGuard(TW.World, GuardClass, Center + FVector(0.f, 1000.f, 0.f));
	if (!TestNotNull(TEXT("Caster"), Caster) || !InA || !InB || !Out)
	{
		return false;
	}
	FSpellExecutionContext Context;
	Context.Caster = Caster;
	Context.Spell = Nova;
	Burst->Execute(Context);
	TestEqual(TEXT("Nova: enemy 5 m from the centre takes 150"), W2GuardHP - InA->GetHealth()->GetHealth(), static_cast<int32>(W2NovaDamage));
	TestEqual(TEXT("Nova: enemy 3 m from the centre takes 150"), W2GuardHP - InB->GetHealth()->GetHealth(), static_cast<int32>(W2NovaDamage));
	TestEqual(TEXT("Nova: enemy 10 m away is untouched"), Out->GetHealth()->GetHealth(), W2GuardHP);

	// Splinters from the same caster: a guard 10 m ahead is in the cone, the one 10 m aside at 40 m is not.
	ADTEnemyCharacter* Ahead = SpawnGuard(TW.World, GuardClass, FVector(1000.f, 0.f, 100.f));
	ADTEnemyCharacter* Aside = SpawnGuard(TW.World, GuardClass, FVector(1000.f, 1500.f, 100.f));
	Context.Spell = Splinters;
	Cone->Execute(Context);
	TestEqual(TEXT("Splinters: 30 to the guard ahead"), W2GuardHP - Ahead->GetHealth()->GetHealth(), static_cast<int32>(W2SplintersDamage));
	TestEqual(TEXT("Splinters: nothing to the guard aside"), Aside->GetHealth()->GetHealth(), W2GuardHP);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTNovaZoneTest, "DarkTouch.Combat.RawNovaShowsItsZoneDuringTheCast", DTCombatTests::DTCombatTestFlags)
bool FDTNovaZoneTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, TEXT("/Game/DarkTouch/Blueprints/BP_DTPlayerCharacter.BP_DTPlayerCharacter_C"));
	const UDTPlayerConfig* Config = LoadObject<UDTPlayerConfig>(nullptr, DTCombatTests::CombatPlayerConfigPath);
	USpellDefinition* Nova = Config && Config->ActionBar ? Config->ActionBar->GetSpellInSlot(DTCombatTests::NovaSlot) : nullptr;
	const UDTSpellEffect_GroundBurst* Burst = Nova ? Cast<UDTSpellEffect_GroundBurst>(Nova->Effect) : nullptr;
	DTCombatTests::FTestWorld Test;
	if (!TestNotNull(TEXT("Player Blueprint"), PlayerClass) || !TestNotNull(TEXT("Raw Nova burst"), Burst) || !TestNotNull(TEXT("World"), Test.World))
	{
		return false;
	}
	TestNotNull(TEXT("The zone has a material"), Burst->ZoneMaterial.Get());

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADTPlayerCharacter* Player = Test.World->SpawnActor<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 150.f), FRotator::ZeroRotator, Params);
	UDecalComponent* Decal = Player ? Player->GetCastZoneDecal() : nullptr;
	UCastingComponent* Casting = Player ? Player->GetCasting() : nullptr;
	if (!TestNotNull(TEXT("Zone decal"), Decal) || !TestNotNull(TEXT("Casting"), Casting))
	{
		return false;
	}
	TestFalse(TEXT("Hidden before the cast"), Decal->IsVisible());

	Casting->OnCastStarted.Broadcast(Nova, DTCombatTests::CanonSpenderCastTime);
	TestTrue(TEXT("Shown during the cast"), Decal->IsVisible());
	TestEqual(TEXT("As wide as the spell"), static_cast<float>(Decal->DecalSize.Y), DTCombatTests::W2NovaRadius);

	Casting->OnCastCancelled.Broadcast(Nova, FGameplayTag());
	TestFalse(TEXT("Hidden when the cast is cancelled"), Decal->IsVisible());

	Casting->OnCastStarted.Broadcast(Nova, DTCombatTests::CanonSpenderCastTime);
	Casting->OnCastSucceeded.Broadcast(Nova);
	TestFalse(TEXT("Hidden when the spell goes off"), Decal->IsVisible());
	Player->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTSoulsOnlyOnHitTest, "DarkTouch.Combat.DeathboltAndSplintersGiveSoulsOnlyOnAHit", DTCombatTests::DTCombatTestFlags)
bool FDTSoulsOnlyOnHitTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, TEXT("/Game/DarkTouch/Blueprints/BP_DTPlayerCharacter.BP_DTPlayerCharacter_C"));
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, DTCombatTests::GuardClassPath);
	const UDTPlayerConfig* Config = LoadObject<UDTPlayerConfig>(nullptr, DTCombatTests::CombatPlayerConfigPath);
	const USpellDefinition* Splinters = Config && Config->ActionBar ? Config->ActionBar->GetSpellInSlot(DTCombatTests::SplintersSlot) : nullptr;
	const USpellDefinition* Bolt = Config && Config->ActionBar ? Config->ActionBar->GetSpellInSlot(DTCombatTests::DeathboltSlot) : nullptr;
	const UDTSpellEffect_Cone* Cone = Splinters ? Cast<UDTSpellEffect_Cone>(Splinters->Effect) : nullptr;
	const UDTSpellEffect_Projectile* BoltEffect = Bolt ? Cast<UDTSpellEffect_Projectile>(Bolt->Effect) : nullptr;
	DTCombatTests::FTestWorld Test;
	if (!TestNotNull(TEXT("Player class"), PlayerClass) || !TestNotNull(TEXT("Guard class"), GuardClass) || !TestNotNull(TEXT("Splinters"), Cone) || !TestNotNull(TEXT("Deathbolt"), BoltEffect) || !TestNotNull(TEXT("World"), Test.World))
	{
		return false;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADTPlayerCharacter* Player = Test.World->SpawnActor<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
	UResourcePoolComponent* Souls = Player ? Player->GetSouls() : nullptr;
	if (!TestNotNull(TEXT("Souls"), Souls))
	{
		return false;
	}
	Souls->SetValue(0);
	FSpellExecutionContext Context;
	Context.Caster = Player;
	Context.Spell = Splinters;

	Cone->Execute(Context);
	TestEqual(TEXT("Splinters that hits nobody: no Soul"), Souls->GetValue(), 0);

	ADTEnemyCharacter* Target = DTCombatTests::SpawnGuard(Test.World, GuardClass, FVector(1000.f, 0.f, 100.f));
	ADTEnemyCharacter* SecondTarget = DTCombatTests::SpawnGuard(Test.World, GuardClass, FVector(1000.f, 200.f, 100.f));
	if (!TestNotNull(TEXT("Guards"), Target) || !TestNotNull(TEXT("Second guard"), SecondTarget))
	{
		return false;
	}
	Cone->Execute(Context);
	TestTrue(TEXT("Splinters hit both guards"), Target->GetHealth()->GetHealth() < DTCombatTests::W2GuardHP && SecondTarget->GetHealth()->GetHealth() < DTCombatTests::W2GuardHP);
	TestEqual(TEXT("Splinters that hits two enemies: 1 Soul, not 2"), Souls->GetValue(), DTCombatTests::CanonSplintersSouls);

	auto FireBolt = [&](const FVector& Direction) -> ADTProjectile*
	{
		FActorSpawnParameters BoltParams = Params;
		BoltParams.Owner = Player;
		BoltParams.Instigator = Player;
		ADTProjectile* Fired = Test.World->SpawnActor<ADTProjectile>(BoltEffect->ProjectileClass, FVector(0.f, 0.f, 100.f), Direction.Rotation(), BoltParams);
		if (Fired)
		{
			Fired->SetSourceSpell(Bolt);
			Fired->InitProjectile(BoltEffect->Damage, BoltEffect->ProjectileSpeed, BoltEffect->ProjectileLifetime, Direction);
			for (int32 Frame = 0; Frame < 600 && !Fired->HasHit(); ++Frame)
			{
				Test.Tick(1.f / 120.f, 1.f / 120.f);
			}
		}
		return Fired;
	};

	// A wall: blocks the bolt but has no health.
	AActor* Wall = Test.World->SpawnActor<AActor>(AActor::StaticClass(), FVector(0.f, -1000.f, 100.f), FRotator::ZeroRotator, Params);
	UBoxComponent* WallBox = Wall ? NewObject<UBoxComponent>(Wall) : nullptr;
	if (!TestNotNull(TEXT("Wall"), WallBox))
	{
		return false;
	}
	WallBox->SetBoxExtent(FVector(300.f));
	WallBox->SetCollisionProfileName(TEXT("BlockAll"));
	Wall->SetRootComponent(WallBox);
	WallBox->RegisterComponent();
	WallBox->SetWorldLocation(FVector(0.f, -1000.f, 100.f));

	Souls->SetValue(0);
	const ADTProjectile* IntoTheWall = FireBolt(FVector(0.f, -1.f, 0.f));
	TestTrue(TEXT("The bolt reached the wall"), IntoTheWall && IntoTheWall->HasHit());
	TestEqual(TEXT("Deathbolt into a wall: no Soul"), Souls->GetValue(), 0);

	const ADTProjectile* IntoTheGuard = FireBolt(FVector::ForwardVector);
	TestTrue(TEXT("The bolt reached the guard"), IntoTheGuard && IntoTheGuard->HasHit());
	TestEqual(TEXT("Deathbolt that hits: 1 Soul"), Souls->GetValue(), DTCombatTests::CanonDeathboltSouls);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTImpaleFormTest,"DarkTouch.Combat.UnholyImpaleFormsAboveTheRightShoulder", DTCombatTests::DTCombatTestFlags)
bool FDTImpaleFormTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, TEXT("/Game/DarkTouch/Blueprints/BP_DTPlayerCharacter.BP_DTPlayerCharacter_C"));
	const UDTPlayerConfig* Config = LoadObject<UDTPlayerConfig>(nullptr, DTCombatTests::CombatPlayerConfigPath);
	USpellDefinition* Impale = Config && Config->ActionBar ? Config->ActionBar->GetSpellInSlot(DTCombatTests::ImpaleSlot) : nullptr;
	const UDTSpellEffect_Projectile* Effect = Impale ? Cast<UDTSpellEffect_Projectile>(Impale->Effect) : nullptr;
	DTCombatTests::FTestWorld Test;
	if (!TestNotNull(TEXT("Player Blueprint"), PlayerClass) || !TestNotNull(TEXT("Impale effect"), Effect) || !TestNotNull(TEXT("World"), Test.World))
	{
		return false;
	}
	TestTrue(TEXT("Impale forms in the air"), Effect->bFormsAboveCaster);
	TestTrue(TEXT("To the right of the caster"), Effect->FormOffset.Y > 0.f);
	TestTrue(TEXT("Above the caster"), Effect->FormOffset.Z > 0.f);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADTPlayerCharacter* Player = Test.World->SpawnActor<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 150.f), FRotator::ZeroRotator, Params);
	UStaticMeshComponent* Form = Player ? Player->GetCastFormVisual() : nullptr;
	UCastingComponent* Casting = Player ? Player->GetCasting() : nullptr;
	if (!TestNotNull(TEXT("Form visual"), Form) || !TestNotNull(TEXT("Casting"), Casting))
	{
		return false;
	}
	TestFalse(TEXT("Hidden before the cast"), Form->IsVisible());

	Casting->OnCastStarted.Broadcast(Impale, DTCombatTests::CanonSpenderCastTime);
	TestTrue(TEXT("Shown during the cast"), Form->IsVisible());
	TestTrue(TEXT("It is the spear of the projectile"), Form->GetStaticMesh() == Effect->ProjectileClass->GetDefaultObject<ADTProjectile>()->VisualMesh);
	const FVector Expected = Player->GetActorTransform().TransformPosition(Effect->FormOffset);
	TestTrue(TEXT("Above the right shoulder, not in the hand"), Form->GetComponentLocation().Equals(Expected, 1.f));

	Casting->OnCastCancelled.Broadcast(Impale, FGameplayTag());
	TestFalse(TEXT("Gone when the cast is cancelled"), Form->IsVisible());

	Casting->OnCastStarted.Broadcast(Impale, DTCombatTests::CanonSpenderCastTime);
	Casting->OnCastSucceeded.Broadcast(Impale);
	TestFalse(TEXT("Gone when the spear leaves"), Form->IsVisible());

	// Firing starts from where it formed.
	FSpellExecutionContext Context;
	Context.Caster = Player;
	Context.Spell = Impale;
	Effect->Execute(Context);
	ADTProjectile* Fired = nullptr;
	for (TActorIterator<ADTProjectile> It(Test.World); It; ++It)
	{
		Fired = *It;
	}
	if (TestNotNull(TEXT("Impale fired"), Fired))
	{
		TestTrue(TEXT("It leaves from where it formed"), Fired->GetActorLocation().Equals(Expected, 1.f));
		Fired->Destroy();
	}
	Player->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTSoulsCostPreviewTest, "DarkTouch.HUD.SpenderCastShowsItsCostOnTheShards", DTCombatTests::DTCombatTestFlags)
bool FDTSoulsCostPreviewTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, TEXT("/Game/DarkTouch/Blueprints/BP_DTPlayerCharacter.BP_DTPlayerCharacter_C"));
	UClass* HUDClass = LoadClass<UDarkTouchHUDWidget>(nullptr, TEXT("/Game/DarkTouch/UI/Widgets/WBP_HUD.WBP_HUD_C"));
	const UDTPlayerConfig* Config = LoadObject<UDTPlayerConfig>(nullptr, DTCombatTests::CombatPlayerConfigPath);
	USpellDefinition* Impale = Config && Config->ActionBar ? Config->ActionBar->GetSpellInSlot(DTCombatTests::ImpaleSlot) : nullptr;
	USpellDefinition* Bolt = Config && Config->ActionBar ? Config->ActionBar->GetSpellInSlot(DTCombatTests::DeathboltSlot) : nullptr;
	DTCombatTests::FTestWorld Test;
	if (!TestNotNull(TEXT("Player Blueprint"), PlayerClass) || !TestNotNull(TEXT("WBP_HUD"), HUDClass) || !TestNotNull(TEXT("Impale"), Impale)
		|| !TestNotNull(TEXT("Deathbolt"), Bolt) || !TestNotNull(TEXT("World"), Test.World))
	{
		return false;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADTPlayerCharacter* Player = Test.World->SpawnActor<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 150.f), FRotator::ZeroRotator, Params);
	UCastingComponent* Casting = Player ? Player->GetCasting() : nullptr;
	UDarkTouchHUDWidget* HUD = NewObject<UDarkTouchHUDWidget>(GetTransientPackage(), HUDClass);
	if (!TestNotNull(TEXT("Casting"), Casting) || !TestNotNull(TEXT("HUD"), HUD))
	{
		return false;
	}
	HUD->Initialize();
	const UPipBarWidget* Shards = HUD->WidgetTree ? HUD->WidgetTree->FindWidget<UPipBarWidget>(TEXT("SoulsBar")) : nullptr;
	if (!TestNotNull(TEXT("Souls gauge"), Shards))
	{
		return false;
	}
	HUD->BindToPawn(Player);
	TestTrue(TEXT("Impale costs Souls"), Impale->ResourceCost > 0);
	TestEqual(TEXT("Nothing reserved before the cast"), Shards->GetReservedCount(), 0);

	Casting->OnCastStarted.Broadcast(Impale, DTCombatTests::CanonSpenderCastTime);
	TestEqual(TEXT("The spender's cost is shown during the cast"), Shards->GetReservedCount(), Impale->ResourceCost);
	Casting->OnCastCancelled.Broadcast(Impale, FGameplayTag());
	TestEqual(TEXT("Gone when the cast is cancelled"), Shards->GetReservedCount(), 0);

	Casting->OnCastStarted.Broadcast(Impale, DTCombatTests::CanonSpenderCastTime);
	Casting->OnCastInterrupted.Broadcast(Impale, FGameplayTag());
	TestEqual(TEXT("Gone when the cast is interrupted"), Shards->GetReservedCount(), 0);

	Casting->OnCastStarted.Broadcast(Impale, DTCombatTests::CanonSpenderCastTime);
	Casting->OnCastSucceeded.Broadcast(Impale);
	TestEqual(TEXT("Gone when the spell leaves"), Shards->GetReservedCount(), 0);

	// Chaining (W2-GP-22): keys pressed during the cast must not remove the preview of the running cast.
	Casting->OnCastStarted.Broadcast(Impale, DTCombatTests::CanonSpenderCastTime);
	Casting->OnCastFailed.Broadcast(Bolt, FGameplayTag());
	TestEqual(TEXT("Another spell refused during the cast keeps the cost shown"), Shards->GetReservedCount(), Impale->ResourceCost);
	Casting->OnCastFailed.Broadcast(Impale, FGameplayTag());
	TestEqual(TEXT("The same spell refused during its own cast keeps the cost shown"), Shards->GetReservedCount(), Impale->ResourceCost);
	Casting->OnCastSucceeded.Broadcast(Bolt);
	TestEqual(TEXT("Another spell firing during the cast keeps the cost shown"), Shards->GetReservedCount(), Impale->ResourceCost);
	Casting->OnCastSucceeded.Broadcast(Impale);
	Casting->OnCastStarted.Broadcast(Impale, DTCombatTests::CanonSpenderCastTime);
	TestEqual(TEXT("The next spender of a chain shows its cost"), Shards->GetReservedCount(), Impale->ResourceCost);
	Casting->OnCastCancelled.Broadcast(Impale, FGameplayTag());
	TestEqual(TEXT("Gone when the chained cast is cancelled"), Shards->GetReservedCount(), 0);

	Casting->OnCastStarted.Broadcast(Bolt, Bolt->CastTime);
	TestEqual(TEXT("A spell that costs no Souls reserves nothing"), Shards->GetReservedCount(), 0);
	Casting->OnCastCancelled.Broadcast(Bolt, FGameplayTag());

	HUD->BindToPawn(nullptr);
	Player->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTFormRotationTest,"DarkTouch.Combat.FormRotationTurnsTheFormButNotTheFlight", DTCombatTests::DTCombatTestFlags)
bool FDTFormRotationTest::RunTest(const FString& Parameters)
{
	const FRotator TestTurn(0.f, 30.f, 0.f);
	const UDTPlayerConfig* Config = LoadObject<UDTPlayerConfig>(nullptr, DTCombatTests::CombatPlayerConfigPath);
	USpellDefinition* Impale = Config && Config->ActionBar ? Config->ActionBar->GetSpellInSlot(DTCombatTests::ImpaleSlot) : nullptr;
	const UDTSpellEffect_Projectile* Effect = Impale ? Cast<UDTSpellEffect_Projectile>(Impale->Effect) : nullptr;
	DTCombatTests::FTestWorld Test;
	if (!TestNotNull(TEXT("Impale effect"), Effect) || !TestNotNull(TEXT("World"), Test.World))
	{
		return false;
	}
	// A copy: the test does not depend on the value the designer has set, and never changes the asset.
	UDTSpellEffect_Projectile* Copy = DuplicateObject<UDTSpellEffect_Projectile>(Effect, GetTransientPackage());
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Caster = Test.World->SpawnActor<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
	if (!TestNotNull(TEXT("Copy"), Copy) || !TestNotNull(TEXT("Caster"), Caster))
	{
		return false;
	}

	Copy->FormRotation = FRotator::ZeroRotator;
	FDTCastForm Straight;
	TestTrue(TEXT("Has a form"), Copy->GetCastForm(Caster, Straight));
	Copy->FormRotation = TestTurn;
	FDTCastForm Turned;
	TestTrue(TEXT("Still has a form"), Copy->GetCastForm(Caster, Turned));
	TestTrue(TEXT("The form turns by FormRotation"), Turned.Rotation.Vector().Equals(TestTurn.RotateVector(Straight.Rotation.Vector()), 0.01f));
	TestTrue(TEXT("It does not move"), Turned.Location.Equals(Straight.Location, 0.01f));

	FSpellExecutionContext Context;
	Context.Caster = Caster;
	Context.Spell = Impale;
	Copy->Execute(Context);
	ADTProjectile* Fired = nullptr;
	for (TActorIterator<ADTProjectile> It(Test.World); It; ++It)
	{
		Fired = *It;
	}
	if (TestNotNull(TEXT("Fired"), Fired))
	{
		TestTrue(TEXT("The flight ignores FormRotation"), Fired->GetActorForwardVector().Equals(Straight.Rotation.Vector(), 0.01f));
		Fired->Destroy();
	}
	Caster->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTImpaleStickTest, "DarkTouch.Combat.UnholyImpaleStaysPlantedHalfwayThenShrinks", DTCombatTests::DTCombatTestFlags)
bool FDTImpaleStickTest::RunTest(const FString& Parameters)
{
	constexpr float CanonStuckDuration = 10.f; // designer, 2026-11-08
	constexpr float CanonEmbedFraction = 0.5f;
	const UDTPlayerConfig* Config = LoadObject<UDTPlayerConfig>(nullptr, DTCombatTests::CombatPlayerConfigPath);
	const USpellDefinition* Impale = Config && Config->ActionBar ? Config->ActionBar->GetSpellInSlot(DTCombatTests::ImpaleSlot) : nullptr;
	const UDTSpellEffect_Projectile* Effect = Impale ? Cast<UDTSpellEffect_Projectile>(Impale->Effect) : nullptr;
	UClass* DummyClass = LoadClass<ADTTrainingDummy>(nullptr, DTCombatTests::DummyClassPath);
	DTCombatTests::FTestWorld Test;
	if (!TestNotNull(TEXT("Impale effect"), Effect) || !TestNotNull(TEXT("Dummy class"), DummyClass) || !TestNotNull(TEXT("World"), Test.World) || !TestNotNull(TEXT("Projectile class"), Effect->ProjectileClass.Get()))
	{
		return false;
	}
	const ADTProjectile* Defaults = Effect->ProjectileClass->GetDefaultObject<ADTProjectile>();
	TestTrue(TEXT("The spear mesh"), Defaults->VisualMesh && Defaults->VisualMesh->GetName() == TEXT("SM_UnholyImpale"));
	TestTrue(TEXT("Keeps the Deathbolt trail"), Defaults->TrailSystem && Defaults->TrailSystem->GetName() == TEXT("NS_Deathbolt_Trail"));
	TestTrue(TEXT("Sticks on impact"), Defaults->bStickOnImpact);
	TestEqual(TEXT("Half of it goes through"), Defaults->EmbedFraction, CanonEmbedFraction, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("Stays 10 s"), Defaults->StuckDuration, CanonStuckDuration, KINDA_SMALL_NUMBER);
	TestTrue(TEXT("Shrinks before it goes"), Defaults->ShrinkDuration > 0.f);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADTTrainingDummy* Dummy = Test.World->SpawnActor<ADTTrainingDummy>(DummyClass, FVector(600.f, 0.f, 0.f), FRotator::ZeroRotator, Params);
	ADTProjectile* Spear = Test.World->SpawnActor<ADTProjectile>(Effect->ProjectileClass, FVector::ZeroVector, FRotator::ZeroRotator, Params);
	if (!TestNotNull(TEXT("Dummy"), Dummy) || !TestNotNull(TEXT("Spear"), Spear) || !Defaults->VisualMesh)
	{
		return false;
	}
	FVector ImpactPoint = FVector::ZeroVector;
	Spear->InitProjectile(Effect->Damage, Effect->ProjectileSpeed, Effect->ProjectileLifetime, FVector::ForwardVector);
	for (int32 Frame = 0; Frame < 120 && !Spear->HasHit(); ++Frame)
	{
		Test.Tick(1.f / 120.f, 1.f / 120.f);
	}
	if (!TestTrue(TEXT("The spear stuck into the dummy"), Spear->IsStuck()))
	{
		return false;
	}
	UCapsuleComponent* Capsule = Dummy->FindComponentByClass<UCapsuleComponent>();
	if (TestNotNull(TEXT("Dummy capsule"), Capsule))
	{
		ImpactPoint = FVector(Dummy->GetActorLocation().X - Capsule->GetScaledCapsuleRadius(), 0.f, 0.f);
	}
	const FBox Bounds = Defaults->VisualMesh->GetBoundingBox();
	const float Scale = Defaults->VisualScale.X;
	const float Length = Bounds.GetSize().X * Scale;
	const float Tip = Spear->GetActorLocation().X + Bounds.Max.X * Scale;
	TestEqual(TEXT("Half the spear is past the surface it hit"), Tip - static_cast<float>(ImpactPoint.X), Length * CanonEmbedFraction, 2.f);
	TestTrue(TEXT("It stays visible"), Spear->GetVisual()->IsVisible());
	TestNotNull(TEXT("It follows the enemy it hit"), Spear->GetAttachParentActor());
	TestEqual(TEXT("The flight clean-up is off"), Spear->GetLifeSpan(), 0.f, KINDA_SMALL_NUMBER);

	TWeakObjectPtr<ADTProjectile> Weak = Spear;
	Test.Tick(CanonStuckDuration - 0.1f, 0.05f);
	if (TestTrue(TEXT("Still there just before 10 s"), Weak.IsValid()))
	{
		TestFalse(TEXT("Not shrinking yet"), Spear->IsShrinking());
		TestTrue(TEXT("At full size"), Spear->GetVisual()->GetRelativeScale3D().Equals(Defaults->VisualScale, KINDA_SMALL_NUMBER));
	}
	Test.Tick(0.15f + Defaults->ShrinkDuration * 0.5f, 0.05f);
	if (TestTrue(TEXT("Still there while it shrinks"), Weak.IsValid()))
	{
		TestTrue(TEXT("Shrinking after 10 s"), Spear->IsShrinking());
		TestTrue(TEXT("Smaller"), Spear->GetVisual()->GetRelativeScale3D().X < Defaults->VisualScale.X);
	}
	Test.Tick(Defaults->ShrinkDuration + 0.1f, 0.05f);
	TestFalse(TEXT("Destroyed once it has shrunk"), Weak.IsValid() && !Weak->IsActorBeingDestroyed());
	return true;
}

namespace DTCombatTests
{
	constexpr int32 GraspSlot = 8; // Key 5.
	constexpr float CanonGraspRootDuration = 4.f;
	constexpr int32 CanonGraspArmPairs = 3; // W2-GP-27.

	const UDTSpellEffect_GroundRoot* LoadGraspEffect(const USpellDefinition*& OutSpell)
	{
		const UDTPlayerConfig* Config = LoadObject<UDTPlayerConfig>(nullptr, CombatPlayerConfigPath);
		OutSpell = Config && Config->ActionBar ? Config->ActionBar->GetSpellInSlot(GraspSlot) : nullptr;
		return OutSpell ? Cast<UDTSpellEffect_GroundRoot>(OutSpell->Effect) : nullptr;
	}

	ADTGraspHands* FindHandsOn(UWorld* World, const AActor* Target)
	{
		for (TActorIterator<ADTGraspHands> It(World); It; ++It)
		{
			if (It->GetTarget() == Target && !It->IsActorBeingDestroyed())
			{
				return *It;
			}
		}
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTGraspRootTest, "DarkTouch.Combat.GraspRootsEveryTargetForFourSeconds", DTCombatTests::DTCombatTestFlags)
bool FDTGraspRootTest::RunTest(const FString& Parameters)
{
	using namespace DTCombatTests;
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, GuardClassPath);
	UClass* DummyClass = LoadClass<ADTTrainingDummy>(nullptr, DummyClassPath);
	const USpellDefinition* Spell = nullptr;
	const UDTSpellEffect_GroundRoot* Effect = LoadGraspEffect(Spell);
	if (!TestNotNull(TEXT("Guard"), GuardClass) || !TestNotNull(TEXT("Dummy"), DummyClass) || !TestNotNull(TEXT("Grasp on key 5"), Effect))
	{
		return false;
	}
	TestEqual(TEXT("Rooted for 4 s"), Effect->RootDuration, CanonGraspRootDuration);
	TestEqual(TEXT("3 pairs of arms"), Effect->Hands.PairCount, CanonGraspArmPairs);
	TestTrue(TEXT("No cast: it goes on the click"), Spell->IsInstant() && Effect->bPlacedWithClick);
	TestTrue(TEXT("Low damage, but some"), Effect->Damage > 0.f && Effect->Damage < W2NovaDamage);
	TestNotNull(TEXT("The zone has a material"), Effect->ZoneMaterial.Get());
	TestNotNull(TEXT("The arm has a mesh"), Effect->Hands.ArmMesh.Get());

	FTestWorld TW;
	ADTTrainingDummy* Caster = TW.World->SpawnActor<ADTTrainingDummy>(DummyClass, FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator);
	const FVector Center(Effect->MaxRange, 0.f, 100.f);
	ADTEnemyCharacter* Inside = SpawnGuard(TW.World, GuardClass, Center + FVector(0.f, Effect->Radius * 0.5f, 0.f));
	ADTEnemyCharacter* Outside = SpawnGuard(TW.World, GuardClass, Center + FVector(0.f, Effect->Radius * 2.f, 0.f));
	if (!TestNotNull(TEXT("Caster"), Caster) || !TestNotNull(TEXT("Inside"), Inside) || !TestNotNull(TEXT("Outside"), Outside))
	{
		return false;
	}
	FSpellExecutionContext Context;
	Context.Caster = Caster;
	Context.Spell = const_cast<USpellDefinition*>(Spell);
	Effect->Execute(Context);
	const FVector HeldAt = Inside->GetActorLocation();

	TestEqual(TEXT("The target takes the damage"), W2GuardHP - Inside->GetHealth()->GetHealth(), static_cast<int32>(Effect->Damage));
	TestTrue(TEXT("The target is rooted"), Inside->IsRooted());
	TestFalse(TEXT("Outside the circle: not rooted"), Outside->IsRooted());
	const ADTGraspHands* Hands = FindHandsOn(TW.World, Inside);
	if (TestNotNull(TEXT("Hands on the target"), Hands))
	{
		TestEqual(TEXT("3 pairs = 6 arms"), Hands->GetArms().Num(), 2 * CanonGraspArmPairs);
	}
	TestNull(TEXT("No hands outside the circle"), FindHandsOn(TW.World, Outside));

	TW.Tick(CanonGraspRootDuration - 0.1f, 0.05f);
	TestTrue(TEXT("Still rooted just before 4 s"), Inside->IsRooted());
	TestTrue(TEXT("It has not walked"), FVector::Dist2D(HeldAt, Inside->GetActorLocation()) < 1.f);
	TW.Tick(0.2f, 0.05f);
	TestFalse(TEXT("Free just after 4 s"), Inside->IsRooted());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTGraspHandsTest, "DarkTouch.Combat.GraspHandsRiseHoldSinkAndFitTheMob", DTCombatTests::DTCombatTestFlags)
bool FDTGraspHandsTest::RunTest(const FString& Parameters)
{
	using namespace DTCombatTests;
	TestEqual(TEXT("Buried at the start"), ADTGraspHands::ComputeRise(0.f, 4.f, 0.25f, 0.4f), 0.f, 0.001f);
	TestEqual(TEXT("Out after the rise"), ADTGraspHands::ComputeRise(0.25f, 4.f, 0.25f, 0.4f), 1.f, 0.001f);
	TestEqual(TEXT("Holds until the end"), ADTGraspHands::ComputeRise(3.9f, 4.f, 0.25f, 0.4f), 1.f, 0.001f);
	TestEqual(TEXT("Half way down"), ADTGraspHands::ComputeRise(4.2f, 4.f, 0.25f, 0.4f), 0.5f, 0.001f);
	TestEqual(TEXT("Gone after the sink"), ADTGraspHands::ComputeRise(4.4f, 4.f, 0.25f, 0.4f), 0.f, 0.001f);
	TestEqual(TEXT("A mob twice as tall gets arms twice as big"), ADTGraspHands::ComputeSizeFactor(178.f, 89.f), 2.f, 0.001f);

	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, GuardClassPath);
	const USpellDefinition* Spell = nullptr;
	const UDTSpellEffect_GroundRoot* Effect = LoadGraspEffect(Spell);
	if (!TestNotNull(TEXT("Guard"), GuardClass) || !TestNotNull(TEXT("Grasp"), Effect))
	{
		return false;
	}
	FTestWorld TW;
	ADTEnemyCharacter* Guard = SpawnGuard(TW.World, GuardClass, FVector(0.f, 0.f, 100.f));
	if (!TestNotNull(TEXT("Guard spawned"), Guard))
	{
		return false;
	}
	Guard->ApplyRoot(CanonGraspRootDuration);
	ADTGraspHands* Hands = ADTGraspHands::ShowOn(Guard, Effect->Hands, CanonGraspRootDuration);
	if (!TestNotNull(TEXT("Hands"), Hands))
	{
		return false;
	}
	TW.Tick(2.f, 0.05f);
	// A second Grasp: the same hands stay, for the new full duration.
	TestTrue(TEXT("A new root extends the same hands"), ADTGraspHands::ShowOn(Guard, Effect->Hands, CanonGraspRootDuration) == Hands);
	TestEqual(TEXT("Held 4 more seconds"), Hands->GetHoldEnd(), 6.f, 0.1f);
	Guard->ApplyRoot(CanonGraspRootDuration);
	TW.Tick(3.f, 0.05f);
	TestTrue(TEXT("The new root counts from the second Grasp"), Guard->IsRooted());

	TWeakObjectPtr<ADTGraspHands> Weak = Hands;
	UGameplayStatics::ApplyDamage(Guard, static_cast<float>(W2GuardHP), nullptr, nullptr, UDamageType::StaticClass());
	TestFalse(TEXT("A dead enemy is not rooted"), Guard->IsRooted());
	TW.Tick(Effect->Hands.SinkTime + 0.2f, 0.05f);
	TestFalse(TEXT("The hands let go of a dead enemy"), Weak.IsValid() && !Weak->IsActorBeingDestroyed());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTGraspPlacementTest, "DarkTouch.Combat.GraspKeyShowsTheZoneAndLeftClickLaunchesIt", DTCombatTests::DTCombatTestFlags)
bool FDTGraspPlacementTest::RunTest(const FString& Parameters)
{
	using namespace DTCombatTests;
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, TEXT("/Game/DarkTouch/Blueprints/BP_DTPlayerCharacter.BP_DTPlayerCharacter_C"));
	const USpellDefinition* Spell = nullptr;
	const UDTSpellEffect_GroundRoot* Effect = LoadGraspEffect(Spell);
	const UDTInputConfig* Input = LoadObject<UDTInputConfig>(nullptr, TEXT("/Game/DarkTouch/Data/DA_InputConfig.DA_InputConfig"));
	FTestWorld TW;
	if (!TestNotNull(TEXT("Player"), PlayerClass) || !TestNotNull(TEXT("Grasp"), Effect) || !TestNotNull(TEXT("Input"), Input) || !TestNotNull(TEXT("World"), TW.World))
	{
		return false;
	}
	const FDTKeyBinding* Click = Input->Bindings.FindByPredicate([Input](const FDTKeyBinding& Binding) { return Binding.Action == Input->ConfirmPlacementAction; });
	if (TestNotNull(TEXT("A key launches the placed spell"), Click))
	{
		TestEqual(TEXT("It is the left click"), Click->Key, EKeys::LeftMouseButton);
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADTPlayerCharacter* Player = TW.World->SpawnActor<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 150.f), FRotator::ZeroRotator, Params);
	UDecalComponent* Decal = Player ? Player->GetCastZoneDecal() : nullptr;
	UCastingComponent* Casting = Player ? Player->GetCasting() : nullptr;
	if (!TestNotNull(TEXT("Zone decal"), Decal) || !TestNotNull(TEXT("Casting"), Casting))
	{
		return false;
	}

	Player->CastSlot(GraspSlot);
	TestTrue(TEXT("The key starts the placement"), Player->GetPlacingSpell() == Spell);
	TestTrue(TEXT("The zone is shown"), Decal->IsVisible());
	TestFalse(TEXT("Nothing is being cast"), Casting->IsCasting());
	TestEqual(TEXT("Not launched yet"), Casting->GetCooldownRemaining(Spell), 0.f);

	Player->CastSlot(GraspSlot);
	TestNull(TEXT("The same key again cancels"), Player->GetPlacingSpell());
	TestFalse(TEXT("The zone is gone"), Decal->IsVisible());
	TestEqual(TEXT("A cancel costs nothing"), Casting->GetCooldownRemaining(Spell), 0.f);

	Player->CastSlot(GraspSlot);
	Player->CastSlot(DeathboltSlot);
	TestNull(TEXT("Another spell's key leaves the placement"), Player->GetPlacingSpell());
	Casting->InterruptCast(CastingTags::End_Interrupted);
	Casting->AdvanceTime(5.f); // Past the global cooldown of that Deathbolt.

	Player->CastSlot(GraspSlot);
	Player->ApplyStun(0.1f);
	TestNull(TEXT("A stun cancels the placement"), Player->GetPlacingSpell());
	TW.Tick(0.2f, 0.05f);

	Player->CastSlot(GraspSlot);
	Player->ConfirmPlacement();
	TestNull(TEXT("The click ends the placement"), Player->GetPlacingSpell());
	TestFalse(TEXT("The zone is gone after the launch"), Decal->IsVisible());
	TestTrue(TEXT("The spell went off: its cooldown runs"), Casting->GetCooldownRemaining(Spell) > 0.f);

	Player->CastSlot(GraspSlot);
	TestNull(TEXT("On cooldown: no placement"), Player->GetPlacingSpell());
	Player->Destroy();
	return true;
}


/** Rot (canon): instant hitscan curse, a tick every 1 s for 10 s, several enemies at once, a recast refreshes (no
 *  stacking), no Souls; first hit 10% Splinters proc, later ticks 1%. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTRotTest, "DarkTouch.Combat.RotCursesTheAimedEnemyFor10Ticks", DTCombatTests::DTCombatTestFlags)
bool FDTRotTest::RunTest(const FString& Parameters)
{
	constexpr float CanonRotDuration = 10.f;
	constexpr float CanonRotInterval = 1.f;
	constexpr float CanonRotLaterTickProc = 0.01f;
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, TEXT("/Game/DarkTouch/Blueprints/BP_DTPlayerCharacter.BP_DTPlayerCharacter_C"));
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, DTCombatTests::GuardClassPath);
	const UDTPlayerConfig* Config = LoadObject<UDTPlayerConfig>(nullptr, DTCombatTests::CombatPlayerConfigPath);
	USpellDefinition* Rot = LoadObject<USpellDefinition>(nullptr, TEXT("/Game/DarkTouch/Data/DA_Spell_Rot.DA_Spell_Rot"));
	const UDTSpellEffect_Rot* Effect = Rot ? Cast<UDTSpellEffect_Rot>(Rot->Effect) : nullptr;
	DTCombatTests::FTestWorld Test;
	if (!TestNotNull(TEXT("Player class"), PlayerClass) || !TestNotNull(TEXT("Guard class"), GuardClass) || !TestNotNull(TEXT("Rot effect"), Effect)
		|| !TestNotNull(TEXT("Combat config"), Config ? Config->Combat.Get() : nullptr) || !TestNotNull(TEXT("World"), Test.World))
	{
		return false;
	}
	TestTrue(TEXT("Rot is instant"), Rot->IsInstant());
	TestEqual(TEXT("Rot generates no Souls"), Rot->ResourceGain, 0);
	TestEqual(TEXT("A tick every 1 s"), Effect->TickInterval, CanonRotInterval, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("For 10 s"), Effect->Duration, CanonRotDuration, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("First hit 10 % Splinters proc"), Config->Combat->SplintersProcChance, DTCombatTests::CanonSplintersProcChance, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("Later ticks 1 %"), Config->Combat->LaterTickProcChance, CanonRotLaterTickProc, KINDA_SMALL_NUMBER);
	TestTrue(TEXT("Rot has its look"), Effect->VeinMaterial && Effect->ThreadMesh && Effect->MistSystem);
	TestTrue(TEXT("No burst: only the veins show the curse (designer, 2026-11-13)"), !Effect->StrikeSystem && !Effect->PulseSystem);
	TestTrue(TEXT("A spike of smoke at the first strike (designer, 2026-11-13)"), Effect->StrikeSmokeSystem && Effect->StrikeSmokeTime > 0.f);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADTPlayerCharacter* Player = Test.World->SpawnActor<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
	ADTEnemyCharacter* First = DTCombatTests::SpawnGuard(Test.World, GuardClass, FVector(800.f, 0.f, 100.f));
	ADTEnemyCharacter* Second = DTCombatTests::SpawnGuard(Test.World, GuardClass, FVector(800.f, 600.f, 100.f));
	if (!TestNotNull(TEXT("Player"), Player) || !First || !Second || !Player->GetSouls())
	{
		return false;
	}
	Player->GetSouls()->SetValue(0);
	Test.Tick(1.f / 60.f);
	TestTrue(TEXT("The enemy under the crosshair is the target"), Effect->FindTarget(Player) == First);

	FSpellExecutionContext Context;
	Context.Caster = Player;
	Context.Spell = Rot;
	Effect->Execute(Context);
	UDTRotCurseComponent* FirstCurse = UDTRotCurseComponent::Find(First);
	if (!TestNotNull(TEXT("The enemy is cursed"), FirstCurse))
	{
		return false;
	}
	TestEqual(TEXT("No damage at the cast"), First->GetHealth()->GetHealth(), DTCombatTests::W2GuardHP);
	// A second enemy cursed at the same time.
	UDTRotCurseComponent::Apply(Second, Player, Effect, Rot, Second->GetActorLocation());
	Test.Tick(5.5f);
	TestEqual(TEXT("5 ticks after 5.5 s"), FirstCurse->GetTicksDealt(), 5);
	TestEqual(TEXT("5 ticks of damage"), DTCombatTests::W2GuardHP - First->GetHealth()->GetHealth(), FMath::FloorToInt(5 * Effect->TickDamage));
	// Cast again: back to 10 ticks left, the same curse (no stacking).
	TestTrue(TEXT("A recast refreshes the same curse"), UDTRotCurseComponent::Apply(First, Player, Effect, Rot, First->GetActorLocation()) == FirstCurse);
	TestEqual(TEXT("Back to 10 ticks"), FirstCurse->GetTicksLeft(), 10);
	TWeakObjectPtr<UDTRotCurseComponent> WeakFirst = FirstCurse;
	TWeakObjectPtr<UDTRotCurseComponent> WeakSecond = UDTRotCurseComponent::Find(Second);
	Test.Tick(5.f);
	TestFalse(TEXT("The second curse is over after its 10 s"), WeakSecond.IsValid() && WeakSecond->IsCursing());
	TestEqual(TEXT("The second enemy took 10 ticks"), DTCombatTests::W2GuardHP - Second->GetHealth()->GetHealth(), FMath::FloorToInt(10 * Effect->TickDamage));
	TestTrue(TEXT("The refreshed curse still runs"), WeakFirst.IsValid() && WeakFirst->IsCursing());
	Test.Tick(5.5f + Effect->FadeOutTime);
	TestEqual(TEXT("The refreshed enemy took 5 + 10 ticks, never two at once"), DTCombatTests::W2GuardHP - First->GetHealth()->GetHealth(), FMath::FloorToInt(15 * Effect->TickDamage));
	TestNull(TEXT("The curse is gone"), UDTRotCurseComponent::Find(First));
	TestEqual(TEXT("Rot gave no Souls"), Player->GetSouls()->GetValue(), 0);
	return true;
}

/** Designer, 2026-11-16: a training dummy wears the Guard's skin frozen in a T-pose (arms level), never taken for an enemy. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTDummyTPoseTest, "DarkTouch.Dummy.GuardSkinInATPose", DTCombatTests::DTCombatTestFlags)
bool FDTDummyTPoseTest::RunTest(const FString& Parameters)
{
	UClass* DummyClass = LoadClass<ADTTrainingDummy>(nullptr, DTCombatTests::DummyClassPath);
	DTCombatTests::FTestWorld TW;
	ADTTrainingDummy* Dummy = DummyClass && TW.World ? TW.World->SpawnActor<ADTTrainingDummy>(DummyClass, FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator) : nullptr;
	if (!TestNotNull(TEXT("Dummy spawned"), Dummy))
	{
		return false;
	}
	TestTrue(TEXT("Shown in its T-pose skin"), Dummy->IsShownInTPose());
	TestTrue(TEXT("The Guard's skin"), Dummy->TPoseMesh && Dummy->TPoseMesh->GetName() == TEXT("SKM_Guard_AR"));
	TestFalse(TEXT("Its body mesh is hidden"), Dummy->GetMesh() && Dummy->GetMesh()->IsVisible());
	TestTrue(TEXT("Left arm level (within 3 degrees)"), FMath::Abs(Dummy->GetTPoseArmDrop(0)) < 3.f);
	TestTrue(TEXT("Right arm level (within 3 degrees)"), FMath::Abs(Dummy->GetTPoseArmDrop(1)) < 3.f);
	// Effects drawn over the body (Rot's veins and mist) find the T-pose body, not the hidden one.
	const USkinnedMeshComponent* Skin = UDTCombatLibrary::FindVisibleSkin(Dummy);
	TestTrue(TEXT("Rot's body is the visible T-pose body"), Skin && Skin->IsVisible() && Skin->GetSkinnedAsset() == Dummy->TPoseMesh);
	TestTrue(TEXT("Still a target with an HP bar"), Dummy->IsAimTargetable() && Dummy->GetOverheadBar() != nullptr);
	return true;
}
#endif // WITH_DEV_AUTOMATION_TESTS
