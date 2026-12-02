#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ActionBarLayout.h"
#include "CastingComponent.h"
#include "DTEnemyCharacter.h"
#include "DTPlayerCharacter.h"
#include "DTPlayerConfig.h"
#include "DTPowerOfBelowComponent.h"
#include "DTProgressSubsystem.h"
#include "DTRotCurseComponent.h"
#include "DTSpellEffect_Cone.h"
#include "DTSpellEffect_PowerOfBelow.h"
#include "DTSpellEffect_Rot.h"
#include "DTSpellZone.h"
#include "DTStatusComponent.h"
#include "DTVariantLooks.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HealthComponent.h"
#include "SpellDefinition.h"

namespace DTVariantTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
	const TCHAR* VariantPlayerPath = TEXT("/Game/DarkTouch/Blueprints/BP_DTPlayerCharacter.BP_DTPlayerCharacter_C");
	const TCHAR* VariantGuardPath = TEXT("/Game/DarkTouch/Blueprints/BP_DTEnemy_Guard.BP_DTEnemy_Guard_C");

	/** A game world (ticked by hand) whose progress never touches the player's save. */
	struct FVariantWorld
	{
		UGameInstance* GameInstance = nullptr;
		UWorld* World = nullptr;
		UDTProgressSubsystem* Progress = nullptr;

		FVariantWorld()
		{
			if (!GEngine)
			{
				return;
			}
			GameInstance = NewObject<UGameInstance>(GEngine);
			GameInstance->AddToRoot();
			GameInstance->InitializeStandalone();
			World = GameInstance->GetWorld();
			Progress = GameInstance->GetSubsystem<UDTProgressSubsystem>();
			if (Progress)
			{
				Progress->SetSaveToDisk(false);
				Progress->ResetProgress();
			}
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

		template <typename TActor>
		TActor* Spawn(const TCHAR* ClassPath, const FVector& Location)
		{
			UClass* Class = LoadClass<TActor>(nullptr, ClassPath);
			if (!World || !Class)
			{
				return nullptr;
			}
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			return World->SpawnActor<TActor>(Class, Location, FRotator::ZeroRotator, Params);
		}

		~FVariantWorld()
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

	/** The bar's spell whose effect is of class TEffect. */
	template <typename TEffect>
	USpellDefinition* FindSpell(const ADTPlayerCharacter* Player)
	{
		const UActionBarLayout* Layout = Player && Player->PlayerConfig ? Player->PlayerConfig->ActionBar.Get() : nullptr;
		if (Layout)
		{
			for (USpellDefinition* Spell : Layout->Slots)
			{
				if (Spell && Cast<TEffect>(Spell->Effect))
				{
					return Spell;
				}
			}
		}
		return nullptr;
	}
}

using namespace DTVariantTests;

/** The variants saved on the Builds screen are the run's; their lasting rules follow (Heavy Splinters: 1 charge;
 *  Long Power: 150 s cooldown, 20 s). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTVariantLoadTest, "DarkTouch.Variants.PlayerLoadsTheSavedVariants", Flags)
bool FDTVariantLoadTest::RunTest(const FString& Parameters)
{
	FVariantWorld Test;
	if (!TestNotNull(TEXT("Progress"), Test.Progress))
	{
		return false;
	}
	Test.Progress->GetVariants().Equipped = { TEXT("Splinters.Heavy"), TEXT("PowerOfBelow.Long") };
	ADTPlayerCharacter* Player = Test.Spawn<ADTPlayerCharacter>(DTVariantTests::VariantPlayerPath, FVector(0.f, 0.f, 100.f));
	USpellDefinition* Splinters = FindSpell<UDTSpellEffect_Cone>(Player);
	USpellDefinition* Power = FindSpell<UDTSpellEffect_PowerOfBelow>(Player);
	if (!TestNotNull(TEXT("Player"), Player) || !TestNotNull(TEXT("Splinters"), Splinters) || !TestNotNull(TEXT("Power of Below"), Power))
	{
		return false;
	}
	TestTrue(TEXT("Heavy Splinters equipped"), Player->HasVariant(TEXT("Splinters.Heavy")));
	TestEqual(TEXT("Heavy Splinters: 1 charge"), Player->GetCasting()->GetMaxCharges(Splinters), 1);
	TestEqual(TEXT("Long Power: 150 s cooldown"), Player->GetCasting()->GetEffectiveCooldown(Power), 150.f, 0.01f);
	TestEqual(TEXT("Long Power: lasts 20 s"), Cast<UDTSpellEffect_PowerOfBelow>(Power->Effect)->GetDurationFor(Player), 20.f, 0.01f);
	Player->SetEquippedVariants({});
	TestEqual(TEXT("Without it: 2 charges again"), Player->GetCasting()->GetMaxCharges(Splinters), 2);
	TestEqual(TEXT("Without it: the spell's own cooldown"), Player->GetCasting()->GetEffectiveCooldown(Power), Power->Cooldown, 0.01f);
	Player->Destroy();
	return true;
}

/** Heavy Splinters: half as wide, damage doubled. Grave Splinters: the enemies in the cone are slowed by 30%. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTVariantSplintersTest, "DarkTouch.Variants.HeavyAndGraveSplinters", Flags)
bool FDTVariantSplintersTest::RunTest(const FString& Parameters)
{
	FVariantWorld Test;
	ADTPlayerCharacter* Player = Test.Spawn<ADTPlayerCharacter>(DTVariantTests::VariantPlayerPath, FVector(0.f, 0.f, 100.f));
	USpellDefinition* Splinters = FindSpell<UDTSpellEffect_Cone>(Player);
	const UDTSpellEffect_Cone* Cone = Splinters ? Cast<UDTSpellEffect_Cone>(Splinters->Effect) : nullptr;
	if (!TestNotNull(TEXT("Splinters"), Cone))
	{
		return false;
	}
	// One guard on the axis, one at the edge of the full cone (outside a cone half as wide).
	const float Half = FMath::DegreesToRadians(Cone->AngleDeg * 0.5f * 0.8f);
	const float Distance = Cone->Length * 0.6f;
	ADTEnemyCharacter* Center = Test.Spawn<ADTEnemyCharacter>(DTVariantTests::VariantGuardPath, FVector(Distance, 0.f, 100.f));
	ADTEnemyCharacter* Edge = Test.Spawn<ADTEnemyCharacter>(DTVariantTests::VariantGuardPath, FVector(Distance * FMath::Cos(Half), Distance * FMath::Sin(Half), 100.f));
	if (!TestNotNull(TEXT("Guards"), Center) || !TestNotNull(TEXT("Edge guard"), Edge))
	{
		return false;
	}
	FSpellExecutionContext Context;
	Context.Caster = Player;
	Context.Spell = Splinters;
	Player->SetEquippedVariants({ Cone->HeavyVariant });
	const int32 Before = Center->GetHealth()->GetHealth();
	const int32 EdgeBefore = Edge->GetHealth()->GetHealth();
	Cone->Execute(Context);
	TestEqual(TEXT("Heavy: the centre takes double damage"), Before - Center->GetHealth()->GetHealth(), UHealthComponent::RoundDamage(Cone->Damage * Cone->HeavyDamageScale));
	TestEqual(TEXT("Heavy: the edge is outside the narrow cone"), Edge->GetHealth()->GetHealth(), EdgeBefore);

	Player->SetEquippedVariants({ Cone->GraveVariant });
	Cone->Execute(Context);
	Test.Tick(0.1f);
	TestEqual(TEXT("Grave: the edge guard in the cone is slowed by 30%"), UDTStatusComponent::GetValueOf(Edge, EDTStatus::MoveSpeed), Cone->GraveSlowScale, 0.001f);
	Test.Tick(Cone->GraveDuration + 1.f);
	TestEqual(TEXT("Grave: free again once the shards are gone"), UDTStatusComponent::GetValueOf(Edge, EDTStatus::MoveSpeed), 1.f, 0.001f);
	return true;
}

/** Weakening Rot: the cursed enemy deals 20% less damage. Contagion: when it dies, the curse jumps to the nearest enemy. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTVariantRotTest, "DarkTouch.Variants.WeakeningRotAndContagion", Flags)
bool FDTVariantRotTest::RunTest(const FString& Parameters)
{
	FVariantWorld Test;
	ADTPlayerCharacter* Player = Test.Spawn<ADTPlayerCharacter>(DTVariantTests::VariantPlayerPath, FVector(0.f, 0.f, 100.f));
	USpellDefinition* RotSpell = FindSpell<UDTSpellEffect_Rot>(Player);
	const UDTSpellEffect_Rot* Rot = RotSpell ? Cast<UDTSpellEffect_Rot>(RotSpell->Effect) : nullptr;
	ADTEnemyCharacter* First = Test.Spawn<ADTEnemyCharacter>(DTVariantTests::VariantGuardPath, FVector(1000.f, 0.f, 100.f));
	ADTEnemyCharacter* Near = Test.Spawn<ADTEnemyCharacter>(DTVariantTests::VariantGuardPath, FVector(1000.f, 300.f, 100.f));
	if (!TestNotNull(TEXT("Rot"), Rot) || !TestNotNull(TEXT("Guards"), First) || !TestNotNull(TEXT("Second guard"), Near))
	{
		return false;
	}
	Player->SetEquippedVariants({ Rot->WeakeningVariant, Rot->ContagionVariant });
	const float Base = First->GetAttackDamage();
	UDTRotCurseComponent::Apply(First, Player, Rot, RotSpell, First->GetActorLocation());
	TestEqual(TEXT("Weakening: the cursed guard hits 20% softer"), First->GetAttackDamage(), Base * Rot->WeakeningDamageScale, 0.01f);
	TestNull(TEXT("The other guard is not cursed yet"), UDTRotCurseComponent::Find(Near));

	First->GetHealth()->ApplyDamage(static_cast<float>(First->GetHealth()->GetHealth()) + 1.f, Player);
	Test.Tick(0.1f);
	TestNotNull(TEXT("Contagion: the curse jumped to the nearest guard"), UDTRotCurseComponent::Find(Near));
	TestEqual(TEXT("It is weakened too"), UDTStatusComponent::GetValueOf(Near, EDTStatus::DamageDealt), Rot->WeakeningDamageScale, 0.001f);
	return true;
}

/** Rage from Below: while Power of Below is on, the spenders deal 30% more; Long Power: 20 s. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTVariantPowerTest, "DarkTouch.Variants.RageFromBelowRaisesTheSpenders", Flags)
bool FDTVariantPowerTest::RunTest(const FString& Parameters)
{
	FVariantWorld Test;
	ADTPlayerCharacter* Player = Test.Spawn<ADTPlayerCharacter>(DTVariantTests::VariantPlayerPath, FVector(0.f, 0.f, 100.f));
	USpellDefinition* Power = FindSpell<UDTSpellEffect_PowerOfBelow>(Player);
	const UDTSpellEffect_PowerOfBelow* Effect = Power ? Cast<UDTSpellEffect_PowerOfBelow>(Power->Effect) : nullptr;
	if (!TestNotNull(TEXT("Power of Below"), Effect))
	{
		return false;
	}
	USpellDefinition* Spender = NewObject<USpellDefinition>();
	Spender->ResourceTag = Effect->SpenderResource;
	Spender->ResourceCost = 3;
	USpellDefinition* Filler = NewObject<USpellDefinition>();
	Player->SetEquippedVariants({ Effect->RageVariant });
	TestEqual(TEXT("Off: no bonus"), UDTPowerOfBelowComponent::GetSpellDamageScale(Player, Spender), 1.f, 0.001f);
	UDTPowerOfBelowComponent* Component = UDTPowerOfBelowComponent::Apply(Player, Effect);
	TestEqual(TEXT("Rage: 8 s"), Component ? Component->GetTimeLeft() : 0.f, Effect->RageDuration, 0.01f);
	TestEqual(TEXT("On: spenders +30%"), UDTPowerOfBelowComponent::GetSpellDamageScale(Player, Spender), Effect->RageSpenderDamageScale, 0.001f);
	TestEqual(TEXT("On: a filler gets nothing"), UDTPowerOfBelowComponent::GetSpellDamageScale(Player, Filler), 1.f, 0.001f);
	return true;
}

/** Statuses: one per source, a kind's values multiply, they expire with their time. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTVariantStatusTest, "DarkTouch.Variants.StatusesMultiplyAndExpire", Flags)
bool FDTVariantStatusTest::RunTest(const FString& Parameters)
{
	FVariantWorld Test;
	ADTEnemyCharacter* Guard = Test.Spawn<ADTEnemyCharacter>(DTVariantTests::VariantGuardPath, FVector(0.f, 0.f, 100.f));
	UDTStatusComponent* Status = UDTStatusComponent::Get(Guard, /*bCreate*/ true);
	if (!TestNotNull(TEXT("Status"), Status))
	{
		return false;
	}
	Status->SetStatus(EDTStatus::MoveSpeed, TEXT("Slow"), 0.7f, 3.f);
	Status->SetStatus(EDTStatus::MoveSpeed, TEXT("Haste"), 1.2f, 1.f);
	TestEqual(TEXT("0.7 x 1.2"), Status->GetValue(EDTStatus::MoveSpeed), 0.84f, 0.001f);
	Status->AdvanceTime(1.5f);
	TestEqual(TEXT("The haste is over"), Status->GetValue(EDTStatus::MoveSpeed), 0.7f, 0.001f);
	Status->SetStatus(EDTStatus::Lifesteal, TEXT("Voracious"), 0.1f, 0.f);
	TestEqual(TEXT("Lifesteal adds"), Status->GetValue(EDTStatus::Lifesteal), 0.1f, 0.001f);
	Status->AdvanceTime(2.f);
	TestEqual(TEXT("The slow is over"), Status->GetValue(EDTStatus::MoveSpeed), 1.f, 0.001f);
	TestEqual(TEXT("Until removed: still there"), Status->GetValue(EDTStatus::Lifesteal), 0.1f, 0.001f);
	return true;
}

