#include "DTArmyPanelWidget.h"
#include "ArmyComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/PanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "DTEnemyCharacter.h"
#include "DTEnemyDefinition.h"
#include "DTPlayerCharacter.h"
#include "DTSpellEffect_Corpse.h"
#include "DTRankStyle.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HealthComponent.h"
#include "ResourceBarWidget.h"
#include "UIKitLibrary.h"
#include "UIKitStyle.h"

TArray<FDTArmyPanelRow> UDTArmyPanelWidget::BuildRows(const AActor* Commander)
{
	TArray<FDTArmyPanelRow> Result;
	const UArmyComponent* Army = UArmyComponent::FindArmy(Commander);
	if (!Army)
	{
		return Result;
	}
	// Revive prices come from the commander's Raise (the same price Raise asks on the corpse).
	const ADTPlayerCharacter* Player = Cast<ADTPlayerCharacter>(Commander);
	const UDTSpellEffect_Raise* Raise = Player ? Player->FindRaiseEffect() : nullptr;
	for (AActor* Member : Army->GetMembers())
	{
		FDTArmyPanelRow Row;
		Row.Soldier = Member;
		Row.Groups = Army->GetGroupsOf(Member);
		if (const ADTEnemyCharacter* Unit = Cast<ADTEnemyCharacter>(Member))
		{
			const FDTCorpseInfo& Info = Unit->GetCorpseInfo();
			Row.Name = Unit->UnitName.IsEmpty() ? Info.Name : Unit->UnitName;
			Row.Type = Unit->Definition ? Unit->Definition->DisplayName : FText::GetEmpty();
			Row.Rank = UEnum::GetDisplayValueAsText(Unit->Rank);
			Row.RankColor = Unit->RankStyle ? Unit->RankStyle->GetRankTextColor(Unit->Rank) : Info.RankColor;
			Row.RankSymbol = Unit->RankStyle ? Unit->RankStyle->GetBarSymbol(Unit->Rank) : EUIKitBadgeShape::None;
			Row.Grades = Unit->GetGradeLines();
			if (const UHealthComponent* Health = Unit->GetHealth())
			{
				Row.Health = Health->GetHealth();
				Row.MaxHealth = Health->GetMaxHealth();
			}
			Row.Damage = FMath::FloorToInt(Unit->GetAttackDamage());
			if (const UCharacterMovementComponent* Move = Unit->GetCharacterMovement())
			{
				Row.Speed = FMath::FloorToInt(Move->MaxWalkSpeed);
			}
			Row.bFallen = Unit->IsDead();
			Row.RankNumber = static_cast<int32>(Unit->Rank) + 1;
			if (Row.bFallen && Raise)
			{
				Row.ReviveCost = Raise->GetRaiseCost(Commander, Unit);
			}
		}
		else if (Member)
		{
			Row.Name = FText::FromString(Member->GetName());
		}
		Result.Add(Row);
	}
	// The free places after the soldiers.
	for (int32 Free = Result.Num(); Free < Army->MaxMembers; ++Free)
	{
		Result.AddDefaulted();
	}
	return Result;
}

FText UDTArmyPanelWidget::MakeHealthText(const FDTArmyPanelRow& Row) const
{
	if (!Row.bFallen)
	{
		return FText::Format(NSLOCTEXT("DTArmyPanel", "Hp", "{0} / {1}"), Row.Health, Row.MaxHealth);
	}
	if (Row.ReviveCost < 0)
	{
		return FallenText;
	}
	FFormatNamedArguments Args;
	Args.Add(TEXT("Cost"), FText::AsNumber(Row.ReviveCost));
	return FText::Format(FallenCostFormat, Args);
}

void UDTArmyPanelWidget::SetCommander(AActor* InCommander)
{
	Commander = InCommander;
	Refresh();
}

void UDTArmyPanelWidget::Refresh()
{
	Rows = BuildRows(Commander.Get());
	if (!Rows.IsValidIndex(SelectedPlace) || !Rows[SelectedPlace].Soldier.IsValid())
	{
		SelectedPlace = INDEX_NONE;
	}
	SinceRefresh = 0.f;
	// Rebuilt only when what is listed changes; otherwise only the HP moves (a rebuild every refresh flickers).
	const FString Key = MakeLayoutKey();
	if (Key != LayoutKey || RowBars.Num() != Rows.Num())
	{
		Redraw();
	}
	else
	{
		UpdateValues();
	}
}

