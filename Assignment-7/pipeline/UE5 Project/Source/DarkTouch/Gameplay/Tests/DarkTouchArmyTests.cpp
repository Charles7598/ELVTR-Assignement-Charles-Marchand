#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ActionBarComponent.h"
#include "ArmyComponent.h"
#include "CastingComponent.h"
#include "DTArmyPanelWidget.h"
#include "DTArmyScreenWidget.h"
#include "DarkTouchHUDWidget.h"
#include "Blueprint/UserWidget.h"
#include "Components/PanelSlot.h"
#include "DTCombatConfig.h"
#include "DTCombatLibrary.h"
#include "DTEnemyAIController.h"
#include "DTEnemyCharacter.h"
#include "DTEnemyDefinition.h"
#include "DTGameplayTags.h"
#include "DTPlayerCharacter.h"
#include "DTPlayerCombatComponent.h"
#include "DTPlayerConfig.h"
#include "InputAction.h"
#include "DTPowerOfBelowComponent.h"
#include "DTReapBuffComponent.h"
#include "DTSpellEffect_PowerOfBelow.h"
#include "DTSpellEffect_Corpse.h"
#include "DTSpellEffect_Swap.h"
#include "DTSpellEffect_Hunger.h"
#include "DTSpellEffect_Frenzy.h"
#include "DTFrenzyBuffComponent.h"
#include "DTOrderMarker.h"
#include "DTOrderMarkerComponent.h"
#include "DTOrderMarkerStyle.h"
#include "SpellEffect.h"
#include "DTHungerSequence.h"
#include "DTSwapSequence.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "HealthComponent.h"
#include "Kismet/GameplayStatics.h"
#include "OverheadBarComponent.h"
#include "ResourcePoolComponent.h"
#include "SpellDefinition.h"
#include "StatGradesComponent.h"
#include "NiagaraComponent.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace DTArmyTests
{
	constexpr EAutomationTestFlags ArmyTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	// Canon (Rank Odds board, economy/spirit) and the designer's answers of 2026-11-11.
	constexpr int32 CanonRaiseShadow = 50;
	constexpr int32 CanonRaiseAsset = 75;
	constexpr int32 CanonRaiseAce = 110;
	constexpr int32 CanonRaiseGeneral = 150;
	constexpr int32 CanonRevivePercent = 60;
	constexpr int32 CanonSpiritMaxLevel1 = 100;
	constexpr int32 CanonSpiritMaxLevel15 = 380;
	constexpr int32 CanonSpiritSectionEntry = 50;
	constexpr int32 CanonReapSpirit = 5;
	constexpr float CanonReapHeal = 0.2f;
	constexpr float CanonReapCastTime = 2.f;
	constexpr float CanonReapGCD = 0.5f;
	constexpr float CanonReapBuffTime = 10.f;
	constexpr float CanonReapBuffHeal = 0.01f;
	constexpr int32 CanonArmySize = 10;
	constexpr float CanonLevitateTime = 2.f;
	constexpr float W2RaiseCastTime = 2.f;   // W2-GP-37
	constexpr float W2CorpseRange = 800.f;   // W2-GP-37: 8 m for Raise and Reap
	constexpr float W2FollowDistance = 400.f; // W2-AI-01
	constexpr float W2LeashRange = 3000.f;    // W2-AI-01

	const TCHAR* ArmyPlayerClassPath = TEXT("/Game/DarkTouch/Blueprints/BP_DTPlayerCharacter.BP_DTPlayerCharacter_C");
	const TCHAR* ArmyGuardClassPath = TEXT("/Game/DarkTouch/Blueprints/BP_DTEnemy_Guard.BP_DTEnemy_Guard_C");
	const TCHAR* ArmyRaisePath = TEXT("/Game/DarkTouch/Data/DA_Spell_Raise.DA_Spell_Raise");
	const TCHAR* ArmyReapPath = TEXT("/Game/DarkTouch/Data/DA_Spell_Reap.DA_Spell_Reap");

	struct FArmyTestWorld
	{
		UGameInstance* GameInstance = nullptr;
		UWorld* World = nullptr;

		FArmyTestWorld()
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

		~FArmyTestWorld()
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

		void Tick(float Seconds, float Step = 1.f / 30.f) const
		{
			for (float Time = 0.f; World && Time < Seconds - KINDA_SMALL_NUMBER; Time += Step)
			{
				++GFrameCounter;
				World->Tick(LEVELTICK_All, Step);
			}
		}

		/** A wide floor at z = 0. */
		bool AddFloor() const
		{
			UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
			AStaticMeshActor* Floor = World && Cube ? World->SpawnActor<AStaticMeshActor>(FVector(0.f, 0.f, -50.f), FRotator::ZeroRotator) : nullptr;
			if (!Floor || !Floor->GetStaticMeshComponent())
			{
				return false;
			}
			Floor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Floor->GetStaticMeshComponent()->SetStaticMesh(Cube);
			Floor->SetActorScale3D(FVector(200.f, 200.f, 1.f));
			return true;
		}

		template <class T>
		T* Spawn(UClass* Class, const FVector& Location) const
		{
			if (!World || !Class)
			{
				return nullptr;
			}
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			return World->SpawnActor<T>(Class, Location, FRotator::ZeroRotator, Params);
		}
	};

	/** A Guard of Rank, killed, lying as a corpse once the time has run. */
	ADTEnemyCharacter* SpawnArmyCorpse(const FArmyTestWorld& TW, UClass* GuardClass, const FVector& Location, EDTRank Rank)
	{
		ADTEnemyCharacter* Guard = TW.Spawn<ADTEnemyCharacter>(GuardClass, Location);
		if (Guard)
		{
			Guard->Rank = Rank;
			// Grades are random: all A here, so the prices are the rank's (tests that need grades set their own).
			if (UStatGradesComponent* Grades = Guard->GetGrades())
			{
				for (const FName Stat : { DTUnitStats::Vitality, DTUnitStats::Attack, DTUnitStats::Speed })
				{
					Grades->SetGrade(Stat, EStatGrade::A);
				}
			}
			UGameplayStatics::ApplyDamage(Guard, 100000.f, nullptr, nullptr, UDamageType::StaticClass());
		}
		return Guard;
	}

	const UDTSpellEffect_ReapChoice* GetArmyReapChoice(const USpellDefinition* Reap)
	{
		return Reap ? Cast<UDTSpellEffect_ReapChoice>(Reap->Effect) : nullptr;
	}
}

using namespace DTArmyTests;

