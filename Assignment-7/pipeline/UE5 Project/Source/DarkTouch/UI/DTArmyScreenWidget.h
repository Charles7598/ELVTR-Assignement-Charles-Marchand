#pragma once

#include "CoreMinimal.h"
#include "DTArmyPanelWidget.h"
#include "UIKitUserWidget.h"
#include "DTArmyScreenWidget.generated.h"

class UBorder;
class UButton;
class UHorizontalBox;
class UTextBlock;
class UUniformGridPanel;
class UVerticalBox;

/**
 * The army screen on T (designer, 2026-11-16, W2-UI-06, proposal B "Le Cortège"): full screen, the game paused behind
 * it. One card per army place (the golden places first): rank symbol on the HP bar, name, type and rank, the 3 grades
 * as pips; the chosen soldier's details on the right (its numbers, rank multiplier, HP). A tab row on top: Army now,
 * Talismans and Variants later (designer: more categories come to this screen). T or Escape closes it.
 */
UCLASS()
class DARKTOUCH_API UDTArmyScreenWidget : public UUIKitUserWidget
{
	GENERATED_BODY()

public:
	/** Whose army it shows (the player); reads it now. */
	UFUNCTION(BlueprintCallable, Category = "Army Screen")
	void SetCommander(AActor* InCommander);

	/** Reads the army again and redraws. */
	UFUNCTION(BlueprintCallable, Category = "Army Screen")
	void Refresh();

	/** Shows this place's soldier on the right (a free place: nothing). */
	UFUNCTION(BlueprintCallable, Category = "Army Screen")
	void SelectPlace(int32 Place);

	int32 GetSelectedPlace() const { return SelectedPlace; }
	const TArray<FDTArmyPanelRow>& GetRows() const { return Rows; }

	/** Group seals (designer, 2026-11-17, W2-UI-09 "Les Sceaux"): seal g is command group g; the last seal (index =
	 *  number of groups) takes a soldier out of every group. A sweep starts when a seal is picked up. */
	UFUNCTION(BlueprintCallable, Category = "Army Screen|Groups")
	void BeginSealSweep(int32 Seal);

	/** Stamps the soldier at Place with the seal being swept, once per sweep. The first soldier stamped decides the
	 *  sweep: not in the group yet -> the sweep adds, already in it -> the sweep takes out (a soldier can be in several). */
	UFUNCTION(BlueprintCallable, Category = "Army Screen|Groups")
	void StampPlace(int32 Place);

	UFUNCTION(BlueprintCallable, Category = "Army Screen|Groups")
	void EndSealSweep();

	/** Keyboard: toggles group Group for the soldier at Place (INDEX_NONE group: takes it out of every group). */
	UFUNCTION(BlueprintCallable, Category = "Army Screen|Groups")
	void ToggleGroupAt(int32 Place, int32 Group);

	int32 GetSweepingSeal() const { return SweepSeal; }

