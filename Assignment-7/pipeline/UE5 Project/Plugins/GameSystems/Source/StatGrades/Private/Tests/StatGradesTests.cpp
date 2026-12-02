#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "StatGradesComponent.h"

namespace StatGradesTestUtils
{
	constexpr EAutomationTestFlags StatGradesTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
}

using namespace StatGradesTestUtils;

/** Rule: grades are drawn with the odds' weights (S 5, A 60, B 35 over many rolls). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStatGradesOddsTest, "GameSystems.StatGrades.RollsFollowTheOdds", StatGradesTestFlags)
bool FStatGradesOddsTest::RunTest(const FString& Parameters)
{
	FStatGradeOdds Odds;
	Odds.S = 5.f;
	Odds.A = 60.f;
	Odds.B = 35.f;
	FRandomStream Random(1234);
	constexpr int32 Rolls = 20000;
	int32 Counts[3] = { 0, 0, 0 };
	for (int32 Index = 0; Index < Rolls; ++Index)
	{
		++Counts[static_cast<int32>(Odds.Roll(Random))];
	}
	const float PercentS = 100.f * Counts[0] / Rolls;
	const float PercentA = 100.f * Counts[1] / Rolls;
	const float PercentB = 100.f * Counts[2] / Rolls;
	TestTrue(FString::Printf(TEXT("S about 5 %% (%.1f)"), PercentS), FMath::Abs(PercentS - 5.f) < 1.f);
	TestTrue(FString::Printf(TEXT("A about 60 %% (%.1f)"), PercentA), FMath::Abs(PercentA - 60.f) < 1.5f);
	TestTrue(FString::Printf(TEXT("B about 35 %% (%.1f)"), PercentB), FMath::Abs(PercentB - 35.f) < 1.5f);

	FStatGradeOdds NoS;
	NoS.S = 0.f;
	bool bRolledS = false;
	for (int32 Index = 0; Index < 2000; ++Index)
	{
		bRolledS |= NoS.Roll(Random) == EStatGrade::S;
	}
	TestFalse(TEXT("A weight of 0 never rolls"), bRolledS);
	return true;
}

/** Rule: each graded stat gets one grade; S 1.25, A 1, B 0.75; an ungraded stat counts as A. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStatGradesComponentTest, "GameSystems.StatGrades.OneGradePerStat", StatGradesTestFlags)
bool FStatGradesComponentTest::RunTest(const FString& Parameters)
{
	UStatGradesConfig* Config = NewObject<UStatGradesConfig>();
	for (const TCHAR* Id : { TEXT("Vitality"), TEXT("Attack"), TEXT("Speed") })
	{
		FGradedStat Stat;
		Stat.Id = Id;
		Config->Stats.Add(Stat);
	}
	UStatGradesComponent* Grades = NewObject<UStatGradesComponent>();
	Grades->Config = Config;
	Grades->Roll(7);
	TestEqual(TEXT("Three grades"), Grades->CountGrade(EStatGrade::S) + Grades->CountGrade(EStatGrade::A) + Grades->CountGrade(EStatGrade::B), 3);
	Grades->SetGrade(TEXT("Vitality"), EStatGrade::S);
	Grades->SetGrade(TEXT("Attack"), EStatGrade::A);
	Grades->SetGrade(TEXT("Speed"), EStatGrade::B);
	TestEqual(TEXT("S = 1.25"), Grades->GetMultiplier(TEXT("Vitality")), 1.25f);
	TestEqual(TEXT("A = 1"), Grades->GetMultiplier(TEXT("Attack")), 1.f);
	TestEqual(TEXT("B = 0.75"), Grades->GetMultiplier(TEXT("Speed")), 0.75f);
	TestEqual(TEXT("Not graded = A"), Grades->GetMultiplier(TEXT("Luck")), 1.f);
	UStatGradesComponent* Same = NewObject<UStatGradesComponent>();
	Same->Config = Config;
	UStatGradesComponent* Again = NewObject<UStatGradesComponent>();
	Again->Config = Config;
	Same->Roll(42);
	Again->Roll(42);
	TestTrue(TEXT("Same seed, same grades"), Same->GetGrade(TEXT("Vitality")) == Again->GetGrade(TEXT("Vitality"))
		&& Same->GetGrade(TEXT("Attack")) == Again->GetGrade(TEXT("Attack")) && Same->GetGrade(TEXT("Speed")) == Again->GetGrade(TEXT("Speed")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
