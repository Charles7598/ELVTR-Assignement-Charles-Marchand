#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HealthComponent.h"
#include "HealthConfig.h"
#include "UObject/Package.h"

namespace HealthTestUtils
{
	constexpr EAutomationTestFlags HealthTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	inline UHealthComponent* MakeHealth(int32 MaxHealth)
	{
		UHealthConfig* Config = NewObject<UHealthConfig>(GetTransientPackage());
		Config->MaxHealth = MaxHealth;
		UHealthComponent* Comp = NewObject<UHealthComponent>(GetTransientPackage());
		Comp->Config = Config;
		Comp->ResetToMax();
		return Comp;
	}
}

using namespace HealthTestUtils;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHealthRoundDownTest, "GameSystems.Health.DamageIsRoundedDown", HealthTestFlags)
bool FHealthRoundDownTest::RunTest(const FString& Parameters)
{
	UHealthComponent* Health = MakeHealth(100);
	TestEqual(TEXT("12.9 damage applies 12"), Health->ApplyDamage(12.9f, nullptr), 12);
	TestEqual(TEXT("Health 88"), Health->GetHealth(), 88);
	TestEqual(TEXT("0.99 damage applies 0"), Health->ApplyDamage(0.99f, nullptr), 0);
	TestEqual(TEXT("Health still 88"), Health->GetHealth(), 88);
	TestEqual(TEXT("RoundDamage(59.999) = 59"), UHealthComponent::RoundDamage(59.999f), 59);
	TestEqual(TEXT("Heal 5.7 heals 5"), Health->Heal(5.7f, nullptr), 5);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHealthDeathTest, "GameSystems.Health.DiesAtZeroAndRevivesFull", HealthTestFlags)
bool FHealthDeathTest::RunTest(const FString& Parameters)
{
	UHealthComponent* Health = MakeHealth(100);
	Health->ApplyDamage(99.f, nullptr);
	TestFalse(TEXT("Alive at 1"), Health->IsDead());
	TestEqual(TEXT("Overkill is capped at remaining health"), Health->ApplyDamage(50.f, nullptr), 1);
	TestTrue(TEXT("Dead at 0"), Health->IsDead());
	TestEqual(TEXT("No damage once dead"), Health->ApplyDamage(10.f, nullptr), 0);
	Health->Revive();
	TestFalse(TEXT("Revived"), Health->IsDead());
	TestEqual(TEXT("Full health after revive"), Health->GetHealth(), 100);
	return true;
}

/** Rule: max health = config x multiplier (rounded down); health keeps its fraction of the max. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHealthMultiplierTest, "GameSystems.Health.MaxHealthMultiplierKeepsTheFraction", HealthTestFlags)
bool FHealthMultiplierTest::RunTest(const FString& Parameters)
{
	UHealthComponent* Health = MakeHealth(500);
	Health->ApplyDamage(250.f, nullptr);
	Health->SetMaxHealthMultiplier(1.875f); // An S grade (1.25) on an Asset (1.5).
	TestEqual(TEXT("Max 500 x 1.875 = 937"), Health->GetMaxHealth(), 937);
	TestEqual(TEXT("Still half health"), Health->GetHealth(), 468);
	Health->ResetToMax();
	TestEqual(TEXT("Full = the new max"), Health->GetHealth(), 937);
	Health->SetMaxHealthMultiplier(1.f);
	TestEqual(TEXT("Back to the config"), Health->GetMaxHealth(), 500);
	return true;
}

/** Rule: damage taken modifiers multiply the hit (by source, optionally only from some instigators). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHealthDamageModifierTest, "GameSystems.Health.DamageTakenModifiersMultiplyTheHit", HealthTestFlags)
bool FHealthDamageModifierTest::RunTest(const FString& Parameters)
{
	UHealthComponent* Health = MakeHealth(1000);
	Health->SetDamageTakenModifier(TEXT("Mark"), 1.5f, 0.f);
	TestEqual(TEXT("+50%: 100 -> 150"), Health->ApplyDamage(100.f, nullptr), 150);
	Health->SetDamageTakenModifier(TEXT("Mark"), 1.2f, 0.f);
	TestEqual(TEXT("Same source replaces: +20%"), Health->ApplyDamage(100.f, nullptr), 120);
	Health->SetDamageTakenModifier(TEXT("Ward"), 0.5f, 0.f);
	TestEqual(TEXT("Two sources multiply: x1.2 x0.5"), Health->ApplyDamage(100.f, nullptr), 60);
	Health->RemoveDamageTakenModifier(TEXT("Ward"));
	Health->RemoveDamageTakenModifier(TEXT("Mark"));
	Health->SetDamageTakenModifier(TEXT("OnlyFromMarker"), 2.f, 0.f, [](const AActor*) { return false; });
	TestEqual(TEXT("A filter that refuses: no change"), Health->ApplyDamage(100.f, nullptr), 100);
	return true;
}

/** Rule: shields take the damage before health, until used up. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHealthShieldTest, "GameSystems.Health.ShieldsAbsorbBeforeHealth", HealthTestFlags)
bool FHealthShieldTest::RunTest(const FString& Parameters)
{
	UHealthComponent* Health = MakeHealth(100);
	Health->SetShield(TEXT("Ward"), 30, 0.f);
	TestEqual(TEXT("Shield 30"), Health->GetShield(), 30);
	TestEqual(TEXT("20 damage: all absorbed"), Health->ApplyDamage(20.f, nullptr), 0);
	TestEqual(TEXT("Health untouched"), Health->GetHealth(), 100);
	TestEqual(TEXT("25 damage: 10 absorbed, 15 taken"), Health->ApplyDamage(25.f, nullptr), 15);
	TestEqual(TEXT("Shield used up"), Health->GetShield(), 0);
	Health->SetShield(TEXT("Ward"), 10, 0.f);
	Health->SetShield(TEXT("Ward"), 5, 0.f);
	TestEqual(TEXT("Same source replaces"), Health->GetShield(), 5);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
