#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataAsset.h"
#include "StatGradesComponent.generated.h"

/** A unit's grade in one stat. */
UENUM(BlueprintType)
enum class EStatGrade : uint8
{
	S,
	A,
	B
};

/** Chance of each grade, as weights (e.g. percentages). A weight of 0 never rolls. */
USTRUCT(BlueprintType)
struct STATGRADES_API FStatGradeOdds
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades", meta = (ClampMin = "0"))
	float S = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades", meta = (ClampMin = "0"))
	float A = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades", meta = (ClampMin = "0"))
	float B = 35.f;

	/** One grade drawn with these weights (all weights 0 = A). */
	EStatGrade Roll(FRandomStream& Random) const;
};

/** What a grade multiplies its stat by. */
USTRUCT(BlueprintType)
struct STATGRADES_API FStatGradeScale
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades", meta = (ClampMin = "0"))
	float S = 1.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades", meta = (ClampMin = "0"))
	float A = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades", meta = (ClampMin = "0"))
	float B = 0.75f;

	float Get(EStatGrade Grade) const;
};

/** One graded stat: its id (code) and the name the player reads. */
USTRUCT(BlueprintType)
struct STATGRADES_API FGradedStat
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades")
	FText DisplayName;
};

/** Which stats are graded, the odds of each grade and what each grade is worth. One asset per kind of unit or tier. */
UCLASS(BlueprintType)
class STATGRADES_API UStatGradesConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** The graded stats, in display order. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades")
	TArray<FGradedStat> Stats;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades")
	FStatGradeOdds Odds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades")
	FStatGradeScale Scale;

	/** Text shown for each grade. Empty = "S", "A", "B". */
	FText GetGradeText(EStatGrade Grade) const;
};

/**
 * A unit's hidden grade in each graded stat (e.g. Vitality, Attack, Speed), rolled once with the config's odds.
 * Reusable: what a stat does is the game's; this only keeps the grades and their multipliers.
 * Rules:
 * - Each stat of the config gets one grade, drawn independently with the config's odds.
 * - A stat that is not graded counts as A (multiplier of A).
 * - Grades stay until rolled again (Roll) or set (SetGrade).
 */
UCLASS(ClassGroup = (GameSystems), meta = (BlueprintSpawnableComponent))
class STATGRADES_API UStatGradesComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStatGradesComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grades")
	TObjectPtr<UStatGradesConfig> Config;

	/** Draws a grade for every stat of the config. */
	UFUNCTION(BlueprintCallable, Category = "Grades")
	void Roll(int32 Seed);

	/** Draws with a given stream (tests, seeded runs). */
	void RollWith(FRandomStream& Random);

	UFUNCTION(BlueprintCallable, Category = "Grades")
	void SetGrade(FName Stat, EStatGrade Grade);

	UFUNCTION(BlueprintPure, Category = "Grades")
	EStatGrade GetGrade(FName Stat) const;

	/** What this unit's grade multiplies the stat by (A's multiplier when the stat is not graded). */
	UFUNCTION(BlueprintPure, Category = "Grades")
	float GetMultiplier(FName Stat) const;

	/** How many stats have this grade. */
	UFUNCTION(BlueprintPure, Category = "Grades")
	int32 CountGrade(EStatGrade Grade) const;

	UFUNCTION(BlueprintPure, Category = "Grades")
	bool HasGrades() const { return Grades.Num() > 0; }

private:
	UPROPERTY(VisibleInstanceOnly, Category = "Grades")
	TMap<FName, EStatGrade> Grades;
};