/** The numbers of Raise, Reap, Spirit and the army are the canon's and the designer's. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTArmyDataTest, "DarkTouch.Army.SpellAndSpiritNumbers", ArmyTestFlags)
bool FDTArmyDataTest::RunTest(const FString& Parameters)
{
	const USpellDefinition* Raise = LoadObject<USpellDefinition>(nullptr, ArmyRaisePath);
	const USpellDefinition* Reap = LoadObject<USpellDefinition>(nullptr, ArmyReapPath);
	const UDTPlayerConfig* PlayerConfig = LoadObject<UDTPlayerConfig>(nullptr, TEXT("/Game/DarkTouch/Data/DA_PlayerConfig.DA_PlayerConfig"));
	if (!TestNotNull(TEXT("DA_Spell_Raise"), Raise) || !TestNotNull(TEXT("DA_Spell_Reap"), Reap) || !TestNotNull(TEXT("DA_PlayerConfig"), PlayerConfig))
	{
		return false;
	}
	const UDTSpellEffect_Raise* RaiseEffect = Cast<UDTSpellEffect_Raise>(Raise->Effect);
	if (TestNotNull(TEXT("Raise effect"), RaiseEffect))
	{
		TestEqual(TEXT("Raise Shadow 50"), RaiseEffect->Cost.Shadow, CanonRaiseShadow);
		TestEqual(TEXT("Raise Asset 75"), RaiseEffect->Cost.Asset, CanonRaiseAsset);
		TestEqual(TEXT("Raise Ace 110"), RaiseEffect->Cost.Ace, CanonRaiseAce);
		TestEqual(TEXT("Raise General 150"), RaiseEffect->Cost.General, CanonRaiseGeneral);
		TestEqual(TEXT("Revive 60 %"), RaiseEffect->RevivePercent, CanonRevivePercent);
		TestEqual(TEXT("Levitates 2 s"), RaiseEffect->LevitateTime, CanonLevitateTime);
		TestEqual(TEXT("Raise range 8 m"), RaiseEffect->Range, W2CorpseRange);
		TestFalse(TEXT("Raise has its refusal messages"), RaiseEffect->SpiritMaxTooLowText.IsEmpty() || RaiseEffect->NotEnoughSpiritText.IsEmpty() || RaiseEffect->ArmyFullText.IsEmpty() || RaiseEffect->NoCorpseText.IsEmpty());
	}
	TestEqual(TEXT("Raise: 2 s cast"), Raise->CastTime, W2RaiseCastTime);
	TestTrue(TEXT("Raise costs Spirit"), Raise->ResourceTag == DTGameplayTags::Resource_Spirit);
	TestFalse(TEXT("Raise: stand still"), Raise->bCastableWhileMoving);

	const UDTSpellEffect_ReapChoice* Choice = GetArmyReapChoice(Reap);
	if (TestNotNull(TEXT("Reap key: a mouse choice"), Choice) && TestNotNull(TEXT("Left click spell"), Choice->LeftClickSpell.Get()) && TestNotNull(TEXT("Right click spell"), Choice->RightClickSpell.Get()))
	{
		TestEqual(TEXT("Reap range 8 m"), Choice->Range, W2CorpseRange);
		const USpellDefinition* Left = Choice->LeftClickSpell;
		const USpellDefinition* Right = Choice->RightClickSpell;
		TestTrue(TEXT("Left click: instant"), Left->IsInstant());
		TestTrue(TEXT("Left click: +5 Spirit"), Left->ResourceTag == DTGameplayTags::Resource_Spirit && Left->ResourceGain == CanonReapSpirit);
		TestEqual(TEXT("Right click: 2 s cast"), Right->CastTime, CanonReapCastTime);
		TestFalse(TEXT("Right click: stand still"), Right->bCastableWhileMoving);
		for (const USpellDefinition* Spell : { Left, Right })
		{
			TestTrue(*FString::Printf(TEXT("%s: own GCD of 0.5 s"), *Spell->GetName()), Spell->bTriggersGlobalCooldown && Spell->GetGlobalCooldownDuration(1.f) == CanonReapGCD);
			const UDTSpellEffect_Reap* Effect = Cast<UDTSpellEffect_Reap>(Spell->Effect);
			if (TestNotNull(*FString::Printf(TEXT("%s: a Reap effect"), *Spell->GetName()), Effect))
			{
				TestEqual(TEXT("Reap buff 10 s"), Effect->BuffDuration, CanonReapBuffTime);
				TestEqual(TEXT("Reap buff 1 %/s"), Effect->BuffHealPerSecond, CanonReapBuffHeal);
				TestEqual(TEXT("Same range"), Effect->Range, W2CorpseRange);
				TestEqual(TEXT("Heal: 20 % on the right click only"), Effect->HealPercent, Spell == Right ? CanonReapHeal : 0.f);
			}
		}
	}

	const UDTCombatConfig* Combat = PlayerConfig->Combat;
	if (TestNotNull(TEXT("Combat config"), Combat))
	{
		TestEqual(TEXT("Spirit max 100 at level 1"), Combat->GetSpiritMax(1), CanonSpiritMaxLevel1);
		TestEqual(TEXT("Spirit max 380 at level 15"), Combat->GetSpiritMax(15), CanonSpiritMaxLevel15);
		TestEqual(TEXT("+50 Spirit on entering a section"), Combat->SpiritOnSectionEntry, CanonSpiritSectionEntry);
		TestEqual(TEXT("10 army places"), Combat->ArmySize, CanonArmySize);
	}
	const UDTEnemyDefinition* Guard = LoadObject<UDTEnemyDefinition>(nullptr, TEXT("/Game/DarkTouch/Data/DA_Enemy_Guard.DA_Enemy_Guard"));
	if (TestNotNull(TEXT("DA_Enemy_Guard"), Guard))
	{
		TestEqual(TEXT("Soldiers follow at 4 m"), Guard->SoldierFollowDistance, W2FollowDistance);
		TestEqual(TEXT("Soldiers come back beyond 30 m"), Guard->SoldierLeashRange, W2LeashRange);
	}
	// Both spells are on the player's bar.
	bool bRaiseOnBar = false;
	bool bReapOnBar = false;
	if (const UActionBarLayout* Bar = PlayerConfig->ActionBar)
	{
		UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, ArmyPlayerClassPath);
		FArmyTestWorld TW;
		ADTPlayerCharacter* Player = TW.Spawn<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 150.f));
		const UActionBarComponent* PlayerBar = Player ? Player->GetActionBar() : nullptr;
		for (int32 Index = 0; PlayerBar && Index < PlayerBar->GetNumSlots(); ++Index)
		{
			bRaiseOnBar |= PlayerBar->GetSpellInSlot(Index) == Raise;
			bReapOnBar |= PlayerBar->GetSpellInSlot(Index) == Reap;
		}
	}
	TestTrue(TEXT("Raise is on the action bar"), bRaiseOnBar);
	TestTrue(TEXT("Reap is on the action bar"), bReapOnBar);
	return true;
}

/**
 * Raise in play: a corpse costs its rank's Spirit, levitates, then fights on the player's side; a corpse that costs
 * more than the Spirit cap is refused (W2-GP-38); a fallen soldier comes back for 60 %.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTRaiseTest, "DarkTouch.Army.RaiseTurnsACorpseIntoASoldier", ArmyTestFlags)
bool FDTRaiseTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, ArmyPlayerClassPath);
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, ArmyGuardClassPath);
	USpellDefinition* Raise = LoadObject<USpellDefinition>(nullptr, ArmyRaisePath);
	const UDTSpellEffect_Raise* RaiseEffect = Raise ? Cast<UDTSpellEffect_Raise>(Raise->Effect) : nullptr;
	FArmyTestWorld TW;
	if (!TestNotNull(TEXT("Player class"), PlayerClass) || !TestNotNull(TEXT("Guard class"), GuardClass) || !TestNotNull(TEXT("Raise effect"), RaiseEffect)
		|| !TestTrue(TEXT("Floor"), TW.AddFloor()))
	{
		return false;
	}
	ADTPlayerCharacter* Player = TW.Spawn<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 100.f));
	ADTEnemyCharacter* Shadow = SpawnArmyCorpse(TW, GuardClass, FVector(400.f, 0.f, 100.f), EDTRank::Shadow);
	ADTEnemyCharacter* General = SpawnArmyCorpse(TW, GuardClass, FVector(400.f, 300.f, 100.f), EDTRank::General);
	UDTPlayerCombatComponent* Combat = Player ? Player->GetCombat() : nullptr;
	UResourcePoolComponent* Spirit = Player ? Player->GetSpirit() : nullptr;
	UArmyComponent* Army = Player ? Player->GetArmy() : nullptr;
	if (!TestNotNull(TEXT("Player"), Player) || !TestNotNull(TEXT("Shadow"), Shadow) || !TestNotNull(TEXT("General"), General)
		|| !TestNotNull(TEXT("Combat"), Combat) || !TestNotNull(TEXT("Spirit"), Spirit) || !TestNotNull(TEXT("Army"), Army))
	{
		return false;
	}
	TW.Tick(4.5f); // The bodies fall and lie still.
	TestEqual(TEXT("Spirit at start: the section entry gain"), Spirit->GetValue(), CanonSpiritSectionEntry);
	TestEqual(TEXT("Spirit cap at level 1"), Spirit->GetMaxValue(), CanonSpiritMaxLevel1);
	TestTrue(TEXT("The Shadow is a corpse"), Shadow->CanBeTakenAsCorpse());

	// The General costs more than the cap: refused, and said so (W2-GP-38).
	Player->DebugGiveSpirit(1000);
	FGameplayTag Reason;
	FText Message;
	TestFalse(TEXT("A General (150) cannot be raised with a 100 cap"), RaiseEffect->CanTake(Player, General, Reason, Message));
	TestTrue(TEXT("Reason: the Spirit cap is too low"), Reason == DTGameplayTags::Fail_SpiritMaxTooLow);
	TestTrue(TEXT("The refusal names the cost"), Message.ToString().Contains(TEXT("150")));
	Player->DebugGiveSpirit(-1000);
	Player->DebugGiveSpirit(30);
	TestFalse(TEXT("30 Spirit: a Shadow (50) is refused"), RaiseEffect->CanTake(Player, Shadow, Reason, Message));
	TestTrue(TEXT("Reason: not enough Spirit"), Reason == DTGameplayTags::Fail_NotEnoughSpirit);

	// Raise the Shadow with 60 Spirit: 50 spent, the body levitates, then fights for the player.
	Player->DebugGiveSpirit(30);
	TestEqual(TEXT("A Shadow costs 50"), RaiseEffect->GetRaiseCost(Player, Shadow), CanonRaiseShadow);
	TestTrue(TEXT("60 Spirit: a Shadow can be raised"), RaiseEffect->CanTake(Player, Shadow, Reason, Message));
	Combat->SetSpellTarget(Shadow);
	FGameplayTag FailReason;
	TestTrue(TEXT("The Raise cast starts"), Player->GetCasting()->TryCast(Raise, FailReason) == ECastAttemptResult::Started);
	TW.Tick(W2RaiseCastTime + 0.1f);
	TestEqual(TEXT("50 Spirit spent"), Spirit->GetValue(), 10);
	TestTrue(TEXT("It joined the army"), Army->IsMember(Shadow));
	TestTrue(TEXT("It levitates"), Shadow->IsBeingRaised());
	TestFalse(TEXT("A rising body is no corpse to take"), Shadow->CanBeTakenAsCorpse());
	TW.Tick(CanonLevitateTime + 0.5f);
	TestFalse(TEXT("Landed"), Shadow->IsBeingRaised());
	TestFalse(TEXT("Alive"), Shadow->IsDead());
	TestTrue(TEXT("A soldier of the player"), Shadow->IsSoldier() && Shadow->GetCommander() == Player);
	// Designer, 2026-11-11: standing, its mist is the light soldier mist; the outline overlay stays.
	const UDTRankStyle* Style = Shadow->RankStyle;
	if (TestNotNull(TEXT("Rank style"), Style) && TestNotNull(TEXT("A soldier mist"), Style->SummonMistSystem.Get()))
	{
		TestTrue(TEXT("Its mist is the light soldier mist"), Shadow->GetCorpseMist() && Shadow->GetCorpseMist()->GetAsset() == Style->SummonMistSystem);
		TestTrue(TEXT("It keeps its outline"), Shadow->GetVisualMesh() && Shadow->GetVisualMesh()->GetOverlayMaterial() != nullptr);
	}
	TestFalse(TEXT("Not hostile to the player"), UDTCombatLibrary::IsHostile(Player, Shadow));
	TestTrue(TEXT("Hostile to the General's side"), UDTCombatLibrary::IsHostile(Shadow, General));
	TestFalse(TEXT("The aim assist never targets it"), Shadow->IsAimTargetable());
	TestFalse(TEXT("The player's spells never hurt it"), UDTCombatLibrary::DealSpellDamage(Player, Shadow, 10.f, nullptr, Player));

	// It falls: it keeps its army place and comes back for 60 % of its cost.
	UGameplayStatics::ApplyDamage(Shadow, 100000.f, nullptr, nullptr, UDamageType::StaticClass());
	TW.Tick(4.5f);
	TestTrue(TEXT("Fallen: a corpse again"), Shadow->CanBeTakenAsCorpse());
	TestTrue(TEXT("Fallen: still in the army"), Army->IsMember(Shadow));
	TestEqual(TEXT("Revive: 60 % of 50"), RaiseEffect->GetRaiseCost(Player, Shadow), CanonRaiseShadow * CanonRevivePercent / 100);
	TestEqual(TEXT("Revive of a General would be 90"), (CanonRaiseGeneral * CanonRevivePercent) / 100, 90);
	return true;
}

/** Reap: left click +5 Spirit, right click +20 % health after 2 s; the corpse is eaten; the army heals 1 %/s for 10 s. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTReapTest, "DarkTouch.Army.ReapEatsACorpse", ArmyTestFlags)
bool FDTReapTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, ArmyPlayerClassPath);
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, ArmyGuardClassPath);
	const UDTSpellEffect_ReapChoice* Choice = GetArmyReapChoice(LoadObject<USpellDefinition>(nullptr, ArmyReapPath));
	FArmyTestWorld TW;
	if (!TestNotNull(TEXT("Player class"), PlayerClass) || !TestNotNull(TEXT("Guard class"), GuardClass) || !TestNotNull(TEXT("Reap choice"), Choice)
		|| !Choice->LeftClickSpell || !Choice->RightClickSpell || !TestTrue(TEXT("Floor"), TW.AddFloor()))
	{
		return false;
	}
	ADTPlayerCharacter* Player = TW.Spawn<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 100.f));
	ADTEnemyCharacter* First = SpawnArmyCorpse(TW, GuardClass, FVector(400.f, 0.f, 100.f), EDTRank::Shadow);
	ADTEnemyCharacter* Second = SpawnArmyCorpse(TW, GuardClass, FVector(400.f, 300.f, 100.f), EDTRank::Asset);
	ADTEnemyCharacter* Soldier = SpawnArmyCorpse(TW, GuardClass, FVector(-400.f, 0.f, 100.f), EDTRank::Shadow);
	UDTPlayerCombatComponent* Combat = Player ? Player->GetCombat() : nullptr;
	UResourcePoolComponent* Spirit = Player ? Player->GetSpirit() : nullptr;
	UHealthComponent* PlayerHealth = Player ? Player->GetHealth() : nullptr;
	if (!TestNotNull(TEXT("Player"), Player) || !First || !Second || !Soldier || !Combat || !Spirit || !PlayerHealth)
	{
		return false;
	}
	TW.Tick(4.5f);
	// A soldier at half health, to see the Reap buff heal it.
	Player->GetArmy()->AddMember(Soldier);
	Soldier->BeginRaise(Player, 0.f, 0.f);
	TW.Tick(0.5f);
	UHealthComponent* SoldierHealth = Soldier->GetHealth();
	const int32 SoldierMax = SoldierHealth ? SoldierHealth->GetMaxHealth() : 0;
	if (!TestTrue(TEXT("The soldier stands"), SoldierHealth && !SoldierHealth->IsDead()))
	{
		return false;
	}
	UGameplayStatics::ApplyDamage(Soldier, SoldierMax / 2.f, nullptr, nullptr, UDamageType::StaticClass());

	// Left click: instant, +5 Spirit, the corpse is eaten, the army buff starts.
	const int32 SpiritBefore = Spirit->GetValue();
	Combat->SetSpellTarget(First);
	FGameplayTag FailReason;
	TestTrue(TEXT("Left click Reap fires at once"), Player->GetCasting()->TryCast(Choice->LeftClickSpell, FailReason) == ECastAttemptResult::Fired);
	TestEqual(TEXT("+5 Spirit"), Spirit->GetValue(), SpiritBefore + CanonReapSpirit);
	TestFalse(TEXT("The corpse is eaten"), First->CanBeTakenAsCorpse());
	TestTrue(TEXT("The army buff runs"), Player->GetReapBuff() && Player->GetReapBuff()->IsBuffActive());
	const int32 SoldierBefore = SoldierHealth->GetHealth();
	TW.Tick(CanonReapBuffTime + 0.5f);
	const int32 Healed = SoldierHealth->GetHealth() - SoldierBefore;
	const int32 Expected = FMath::FloorToInt(SoldierMax * CanonReapBuffHeal * CanonReapBuffTime);
	TestTrue(FString::Printf(TEXT("The soldier healed 1 %% of its health per second for 10 s (%d, expected %d)"), Healed, Expected), FMath::Abs(Healed - Expected) <= 1);
	TestFalse(TEXT("The buff ended"), Player->GetReapBuff()->IsBuffActive());

	// Right click: 2 s cast, +20 % of the player's max health.
	UGameplayStatics::ApplyDamage(Player, PlayerHealth->GetMaxHealth() / 2.f, nullptr, nullptr, UDamageType::StaticClass());
	const int32 HealthBefore = PlayerHealth->GetHealth();
	Combat->SetSpellTarget(Second);
	TestTrue(TEXT("Right click Reap: a 2 s cast"), Player->GetCasting()->TryCast(Choice->RightClickSpell, FailReason) == ECastAttemptResult::Started);
	TW.Tick(1.f);
	TestTrue(TEXT("Not eaten before the end of the cast"), Second->CanBeTakenAsCorpse());
	TW.Tick(CanonReapCastTime - 1.f + 0.1f);
	TestEqual(TEXT("+20 % health"), PlayerHealth->GetHealth() - HealthBefore, FMath::FloorToInt(PlayerHealth->GetMaxHealth() * CanonReapHeal));
	TestFalse(TEXT("The second corpse is eaten"), Second->CanBeTakenAsCorpse());

	// A Reap whose corpse is gone does not fire (and gives nothing).
	Combat->SetSpellTarget(First);
	const int32 SpiritNow = Spirit->GetValue();
	TW.Tick(0.6f);
	TestTrue(TEXT("No corpse: the Reap fails"), Player->GetCasting()->TryCast(Choice->LeftClickSpell, FailReason) == ECastAttemptResult::Failed);
	TestEqual(TEXT("No corpse: no Spirit"), Spirit->GetValue(), SpiritNow);
	return true;
}

/** Soldiers (W2-AI-01): attack the nearest enemy within 20 m; enemies go for the nearest of the player and soldiers;
 *  beyond 30 m from the player a soldier drops the fight and comes back. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTSoldierBehaviourTest, "DarkTouch.Army.SoldiersFightAndFollow", ArmyTestFlags)
bool FDTSoldierBehaviourTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, ArmyPlayerClassPath);
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, ArmyGuardClassPath);
	FArmyTestWorld TW;
	if (!TestNotNull(TEXT("Player class"), PlayerClass) || !TestNotNull(TEXT("Guard class"), GuardClass) || !TestTrue(TEXT("Floor"), TW.AddFloor()))
	{
		return false;
	}
	ADTPlayerCharacter* Player = TW.Spawn<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 100.f));
	ADTEnemyCharacter* Soldier = SpawnArmyCorpse(TW, GuardClass, FVector(300.f, 0.f, 100.f), EDTRank::Shadow);
	if (!TestNotNull(TEXT("Player"), Player) || !TestNotNull(TEXT("Soldier"), Soldier))
	{
		return false;
	}
	TW.Tick(4.5f);
	Player->GetArmy()->AddMember(Soldier);
	Soldier->BeginRaise(Player, 0.f, 0.f);
	TW.Tick(0.5f);
	ADTEnemyAIController* SoldierAI = Cast<ADTEnemyAIController>(Soldier->GetController());
	if (!TestNotNull(TEXT("Soldier AI"), SoldierAI))
	{
		return false;
	}
	// No enemy: it stays near the player.
	TestTrue(TEXT("No enemy: no target"), SoldierAI->GetTarget() == nullptr);

	// An enemy 15 m away, nearer to the soldier than to the player.
	ADTEnemyCharacter* Enemy = TW.Spawn<ADTEnemyCharacter>(GuardClass, FVector(1700.f, 0.f, 100.f));
	if (!TestNotNull(TEXT("Enemy"), Enemy))
	{
		return false;
	}
	TW.Tick(1.f);
	ADTEnemyAIController* EnemyAI = Cast<ADTEnemyAIController>(Enemy->GetController());
	TestTrue(TEXT("The soldier goes for the enemy (within 20 m)"), SoldierAI->GetTarget() == Enemy);
	TestTrue(TEXT("The enemy goes for the nearest: the soldier"), EnemyAI && EnemyAI->GetTarget() == Soldier);

	// The player leaves: beyond 30 m the soldier drops the fight and comes back.
	Player->SetActorLocation(FVector(-W2LeashRange - 400.f, 0.f, 100.f));
	TW.Tick(0.5f);
	TestTrue(TEXT("Beyond 30 m: it comes back"), SoldierAI->IsReturningToCommander());
	TestTrue(TEXT("Coming back: no target"), SoldierAI->GetTarget() == nullptr);
	return true;
}

/**
 * Names and grades (canon): each unit draws a name from the list and a hidden grade per stat; the aimed corpse's
 * widget shows them with its rank; grades price Raise (+10 per S, -10 per B) and make the soldier's stats
 * (base x grade x rank: Asset 1.5x).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTCorpseIdentityTest, "DarkTouch.Army.CorpseShowsNameRankAndGrades", ArmyTestFlags)
bool FDTCorpseIdentityTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, ArmyPlayerClassPath);
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, ArmyGuardClassPath);
	const USpellDefinition* RaiseSpell = LoadObject<USpellDefinition>(nullptr, ArmyRaisePath);
	const UDTSpellEffect_Raise* Raise = RaiseSpell ? Cast<UDTSpellEffect_Raise>(RaiseSpell->Effect) : nullptr;
	const UDTEnemyDefinition* Definition = LoadObject<UDTEnemyDefinition>(nullptr, TEXT("/Game/DarkTouch/Data/DA_Enemy_Guard.DA_Enemy_Guard"));
	FArmyTestWorld TW;
	if (!TestNotNull(TEXT("Player class"), PlayerClass) || !TestNotNull(TEXT("Guard class"), GuardClass) || !TestNotNull(TEXT("Raise"), Raise)
		|| !TestNotNull(TEXT("DA_Enemy_Guard"), Definition) || !TestTrue(TEXT("Floor"), TW.AddFloor()))
	{
		return false;
	}
	TestTrue(TEXT("The Guard has the name list (200 names)"), Definition->Names && Definition->Names->GetRowNames().Num() == 200);
	const UStatGradesConfig* GradesConfig = Definition->Grades;
	if (TestNotNull(TEXT("The Guard has grades"), GradesConfig))
	{
		TestEqual(TEXT("Three graded stats"), GradesConfig->Stats.Num(), 3);
		TestTrue(TEXT("Tier 1 odds: S 5, A 60, B 35"), GradesConfig->Odds.S == 5.f && GradesConfig->Odds.A == 60.f && GradesConfig->Odds.B == 35.f);
		TestTrue(TEXT("S 1.25, A 1, B 0.75"), GradesConfig->Scale.S == 1.25f && GradesConfig->Scale.A == 1.f && GradesConfig->Scale.B == 0.75f);
	}
	TestEqual(TEXT("+-10 Spirit per S or B grade"), Raise->GradeCostStep, 10);

	ADTPlayerCharacter* Player = TW.Spawn<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 100.f));
	ADTEnemyCharacter* Guard = TW.Spawn<ADTEnemyCharacter>(GuardClass, FVector(400.f, 0.f, 100.f));
	if (!TestNotNull(TEXT("Player"), Player) || !TestNotNull(TEXT("Guard"), Guard) || !TestNotNull(TEXT("Grades"), Guard->GetGrades()))
	{
		return false;
	}
	TestFalse(TEXT("It drew a name"), Guard->UnitName.IsEmpty());
	TestTrue(TEXT("It drew its grades"), Guard->GetGrades()->HasGrades());

	// An Asset with Vitality S, Attack S, Speed B: 75 + 10 + 10 - 10 = 85.
	Guard->Rank = EDTRank::Asset;
	UStatGradesComponent* Grades = Guard->GetGrades();
	Grades->SetGrade(DTUnitStats::Vitality, EStatGrade::S);
	Grades->SetGrade(DTUnitStats::Attack, EStatGrade::S);
	Grades->SetGrade(DTUnitStats::Speed, EStatGrade::B);
	TestEqual(TEXT("Asset S S B costs 85"), Raise->GetRaiseCost(Player, Guard), 85);
	UGameplayStatics::ApplyDamage(Guard, 100000.f, nullptr, nullptr, UDamageType::StaticClass());
	TW.Tick(4.5f);

	// The widget above the aimed corpse.
	Guard->SetAimedAsCorpse(true, Raise->GetCostLine(Player, Guard));
	TestTrue(TEXT("Aimed: the widget shows"), Guard->GetCorpseInfoComponent() && Guard->GetCorpseInfoComponent()->IsVisible());
	const FDTCorpseInfo& Info = Guard->GetCorpseInfo();
	TestTrue(TEXT("Its name"), Info.Name.EqualTo(Guard->UnitName));
	TestEqual(TEXT("Its rank"), Info.Rank.ToString(), FString(TEXT("Asset")));
	if (TestEqual(TEXT("One line per graded stat"), Info.Grades.Num(), 3))
	{
		TestTrue(TEXT("Vitality S"), Info.Grades[0].Grade == EStatGrade::S && Info.Grades[0].GradeText.ToString() == TEXT("S") && !Info.Grades[0].Label.IsEmpty());
		TestTrue(TEXT("Speed B"), Info.Grades[2].Grade == EStatGrade::B);
	}
	TestTrue(TEXT("The Raise price"), Info.CostLine.ToString().Contains(TEXT("85")));
	TestFalse(TEXT("Not an elite: no gold outline"), Info.bElite);
	Guard->SetAimedAsCorpse(false);
	TestFalse(TEXT("Not aimed: hidden"), Guard->GetCorpseInfoComponent()->IsVisible());

	// Raised: base x grade x rank (Asset 1.5x).
	Player->GetArmy()->AddMember(Guard);
	Guard->BeginRaise(Player, 0.f, 0.f);
	TW.Tick(0.2f);
	TestEqual(TEXT("Max HP 500 x 1.25 x 1.5"), Guard->GetHealth()->GetMaxHealth(), 937);
	TestEqual(TEXT("Full health"), Guard->GetHealth()->GetHealth(), 937);
	TestEqual(TEXT("Damage 40 x 1.25 x 1.5"), Guard->GetAttackDamage(), 75.f);
	TestEqual(TEXT("Speed 640 x 0.75 x 1.5"), Guard->GetCharacterMovement()->MaxWalkSpeed, 720.f);
	Guard->ResetEnemy();
	TestEqual(TEXT("An enemy again: the type's health"), Guard->GetHealth()->GetMaxHealth(), 500);
	TestEqual(TEXT("An enemy again: the type's damage"), Guard->GetAttackDamage(), 40.f);
	return true;
}

/** Canon: a rank symbol left of a living mob's health bar: circle Shadow, rhombus Asset, rounded square Ace, gem General. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTRankSymbolTest, "DarkTouch.Army.HealthBarShowsRankSymbol", ArmyTestFlags)
bool FDTRankSymbolTest::RunTest(const FString& Parameters)
{
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, ArmyGuardClassPath);
	FArmyTestWorld TW;
	if (!TestNotNull(TEXT("Guard class"), GuardClass) || !TestTrue(TEXT("Floor"), TW.AddFloor()))
	{
		return false;
	}
	ADTEnemyCharacter* Guard = TW.Spawn<ADTEnemyCharacter>(GuardClass, FVector(400.f, 0.f, 100.f));
	if (!TestNotNull(TEXT("Guard"), Guard) || !TestNotNull(TEXT("Health bar"), Guard->GetOverheadBar()) || !TestNotNull(TEXT("DA_RankStyle"), Guard->RankStyle.Get()))
	{
		return false;
	}
	const TPair<EDTRank, EUIKitBadgeShape> Expected[] = {
		{ EDTRank::Shadow, EUIKitBadgeShape::Circle },
		{ EDTRank::Asset, EUIKitBadgeShape::Rhombus },
		{ EDTRank::Ace, EUIKitBadgeShape::RoundedSquare },
		{ EDTRank::General, EUIKitBadgeShape::Gem } };
	for (const TPair<EDTRank, EUIKitBadgeShape>& Pair : Expected)
	{
		Guard->SetRank(Pair.Key);
		const FString Name = UEnum::GetDisplayValueAsText(Pair.Key).ToString();
		TestEqual(Name + TEXT(": its symbol"), Guard->GetOverheadBar()->GetBadgeShape(), Pair.Value);
		TestEqual(Name + TEXT(": in the rank's colour"), Guard->GetOverheadBar()->GetBadgeColor(), Guard->RankStyle->GetRankTextColor(Pair.Key));
	}
	return true;
}

/** Designer, 2026-11-12: a clip that carries the enemy forward is launched when the gap left is between the distance
 *  it covers and that distance plus the reach, so the blade ends in reach. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTChargeWindowTest, "DarkTouch.Enemy.ChargeAttackWindow", ArmyTestFlags)
bool FDTChargeWindowTest::RunTest(const FString& Parameters)
{
	constexpr float Travel = 200.f;
	constexpr float Reach = 200.f;
	TestFalse(TEXT("Closer than the clip travels: no (it would run past)"), ADTEnemyCharacter::IsInChargeWindow(150.f, Travel, Reach));
	TestTrue(TEXT("Exactly the travel: yes"), ADTEnemyCharacter::IsInChargeWindow(200.f, Travel, Reach));
	TestTrue(TEXT("Travel + reach: yes"), ADTEnemyCharacter::IsInChargeWindow(400.f, Travel, Reach));
	TestFalse(TEXT("Beyond travel + reach: no (it would land short)"), ADTEnemyCharacter::IsInChargeWindow(401.f, Travel, Reach));
	TestFalse(TEXT("A clip that does not move: never"), ADTEnemyCharacter::IsInChargeWindow(10.f, 0.f, Reach));

	const TArray<FVector2D> Profile = { FVector2D(0.0, 0.0), FVector2D(0.5, 100.0), FVector2D(1.0, 200.0) };
	TestEqual(TEXT("Profile: start"), ADTEnemyCharacter::SampleTravelProfile(Profile, 0.f), 0.f);
	TestEqual(TEXT("Profile: between samples"), ADTEnemyCharacter::SampleTravelProfile(Profile, 0.75f), 150.f);
	TestEqual(TEXT("Profile: held after the end"), ADTEnemyCharacter::SampleTravelProfile(Profile, 3.f), 200.f);
	TestEqual(TEXT("Profile: none = no move"), ADTEnemyCharacter::SampleTravelProfile({}, 1.f), 0.f);
	return true;
}

/** Designer, 2026-11-12 (the Rogue's double strike): an attack clip with follow-up hits lands one hit per swing, and
 *  the attack lasts until the last one. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTFollowUpHitsTest, "DarkTouch.Enemy.FollowUpHitsLandEachSwing", ArmyTestFlags)
bool FDTFollowUpHitsTest::RunTest(const FString& Parameters)
{
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, ArmyGuardClassPath);
	FArmyTestWorld TW;
	if (!TestNotNull(TEXT("Guard class"), GuardClass) || !TestTrue(TEXT("Floor"), TW.AddFloor()))
	{
		return false;
	}
	ADTEnemyCharacter* Guard = TW.Spawn<ADTEnemyCharacter>(GuardClass, FVector(0.f, 0.f, 100.f));
	ADTEnemyCharacter* Target = TW.Spawn<ADTEnemyCharacter>(GuardClass, FVector(120.f, 0.f, 100.f));
	if (!TestNotNull(TEXT("Guard"), Guard) || !TestNotNull(TEXT("Target"), Target) || Guard->AttackAnimations.Num() == 0)
	{
		return false;
	}
	for (ADTEnemyCharacter* Unit : { Guard, Target })
	{
		if (AController* AI = Unit->GetController())
		{
			AI->UnPossess(); // The test drives them.
		}
	}
	FDTEnemyAttackAnimation Double = Guard->AttackAnimations[0];
	Double.FollowUpHitTimes = { Double.HitTime + 0.5f };
	Guard->AttackAnimations = { Double };
	const float Rate = Guard->GetAttackPlayRate(Double);
	const float Windup = Guard->Definition->AttackWindup;
	TW.Tick(0.2f);
	TestTrue(TEXT("In reach"), Guard->IsInAttackRange(Target));
	const int32 Before = Target->GetHealth()->GetHealth();
	Guard->StartAttack(Target);
	TW.Tick(Windup + 0.05f);
	TestEqual(TEXT("First swing landed"), Guard->GetAttackHitsLanded(), 1);
	TestTrue(TEXT("Still attacking between the swings"), Guard->IsAttacking());
	TW.Tick(0.5f / Rate + 0.05f);
	TestEqual(TEXT("Second swing landed"), Guard->GetAttackHitsLanded(), 2);
	TestTrue(TEXT("Two hits of damage"), Before - Target->GetHealth()->GetHealth() >= 2 * FMath::FloorToInt(Guard->GetAttackDamage()) - 1);
	TW.Tick(Guard->Definition->AttackRecovery + 0.1f);
	TestFalse(TEXT("Over after the recovery that follows the last swing"), Guard->IsAttacking());
	return true;
}

/** The Blademaster's spin carries him to his target: launched from its window, he ends in reach and the blade lands. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTChargeMoveTest, "DarkTouch.Enemy.ChargeAttackCarriesForward", ArmyTestFlags)
bool FDTChargeMoveTest::RunTest(const FString& Parameters)
{
	UClass* BladeClass = LoadClass<ADTEnemyCharacter>(nullptr, TEXT("/Game/DarkTouch/Blueprints/BP_DTEnemy_Blademaster.BP_DTEnemy_Blademaster_C"));
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, ArmyGuardClassPath);
	FArmyTestWorld TW;
	if (!TestNotNull(TEXT("Blademaster class"), BladeClass) || !TestNotNull(TEXT("Guard class"), GuardClass) || !TestTrue(TEXT("Floor"), TW.AddFloor()))
	{
		return false;
	}
	ADTEnemyCharacter* Blade = TW.Spawn<ADTEnemyCharacter>(BladeClass, FVector(0.f, 0.f, 100.f));
	ADTEnemyCharacter* Target = TW.Spawn<ADTEnemyCharacter>(GuardClass, FVector(0.f, 0.f, 100.f));
	if (!TestNotNull(TEXT("Blademaster"), Blade) || !TestNotNull(TEXT("Target"), Target) || !TestNotNull(TEXT("Definition"), Blade->Definition.Get()))
	{
		return false;
	}
	if (AController* AI = Blade->GetController())
	{
		AI->UnPossess(); // The test drives him.
	}
	// The target in the middle of his window.
	const float Travel = Blade->ChargeAttack.TravelDistance;
	const float Gap = Travel + Blade->Definition->AttackRange * 0.5f;
	const float Radii = Blade->GetCapsuleComponent()->GetScaledCapsuleRadius() + Target->GetCapsuleComponent()->GetScaledCapsuleRadius();
	Target->SetActorLocation(FVector(Gap + Radii, 0.f, Target->GetActorLocation().Z));
	TW.Tick(0.3f);
	const float GapBefore = Blade->GetEdgeGap(Target);
	TestTrue(TEXT("In his window"), Blade->CanChargeAttack(Target));
	const int32 HealthBefore = Target->GetHealth()->GetHealth();
	Blade->StartChargeAttack(Target);
	TestTrue(TEXT("Charging"), Blade->IsChargeAttacking());
	TW.Tick(Blade->ChargeAttack.HitTime + 0.1f);
	const float Moved = GapBefore - Blade->GetEdgeGap(Target);
	TestTrue(FString::Printf(TEXT("Carried about the clip's distance by the hit (%.0f of %.0f cm)"), Moved, Travel), Moved >= Travel * 0.8f);
	TestTrue(TEXT("Ends in reach"), Blade->IsInAttackRange(Target, Blade->Definition->AttackRangeTolerance));
	TestTrue(TEXT("The blade landed"), Target->GetHealth()->GetHealth() < HealthBefore);
	TW.Tick(Blade->ChargeAttack.Animation->GetPlayLength());
	TestFalse(TEXT("Over with its clip"), Blade->IsAttacking());
	return true;
}

/** Designer, 2026-11-12: after 10 to 20 s with nothing happening (no target, standing still, no swing), a unit with
 *  idle-break clips plays one; anything happening restarts the count. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTIdleBreakTest, "DarkTouch.Enemy.IdleBreakAfterQuiet", ArmyTestFlags)
bool FDTIdleBreakTest::RunTest(const FString& Parameters)
{
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, ArmyGuardClassPath);
	UAnimSequenceBase* Clip = LoadObject<UAnimSequenceBase>(nullptr, TEXT("/Game/DarkTouch/Animation/Enemy/Guard/A_Guard_Idle.A_Guard_Idle"));
	FArmyTestWorld TW;
	if (!TestNotNull(TEXT("Guard class"), GuardClass) || !TestNotNull(TEXT("A clip"), Clip) || !TestTrue(TEXT("Floor"), TW.AddFloor()))
	{
		return false;
	}
	ADTEnemyCharacter* Guard = TW.Spawn<ADTEnemyCharacter>(GuardClass, FVector(0.f, 0.f, 100.f));
	if (!TestNotNull(TEXT("Guard"), Guard) || !TestNotNull(TEXT("Definition"), Guard->Definition.Get()))
	{
		return false;
	}
	// A private copy of the definition with a 1 s interval (the asset stays untouched).
	UDTEnemyDefinition* Def = DuplicateObject<UDTEnemyDefinition>(Guard->Definition, GetTransientPackage());
	Def->IdleBreakIntervalMin = 1.f;
	Def->IdleBreakIntervalMax = 1.f;
	Guard->Definition = Def;
	Guard->IdleBreakAnimations = { Clip };
	Guard->IdleBreakCheckInterval = 0.25f;
	TW.Tick(0.5f); // Lands on the floor, settles.
	TestTrue(TEXT("Alone, standing: quiet"), Guard->IsQuietForIdleBreak());

	auto Check = [Guard](int32 Times) { for (int32 i = 0; i < Times; ++i) { Guard->TickIdleBreak(); } };
	Check(3); // 0.75 s quiet.
	TestEqual(TEXT("Not before the interval"), Guard->GetIdleBreakCount(), 0);
	Check(1); // 1 s.
	TestEqual(TEXT("One break after the interval"), Guard->GetIdleBreakCount(), 1);

	// Something happens (rooted stands for any activity here): the count restarts and nothing plays.
	Guard->ApplyRoot(10.f);
	TestFalse(TEXT("Rooted: not quiet"), Guard->IsQuietForIdleBreak());
	Check(8);
	TestEqual(TEXT("No break while something happens"), Guard->GetIdleBreakCount(), 1);

	UGameplayStatics::ApplyDamage(Guard, 100000.f, nullptr, nullptr, UDamageType::StaticClass());
	TestFalse(TEXT("Dead: never"), Guard->IsQuietForIdleBreak());
	return true;
}

/** Power of Below (canon, designer 2026-10-29, provisional): 15 s every 120 s; GCD 0.75 s, cast times halved, spenders
 *  (Souls) instant and castable while moving, Splinters recharge 3 s. It ends with its time. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTPowerOfBelowTest, "DarkTouch.Spells.PowerOfBelowBoostsCastingFor15s", ArmyTestFlags)
bool FDTPowerOfBelowTest::RunTest(const FString& Parameters)
{
	USpellDefinition* Power = LoadObject<USpellDefinition>(nullptr, TEXT("/Game/DarkTouch/Data/DA_Spell_PowerOfBelow.DA_Spell_PowerOfBelow"));
	USpellDefinition* Splinters = LoadObject<USpellDefinition>(nullptr, TEXT("/Game/DarkTouch/Data/DA_Spell_Splinters.DA_Spell_Splinters"));
	USpellDefinition* Deathbolt = LoadObject<USpellDefinition>(nullptr, TEXT("/Game/DarkTouch/Data/DA_Spell_Deathbolt.DA_Spell_Deathbolt"));
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, ArmyPlayerClassPath);
	const UDTSpellEffect_PowerOfBelow* Effect = Power ? Cast<UDTSpellEffect_PowerOfBelow>(Power->Effect) : nullptr;
	FArmyTestWorld TW;
	if (!TestNotNull(TEXT("DA_Spell_PowerOfBelow"), Effect) || !TestNotNull(TEXT("Splinters"), Splinters) || !TestNotNull(TEXT("Deathbolt"), Deathbolt)
		|| !TestNotNull(TEXT("Player class"), PlayerClass) || !TestTrue(TEXT("Floor"), TW.AddFloor()))
	{
		return false;
	}
	TestEqual(TEXT("Lasts 15 s"), Effect->Duration, 15.f);
	TestEqual(TEXT("Every 120 s"), Power->Cooldown, 120.f);
	TestEqual(TEXT("GCD 0.75 s"), Effect->GlobalCooldown, 0.75f);
	TestEqual(TEXT("Cast times halved"), Effect->CastTimeScale, 0.5f);
	TestEqual(TEXT("Splinters recharge 3 s"), Effect->SplintersRecharge, 3.f);
	TestTrue(TEXT("Spenders are the Souls spells"), Effect->SpenderResource == DTGameplayTags::Resource_Souls);
	TestTrue(TEXT("Its Splinters is the game's"), Effect->SplintersSpell == Splinters);

	ADTPlayerCharacter* Player = TW.Spawn<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 100.f));
	UCastingComponent* Casting = Player ? Player->FindComponentByClass<UCastingComponent>() : nullptr;
	if (!TestNotNull(TEXT("Player"), Player) || !TestNotNull(TEXT("Casting"), Casting))
	{
		return false;
	}
	// A Souls spender of the game, for the instant rule.
	USpellDefinition* Spender = nullptr;
	for (const TCHAR* Path : { TEXT("/Game/DarkTouch/Data/DA_Spell_UnholyImpale.DA_Spell_UnholyImpale"), TEXT("/Game/DarkTouch/Data/DA_Spell_RawNova.DA_Spell_RawNova") })
	{
		USpellDefinition* Spell = LoadObject<USpellDefinition>(nullptr, Path);
		if (Spell && Spell->ResourceCost > 0 && Spell->ResourceTag == DTGameplayTags::Resource_Souls && Spell->CastTime > 0.f)
		{
			Spender = Spell;
			break;
		}
	}
	const float NormalGCD = Casting->GetEffectiveGlobalCooldown(Deathbolt);
	FSpellExecutionContext Context;
	Context.Caster = Player;
	Context.Spell = Power;
	Effect->Execute(Context);
	TestTrue(TEXT("The boost is on"), Casting->HasBoost(UDTPowerOfBelowComponent::BoostSource));
	TestEqual(TEXT("Deathbolt's cast halved"), Casting->GetEffectiveCastTime(Deathbolt), Deathbolt->CastTime * 0.5f);
	TestEqual(TEXT("GCD 0.75 s"), Casting->GetEffectiveGlobalCooldown(Deathbolt), FMath::Min(NormalGCD, 0.75f));
	TestEqual(TEXT("Splinters recharge 3 s"), Casting->GetEffectiveCooldown(Splinters), 3.f);
	if (TestNotNull(TEXT("A Souls spender with a cast time"), Spender))
	{
		TestTrue(TEXT("The spender is instant"), Casting->IsInstantNow(Spender));
		TestTrue(TEXT("And castable while moving"), Casting->CanCastWhileMovingNow(Spender));
	}
	TW.Tick(Effect->Duration - 0.5f);
	TestTrue(TEXT("Still on just before 15 s"), Casting->HasBoost(UDTPowerOfBelowComponent::BoostSource));
	TW.Tick(1.f + Effect->FadeTime);
	TestFalse(TEXT("Off after 15 s"), Casting->HasBoost(UDTPowerOfBelowComponent::BoostSource));
	TestEqual(TEXT("Deathbolt back to its own cast"), Casting->GetEffectiveCastTime(Deathbolt), Deathbolt->CastTime);
	TestNull(TEXT("The component has gone"), Player->FindComponentByClass<UDTPowerOfBelowComponent>());
	return true;
}

/** The Rogue (designer, 2026-11-12): two attacks (the 360 and a double strike with a hit per swing), the jump attack
 *  as his dash (a charge attack), a seamless idle. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTRogueSetupTest, "DarkTouch.Enemy.RogueAttacksAndDash", ArmyTestFlags)
bool FDTRogueSetupTest::RunTest(const FString& Parameters)
{
	UClass* Class = LoadClass<ADTEnemyCharacter>(nullptr, TEXT("/Game/DarkTouch/Blueprints/BP_DTEnemy_Rogue.BP_DTEnemy_Rogue_C"));
	if (!TestNotNull(TEXT("BP_DTEnemy_Rogue"), Class))
	{
		return false;
	}
	const ADTEnemyCharacter* CDO = GetDefault<ADTEnemyCharacter>(Class);
	TestEqual(TEXT("Two sabres"), CDO->HeldItems.Num(), 2);
	if (TestEqual(TEXT("Two attacks"), CDO->AttackAnimations.Num(), 2))
	{
		int32 Doubles = 0;
		for (const FDTEnemyAttackAnimation& Attack : CDO->AttackAnimations)
		{
			TestTrue(TEXT("Each attack has a clip and a hit"), Attack.Animation && Attack.HitTime > 0.f);
			if (Attack.FollowUpHitTimes.Num() == 1 && Attack.Animation)
			{
				++Doubles;
				TestTrue(TEXT("The second swing comes after the first, inside the clip"), Attack.FollowUpHitTimes[0] > Attack.HitTime
					&& Attack.FollowUpHitTimes[0] < Attack.Animation->GetPlayLength());
			}
		}
		TestEqual(TEXT("One of them is the double strike"), Doubles, 1);
	}
	TestNotNull(TEXT("The jump attack as his dash"), CDO->ChargeAttack.Animation.Get());
	TestTrue(TEXT("The dash covers a measured distance"), CDO->ChargeAttack.TravelDistance > 50.f && CDO->ChargeAttack.TravelProfile.Num() > 10);
	return true;
}

/** The Blademaster's spin attack and idle break are set from his clips (designer, 2026-11-12). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTBlademasterSetupTest, "DarkTouch.Enemy.BlademasterChargeAndIdleBreak", ArmyTestFlags)
bool FDTBlademasterSetupTest::RunTest(const FString& Parameters)
{
	UClass* Class = LoadClass<ADTEnemyCharacter>(nullptr, TEXT("/Game/DarkTouch/Blueprints/BP_DTEnemy_Blademaster.BP_DTEnemy_Blademaster_C"));
	if (!TestNotNull(TEXT("BP_DTEnemy_Blademaster"), Class))
	{
		return false;
	}
	const ADTEnemyCharacter* CDO = GetDefault<ADTEnemyCharacter>(Class);
	TestNotNull(TEXT("Spin attack clip"), CDO->ChargeAttack.Animation.Get());
	TestTrue(TEXT("The spin covers a measured distance"), CDO->ChargeAttack.TravelDistance > 50.f);
	TestTrue(TEXT("Its travel profile is measured"), CDO->ChargeAttack.TravelProfile.Num() > 10);
	const UAnimSequence* Spin = Cast<UAnimSequence>(CDO->ChargeAttack.Animation.Get());
	TestTrue(TEXT("The spin plays in place (the code moves him)"), Spin && Spin->bForceRootLock);
	TestTrue(TEXT("The blade lands inside the clip"), CDO->ChargeAttack.HitTime > 0.f
		&& CDO->ChargeAttack.Animation && CDO->ChargeAttack.HitTime < CDO->ChargeAttack.Animation->GetPlayLength());
	TestEqual(TEXT("One idle break"), CDO->IdleBreakAnimations.Num(), 1);
	if (TestNotNull(TEXT("Definition"), CDO->Definition.Get()))
	{
		TestEqual(TEXT("Idle break from 10 s"), CDO->Definition->IdleBreakIntervalMin, 10.f);
		TestEqual(TEXT("Idle break up to 20 s"), CDO->Definition->IdleBreakIntervalMax, 20.f);
	}
	TestEqual(TEXT("One normal slash"), CDO->AttackAnimations.Num(), 1);
	TestEqual(TEXT("The greatsword in the hand"), CDO->HeldItems.Num(), 1);
	return true;
}

/** Swap (canon: swap places with a soldier): the soldier under the crosshair, after the smoke, feet on feet. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTSwapTest, "DarkTouch.Army.SwapTradesPlacesWithTheAimedSoldier", ArmyTestFlags)
bool FDTSwapTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, ArmyPlayerClassPath);
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, ArmyGuardClassPath);
	USpellDefinition* Swap = LoadObject<USpellDefinition>(nullptr, TEXT("/Game/DarkTouch/Data/DA_Spell_Swap.DA_Spell_Swap"));
	const UDTSpellEffect_Swap* Effect = Swap ? Cast<UDTSpellEffect_Swap>(Swap->Effect) : nullptr;
	FArmyTestWorld TW;
	if (!TestNotNull(TEXT("Player class"), PlayerClass) || !TestNotNull(TEXT("Guard class"), GuardClass) || !TestNotNull(TEXT("Swap effect"), Effect)
		|| !TestTrue(TEXT("Floor"), TW.AddFloor()))
	{
		return false;
	}
	TestTrue(TEXT("Swap is instant"), Swap->IsInstant());
	TestTrue(TEXT("Swap has a cooldown"), Swap->Cooldown > 0.f);
	TestTrue(TEXT("Swap has its look"), Effect->LinkMesh && Effect->SmokeSystem && Effect->FlashSystem && Effect->ArrivalSystem && Effect->AfterimageMaterial && Effect->RuneMaterial);
	TestTrue(TEXT("Swap has its sounds"), Effect->SwapSounds.Num() > 0);

	ADTPlayerCharacter* Player = TW.Spawn<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 100.f));
	// An enemy between the player and the soldier, on the crosshair: Swap never takes it.
	ADTEnemyCharacter* Enemy = TW.Spawn<ADTEnemyCharacter>(GuardClass, FVector(500.f, 0.f, 100.f));
	ADTEnemyCharacter* Soldier = SpawnArmyCorpse(TW, GuardClass, FVector(1000.f, 0.f, 100.f), EDTRank::Shadow);
	if (!TestNotNull(TEXT("Player"), Player) || !Enemy || !Soldier || !Player->GetArmy() || !Player->GetCombat() || !Player->GetCasting())
	{
		return false;
	}
	TW.Tick(4.5f);
	TestNull(TEXT("A corpse is no soldier to swap with"), Effect->FindSoldier(Player));
	TestFalse(TEXT("No soldier: Swap is refused"), Player->CastOnAimedSoldier(Swap));
	Player->GetArmy()->AddMember(Soldier);
	Soldier->BeginRaise(Player, 0.f, 0.f);
	TW.Tick(0.5f);
	if (!TestTrue(TEXT("The soldier stands"), UDTCombatLibrary::IsStandingSoldierOf(Soldier, Player)))
	{
		return false;
	}
	// The soldier follows the player: put both back where the test wants them.
	Player->SetActorLocation(FVector(0.f, 0.f, Player->GetActorLocation().Z));
	Soldier->SetActorLocation(FVector(1000.f, 0.f, Soldier->GetActorLocation().Z));
	TestTrue(TEXT("The soldier under the crosshair is found, not the enemy before it"), Effect->FindSoldier(Player) == Soldier);

	const FVector PlayerFeet = ADTSwapSequence::GetFeet(Player);
	const FVector SoldierFeet = ADTSwapSequence::GetFeet(Soldier);
	TestTrue(TEXT("Swap fires"), Player->CastOnAimedSoldier(Swap));
	TestTrue(TEXT("Swap is on cooldown"), Player->GetCasting()->GetCooldownRemaining(Swap) > 0.f);
	ADTSwapSequence* Sequence = nullptr;
	for (TActorIterator<ADTSwapSequence> It(TW.World); It; ++It)
	{
		Sequence = *It;
	}
	if (!TestNotNull(TEXT("The swap plays"), Sequence))
	{
		return false;
	}
	TWeakObjectPtr<ADTSwapSequence> WeakSequence = Sequence;
	TW.Tick(Effect->TravelTime * 0.5f);
	TestFalse(TEXT("Halfway through the smoke, nobody has moved yet"), Sequence->HasSwapped());
	TestTrue(TEXT("The player waits in place"), ADTSwapSequence::GetFeet(Player).Equals(PlayerFeet, 30.f));
	TestTrue(TEXT("The soldier waits in place"), ADTSwapSequence::GetFeet(Soldier).Equals(SoldierFeet, 30.f));
	TW.Tick(Effect->TravelTime * 0.5f + 0.1f);
	if (TestTrue(TEXT("They have swapped"), WeakSequence.IsValid() && Sequence->HasSwapped()))
	{
		TestEqual(TEXT("A shadow left at each starting place"), Sequence->GetNumAfterimages(), 2);
	}
	TestTrue(FString::Printf(TEXT("The player stands where the soldier stood (%s, expected %s)"), *ADTSwapSequence::GetFeet(Player).ToString(), *SoldierFeet.ToString()),
		ADTSwapSequence::GetFeet(Player).Equals(SoldierFeet, 30.f));
	TestTrue(FString::Printf(TEXT("The soldier stands where the player stood (%s, expected %s)"), *ADTSwapSequence::GetFeet(Soldier).ToString(), *PlayerFeet.ToString()),
		FVector::Dist2D(ADTSwapSequence::GetFeet(Soldier), PlayerFeet) < 100.f);
	TestTrue(TEXT("The soldier is still a soldier"), UDTCombatLibrary::IsStandingSoldierOf(Soldier, Player));
	TW.Tick(Effect->AfterimageTime + Effect->SmokeAfterSwap + 0.2f);
	TestFalse(TEXT("The swap is over"), WeakSequence.IsValid() && !WeakSequence->IsActorBeingDestroyed());
	return true;
}


/** Hunger (canon): instant, on one of the player's soldiers; eats it, heals the player by its remaining health capped by
 *  rank (30 / 40 / 50 / 60 % of max health); the soldier becomes a corpse again, revivable for 60 %; 10 s cooldown. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTHungerTest, "DarkTouch.Army.HungerEatsASoldierToHeal", ArmyTestFlags)
bool FDTHungerTest::RunTest(const FString& Parameters)
{
	constexpr float CanonHungerCooldown = 10.f;
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, ArmyPlayerClassPath);
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, ArmyGuardClassPath);
	USpellDefinition* Hunger = LoadObject<USpellDefinition>(nullptr, TEXT("/Game/DarkTouch/Data/DA_Spell_Hunger.DA_Spell_Hunger"));
	const UDTSpellEffect_Hunger* Effect = Hunger ? Cast<UDTSpellEffect_Hunger>(Hunger->Effect) : nullptr;
	const USpellDefinition* Raise = LoadObject<USpellDefinition>(nullptr, ArmyRaisePath);
	const UDTSpellEffect_Raise* RaiseEffect = Raise ? Cast<UDTSpellEffect_Raise>(Raise->Effect) : nullptr;
	FArmyTestWorld TW;
	if (!TestNotNull(TEXT("Player class"), PlayerClass) || !TestNotNull(TEXT("Guard class"), GuardClass) || !TestNotNull(TEXT("Hunger effect"), Effect)
		|| !TestNotNull(TEXT("Raise effect"), RaiseEffect) || !TestTrue(TEXT("Floor"), TW.AddFloor()))
	{
		return false;
	}
	TestTrue(TEXT("Hunger is instant"), Hunger->IsInstant());
	TestTrue(TEXT("Castable while moving"), Hunger->bCastableWhileMoving);
	TestEqual(TEXT("10 s cooldown"), Hunger->Cooldown, CanonHungerCooldown, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("Cap Shadow 30 %"), Effect->HealCap.Shadow, 0.3f, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("Cap Asset 40 %"), Effect->HealCap.Asset, 0.4f, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("Cap Ace 50 %"), Effect->HealCap.Ace, 0.5f, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("Cap General 60 %"), Effect->HealCap.General, 0.6f, KINDA_SMALL_NUMBER);
	TestTrue(TEXT("Hunger has its look"), Effect->JawMesh && Effect->JawMaterial && Effect->FlashSystem && Effect->DrainTrailSystem && Effect->HealGlowMaterial);

	ADTPlayerCharacter* Player = TW.Spawn<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 100.f));
	ADTEnemyCharacter* Soldier = SpawnArmyCorpse(TW, GuardClass, FVector(1000.f, 0.f, 100.f), EDTRank::Shadow);
	UHealthComponent* PlayerHealth = Player ? Player->GetHealth() : nullptr;
	if (!TestNotNull(TEXT("Player"), Player) || !Soldier || !PlayerHealth || !Player->GetArmy() || !Player->GetCasting())
	{
		return false;
	}
	TW.Tick(4.5f);
	Player->GetArmy()->AddMember(Soldier);
	Soldier->BeginRaise(Player, 0.f, 0.f);
	TW.Tick(0.5f);
	UHealthComponent* SoldierHealth = Soldier->GetHealth();
	if (!TestTrue(TEXT("The soldier stands"), SoldierHealth && UDTCombatLibrary::IsStandingSoldierOf(Soldier, Player)))
	{
		return false;
	}
	Player->SetActorLocation(FVector(0.f, 0.f, Player->GetActorLocation().Z));
	Soldier->SetActorLocation(FVector(1000.f, 0.f, Soldier->GetActorLocation().Z));
	UGameplayStatics::ApplyDamage(Player, PlayerHealth->GetMaxHealth() / 2.f, nullptr, nullptr, UDamageType::StaticClass());
	const int32 Cap = FMath::FloorToInt(PlayerHealth->GetMaxHealth() * 0.3f);
	TestEqual(TEXT("A full-health Shadow heals the 30 % cap"), Effect->ComputeHeal(Player, Soldier), FMath::Min(SoldierHealth->GetHealth(), Cap));
	// Hurt the soldier below the cap: it heals what it has left.
	SoldierHealth->ApplyDamage(static_cast<float>(SoldierHealth->GetHealth() - 100), nullptr);
	TestEqual(TEXT("A soldier with 100 health left heals 100"), Effect->ComputeHeal(Player, Soldier), 100);

	const int32 Before = PlayerHealth->GetHealth();
	TestTrue(TEXT("Hunger fires on the soldier under the crosshair"), Player->CastOnAimedSoldier(Hunger));
	TestTrue(TEXT("Hunger is on cooldown"), Player->GetCasting()->GetCooldownRemaining(Hunger) > 0.f);
	TW.Tick(Effect->BiteTime + 0.05f);
	TestTrue(TEXT("Bitten: the soldier is a corpse again"), Soldier->CanBeTakenAsCorpse());
	TestTrue(TEXT("It keeps its army place"), Player->GetArmy()->IsMember(Soldier));
	TestEqual(TEXT("Revive for 60 % of its raise cost"), RaiseEffect->GetRaiseCost(Player, Soldier), CanonRaiseShadow * CanonRevivePercent / 100);
	TestEqual(TEXT("Not healed before the life reaches the hero"), PlayerHealth->GetHealth(), Before);
	TW.Tick(Effect->GetHealDelay() + 0.1f);
	TestEqual(TEXT("Healed by what the soldier had left"), PlayerHealth->GetHealth(), Before + 100);
	TW.Tick(Effect->HealGlowTime + Effect->JawFadeTime + 0.2f);
	bool bSequenceLeft = false;
	for (TActorIterator<ADTHungerSequence> It(TW.World); It; ++It)
	{
		bSequenceLeft |= !It->IsActorBeingDestroyed();
	}
	TestFalse(TEXT("The bite is over"), bSequenceLeft);
	return true;
}
// Pause menu Debug page (designer, 2026-11-15): heal, Spirit, full Souls, a soldier already at the player's side,
// kill and reset the enemies.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTDebugPageActionsTest, "DarkTouch.Debug.PauseMenuActionsHealFillAndSummon", ArmyTestFlags)
bool FDTDebugPageActionsTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, ArmyPlayerClassPath);
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, ArmyGuardClassPath);
	FArmyTestWorld TW;
	if (!TestNotNull(TEXT("Player class"), PlayerClass) || !TestNotNull(TEXT("Guard class"), GuardClass) || !TestTrue(TEXT("Floor"), TW.AddFloor()))
	{
		return false;
	}
	ADTPlayerCharacter* Player = TW.Spawn<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 100.f));
	ADTEnemyCharacter* Enemy = TW.Spawn<ADTEnemyCharacter>(GuardClass, FVector(800.f, 0.f, 100.f));
	UHealthComponent* PlayerHealth = Player ? Player->GetHealth() : nullptr;
	UResourcePoolComponent* Spirit = Player ? Player->GetSpirit() : nullptr;
	UResourcePoolComponent* Souls = Player ? Player->GetSouls() : nullptr;
	UArmyComponent* Army = Player ? Player->GetArmy() : nullptr;
	if (!TestNotNull(TEXT("Player"), Player) || !TestNotNull(TEXT("Enemy"), Enemy) || !PlayerHealth || !Spirit || !Souls || !Army
		|| !TestNotNull(TEXT("Player config"), Player->PlayerConfig.Get()))
	{
		return false;
	}
	TW.Tick(0.5f);

	// Heal: back to full health.
	UGameplayStatics::ApplyDamage(Player, PlayerHealth->GetMaxHealth() / 2.f, nullptr, nullptr, UDamageType::StaticClass());
	TestTrue(TEXT("Hurt"), PlayerHealth->GetHealth() < PlayerHealth->GetMaxHealth());
	Player->DebugRevive();
	TestEqual(TEXT("Heal: full health"), PlayerHealth->GetHealth(), PlayerHealth->GetMaxHealth());

	// Spirit: + DebugSpiritAmount, within the cap. Souls: to the cap.
	Spirit->SetValue(0);
	Player->DebugGiveSpirit(Player->PlayerConfig->DebugSpiritAmount);
	TestEqual(TEXT("+ Spirit"), Spirit->GetValue(), FMath::Min(Player->PlayerConfig->DebugSpiritAmount, Spirit->GetMaxValue()));
	Souls->SetValue(0);
	Player->DebugFillSouls();
	TestEqual(TEXT("Full Souls"), Souls->GetValue(), Souls->GetMaxValue());

	// Summon: a soldier of the chosen rank, standing, in the army, at the player's side, for free.
	const int32 SpiritBefore = Spirit->GetValue();
	ADTEnemyCharacter* Soldier = Player->DebugSummonSoldier(EDTRank::Ace);
	TW.Tick(0.5f);
	if (!TestNotNull(TEXT("A soldier is summoned"), Soldier))
	{
		return false;
	}
	TestTrue(TEXT("In the army"), Army->IsMember(Soldier));
	TestTrue(TEXT("A soldier"), Soldier->IsSoldier());
	TestTrue(TEXT("Standing, alive"), Soldier->GetHealth() && !Soldier->GetHealth()->IsDead() && !Soldier->IsBeingRaised());
	TestTrue(TEXT("Rank Ace"), Soldier->Rank == EDTRank::Ace);
	TestEqual(TEXT("Free"), Spirit->GetValue(), SpiritBefore);
	TestTrue(TEXT("At the player's side"), FVector::Dist2D(Soldier->GetActorLocation(), Player->GetActorLocation()) < Player->PlayerConfig->DebugSoldierDistance * 2.f);

	// Kill nearby enemies: the enemy dies, the soldier stays. Reset: the enemy is back, the soldier still ours.
	TestEqual(TEXT("One enemy killed"), Player->DebugKillEnemies(Player->PlayerConfig->DebugKillRadius), 1);
	TestTrue(TEXT("The enemy is dead"), Enemy->IsDead());
	TestTrue(TEXT("The soldier lives"), !Soldier->IsDead());
	TestEqual(TEXT("One enemy reset"), Player->DebugResetEnemies(false), 1);
	TestFalse(TEXT("The enemy is back"), Enemy->IsDead());
	TestTrue(TEXT("The soldier is still ours"), Army->IsMember(Soldier) && Soldier->IsSoldier());

	// The army full: no soldier.
	while (!Army->IsFull())
	{
		if (!Player->DebugSummonSoldier(EDTRank::Shadow))
		{
			AddError(TEXT("A summon failed before the army was full"));
			return false;
		}
	}
	TestNull(TEXT("Army full: none"), Player->DebugSummonSoldier(EDTRank::Shadow));
	return true;
}

// Frenzy (canon, designer 2026-11-15, W2-GP-54): 10 s, +30 % damage, +30 % attack speed.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTFrenzyTest, "DarkTouch.Army.FrenzyBuffsTheSoldiersFor10s", ArmyTestFlags)
bool FDTFrenzyTest::RunTest(const FString& Parameters)
{
	constexpr float FrenzyDuration = 10.f;
	constexpr float FrenzyBonus = 0.3f;
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, ArmyPlayerClassPath);
	FArmyTestWorld TW;
	if (!TestNotNull(TEXT("Player class"), PlayerClass) || !TestTrue(TEXT("Floor"), TW.AddFloor()))
	{
		return false;
	}
	ADTPlayerCharacter* Player = TW.Spawn<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 100.f));
	UDTSpellEffect_Frenzy* Frenzy = NewObject<UDTSpellEffect_Frenzy>(GetTransientPackage());
	if (!TestNotNull(TEXT("Player"), Player) || !Frenzy)
	{
		return false;
	}
	Frenzy->Duration = FrenzyDuration;
	Frenzy->DamageBonus = FrenzyBonus;
	Frenzy->AttackSpeedBonus = FrenzyBonus;
	Frenzy->WaveSpeed = 1000.f;
	TW.Tick(0.5f);
	TestEqual(TEXT("No soldier: nobody to reach"), Frenzy->FindSoldiers(Player).Num(), 0);

	ADTEnemyCharacter* Soldier = Player->DebugSummonSoldier(EDTRank::Shadow);
	TW.Tick(0.2f);
	if (!TestNotNull(TEXT("A soldier"), Soldier))
	{
		return false;
	}
	const float Damage = Soldier->GetAttackDamage();
	const float Interval = Soldier->GetAttackInterval();
	TestEqual(TEXT("One soldier reached"), Frenzy->FindSoldiers(Player).Num(), 1);

	FSpellExecutionContext Context;
	Context.Caster = Player;
	Frenzy->Execute(Context);
	const UDTFrenzyBuffComponent* Buff = Soldier->FindComponentByClass<UDTFrenzyBuffComponent>();
	if (!TestNotNull(TEXT("The soldier rages"), Buff))
	{
		return false;
	}
	TestEqual(TEXT("+30 % damage at once"), Soldier->GetAttackDamage(), Damage * (1.f + FrenzyBonus), 0.01f);
	TestEqual(TEXT("30 % faster swings"), Soldier->GetAttackInterval(), Interval / (1.f + FrenzyBonus), 0.01f);
	TestFalse(TEXT("The look waits for the wave"), Buff->IsLookShown());
	TW.Tick(0.5f);
	TestTrue(TEXT("The wave reached it: the look shows"), Buff->IsLookShown());

	// A second Frenzy restarts it, no stacking.
	TW.Tick(5.f);
	Frenzy->Execute(Context);
	TestEqual(TEXT("Restarted, not stacked"), Soldier->GetAttackDamage(), Damage * (1.f + FrenzyBonus), 0.01f);
	TestEqual(TEXT("Full time again"), Buff->GetTimeLeft(), FrenzyDuration, 0.01f);
	TW.Tick(FrenzyDuration + 1.f);
	TestEqual(TEXT("Over: its own damage"), Soldier->GetAttackDamage(), Damage, 0.01f);
	TestEqual(TEXT("Over: its own pace"), Soldier->GetAttackInterval(), Interval, 0.01f);
	TestNull(TEXT("Over: the buff is gone"), Soldier->FindComponentByClass<UDTFrenzyBuffComponent>());

	// A soldier that falls stops raging.
	Frenzy->Execute(Context);
	UGameplayStatics::ApplyDamage(Soldier, 100000.f, nullptr, nullptr, UDamageType::StaticClass());
	TW.Tick(0.2f);
	TestNull(TEXT("Fallen: the rage ends"), Soldier->FindComponentByClass<UDTFrenzyBuffComponent>());
	TestEqual(TEXT("Fallen: no bonus left"), Soldier->GetBuffDamageScale(), 1.f);
	TestEqual(TEXT("A fallen soldier is not reached"), Frenzy->FindSoldiers(Player).Num(), 0);
	return true;
}

/** Designer, 2026-11-16: a soldier and an enemy fighting each other stand their ground between swings; they used to
 *  circle each other (each walked to its place around the other, which moved too), a step aside after every swing. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTDuelHoldsGroundTest, "DarkTouch.Army.DuelistsHoldTheirGround", ArmyTestFlags)
bool FDTDuelHoldsGroundTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, ArmyPlayerClassPath);
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, ArmyGuardClassPath);
	FArmyTestWorld TW;
	if (!TestNotNull(TEXT("Player class"), PlayerClass) || !TestNotNull(TEXT("Guard class"), GuardClass) || !TestTrue(TEXT("Floor"), TW.AddFloor()))
	{
		return false;
	}
	ADTPlayerCharacter* Player = TW.Spawn<ADTPlayerCharacter>(PlayerClass, FVector(-600.f, 0.f, 100.f));
	ADTEnemyCharacter* Soldier = SpawnArmyCorpse(TW, GuardClass, FVector(0.f, 0.f, 100.f), EDTRank::General);
	if (!TestNotNull(TEXT("Player"), Player) || !TestNotNull(TEXT("Soldier"), Soldier))
	{
		return false;
	}
	TW.Tick(4.5f);
	Player->GetArmy()->AddMember(Soldier);
	Soldier->BeginRaise(Player, 0.f, 0.f);
	TW.Tick(0.5f);
	ADTEnemyCharacter* Enemy = TW.Spawn<ADTEnemyCharacter>(GuardClass, FVector(400.f, 0.f, 100.f));
	if (!TestNotNull(TEXT("Enemy"), Enemy))
	{
		return false;
	}
	// They meet and trade the first swings, then fight on: neither may drift around the other.
	TW.Tick(3.f);
	const FVector SoldierStart = Soldier->GetActorLocation();
	const FVector EnemyStart = Enemy->GetActorLocation();
	int32 SoldierSwings = 0;
	int32 EnemySwings = 0;
	bool bSoldierWasAttacking = false;
	bool bEnemyWasAttacking = false;
	float MaxDrift = 0.f;
	for (int32 Step = 0; Step < 60; ++Step)
	{
		TW.Tick(0.1f);
		SoldierSwings += (Soldier->IsAttacking() && !bSoldierWasAttacking) ? 1 : 0;
		EnemySwings += (Enemy->IsAttacking() && !bEnemyWasAttacking) ? 1 : 0;
		bSoldierWasAttacking = Soldier->IsAttacking();
		bEnemyWasAttacking = Enemy->IsAttacking();
		MaxDrift = FMath::Max(MaxDrift, FVector::Dist2D(SoldierStart, Soldier->GetActorLocation()));
	}
	const ADTEnemyAIController* SoldierAI = Cast<ADTEnemyAIController>(Soldier->GetController());
	const ADTEnemyAIController* EnemyAI = Cast<ADTEnemyAIController>(Enemy->GetController());
	AddInfo(FString::Printf(TEXT("Swings: soldier %d, enemy %d; targets: soldier->enemy %d, enemy->soldier %d; gap %.0f cm; soldier max drift %.0f cm."),
		SoldierSwings, EnemySwings, SoldierAI && SoldierAI->GetTarget() == Enemy, EnemyAI && EnemyAI->GetTarget() == Soldier,
		FVector::Dist2D(Soldier->GetActorLocation(), Enemy->GetActorLocation()), MaxDrift));
	TestTrue(TEXT("They fight each other"), SoldierSwings >= 2 && EnemySwings >= 2);
	const float SoldierDrift = FVector::Dist2D(SoldierStart, Soldier->GetActorLocation());
	const float EnemyDrift = FVector::Dist2D(EnemyStart, Enemy->GetActorLocation());
	AddInfo(FString::Printf(TEXT("Drift over 6 s of duel: soldier %.0f cm, enemy %.0f cm."), SoldierDrift, EnemyDrift));
	TestTrue(TEXT("Both still fighting"), !Soldier->IsDead() && !Enemy->IsDead());
	TestTrue(TEXT("The soldier holds its ground (under 1 m)"), SoldierDrift < 100.f);
	TestTrue(TEXT("The enemy holds its ground (under 1 m)"), EnemyDrift < 100.f);

	// The designer's video (2026-11-16): 1 soldier, 2 Guards running in from both sides. Once engaged, no one runs around.
	TArray<ADTEnemyCharacter*> Soldiers;
	TArray<ADTEnemyCharacter*> Enemies;
	for (int32 Index = 0; Index < 1; ++Index)
	{
		ADTEnemyCharacter* More = SpawnArmyCorpse(TW, GuardClass, FVector(-200.f, 1500.f + Index * 150.f, 100.f), EDTRank::Shadow);
		if (More)
		{
			Soldiers.Add(More);
		}
	}
	TW.Tick(4.5f);
	for (ADTEnemyCharacter* More : Soldiers)
	{
		Player->GetArmy()->AddMember(More);
		More->BeginRaise(Player, 0.f, 0.f);
	}
	Player->SetActorLocation(FVector(-700.f, 1650.f, 100.f));
	TW.Tick(0.5f);
	for (int32 Index = 0; Index < 2; ++Index)
	{
		if (ADTEnemyCharacter* Foe = TW.Spawn<ADTEnemyCharacter>(GuardClass, FVector(Index == 0 ? 700.f : -700.f, 1500.f + (Index == 0 ? 500.f : -500.f), 100.f)))
		{
			Enemies.Add(Foe);
		}
	}
	if (!TestEqual(TEXT("1 soldier"), Soldiers.Num(), 1) || !TestEqual(TEXT("2 enemies"), Enemies.Num(), 2))
	{
		return false;
	}
	TW.Tick(4.f);
	TArray<FVector> Starts;
	TArray<ADTEnemyCharacter*> All = Soldiers;
	All.Append(Enemies);
	for (ADTEnemyCharacter* Unit : All)
	{
		Starts.Add(Unit->GetActorLocation());
	}
	TArray<float> Travel;
	Travel.Init(0.f, All.Num());
	TArray<FVector> Last = Starts;
	for (int32 Step = 0; Step < 60; ++Step)
	{
		TW.Tick(0.1f);
		for (int32 Index = 0; Index < All.Num(); ++Index)
		{
			Travel[Index] += FVector::Dist2D(Last[Index], All[Index]->GetActorLocation());
			Last[Index] = All[Index]->GetActorLocation();
		}
	}
	FString Report;
	float WorstTravel = 0.f;
	for (int32 Index = 0; Index < All.Num(); ++Index)
	{
		Report += FString::Printf(TEXT("%s%d %.0f cm (dead %d)  "), Index < Soldiers.Num() ? TEXT("S") : TEXT("E"), Index, Travel[Index], All[Index]->IsDead());
		if (!All[Index]->IsDead())
		{
			WorstTravel = FMath::Max(WorstTravel, Travel[Index]);
		}
	}
	AddInfo(TEXT("Melee, distance walked over 6 s: ") + Report);

	// The player stands far from the fight (designer, 2026-11-16): close to the 30 m leash.
	{
		Player->SetActorLocation(FVector(-2700.f, 4000.f, 100.f));
		ADTEnemyCharacter* Far = SpawnArmyCorpse(TW, GuardClass, FVector(0.f, 4000.f, 100.f), EDTRank::Shadow);
		TW.Tick(4.5f);
		if (Far)
		{
			Player->GetArmy()->AddMember(Far);
			Far->BeginRaise(Player, 0.f, 0.f);
		}
		TW.Tick(0.5f);
		ADTEnemyCharacter* FarFoe = TW.Spawn<ADTEnemyCharacter>(GuardClass, FVector(450.f, 4000.f, 100.f));
		if (TestNotNull(TEXT("Far soldier"), Far) && TestNotNull(TEXT("Far foe"), FarFoe))
		{
			TW.Tick(2.f);
			FVector LastFar = Far->GetActorLocation();
			float FarTravel = 0.f;
			int32 Returns = 0;
			bool bWasReturning = false;
			const ADTEnemyAIController* FarAI = Cast<ADTEnemyAIController>(Far->GetController());
			FString Trace;
			for (int32 Step = 0; Step < 80; ++Step)
			{
				TW.Tick(0.1f);
				FarTravel += FVector::Dist2D(LastFar, Far->GetActorLocation());
				LastFar = Far->GetActorLocation();
				const bool bReturning = FarAI && FarAI->IsReturningToCommander();
				Returns += (bReturning && !bWasReturning) ? 1 : 0;
				bWasReturning = bReturning;
				if (Step % 10 == 0)
				{
					Trace += FString::Printf(TEXT("[%.0f,%.0f d%.0f %s] "), LastFar.X, LastFar.Y, FVector::Dist2D(LastFar, Player->GetActorLocation()),
						FarAI && FarAI->GetTarget() ? TEXT("T") : TEXT("-"));
				}
			}
			AddInfo(FString::Printf(TEXT("Far fight: walked %.0f cm in 8 s, left the fight %d times. %s"), FarTravel, Returns, *Trace));
			TestTrue(TEXT("Far from the player, it still holds its ground"), FarTravel < 200.f);
		}
	}
	TestTrue(TEXT("In a melee no one walks more than 2 m in 6 s of fighting"), WorstTravel < 200.f);
	return true;
}

/** W2-UI-06 (proposal B, on T): the army screen shows one card per place and the first soldier's details; a click on
 *  a free place changes nothing; it reads the rank number for the stats multiplier. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTArmyScreenTest, "DarkTouch.HUD.ArmyScreenShowsCards", ArmyTestFlags)
bool FDTArmyScreenTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, ArmyPlayerClassPath);
	FArmyTestWorld TW;
	if (!TestNotNull(TEXT("Player class"), PlayerClass) || !TestTrue(TEXT("Floor"), TW.AddFloor()))
	{
		return false;
	}
	ADTPlayerCharacter* Player = TW.Spawn<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 100.f));
	if (!TestNotNull(TEXT("Player"), Player))
	{
		return false;
	}
	TW.Tick(0.5f);
	ADTEnemyCharacter* First = Player->DebugSummonSoldier(EDTRank::Ace);
	ADTEnemyCharacter* Second = Player->DebugSummonSoldier(EDTRank::Shadow);
	TW.Tick(0.5f);
	UDTArmyScreenWidget* Screen = CreateWidget<UDTArmyScreenWidget>(TW.World, UDTArmyScreenWidget::StaticClass());
	if (!TestNotNull(TEXT("Screen"), Screen) || !TestNotNull(TEXT("Soldiers"), First) || !TestNotNull(TEXT("Soldiers"), Second))
	{
		return false;
	}
	Screen->SetCommander(Player);
	TestEqual(TEXT("One card per army place"), Screen->GetRows().Num(), Player->GetArmy()->MaxMembers);
	TestEqual(TEXT("The first soldier is shown first"), Screen->GetSelectedPlace(), 0);
	TestEqual(TEXT("Ace: rank number 3 (stats x2)"), Screen->GetRows()[0].RankNumber, 3);
	Screen->SelectPlace(1);
	TestEqual(TEXT("A click on the second card shows it"), Screen->GetSelectedPlace(), 1);
	Screen->SelectPlace(5);
	TestEqual(TEXT("A free place changes nothing"), Screen->GetSelectedPlace(), 1);
	TestEqual(TEXT("3 golden places"), Screen->GoldenPlaces, 3);
	return true;
}

/** W2-UI-09 (designer, 2026-11-17, "Les Sceaux"): a seal swept over the cards puts each soldier in its group; a soldier
 *  can be in several groups; a sweep that starts on a soldier already in the group takes them out; the clear seal takes
 *  a soldier out of every group; hovered card + key toggles. Ctrl+1/2/3 select a group (again: unselect). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTArmySealsTest, "DarkTouch.HUD.ArmyScreenSealsSetGroups", ArmyTestFlags)
bool FDTArmySealsTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, ArmyPlayerClassPath);
	FArmyTestWorld TW;
	if (!TestNotNull(TEXT("Player class"), PlayerClass) || !TestTrue(TEXT("Floor"), TW.AddFloor()))
	{
		return false;
	}
	ADTPlayerCharacter* Player = TW.Spawn<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 100.f));
	if (!TestNotNull(TEXT("Player"), Player))
	{
		return false;
	}
	TW.Tick(0.5f);
	ADTEnemyCharacter* A = Player->DebugSummonSoldier(EDTRank::Shadow);
	ADTEnemyCharacter* B = Player->DebugSummonSoldier(EDTRank::Shadow);
	ADTEnemyCharacter* C = Player->DebugSummonSoldier(EDTRank::Asset);
	TW.Tick(0.5f);
	UDTArmyScreenWidget* Screen = CreateWidget<UDTArmyScreenWidget>(TW.World, UDTArmyScreenWidget::StaticClass());
	UArmyComponent* Army = Player->GetArmy();
	if (!TestNotNull(TEXT("Screen"), Screen) || !TestNotNull(TEXT("Army"), Army) || !A || !B || !C)
	{
		return false;
	}
	Screen->SetCommander(Player);
	TestEqual(TEXT("3 command groups"), Army->NumGroups, 3);

	// Seal I over A and B.
	Screen->BeginSealSweep(0);
	Screen->StampPlace(0);
	Screen->StampPlace(1);
	Screen->StampPlace(0); // passing over A again does nothing
	Screen->EndSealSweep();
	TestTrue(TEXT("A and B in group I"), Army->IsInGroup(A, 0) && Army->IsInGroup(B, 0));
	TestFalse(TEXT("C not stamped"), Army->IsInGroup(C, 0));
	TestTrue(TEXT("The card shows it"), Screen->GetRows()[0].Groups == TArray<int32>({ 0 }));

	// Seal III over A: A is in two groups.
	Screen->BeginSealSweep(2);
	Screen->StampPlace(0);
	Screen->EndSealSweep();
	TestTrue(TEXT("A in groups I and III"), Army->GetGroupsOf(A) == TArray<int32>({ 0, 2 }));

	// Seal I starting on B (already in I): the sweep takes out, C stays out.
	Screen->BeginSealSweep(0);
	Screen->StampPlace(1);
	Screen->StampPlace(2);
	Screen->EndSealSweep();
	TestFalse(TEXT("B taken out of I"), Army->IsInGroup(B, 0));
	TestFalse(TEXT("C still out of I"), Army->IsInGroup(C, 0));

	// Clear seal (after the 3 group seals) on A.
	Screen->BeginSealSweep(3);
	Screen->StampPlace(0);
	Screen->EndSealSweep();
	TestTrue(TEXT("A in no group"), Army->GetGroupsOf(A).IsEmpty());

	// Hovered card + 2 / 0.
	Screen->ToggleGroupAt(2, 1);
	TestTrue(TEXT("Key 2 puts C in group II"), Army->IsInGroup(C, 1));
	Screen->ToggleGroupAt(2, INDEX_NONE);
	TestTrue(TEXT("Key 0 takes C out of every group"), Army->GetGroupsOf(C).IsEmpty());

	// Ctrl+1 selects group I, again unselects.
	Screen->ToggleGroupAt(0, 0);
	TestEqual(TEXT("Ctrl+1: group I selected"), Player->SelectCommandGroup(0), 0);
	TestEqual(TEXT("Ctrl+1 again: unselected"), Player->SelectCommandGroup(0), static_cast<int32>(INDEX_NONE));

	// The keys: Ctrl + 1, 2, 3 (number row by position).
	const UDTInputConfig* Input = Player->PlayerConfig ? Player->PlayerConfig->Input.Get() : nullptr;
	if (TestNotNull(TEXT("Input config"), Input))
	{
		TestNotNull(TEXT("Ctrl chord action"), Input->CtrlModifierAction.Get());
		TestEqual(TEXT("3 group actions"), Input->SelectGroupActions.Num(), 3);
		const FKey Keys[3] = { EKeys::One, EKeys::Two, EKeys::Three };
		for (int32 Group = 0; Group < Input->SelectGroupActions.Num() && Group < 3; ++Group)
		{
			const UInputAction* Action = Input->SelectGroupActions[Group];
			const bool bFound = Action && Input->Bindings.ContainsByPredicate([&](const FDTKeyBinding& Binding)
			{
				return Binding.Action == Action && Binding.Key == Keys[Group] && Binding.bWithCtrl && !Binding.bWithShift;
			});
			TestTrue(FString::Printf(TEXT("Group %d on Ctrl+%d"), Group + 1, Group + 1), bFound);
		}
	}
	return true;
}

/** W2-UI-06 (proposal C): the army panel on Tab lists every place: each soldier with its name, rank, 3 grades and HP,
 *  a fallen one marked fallen, then the free places up to the army's size. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTArmyPanelTest, "DarkTouch.HUD.ArmyPanelListsTheArmy", ArmyTestFlags)
bool FDTArmyPanelTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, ArmyPlayerClassPath);
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, ArmyGuardClassPath);
	FArmyTestWorld TW;
	if (!TestNotNull(TEXT("Player class"), PlayerClass) || !TestNotNull(TEXT("Guard class"), GuardClass) || !TestTrue(TEXT("Floor"), TW.AddFloor()))
	{
		return false;
	}
	ADTPlayerCharacter* Player = TW.Spawn<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 100.f));
	ADTEnemyCharacter* First = SpawnArmyCorpse(TW, GuardClass, FVector(300.f, 0.f, 100.f), EDTRank::Asset);
	ADTEnemyCharacter* Second = SpawnArmyCorpse(TW, GuardClass, FVector(300.f, 300.f, 100.f), EDTRank::Shadow);
	if (!TestNotNull(TEXT("Player"), Player) || !TestNotNull(TEXT("First"), First) || !TestNotNull(TEXT("Second"), Second))
	{
		return false;
	}
	TW.Tick(4.5f);
	for (ADTEnemyCharacter* Soldier : { First, Second })
	{
		Player->GetArmy()->AddMember(Soldier);
		Soldier->BeginRaise(Player, 0.f, 0.f);
	}
	TW.Tick(0.5f);
	UGameplayStatics::ApplyDamage(Second, 100000.f, nullptr, nullptr, UDamageType::StaticClass());
	TW.Tick(0.2f);

	const TArray<FDTArmyPanelRow> Rows = UDTArmyPanelWidget::BuildRows(Player);
	TestEqual(TEXT("One row per army place"), Rows.Num(), Player->GetArmy()->MaxMembers);
	if (!TestTrue(TEXT("Two soldiers listed first"), Rows.Num() >= 3 && Rows[0].Soldier.Get() == First && Rows[1].Soldier.Get() == Second))
	{
		return false;
	}
	TestTrue(TEXT("Its name"), Rows[0].Name.EqualTo(First->UnitName) && !Rows[0].Name.IsEmpty());
	TestTrue(TEXT("Its rank"), Rows[0].Rank.ToString() == TEXT("Asset"));
	TestEqual(TEXT("Its 3 grades"), Rows[0].Grades.Num(), 3);
	TestTrue(TEXT("Its HP"), Rows[0].MaxHealth > 0 && Rows[0].Health == Rows[0].MaxHealth);
	TestTrue(TEXT("Its numbers"), Rows[0].Damage > 0 && Rows[0].Speed > 0);
	TestTrue(TEXT("Standing"), !Rows[0].bFallen);
	TestTrue(TEXT("The fallen one is still listed, fallen"), Rows[1].bFallen);
	TestFalse(TEXT("Then a free place"), Rows[2].Soldier.IsValid());

	// The fallen one shows its revive price: what Raise asks on it (60 % of its raise cost); a standing one shows none.
	const UDTSpellEffect_Raise* Raise = Player->FindRaiseEffect();
	if (TestNotNull(TEXT("Raise is on the action bar"), Raise))
	{
		TestEqual(TEXT("Fallen: the revive price Raise asks"), Rows[1].ReviveCost, Raise->GetRaiseCost(Player, Second));
		const UStatGradesComponent* Grades = Second->GetGrades();
		const int32 Steps = Grades ? Grades->CountGrade(EStatGrade::S) - Grades->CountGrade(EStatGrade::B) : 0;
		const int32 FullPrice = FMath::Max(0, Raise->Cost.Get(EDTRank::Shadow) + Raise->GradeCostStep * Steps);
		TestEqual(TEXT("Revive = 60 % of its raise price, rounded down"), Rows[1].ReviveCost, FullPrice * CanonRevivePercent / 100);
		TestEqual(TEXT("Standing: no revive price"), Rows[0].ReviveCost, -1);
	}

	// A soldier summoned from the debug page was never aimed as a corpse: its grades show all the same.
	ADTEnemyCharacter* Summoned = Player->DebugSummonSoldier(EDTRank::Ace);
	TW.Tick(0.5f);
	const TArray<FDTArmyPanelRow> After = UDTArmyPanelWidget::BuildRows(Player);
	const FDTArmyPanelRow* SummonedRow = After.FindByPredicate([Summoned](const FDTArmyPanelRow& Row) { return Summoned && Row.Soldier.Get() == Summoned; });
	TestTrue(TEXT("A debug soldier has its 3 grades"), SummonedRow && SummonedRow->Grades.Num() == 3);

	// Shown: refreshing with nothing changed keeps the same lines (only the HP moves: no flicker).
	UDTArmyPanelWidget* Panel = CreateWidget<UDTArmyPanelWidget>(TW.World, UDTArmyPanelWidget::StaticClass());
	if (TestNotNull(TEXT("Panel"), Panel))
	{
		Panel->SetCommander(Player);
		const TArray<TObjectPtr<UPanelSlot>> Before = Panel->GetRowsBoxSlotsForTest();
		Panel->Refresh();
		TestTrue(TEXT("Nothing changed: the lines are not rebuilt"), Before.Num() > 0 && Before == Panel->GetRowsBoxSlotsForTest());
		Panel->SelectPlace(0);
		TestTrue(TEXT("A click rebuilds them"), Before != Panel->GetRowsBoxSlotsForTest());
	}
	return true;
}

/** W2-UI-11 (first version, provisional rules): the orders a group's soldiers follow.
 *  Attack = the ordered enemy even when another is nearer, then back to normal once it falls; Protect = the enemy going
 *  for the player before a nearer one; Move = walks to the place ignoring enemies on the way, then holds it. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTSoldierOrdersTest, "DarkTouch.Army.SoldiersFollowGroupOrders", ArmyTestFlags)
bool FDTSoldierOrdersTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, ArmyPlayerClassPath);
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, ArmyGuardClassPath);
	FArmyTestWorld TW;
	if (!TestNotNull(TEXT("Player class"), PlayerClass) || !TestNotNull(TEXT("Guard class"), GuardClass) || !TestTrue(TEXT("Floor"), TW.AddFloor()))
	{
		return false;
	}
	ADTPlayerCharacter* Player = TW.Spawn<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 100.f));
	if (!TestNotNull(TEXT("Player"), Player))
	{
		return false;
	}
	TW.Tick(0.5f);
	ADTEnemyCharacter* Soldier = Player->DebugSummonSoldier(EDTRank::Shadow);
	UArmyComponent* Army = Player->GetArmy();
	if (!TestNotNull(TEXT("Soldier"), Soldier) || !TestNotNull(TEXT("Army"), Army))
	{
		return false;
	}
	TW.Tick(0.5f);
	Soldier->SetActorLocation(FVector(0.f, 600.f, 100.f));
	Army->SetInGroup(Soldier, 0, true);
	ADTEnemyAIController* SoldierAI = Cast<ADTEnemyAIController>(Soldier->GetController());
	if (!TestNotNull(TEXT("Soldier AI"), SoldierAI))
	{
		return false;
	}

	// Protect: Near (4 m from the soldier) goes for the soldier; Threat goes for the player. Protect picks Threat.
	ADTEnemyCharacter* Threat = TW.Spawn<ADTEnemyCharacter>(GuardClass, FVector(300.f, -100.f, 100.f));
	ADTEnemyCharacter* Near = TW.Spawn<ADTEnemyCharacter>(GuardClass, FVector(0.f, 1000.f, 100.f));
	if (!TestNotNull(TEXT("Threat"), Threat) || !TestNotNull(TEXT("Near"), Near))
	{
		return false;
	}
	TW.Tick(0.6f);
	const ADTEnemyAIController* ThreatAI = Cast<ADTEnemyAIController>(Threat->GetController());
	TestTrue(TEXT("Threat goes for the player"), ThreatAI && ThreatAI->GetTarget() == Player);
	TestTrue(TEXT("No order: the soldier takes the nearest (Near)"), SoldierAI->GetTarget() == Near);
	Army->IssueGroupOrder(0, EArmyOrder::Protect, nullptr, FVector::ZeroVector);
	TW.Tick(0.6f);
	TestTrue(FString::Printf(TEXT("Protect: it goes for the enemy attacking the player (target %s, Threat targets %s)"), *GetNameSafe(SoldierAI->GetTarget()), *GetNameSafe(ThreatAI ? ThreatAI->GetTarget() : nullptr)), SoldierAI->GetTarget() == Threat);

	// Attack: a far enemy (25 m away, beyond its 20 m sight) is the target, the nearer ones are ignored.
	ADTEnemyCharacter* Far = TW.Spawn<ADTEnemyCharacter>(GuardClass, FVector(-2500.f, 600.f, 100.f));
	if (!TestNotNull(TEXT("Far"), Far))
	{
		return false;
	}
	Army->IssueGroupOrder(0, EArmyOrder::Attack, Far, FVector::ZeroVector);
	TW.Tick(0.2f);
	TestTrue(TEXT("Attack: the ordered enemy"), SoldierAI->GetTarget() == Far);
	TestFalse(TEXT("Attack: no leash back to the player"), SoldierAI->IsReturningToCommander());
	UGameplayStatics::ApplyDamage(Far, 100000.f, nullptr, nullptr, UDamageType::StaticClass());
	TW.Tick(0.2f);
	TestTrue(TEXT("The ordered enemy fell: the order is done"), Army->GetOrderOf(Soldier).Order == EArmyOrder::None);
	TestTrue(TEXT("Back to normal: another enemy"), SoldierAI->GetTarget() != Far);

	// Move: walks to the place 15 m away (ignoring the fight), then holds it.
	UGameplayStatics::ApplyDamage(Threat, 100000.f, nullptr, nullptr, UDamageType::StaticClass());
	UGameplayStatics::ApplyDamage(Near, 100000.f, nullptr, nullptr, UDamageType::StaticClass());
	const FVector Place(1500.f, 600.f, 0.f);
	Army->IssueGroupOrder(0, EArmyOrder::Move, nullptr, Place);
	TW.Tick(0.2f);
	TestTrue(TEXT("Move: on its way"), SoldierAI->IsReturningToCommander() && SoldierAI->GetState() == EDTEnemyState::Follow);
	TW.Tick(6.f);
	const float Arrive = Soldier->Definition ? Soldier->Definition->SoldierHoldArriveRadius : 120.f;
	const float FromPlace = FVector::Dist2D(Soldier->GetActorLocation(), Place);
	TestTrue(FString::Printf(TEXT("Move: it reached the place (%.0f cm away)"), FromPlace), FromPlace <= Arrive + 30.f);
	TestTrue(TEXT("Move: it holds the place"), SoldierAI->GetState() == EDTEnemyState::Idle);
	TestTrue(TEXT("Move lasts until the next order"), Army->GetOrderOf(Soldier).Order == EArmyOrder::Move);
	return true;
}

/** W2-UI-11 "La Bascule": selecting a group flips the whole action bar to the order bar (the 3 orders on A, E, R, the
 *  other buttons empty, the group's banner); an order goes to the group and the spells come back. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTOrderBarTest, "DarkTouch.HUD.OrderBarFlipsTheActionBar", ArmyTestFlags)
bool FDTOrderBarTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, ArmyPlayerClassPath);
	UClass* HUDClass = LoadClass<UDarkTouchHUDWidget>(nullptr, TEXT("/Game/DarkTouch/UI/Widgets/WBP_HUD.WBP_HUD_C"));
	FArmyTestWorld TW;
	if (!TestNotNull(TEXT("Player class"), PlayerClass) || !TestNotNull(TEXT("WBP_HUD"), HUDClass) || !TestTrue(TEXT("Floor"), TW.AddFloor()))
	{
		return false;
	}
	ADTPlayerCharacter* Player = TW.Spawn<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 100.f));
	if (!TestNotNull(TEXT("Player"), Player))
	{
		return false;
	}
	TW.Tick(0.5f);
	ADTEnemyCharacter* Soldier = Player->DebugSummonSoldier(EDTRank::Shadow);
	UArmyComponent* Army = Player->GetArmy();
	UDarkTouchHUDWidget* HUD = NewObject<UDarkTouchHUDWidget>(GetTransientPackage(), HUDClass);
	if (!TestNotNull(TEXT("Soldier"), Soldier) || !TestNotNull(TEXT("Army"), Army) || !TestNotNull(TEXT("HUD"), HUD))
	{
		return false;
	}
	HUD->Initialize();
	HUD->BindToPawn(Player);
	Army->SetInGroup(Soldier, 0, true);

	// The three orders, on A, E, R (slots 0, 1, 2), each with its icon.
	TestEqual(TEXT("3 orders on the order bar"), Player->OrderSlots.Num(), 3);
	const EArmyOrder Expected[3] = { EArmyOrder::Attack, EArmyOrder::Protect, EArmyOrder::Move };
	for (int32 Index = 0; Index < 3; ++Index)
	{
		FDTOrderSlot OrderSlot;
		TestTrue(FString::Printf(TEXT("Slot %d holds an order"), Index), Player->GetOrderInSlot(Index, OrderSlot));
		TestTrue(FString::Printf(TEXT("Slot %d: the right order"), Index), OrderSlot.Order == Expected[Index]);
		TestTrue(FString::Printf(TEXT("Slot %d: shown with an icon"), Index), OrderSlot.Display && !OrderSlot.Display->Icon.IsNull());
	}
	FDTOrderSlot NoOrder;
	TestFalse(TEXT("Slot F (3) holds no order"), Player->GetOrderInSlot(3, NoOrder));

	// The buttons, left to right, show the action bar slots of ActionBarSlotIndices.
	const int32 ButtonA = HUD->ActionBarSlotIndices.IndexOfByKey(0);
	const int32 ButtonOne = HUD->ActionBarSlotIndices.IndexOfByKey(4);
	USpellDefinition* SpellOnA = HUD->GetSpellOnButton(ButtonA);
	TestNotNull(TEXT("A shows a spell"), SpellOnA);
	TestEqual(TEXT("Spells shown: no group"), HUD->GetShownOrderGroup(), static_cast<int32>(INDEX_NONE));

	// Ctrl+1: the bar flips.
	Player->SelectCommandGroup(0);
	TestEqual(TEXT("Ctrl+1: the order bar of group I"), HUD->GetShownOrderGroup(), 0);
	FDTOrderSlot AttackSlot;
	Player->GetOrderInSlot(0, AttackSlot);
	TestTrue(TEXT("A shows Attack"), HUD->GetSpellOnButton(ButtonA) == AttackSlot.Display);
	TestNull(TEXT("Key 1 is empty"), HUD->GetSpellOnButton(ButtonOne));
	const FString Banner = HUD->GetOrderBannerText().ToString();
	TestTrue(FString::Printf(TEXT("The banner names group I and its soldier (%s)"), *Banner), Banner.Contains(TEXT("Groupe I ")) && Banner.Contains(TEXT("1 soldat")));

	// Attack with no enemy under the crosshair: refused, the order bar stays.
	TestFalse(TEXT("Attack with nothing aimed is refused"), Player->GiveOrder(EArmyOrder::Attack));
	TestEqual(TEXT("Refused: the order bar stays"), HUD->GetShownOrderGroup(), 0);

	// Protect: given, and the spells come back at once.
	TestTrue(TEXT("Protect is given"), Player->GiveOrder(EArmyOrder::Protect));
	TestTrue(TEXT("The soldier protects"), Army->GetOrderOf(Soldier).Order == EArmyOrder::Protect);
	TestEqual(TEXT("After an order: the spells"), HUD->GetShownOrderGroup(), static_cast<int32>(INDEX_NONE));
	TestTrue(TEXT("A shows its spell again"), HUD->GetSpellOnButton(ButtonA) == SpellOnA);
	TestTrue(TEXT("No banner"), HUD->GetOrderBannerText().IsEmpty());

	// Move: the place under the crosshair, at most OrderMoveRange away.
	Player->SelectCommandGroup(0);
	TestTrue(TEXT("Move is given"), Player->GiveOrder(EArmyOrder::Move));
	const FArmyMemberOrder MoveOrder = Army->GetOrderOf(Soldier);
	TestTrue(TEXT("The soldier moves"), MoveOrder.Order == EArmyOrder::Move);
	TestTrue(TEXT("Within OrderMoveRange"), FVector::Dist2D(MoveOrder.Location, Player->GetActorLocation()) <= Player->OrderMoveRange + 1.f);

	// The group key again: back to the spells without an order.
	Player->SelectCommandGroup(0);
	Player->SelectCommandGroup(0);
	TestEqual(TEXT("Ctrl+1 twice: the spells"), HUD->GetShownOrderGroup(), static_cast<int32>(INDEX_NONE));
	TestTrue(TEXT("No order given: Move still stands"), Army->GetOrderOf(Soldier).Order == EArmyOrder::Move);

	// No soldier in group III: refused.
	Player->SelectCommandGroup(2);
	TestFalse(TEXT("An empty group gets no order"), Player->GiveOrder(EArmyOrder::Protect));
	Player->SelectCommandGroup(2);
	HUD->BindToPawn(nullptr);
	return true;
}

// Order markers (designer, 2026-11-19, W2-UI-12): an aim ring while a group is selected, one marker per group's order
// that lasts while the order holds, a Protect pulse that goes by itself, a ring under the aimed corpse.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTOrderMarkersTest, "DarkTouch.Army.OrderMarkersFollowTheOrders", ArmyTestFlags)
bool FDTOrderMarkersTest::RunTest(const FString& Parameters)
{
	UClass* PlayerClass = LoadClass<ADTPlayerCharacter>(nullptr, ArmyPlayerClassPath);
	UClass* GuardClass = LoadClass<ADTEnemyCharacter>(nullptr, ArmyGuardClassPath);
	FArmyTestWorld TW;
	if (!TestNotNull(TEXT("Player class"), PlayerClass) || !TestNotNull(TEXT("Guard class"), GuardClass) || !TestTrue(TEXT("Floor"), TW.AddFloor()))
	{
		return false;
	}
	ADTPlayerCharacter* Player = TW.Spawn<ADTPlayerCharacter>(PlayerClass, FVector(0.f, 0.f, 100.f));
	UDTOrderMarkerComponent* Markers = Player ? Player->GetOrderMarkers() : nullptr;
	UArmyComponent* Army = Player ? Player->GetArmy() : nullptr;
	if (!TestNotNull(TEXT("Player"), Player) || !TestNotNull(TEXT("Order markers"), Markers) || !Army)
	{
		return false;
	}
	// A style with no asset: the markers run their rules and show nothing.
	UDTOrderMarkerStyle* Style = NewObject<UDTOrderMarkerStyle>(GetTransientPackage());
	Markers->Style = Style;
	TW.Tick(0.5f);
	ADTEnemyCharacter* Soldier = Player->DebugSummonSoldier(EDTRank::Shadow);
	if (!TestNotNull(TEXT("A soldier"), Soldier))
	{
		return false;
	}
	Army->SetInGroup(Soldier, 0, true);

	// The aim ring shows only while a group is selected.
	TW.Tick(0.1f);
	TestNull(TEXT("No group selected: no aim ring"), Markers->GetAimMarker());
	Player->SelectCommandGroup(0);
	TW.Tick(0.1f);
	TestNotNull(TEXT("Group selected: the aim ring"), Markers->GetAimMarker());

	// Move: the group's marker, the banner plants itself, it stays while the group holds the place.
	TestTrue(TEXT("Move given"), Player->GiveOrder(EArmyOrder::Move));
	TW.Tick(0.1f);
	TestNull(TEXT("Order given: the aim ring goes"), Markers->GetAimMarker());
	ADTOrderMarker* Move = Markers->GetGroupMarker(0);
	if (!TestNotNull(TEXT("A Move marker"), Move))
	{
		return false;
	}
	TestTrue(TEXT("It is a Move marker"), Move->GetKind() == EDTOrderMarkerKind::Move);
	TW.Tick(Style->SnapTime + Style->PlantTime + 0.1f);
	TestTrue(TEXT("The banner is planted"), Move->HasPlanted());
	TW.Tick(1.f);
	TestTrue(TEXT("It holds while the group does"), Markers->GetGroupMarker(0) == Move);

	// Attack replaces it; the marker goes when the enemy falls.
	ADTEnemyCharacter* Enemy = TW.Spawn<ADTEnemyCharacter>(GuardClass, FVector(600.f, 400.f, 100.f));
	TW.Tick(0.2f);
	Army->IssueGroupOrder(0, EArmyOrder::Attack, Enemy, Enemy->GetActorLocation());
	Markers->ShowOrder(0, EArmyOrder::Attack, Enemy, Enemy->GetActorLocation());
	ADTOrderMarker* Attack = Markers->GetGroupMarker(0);
	TestTrue(TEXT("An Attack marker replaces it"), Attack && Attack != Move && Attack->GetKind() == EDTOrderMarkerKind::Attack);
	TestTrue(TEXT("The Move marker fades"), !IsValid(Move) || Move->IsFadingOut());
	TestTrue(TEXT("Under the enemy"), Attack && Attack->GetTarget() == Enemy);
	UGameplayStatics::ApplyDamage(Enemy, 100000.f, nullptr, nullptr, UDamageType::StaticClass());
	TW.Tick(0.5f);
	TestNull(TEXT("The enemy fell: the marker goes"), Markers->GetGroupMarker(0));

	// Protect: a pulse that goes by itself.
	Markers->ShowOrder(0, EArmyOrder::Protect, Player, Player->GetActorLocation());
	TestNull(TEXT("Protect leaves no lasting marker"), Markers->GetGroupMarker(0));
	auto CountKind = [&TW](EDTOrderMarkerKind Kind)
	{
		int32 Count = 0;
		for (TActorIterator<ADTOrderMarker> It(TW.World); It; ++It)
		{
			Count += It->GetKind() == Kind && !It->IsFadingOut() ? 1 : 0;
		}
		return Count;
	};
	TestEqual(TEXT("The pulse"), CountKind(EDTOrderMarkerKind::Protect), 1);
	TW.Tick(Style->ProtectPulseTime + 0.2f);
	TestEqual(TEXT("The pulse is over"), CountKind(EDTOrderMarkerKind::Protect), 0);

	// The aimed corpse: a ring under it, gone when it is no longer aimed.
	Markers->SetAimedCorpse(Enemy);
	ADTOrderMarker* CorpseRing = Markers->GetCorpseMarker();
	TestTrue(TEXT("A ring under the aimed corpse"), CorpseRing && CorpseRing->GetTarget() == Enemy && CorpseRing->GetKind() == EDTOrderMarkerKind::Corpse);
	Markers->SetAimedCorpse(nullptr);
	TestNull(TEXT("Not aimed: no ring"), Markers->GetCorpseMarker());
	TestTrue(TEXT("The old ring fades"), !IsValid(CorpseRing) || CorpseRing->IsFadingOut());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