/** A spell zone pulses every Interval for its Duration, then ends once. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTVariantZoneTest, "DarkTouch.Variants.SpellZonePulsesThenEnds", Flags)
bool FDTVariantZoneTest::RunTest(const FString& Parameters)
{
	FVariantWorld Test;
	ADTEnemyCharacter* Caster = Test.Spawn<ADTEnemyCharacter>(DTVariantTests::VariantGuardPath, FVector(0.f, 0.f, 100.f));
	int32 Pulses = 0;
	int32 Ends = 0;
	ADTSpellZone* Zone = ADTSpellZone::Start(Caster, FVector::ZeroVector, 1.f, 0.25f, /*bPulseAtStart*/ true,
		[&Pulses](ADTSpellZone&) { ++Pulses; }, [&Ends](ADTSpellZone&) { ++Ends; });
	if (!TestNotNull(TEXT("Zone"), Zone))
	{
		return false;
	}
	TestEqual(TEXT("A pulse at the start"), Pulses, 1);
	Zone->AdvanceTime(0.6f);
	TestEqual(TEXT("Two more after 0.6 s"), Pulses, 3);
	Zone->AdvanceTime(1.f);
	TestEqual(TEXT("Ends after 1 s"), Ends, 1);
	TestEqual(TEXT("Five pulses in all (0, .25, .5, .75, 1), then the end"), Pulses, 5);
	return true;
}

