#pragma once

#include "CoreMinimal.h"
#include "DTCorpseInfoWidget.h"
#include "UIKitTypes.h"
#include "UIKitUserWidget.h"
#include "DTArmyPanelWidget.generated.h"

class UBorder;
class UButton;
class UResourceBarWidget;
class UTextBlock;
class UVerticalBox;
class UPanelSlot;

/** One soldier as the army panel shows it. */
USTRUCT(BlueprintType)
struct DARKTOUCH_API FDTArmyPanelRow
{
	GENERATED_BODY()

	/** The soldier itself (null for a free place). */
	UPROPERTY(BlueprintReadOnly, Category = "Army Panel")
	TWeakObjectPtr<AActor> Soldier;

	UPROPERTY(BlueprintReadOnly, Category = "Army Panel")
	FText Name;

	/** Its kind (the definition's DisplayName: Guard, Tank...). */
	UPROPERTY(BlueprintReadOnly, Category = "Army Panel")
	FText Type;

	UPROPERTY(BlueprintReadOnly, Category = "Army Panel")
	FText Rank;

	UPROPERTY(BlueprintReadOnly, Category = "Army Panel")
	FLinearColor RankColor = FLinearColor::White;

	UPROPERTY(BlueprintReadOnly, Category = "Army Panel")
	EUIKitBadgeShape RankSymbol = EUIKitBadgeShape::None;

	/** Vitalité, Attaque, Vitesse with their grade (as on the corpse widget). */
	UPROPERTY(BlueprintReadOnly, Category = "Army Panel")
	TArray<FDTCorpseInfoGrade> Grades;

	UPROPERTY(BlueprintReadOnly, Category = "Army Panel")
	int32 Health = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Army Panel")
	int32 MaxHealth = 0;

	/** Damage of one swing (grade and rank in). */
	UPROPERTY(BlueprintReadOnly, Category = "Army Panel")
	int32 Damage = 0;

	/** Move speed, cm/s (grade and rank in). */
	UPROPERTY(BlueprintReadOnly, Category = "Army Panel")
	int32 Speed = 0;

	/** Fallen: still in the army, waiting for a revive. */
	UPROPERTY(BlueprintReadOnly, Category = "Army Panel")
	bool bFallen = false;

	/** Canon rank number: Shadow 1, Asset 2, Ace 3, General 4 (0 for a free place). */
	UPROPERTY(BlueprintReadOnly, Category = "Army Panel")
	int32 RankNumber = 0;

	/** Fallen: Spirit to revive it with Raise (canon: 60 % of its raise cost, rounded down). -1: not fallen, or no Raise on the bar. */
	UPROPERTY(BlueprintReadOnly, Category = "Army Panel")
	int32 ReviveCost = -1;

	/** The command groups it is in (0-based, ascending; none: empty). */
	UPROPERTY(BlueprintReadOnly, Category = "Army Panel")
	TArray<int32> Groups;
};

/**
 * The army panel on Tab (designer, 2026-11-16, W2-UI-06, proposal C "Le Fil du bras"): a narrow panel on the left, the
 * fight goes on behind it. One line per army place: rank symbol on the HP bar, name, grades (S gold, A plain, B dim),
 * HP; a click on a soldier unrolls its type, rank and numbers. Free places are listed too. Built in C++ (UIKit style);
 * it reads the commander's UArmyComponent every RefreshInterval while shown.
 */
UCLASS()
class DARKTOUCH_API UDTArmyPanelWidget : public UUIKitUserWidget
{
	GENERATED_BODY()

public:
	/** Whose army it shows (the player). */
	UFUNCTION(BlueprintCallable, Category = "Army Panel")
	void SetCommander(AActor* InCommander);

	/** Reads the army again and redraws. */
	UFUNCTION(BlueprintCallable, Category = "Army Panel")
	void Refresh();

	/** Unrolls the numbers of the soldier at this place (again: rolls it up). */
	UFUNCTION(BlueprintCallable, Category = "Army Panel")
	void SelectPlace(int32 Place);

	int32 GetSelectedPlace() const { return SelectedPlace; }

	/** The places as shown: one row per army place, soldiers first in join order, then the free places. */
	const TArray<FDTArmyPanelRow>& GetRows() const { return Rows; }

	/** The slots of the lines now shown (tests: a refresh with nothing changed keeps the same ones). */
	TArray<TObjectPtr<UPanelSlot>> GetRowsBoxSlotsForTest() const;

	/** The rows for a commander's army (no widget needed; used by the tests). */
	static TArray<FDTArmyPanelRow> BuildRows(const AActor* Commander);

	/** Seconds between two reads of the army while the panel is shown. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Panel", meta = (ClampMin = "0.05", Units = "s"))
	float RefreshInterval = 0.25f;

	/** Width of the panel, reference pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Panel|Layout", meta = (ClampMin = "100"))
	float PanelWidth = 380.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Panel|Layout", meta = (ClampMin = "1"))
	float TitleFontSize = 22.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Panel|Layout", meta = (ClampMin = "1"))
	float NameFontSize = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Panel|Layout", meta = (ClampMin = "1"))
	float LineFontSize = 12.f;

	/** Size of a soldier's HP bar, reference pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Panel|Layout")
	FVector2D BarSize = FVector2D(250.f, 8.f);

	/** Texts (French by default). Title: {Count} soldiers, {Max} places. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Panel|Text")
	FText TitleFormat = NSLOCTEXT("DTArmyPanel", "Title", "Armée  {Count} / {Max}");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Panel|Text")
	FText FreePlaceText = NSLOCTEXT("DTArmyPanel", "Free", "Place libre");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Panel|Text")
	FText FallenText = NSLOCTEXT("DTArmyPanel", "Fallen", "Tombé");

	/** A fallen soldier whose revive price is known. Format: {Cost} (Spirit). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Panel|Text")
	FText FallenCostFormat = NSLOCTEXT("DTArmyPanel", "FallenCost", "Tombé · relever : {Cost} Spirit");

	/** The HP text of a row: the HP, or fallen with its revive price. */
	FText MakeHealthText(const FDTArmyPanelRow& Row) const;

	/** {Type} · {Rank}, then the numbers: {Health}, {Damage}, {Speed}. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Panel|Text")
	FText DetailFormat = NSLOCTEXT("DTArmyPanel", "Detail", "{Type} · {Rank}\nVitalité {Health} PV · Attaque {Damage} · Vitesse {Speed}");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Panel|Text")
	FText FooterText = NSLOCTEXT("DTArmyPanel", "Footer", "Tab : fermer · clic droit puis clic : détail · le combat continue");

protected:
	virtual void BuildDefaultLayout() override;
	virtual void ApplyStyle() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	/** Rebuilds every line (only when what is listed changes: no flicker). */
	void Redraw();

	/** Moves the HP bars and numbers of the lines already built. */
	void UpdateValues();

	/** What the lines show apart from HP: when it changes, the lines are rebuilt. */
	FString MakeLayoutKey() const;

	FString LayoutKey;

	/** Per place (null for a free place): the HP bar and the HP text, updated in place. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UResourceBarWidget>> RowBars;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> RowHealthTexts;

	UFUNCTION()
	void HandleRowClicked();

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Frame;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> RowsBox;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> FooterLine;

	/** One button per row, in row order (to know which one was clicked). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UButton>> RowButtons;

	TWeakObjectPtr<AActor> Commander;
	TArray<FDTArmyPanelRow> Rows;
	int32 SelectedPlace = INDEX_NONE;
	float SinceRefresh = 0.f;
};