	/** Group colours and names, by group (canon: 3 groups). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Groups")
	TArray<FLinearColor> GroupColors = { FLinearColor(0.25f, 0.88f, 0.82f), FLinearColor(0.88f, 0.48f, 0.25f), FLinearColor(0.42f, 0.61f, 0.94f) };

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Groups")
	TArray<FText> GroupNames = { NSLOCTEXT("DTArmyScreen", "G1", "I"), NSLOCTEXT("DTArmyScreen", "G2", "II"), NSLOCTEXT("DTArmyScreen", "G3", "III") };

	/** Diameter of a seal in the strip, and of the stamps on the cards, reference pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Groups", meta = (ClampMin = "10"))
	float SealSize = 64.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Groups", meta = (ClampMin = "10"))
	float StampSize = 26.f;

	/** Height of the seal strip under the cards (designer: lower than the mockup). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Groups", meta = (ClampMin = "40"))
	float SealStripHeight = 104.f;

	/** Under a seal: {Group} (its name), {Count} (its soldiers). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Groups")
	FText SealLabelFormat = NSLOCTEXT("DTArmyScreen", "SealLabel", "Groupe {Group} · {Count}");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Groups")
	FText ClearSealText = NSLOCTEXT("DTArmyScreen", "SealClear", "Retirer");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Groups")
	FText SealHelpText = NSLOCTEXT("DTArmyScreen", "SealHelp", "Attrape un sceau et passe sur les cartes sans lâcher : chacune est marquée (déjà marquée : le sceau l'enlève). Survol d'une carte + 1, 2, 3 ou 0. Ctrl+1/2/3 en jeu.");

	/** Detail line: {Groups} (their names) or NoGroupText. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Groups")
	FText GroupsLineFormat = NSLOCTEXT("DTArmyScreen", "GroupsLine", "Groupes : {Groups}");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Groups")
	FText NoGroupText = NSLOCTEXT("DTArmyScreen", "NoGroup", "Sans groupe");

	/** The first places are golden (canon: 3; a soldier there will give its type ability to the player, not built yet). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen", meta = (ClampMin = "0"))
	int32 GoldenPlaces = 3;

	/** Cards per row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Layout", meta = (ClampMin = "1"))
	int32 Columns = 5;

	/** Size of a card, reference pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Layout")
	FVector2D CardSize = FVector2D(230.f, 300.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Layout", meta = (ClampMin = "100"))
	float DetailWidth = 420.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Layout")
	float TitleFontSize = 34.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Layout")
	float CardNameFontSize = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Layout")
	float LineFontSize = 14.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Layout")
	float GradeFontSize = 22.f;

	/** How dark the game behind gets (0..1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Layout", meta = (ClampMin = "0", ClampMax = "1"))
	float BackdropOpacity = 0.78f;

	/** Texts (French by default). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Text")
	FText TitleFormat = NSLOCTEXT("DTArmyScreen", "Title", "Armée  {Count} / {Max}");

	/** The tabs: the first is this screen; the others are greyed until they exist. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Text")
	TArray<FText> Tabs = { NSLOCTEXT("DTArmyScreen", "TabArmy", "Armée"), NSLOCTEXT("DTArmyScreen", "TabTalismans", "Talismans · à venir"), NSLOCTEXT("DTArmyScreen", "TabVariants", "Variantes · à venir") };

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Text")
	FText FreePlaceText = NSLOCTEXT("DTArmyScreen", "Free", "Place libre");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Text")
	FText GoldenText = NSLOCTEXT("DTArmyScreen", "Golden", "Dorée");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Text")
	FText FallenText = NSLOCTEXT("DTArmyScreen", "Fallen", "Tombé");

	/** A fallen soldier's card when its revive price is known. Format: {Cost} (Spirit). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Text")
	FText FallenCostFormat = NSLOCTEXT("DTArmyScreen", "FallenCost", "Tombé · relever : {Cost} Spirit");

	/** The detail of a fallen soldier. Format: {Cost} (Spirit), {Percent} (share of its raise price). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Text")
	FText FallenDetailFormat = NSLOCTEXT("DTArmyScreen", "FallenDetail", "Tombé. Raise le relève pour {Cost} Spirit ({Percent} % de son prix).");

	/** The HP line of a card, or of the detail (bDetail): the HP, or fallen with its revive price. */
	FText MakeHealthText(const FDTArmyPanelRow& Row, bool bDetail) const;

	/** Under the grades of the detail: {0} = the stat's value. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Text")
	TArray<FText> StatUnits = { NSLOCTEXT("DTArmyScreen", "UnitHp", "{0} PV max"), NSLOCTEXT("DTArmyScreen", "UnitDmg", "{0} dégâts par coup"), NSLOCTEXT("DTArmyScreen", "UnitSpd", "{0} de vitesse") };

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army Screen|Text")
	FText FooterText = NSLOCTEXT("DTArmyScreen", "Footer", "T ou Échap : fermer · clic : détail du soldat · sceaux : groupes · le jeu est en pause");

protected:
	virtual void BuildDefaultLayout() override;
	virtual void ApplyStyle() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	void Redraw();
	void RedrawDetail();
	void RedrawSeals();
	UWidget* MakeCard(int32 Place);
	/** A round disc: a seal (Size SealSize) or a stamp on a card. Group INDEX_NONE: the clear seal. */
	UWidget* MakeDisc(int32 Group, float Size, float FontSize);
	FLinearColor GetGroupColor(int32 Group) const;
	FText GetGroupName(int32 Group) const;
	int32 GetNumGroups() const;
	class UArmyComponent* GetArmy() const;
	void MoveGhost(const FVector2D& ScreenPosition);

	UPROPERTY(Transient)
	TObjectPtr<class USizeBox> SealStrip;

	/** One per seal, in order; the last one is the clear seal. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UWidget>> SealWidgets;

	UPROPERTY(Transient)
	TObjectPtr<class UCanvasPanel> DragLayer;

	UPROPERTY(Transient)
	TObjectPtr<class USizeBox> DragGhost;

	int32 SweepSeal = INDEX_NONE;
	/** -1: decided by the first soldier stamped; 1: the sweep adds; 0: it takes out. */
	int32 SweepAdds = -1;
	TSet<int32> StampedPlaces;

	UFUNCTION()
	void HandleCardPressed();

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Backdrop;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> TabsBox;

	UPROPERTY(Transient)
	TObjectPtr<UUniformGridPanel> Grid;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> DetailFrame;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> DetailBox;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> FooterLine;

	/** One button per card, by place (null for a free place). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UButton>> CardButtons;

	TWeakObjectPtr<AActor> Commander;
	TArray<FDTArmyPanelRow> Rows;
	int32 SelectedPlace = INDEX_NONE;
};