TArray<TObjectPtr<UPanelSlot>> UDTArmyPanelWidget::GetRowsBoxSlotsForTest() const
{
	return RowsBox ? TArray<TObjectPtr<UPanelSlot>>(RowsBox->GetSlots()) : TArray<TObjectPtr<UPanelSlot>>();
}

FString UDTArmyPanelWidget::MakeLayoutKey() const
{
	FString Key = FString::Printf(TEXT("%d|"), SelectedPlace);
	for (int32 Place = 0; Place < Rows.Num(); ++Place)
	{
		const FDTArmyPanelRow& Row = Rows[Place];
		Key += FString::Printf(TEXT("%p,%d,%d,%s"), Row.Soldier.Get(), Row.bFallen ? 1 : 0, Row.MaxHealth, *Row.Name.ToString());
		for (const FDTCorpseInfoGrade& Grade : Row.Grades)
		{
			Key += Grade.GradeText.ToString();
		}
		if (Place == SelectedPlace)
		{
			Key += FString::Printf(TEXT(",%d,%d"), Row.Damage, Row.Speed);
		}
		Key += TEXT(";");
	}
	return Key;
}

void UDTArmyPanelWidget::UpdateValues()
{
	for (int32 Place = 0; Place < Rows.Num() && Place < RowBars.Num(); ++Place)
	{
		const FDTArmyPanelRow& Row = Rows[Place];
		if (UResourceBarWidget* Bar = RowBars[Place])
		{
			Bar->SetValues(static_cast<float>(Row.Health), static_cast<float>(FMath::Max(1, Row.MaxHealth)));
		}
		if (UTextBlock* HealthText = RowHealthTexts.IsValidIndex(Place) ? RowHealthTexts[Place].Get() : nullptr)
		{
			HealthText->SetText(MakeHealthText(Row));
		}
	}
}

void UDTArmyPanelWidget::SelectPlace(int32 Place)
{
	SelectedPlace = (Place == SelectedPlace || !Rows.IsValidIndex(Place) || !Rows[Place].Soldier.IsValid()) ? INDEX_NONE : Place;
	Redraw();
}

void UDTArmyPanelWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	SinceRefresh += InDeltaTime;
	if (SinceRefresh >= RefreshInterval && IsVisible())
	{
		Refresh();
	}
}

void UDTArmyPanelWidget::BuildDefaultLayout()
{
	USizeBox* Width = MakeWidget<USizeBox>(TEXT("Width"));
	Frame = MakeWidget<UBorder>(TEXT("Frame"));
	UVerticalBox* Column = MakeWidget<UVerticalBox>(TEXT("Column"));
	TitleText = MakeWidget<UTextBlock>(TEXT("TitleText"));
	RowsBox = MakeWidget<UVerticalBox>(TEXT("RowsBox"));
	FooterLine = MakeWidget<UTextBlock>(TEXT("FooterLine"));
	if (!Width || !Frame || !Column || !TitleText || !RowsBox || !FooterLine)
	{
		return;
	}
	// A narrow column on the left edge, from top to bottom (the fight stays visible on the right).
	UBorder* Root = MakeWidget<UBorder>(TEXT("Root"));
	if (!Root)
	{
		return;
	}
	WidgetTree->RootWidget = Root;
	Root->SetBrushColor(FLinearColor::Transparent);
	// The full-screen root never takes a click: only the panel does.
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	Root->SetPadding(FMargin(24.f, 60.f, 0.f, 40.f));
	Root->SetHorizontalAlignment(HAlign_Left);
	Root->SetVerticalAlignment(VAlign_Top);
	Root->SetContent(Width);
	Width->SetWidthOverride(PanelWidth);
	Width->SetContent(Frame);
	Frame->SetPadding(FMargin(16.f, 14.f));
	Frame->SetContent(Column);
	if (UVerticalBoxSlot* TitleSlot = Column->AddChildToVerticalBox(TitleText))
	{
		TitleSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
	}
	Column->AddChildToVerticalBox(RowsBox);
	if (UVerticalBoxSlot* FooterSlot = Column->AddChildToVerticalBox(FooterLine))
	{
		FooterSlot->SetPadding(FMargin(0.f, 12.f, 0.f, 0.f));
	}
	FooterLine->SetAutoWrapText(true);
}

