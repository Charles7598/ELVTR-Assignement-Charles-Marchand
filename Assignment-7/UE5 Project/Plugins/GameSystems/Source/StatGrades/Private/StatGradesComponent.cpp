#include "StatGradesComponent.h"

EStatGrade FStatGradeOdds::Roll(FRandomStream& Random) const
{
	const float WS = FMath::Max(0.f, S);
	const float WA = FMath::Max(0.f, A);
	const float WB = FMath::Max(0.f, B);
	const float Total = WS + WA + WB;
	if (Total <= 0.f)
	{
		return EStatGrade::A;
	}
	const float Pick = Random.FRand() * Total;
	if (Pick < WS)
	{
		return EStatGrade::S;
	}
	if (Pick < WS + WA)
	{
		return EStatGrade::A;
	}
	return WB > 0.f ? EStatGrade::B : (WA > 0.f ? EStatGrade::A : EStatGrade::S);
}

float FStatGradeScale::Get(EStatGrade Grade) const
{
	switch (Grade)
	{
	case EStatGrade::S: return S;
	case EStatGrade::B: return B;
	default: return A;
	}
}

FText UStatGradesConfig::GetGradeText(EStatGrade Grade) const
{
	switch (Grade)
	{
	case EStatGrade::S: return NSLOCTEXT("StatGrades", "GradeS", "S");
	case EStatGrade::B: return NSLOCTEXT("StatGrades", "GradeB", "B");
	default: return NSLOCTEXT("StatGrades", "GradeA", "A");
	}
}

UStatGradesComponent::UStatGradesComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UStatGradesComponent::Roll(int32 Seed)
{
	FRandomStream Random(Seed);
	RollWith(Random);
}

void UStatGradesComponent::RollWith(FRandomStream& Random)
{
	Grades.Reset();
	if (!Config)
	{
		return;
	}
	for (const FGradedStat& Stat : Config->Stats)
	{
		Grades.Add(Stat.Id, Config->Odds.Roll(Random));
	}
}

void UStatGradesComponent::SetGrade(FName Stat, EStatGrade Grade)
{
	Grades.Add(Stat, Grade);
}

EStatGrade UStatGradesComponent::GetGrade(FName Stat) const
{
	const EStatGrade* Grade = Grades.Find(Stat);
	return Grade ? *Grade : EStatGrade::A;
}

float UStatGradesComponent::GetMultiplier(FName Stat) const
{
	const FStatGradeScale Scale = Config ? Config->Scale : FStatGradeScale();
	return Scale.Get(GetGrade(Stat));
}

int32 UStatGradesComponent::CountGrade(EStatGrade Grade) const
{
	int32 Count = 0;
	for (const TPair<FName, EStatGrade>& Pair : Grades)
	{
		Count += Pair.Value == Grade ? 1 : 0;
	}
	return Count;
}