/** Looks: a ring under the character for the effect's time (a shield's goes with the shield); an accent ring in the
 *  variant's colour only when the variant is equipped. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTVariantLooksTest, "DarkTouch.Variants.LooksShowRingsAndAccents", Flags)
bool FDTVariantLooksTest::RunTest(const FString& Parameters)
{
	FVariantWorld Test;
	ADTPlayerCharacter* Player = Test.Spawn<ADTPlayerCharacter>(DTVariantTests::VariantPlayerPath, FVector(0.f, 0.f, 100.f));
	ADTEnemyCharacter* Guard = Test.Spawn<ADTEnemyCharacter>(DTVariantTests::VariantGuardPath, FVector(500.f, 0.f, 100.f));
	if (!TestNotNull(TEXT("Player"), Player) || !TestNotNull(TEXT("Guard"), Guard) || !TestNotNull(TEXT("DA_VariantLooks"), UDTVariantLookStyle::Get(Player)))
	{
		return false;
	}
	UDTVariantLookComponent::ShowRing(Guard, Player, EDTVariantLook::Vulnerable, 1.f);
	const UDTVariantLookComponent* Looks = Guard->FindComponentByClass<UDTVariantLookComponent>();
	TestTrue(TEXT("The mark ring shows"), Looks && Looks->IsShowing(EDTVariantLook::Vulnerable));
	Test.Tick(1.6f);
	TestFalse(TEXT("Gone after its time"), Looks && Looks->IsShowing(EDTVariantLook::Vulnerable));

	Guard->GetHealth()->SetShield(TEXT("Test"), 10, 0.f);
	UDTVariantLookComponent::ShowRing(Guard, Player, EDTVariantLook::Shield, 10.f);
	Test.Tick(0.1f);
	TestTrue(TEXT("The shield ring shows"), Looks && Looks->IsShowing(EDTVariantLook::Shield));
	Guard->GetHealth()->ApplyDamage(20.f, nullptr);
	Test.Tick(0.1f);
	TestFalse(TEXT("It goes with the shield"), Looks && Looks->IsShowing(EDTVariantLook::Shield));

	auto CountDecals = [&Test]()
	{
		int32 Count = 0;
		for (TActorIterator<ADTVariantDecal> It(Test.World); It; ++It)
		{
			++Count;
		}
		return Count;
	};
	const int32 Before = CountDecals();
	UDTVariantLookStyle::Accent(Player, TEXT("Deathbolt.Piercing"), Guard->GetActorLocation());
	TestEqual(TEXT("Not equipped: no accent"), CountDecals(), Before);
	Player->SetEquippedVariants({ TEXT("Deathbolt.Piercing") });
	UDTVariantLookStyle::Accent(Player, TEXT("Deathbolt.Piercing"), Guard->GetActorLocation());
	TestEqual(TEXT("Equipped: an accent ring"), CountDecals(), Before + 1);
	return true;
}

#endif