void UDTArmyPanelWidget::ApplyStyle()
{
	Redraw();
}

void UDTArmyPanelWidget::Redraw()
{
	if (!RowsBox || !WidgetTree)
	{
		return;
	}
	const UUIKitStyle& S = GetStyle();
	if (Frame)
	{
		Frame->SetBrush(UUIKitLibrary::MakeRoundedBrush(S.Panel.CopyWithNewOpacity(0.82f), S.Line, S.FrameWidth, S.SlotRadius));
	}
	int32 Soldiers = 0;
	for (const FDTArmyPanelRow& Row : Rows)
	{
		Soldiers += Row.Soldier.IsValid() ? 1 : 0;
	}
	if (TitleText)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Count"), Soldiers);
		Args.Add(TEXT("Max"), Rows.Num());
		UUIKitLibrary::StyleText(TitleText, S.FontDisplay, TitleFontSize, S.Text, S);
		TitleText->SetText(FText::Format(TitleFormat, Args));
	}
	if (FooterLine)
	{
		UUIKitLibrary::StyleText(FooterLine, S.FontBody, LineFontSize * 0.9f, S.Muted, S);
		FooterLine->SetText(FooterText);
	}

	RowsBox->ClearChildren();
	RowButtons.Reset();
	LayoutKey = MakeLayoutKey();
	RowBars.Init(nullptr, Rows.Num());
	RowHealthTexts.Init(nullptr, Rows.Num());
	FButtonStyle Plain;
	Plain.SetNormal(UUIKitLibrary::MakeRoundedBrush(FLinearColor::Transparent, FLinearColor::Transparent, 0.f, 3.f));
	Plain.SetHovered(UUIKitLibrary::MakeRoundedBrush(S.Text.CopyWithNewOpacity(0.05f), FLinearColor::Transparent, 0.f, 3.f));
	Plain.SetPressed(UUIKitLibrary::MakeRoundedBrush(S.Cyan.CopyWithNewOpacity(0.10f), FLinearColor::Transparent, 0.f, 3.f));
	FButtonStyle Selected = Plain;
	Selected.SetNormal(UUIKitLibrary::MakeRoundedBrush(S.Cyan.CopyWithNewOpacity(0.08f), S.Cyan.CopyWithNewOpacity(0.6f), 1.f, 3.f));
	Selected.SetHovered(Selected.Normal);

	for (int32 Place = 0; Place < Rows.Num(); ++Place)
	{
		const FDTArmyPanelRow& Row = Rows[Place];
		UVerticalBox* Lines = WidgetTree->ConstructWidget<UVerticalBox>();
		UHorizontalBox* Top = WidgetTree->ConstructWidget<UHorizontalBox>();
		UTextBlock* Name = WidgetTree->ConstructWidget<UTextBlock>();
		if (!Lines || !Top || !Name)
		{
			continue;
		}
		const bool bSoldier = Row.Soldier.IsValid();
		if (!bSoldier)
		{
			// A free place: one dim line.
			UUIKitLibrary::StyleText(Name, S.FontBody, LineFontSize, S.Muted.CopyWithNewOpacity(0.6f), S);
			Name->SetText(FText::Format(NSLOCTEXT("DTArmyPanel", "FreeLine", "{0}. {1}"), Place + 1, FreePlaceText));
			if (UVerticalBoxSlot* FreeSlot = RowsBox->AddChildToVerticalBox(Name))
			{
				FreeSlot->SetPadding(FMargin(10.f, 4.f));
			}
			continue;
		}
		UUIKitLibrary::StyleText(Name, S.FontBold, NameFontSize, Row.bFallen ? S.Muted : S.Text, S);
		Name->SetText(Row.Name);
		if (UHorizontalBoxSlot* NameSlot = Top->AddChildToHorizontalBox(Name))
		{
			NameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			NameSlot->SetVerticalAlignment(VAlign_Center);
		}
		// Grades: S gold, A plain, B dim (as on the corpse widget).
		for (const FDTCorpseInfoGrade& Grade : Row.Grades)
		{
			UTextBlock* Letter = WidgetTree->ConstructWidget<UTextBlock>();
			if (!Letter)
			{
				continue;
			}
			const FLinearColor GradeColor = Grade.Grade == EStatGrade::S ? S.Gold : (Grade.Grade == EStatGrade::B ? S.Muted : S.Text);
			UUIKitLibrary::StyleText(Letter, S.FontBold, NameFontSize, GradeColor, S);
			Letter->SetText(Grade.GradeText);
			Letter->SetToolTipText(Grade.Label);
			if (UHorizontalBoxSlot* LetterSlot = Top->AddChildToHorizontalBox(Letter))
			{
				LetterSlot->SetPadding(FMargin(6.f, 0.f, 0.f, 0.f));
				LetterSlot->SetVerticalAlignment(VAlign_Center);
			}
		}
		Lines->AddChildToVerticalBox(Top);

		// HP bar with the rank symbol on its left, then the HP numbers.
		UHorizontalBox* BarLine = WidgetTree->ConstructWidget<UHorizontalBox>();
		UResourceBarWidget* Bar = WidgetTree->ConstructWidget<UResourceBarWidget>(UResourceBarWidget::StaticClass());
		UTextBlock* HealthText = WidgetTree->ConstructWidget<UTextBlock>();
		if (BarLine && Bar && HealthText)
		{
			RowBars[Place] = Bar;
			RowHealthTexts[Place] = HealthText;
			Bar->SetBarSize(BarSize);
			Bar->SetShowValueText(false);
			Bar->SetBadge(Row.RankSymbol, Row.RankColor);
			Bar->SetValues(static_cast<float>(Row.Health), static_cast<float>(FMath::Max(1, Row.MaxHealth)), /*bInstant*/ true);
			if (UHorizontalBoxSlot* BarSlot = BarLine->AddChildToHorizontalBox(Bar))
			{
				BarSlot->SetVerticalAlignment(VAlign_Center);
			}
			UUIKitLibrary::StyleText(HealthText, S.FontBody, LineFontSize, S.Muted, S);
			HealthText->SetText(MakeHealthText(Row));
			if (UHorizontalBoxSlot* HpSlot = BarLine->AddChildToHorizontalBox(HealthText))
			{
				HpSlot->SetPadding(FMargin(8.f, 0.f, 0.f, 0.f));
				HpSlot->SetVerticalAlignment(VAlign_Center);
			}
			if (UVerticalBoxSlot* BarLineSlot = Lines->AddChildToVerticalBox(BarLine))
			{
				BarLineSlot->SetPadding(FMargin(0.f, 3.f, 0.f, 0.f));
			}
		}

		// Unrolled: type, rank and the numbers.
		if (Place == SelectedPlace)
		{
			UTextBlock* Detail = WidgetTree->ConstructWidget<UTextBlock>();
			if (Detail)
			{
				FFormatNamedArguments Args;
				Args.Add(TEXT("Type"), Row.Type);
				Args.Add(TEXT("Rank"), Row.Rank);
				Args.Add(TEXT("Health"), Row.MaxHealth);
				Args.Add(TEXT("Damage"), Row.Damage);
				Args.Add(TEXT("Speed"), Row.Speed);
				UUIKitLibrary::StyleText(Detail, S.FontBody, LineFontSize, S.Text, S);
				Detail->SetText(FText::Format(DetailFormat, Args));
				Detail->SetAutoWrapText(true);
				if (UVerticalBoxSlot* DetailSlot = Lines->AddChildToVerticalBox(Detail))
				{
					DetailSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));
				}
			}
		}

		UButton* Button = WidgetTree->ConstructWidget<UButton>();
		if (!Button)
		{
			continue;
		}
		Button->SetStyle(Place == SelectedPlace ? Selected : Plain);
		Button->SetContent(Lines);
		// Pressed (not clicked): the panel is rebuilt a few times a second, a click could span two rebuilds.
		Button->OnPressed.AddDynamic(this, &UDTArmyPanelWidget::HandleRowClicked);
		// Soldiers come first, so a soldier's button index is its place.
		RowButtons.Add(Button);
		if (UVerticalBoxSlot* RowSlot = RowsBox->AddChildToVerticalBox(Button))
		{
			RowSlot->SetPadding(FMargin(0.f, 2.f));
		}
	}
}

void UDTArmyPanelWidget::HandleRowClicked()
{
	for (int32 Place = 0; Place < RowButtons.Num(); ++Place)
	{
		if (RowButtons[Place] && RowButtons[Place]->IsPressed())
		{
			SelectPlace(Place);
			return;
		}
	}
}
