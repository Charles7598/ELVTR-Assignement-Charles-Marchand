#pragma once

#include "CoreMinimal.h"
#include "StatGradesComponent.h"
#include "UIKitUserWidget.h"
#include "DTCorpseInfoWidget.generated.h"

class UBorder;
class UHorizontalBox;
class UTextBlock;
class UVerticalBox;

/** One graded stat as the corpse widget shows it. */
USTRUCT(BlueprintType)
struct DARKTOUCH_API FDTCorpseInfoGrade
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Corpse Info")
	FText Label;

	UPROPERTY(BlueprintReadOnly, Category = "Corpse Info")
	FText GradeText;

	UPROPERTY(BlueprintReadOnly, Category = "Corpse Info")
	EStatGrade Grade = EStatGrade::A;
};

/** What the corpse widget shows (canon: name, rank, grade of each stat; gold outline for elites). */
USTRUCT(BlueprintType)
struct DARKTOUCH_API FDTCorpseInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Corpse Info")
	FText Name;

	UPROPERTY(BlueprintReadOnly, Category = "Corpse Info")
	FText Rank;

	UPROPERTY(BlueprintReadOnly, Category = "Corpse Info")
	FLinearColor RankColor = FLinearColor::White;

	UPROPERTY(BlueprintReadOnly, Category = "Corpse Info")
	TArray<FDTCorpseInfoGrade> Grades;

	/** What Raise costs on it now (e.g. "Raise : 60 Spirit"). Empty = no line. */
	UPROPERTY(BlueprintReadOnly, Category = "Corpse Info")
	FText CostLine;

	UPROPERTY(BlueprintReadOnly, Category = "Corpse Info")
	bool bElite = false;
};

/**
 * The world widget above an aimed corpse (canon): its name, its rank in the rank's colour, the grade of each stat and
 * the Raise price; a gold outline for an elite. Built in C++ (UIKit style); the game fills it with SetInfo.
 */
UCLASS()
class DARKTOUCH_API UDTCorpseInfoWidget : public UUIKitUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Corpse Info")
	void SetInfo(const FDTCorpseInfo& InInfo);

	const FDTCorpseInfo& GetInfo() const { return Info; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corpse Info|Layout", meta = (ClampMin = "1"))
	float NameFontSize = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corpse Info|Layout", meta = (ClampMin = "1"))
	float LineFontSize = 11.5f;

protected:
	virtual void BuildDefaultLayout() override;
	virtual void ApplyStyle() override;

	UPROPERTY(BlueprintReadOnly, Category = "Corpse Info", meta = (BindWidgetOptional))
	TObjectPtr<UBorder> Frame;

	UPROPERTY(BlueprintReadOnly, Category = "Corpse Info", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(BlueprintReadOnly, Category = "Corpse Info", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RankText;

	UPROPERTY(BlueprintReadOnly, Category = "Corpse Info", meta = (BindWidgetOptional))
	TObjectPtr<UHorizontalBox> GradesBox;

	UPROPERTY(BlueprintReadOnly, Category = "Corpse Info", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CostText;

private:
	void Refresh();

	FDTCorpseInfo Info;
};
