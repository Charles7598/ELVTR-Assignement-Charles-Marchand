#include "DTArmyScreenWidget.h"
#include "ArmyComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "DTInputConfig.h"
#include "DTKeyboardLayout.h"
#include "DTPlayerConfig.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "DTPlayerCharacter.h"
#include "DTPlayerController.h"
#include "DTSpellEffect_Corpse.h"
#include "ResourceBarWidget.h"
#include "UIKitLibrary.h"
#include "UIKitStyle.h"

namespace DTArmyScreenLocal
{
	FLinearColor GradeColor(EStatGrade Grade, const UUIKitStyle& S)
	{
		return Grade == EStatGrade::S ? S.Gold : (Grade == EStatGrade::B ? S.Muted : S.Text);
	}
}

FText UDTArmyScreenWidget::MakeHealthText(const FDTArmyPanelRow& Row, bool bDetail) const
{
	if (!Row.bFallen)
	{
		return bDetail ? FText::Format(NSLOCTEXT("DTArmyScreen", "HpDetail", "{0} / {1} PV"), Row.Health, Row.MaxHealth)
			: FText::Format(NSLOCTEXT("DTArmyScreen", "Hp", "{0} / {1} PV"), Row.Health, Row.MaxHealth);
	}
	if (Row.ReviveCost < 0)
	{
		return FallenText;
	}
	int32 Percent = 0;
	const ADTPlayerCharacter* Player = Cast<ADTPlayerCharacter>(Commander.Get());
	if (const UDTSpellEffect_Raise* Raise = Player ? Player->FindRaiseEffect() : nullptr)
	{
		Percent = Raise->RevivePercent;
	}
	FFormatNamedArguments Args;
	Args.Add(TEXT("Cost"), FText::AsNumber(Row.ReviveCost));
	Args.Add(TEXT("Percent"), FText::AsNumber(Percent));
	return FText::Format(bDetail ? FallenDetailFormat : FallenCostFormat, Args);
}

void UDTArmyScreenWidget::SetCommander(AActor* InCommander)
{
	Commander = InCommander;
	Refresh();
}

void UDTArmyScreenWidget::Refresh()
{
	Rows = UDTArmyPanelWidget::BuildRows(Commander.Get());
	if (!Rows.IsValidIndex(SelectedPlace) || !Rows[SelectedPlace].Soldier.IsValid())
	{
		// The first soldier is shown by default.
		SelectedPlace = Rows.IndexOfByPredicate([](const FDTArmyPanelRow& Row) { return Row.Soldier.IsValid(); });
	}
	Redraw();
}

void UDTArmyScreenWidget::SelectPlace(int32 Place)
{
	if (Rows.IsValidIndex(Place) && Rows[Place].Soldier.IsValid())
	{
		SelectedPlace = Place;
		Redraw();
	}
}

FReply UDTArmyScreenWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (ADTPlayerController* Controller = Cast<ADTPlayerController>(GetOwningPlayer()))
	{
		if (!InKeyEvent.IsRepeat() && Controller->IsArmyScreenKey(InKeyEvent.GetKey()))
		{
			Controller->CloseArmyScreen();
			return FReply::Handled();
		}
	}

	// A hovered card + 1, 2, 3 toggles that group; 0 takes the soldier out of every group (number row, by its place on
	// the keyboard, or the numpad).
	const ADTPlayerCharacter* Player = Cast<ADTPlayerCharacter>(Commander.Get());
	const UDTInputConfig* Input = (Player && Player->PlayerConfig) ? Player->PlayerConfig->Input.Get() : nullptr;
	const EDTKeyboardLayoutMode Mode = Input ? Input->LayoutMode : EDTKeyboardLayoutMode::Auto;
	static const FKey RowKeys[] = { EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three };
	static const FKey PadKeys[] = { EKeys::NumPadZero, EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree };
	const FKey Key = InKeyEvent.GetKey();
	int32 Digit = INDEX_NONE;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		if (Key == RowKeys[Index] || Key == PadKeys[Index] || Key == DTKeyboardLayout::TranslatePhysicalKey(RowKeys[Index], Mode))
		{
			Digit = Index;
			break;
		}
	}
	if (Digit != INDEX_NONE && !InKeyEvent.IsRepeat())
	{
		for (int32 Place = 0; Place < CardButtons.Num(); ++Place)
		{
			if (CardButtons[Place] && CardButtons[Place]->IsHovered())
			{
				ToggleGroupAt(Place, Digit == 0 ? INDEX_NONE : Digit - 1);
				return FReply::Handled();
			}
		}
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UDTArmyScreenWidget::BuildDefaultLayout()
{
	UOverlay* Root = MakeWidget<UOverlay>(TEXT("Root"));
	Backdrop = MakeWidget<UBorder>(TEXT("Backdrop"));
	UHorizontalBox* Columns2 = MakeWidget<UHorizontalBox>(TEXT("Columns"));
	UVerticalBox* Left = MakeWidget<UVerticalBox>(TEXT("Left"));
	TitleText = MakeWidget<UTextBlock>(TEXT("TitleText"));
	TabsBox = MakeWidget<UHorizontalBox>(TEXT("TabsBox"));
	Grid = MakeWidget<UUniformGridPanel>(TEXT("Grid"));
	USizeBox* DetailSize = MakeWidget<USizeBox>(TEXT("DetailSize"));
	DetailFrame = MakeWidget<UBorder>(TEXT("DetailFrame"));
	DetailBox = MakeWidget<UVerticalBox>(TEXT("DetailBox"));
	FooterLine = MakeWidget<UTextBlock>(TEXT("FooterLine"));
	SealStrip = MakeWidget<USizeBox>(TEXT("SealStrip"));
	DragLayer = MakeWidget<UCanvasPanel>(TEXT("DragLayer"));
	DragGhost = MakeWidget<USizeBox>(TEXT("DragGhost"));
	if (!Root || !Backdrop || !Columns2 || !Left || !TitleText || !TabsBox || !Grid || !DetailSize || !DetailFrame || !DetailBox || !FooterLine
		|| !SealStrip || !DragLayer || !DragGhost)
	{
		return;
	}
	WidgetTree->RootWidget = Root;
	SetIsFocusable(true);
	if (UOverlaySlot* BackSlot = Root->AddChildToOverlay(Backdrop))
	{
		BackSlot->SetHorizontalAlignment(HAlign_Fill);
		BackSlot->SetVerticalAlignment(VAlign_Fill);
	}
	if (UOverlaySlot* ContentSlot = Root->AddChildToOverlay(Columns2))
	{
		ContentSlot->SetHorizontalAlignment(HAlign_Center);
		ContentSlot->SetVerticalAlignment(VAlign_Center);
		ContentSlot->SetPadding(FMargin(60.f, 50.f));
	}
	Columns2->AddChildToHorizontalBox(Left);
	if (UHorizontalBoxSlot* DetailSlot = Columns2->AddChildToHorizontalBox(DetailSize))
	{
		DetailSlot->SetPadding(FMargin(36.f, 92.f, 0.f, 0.f));
		DetailSlot->SetVerticalAlignment(VAlign_Top);
	}
	DetailSize->SetWidthOverride(DetailWidth);
	DetailSize->SetContent(DetailFrame);
	DetailFrame->SetPadding(FMargin(26.f, 22.f));
	DetailFrame->SetContent(DetailBox);

	Left->AddChildToVerticalBox(TitleText);
	if (UVerticalBoxSlot* TabsSlot = Left->AddChildToVerticalBox(TabsBox))
	{
		TabsSlot->SetPadding(FMargin(0.f, 10.f, 0.f, 18.f));
	}
	Left->AddChildToVerticalBox(Grid);
	if (UVerticalBoxSlot* SealSlot = Left->AddChildToVerticalBox(SealStrip))
	{
		SealSlot->SetPadding(FMargin(8.f, 12.f, 8.f, 0.f));
	}
	if (UVerticalBoxSlot* FooterSlot = Left->AddChildToVerticalBox(FooterLine))
	{
		FooterSlot->SetPadding(FMargin(0.f, 12.f, 0.f, 0.f));
	}
	Grid->SetSlotPadding(FMargin(8.f));

	// The seal being dragged follows the mouse on a layer above everything; it never takes the clicks.
	if (UOverlaySlot* LayerSlot = Root->AddChildToOverlay(DragLayer))
	{
		LayerSlot->SetHorizontalAlignment(HAlign_Fill);
		LayerSlot->SetVerticalAlignment(VAlign_Fill);
	}
	DragLayer->SetVisibility(ESlateVisibility::HitTestInvisible);
	if (UCanvasPanelSlot* GhostSlot = DragLayer->AddChildToCanvas(DragGhost))
	{
		GhostSlot->SetAutoSize(true);
		GhostSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	}
	DragGhost->SetVisibility(ESlateVisibility::Collapsed);
}

void UDTArmyScreenWidget::ApplyStyle()
{
	Redraw();
}

UWidget* UDTArmyScreenWidget::MakeCard(int32 Place)
{
	const UUIKitStyle& S = GetStyle();
	const FDTArmyPanelRow& Row = Rows[Place];
	const bool bGolden = Place < GoldenPlaces;
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>();
	UVerticalBox* Lines = WidgetTree->ConstructWidget<UVerticalBox>();
	if (!Size || !Lines)
	{
		return nullptr;
	}
	Size->SetWidthOverride(CardSize.X);
	Size->SetHeightOverride(CardSize.Y);

	auto AddText = [&](const FText& Text, const FSlateFontInfo& Face, float FontSize, const FLinearColor& Color, float Top)
	{
		UTextBlock* Line = WidgetTree->ConstructWidget<UTextBlock>();
		if (Line)
		{
			UUIKitLibrary::StyleText(Line, Face, FontSize, Color, S);
			Line->SetText(Text);
			if (UVerticalBoxSlot* LineSlot = Lines->AddChildToVerticalBox(Line))
			{
				LineSlot->SetPadding(FMargin(0.f, Top, 0.f, 0.f));
			}
		}
		return Line;
	};

	if (bGolden)
	{
		AddText(GoldenText, S.FontBold, LineFontSize * 0.85f, S.Gold, 0.f);
	}
	if (!Row.Soldier.IsValid())
	{
		// A free place: a dim frame and one line.
		AddText(FreePlaceText, S.FontBody, LineFontSize, S.Muted.CopyWithNewOpacity(0.6f), bGolden ? 100.f : 120.f);
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>();
		if (!Frame)
		{
			return nullptr;
		}
		Frame->SetBrush(UUIKitLibrary::MakeRoundedBrush(S.Panel.CopyWithNewOpacity(0.35f), (bGolden ? S.GoldDim : S.Line).CopyWithNewOpacity(0.6f), 1.f, S.SlotRadius));
		Frame->SetPadding(FMargin(16.f, 14.f));
		Frame->SetHorizontalAlignment(HAlign_Center);
		Frame->SetContent(Lines);
		Size->SetContent(Frame);
		return Size;
	}

	// The name, then the stamps of its groups on the right.
	UHorizontalBox* NameLine = WidgetTree->ConstructWidget<UHorizontalBox>();
	UTextBlock* NameText = WidgetTree->ConstructWidget<UTextBlock>();
	if (NameLine && NameText)
	{
		UUIKitLibrary::StyleText(NameText, S.FontDisplay, CardNameFontSize, Row.bFallen ? S.Muted : S.Text, S);
		NameText->SetText(Row.Name);
		NameText->SetClipping(EWidgetClipping::ClipToBounds);
		if (UHorizontalBoxSlot* NameSlot = NameLine->AddChildToHorizontalBox(NameText))
		{
			NameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			NameSlot->SetVerticalAlignment(VAlign_Center);
		}
		for (const int32 Group : Row.Groups)
		{
			if (UWidget* Stamp = MakeDisc(Group, StampSize, StampSize * 0.48f))
			{
				if (UHorizontalBoxSlot* StampSlot = NameLine->AddChildToHorizontalBox(Stamp))
				{
					StampSlot->SetPadding(FMargin(3.f, 0.f, 0.f, 0.f));
					StampSlot->SetVerticalAlignment(VAlign_Center);
				}
			}
		}
		if (UVerticalBoxSlot* NameLineSlot = Lines->AddChildToVerticalBox(NameLine))
		{
			NameLineSlot->SetPadding(FMargin(0.f, bGolden ? 4.f : 0.f, 0.f, 0.f));
		}
	}
	AddText(Row.Type, S.FontBody, LineFontSize, S.Muted, 2.f);
	AddText(Row.Rank, S.FontBold, LineFontSize, Row.RankColor, 2.f);

	// The 3 grades as pips: big letter, small label.
	UHorizontalBox* Pips = WidgetTree->ConstructWidget<UHorizontalBox>();
	if (Pips)
	{
		for (const FDTCorpseInfoGrade& Grade : Row.Grades)
		{
			UBorder* Pip = WidgetTree->ConstructWidget<UBorder>();
			UVerticalBox* PipLines = WidgetTree->ConstructWidget<UVerticalBox>();
			UTextBlock* Letter = WidgetTree->ConstructWidget<UTextBlock>();
			UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>();
			if (!Pip || !PipLines || !Letter || !Label)
			{
				continue;
			}
			Pip->SetBrush(UUIKitLibrary::MakeRoundedBrush(FLinearColor::Transparent, S.Line, 1.f, 3.f));
			Pip->SetPadding(FMargin(4.f, 2.f));
			UUIKitLibrary::StyleText(Letter, S.FontBold, GradeFontSize, DTArmyScreenLocal::GradeColor(Grade.Grade, S), S);
			Letter->SetText(Grade.GradeText);
			Letter->SetJustification(ETextJustify::Center);
			UUIKitLibrary::StyleText(Label, S.FontBody, LineFontSize * 0.75f, S.Muted, S);
			Label->SetText(Grade.Label);
			Label->SetJustification(ETextJustify::Center);
			PipLines->AddChildToVerticalBox(Letter);
			PipLines->AddChildToVerticalBox(Label);
			Pip->SetContent(PipLines);
			if (UHorizontalBoxSlot* PipSlot = Pips->AddChildToHorizontalBox(Pip))
			{
				PipSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				PipSlot->SetPadding(FMargin(2.f, 0.f));
			}
		}
		if (UVerticalBoxSlot* PipsSlot = Lines->AddChildToVerticalBox(Pips))
		{
			PipsSlot->SetPadding(FMargin(0.f, 14.f, 0.f, 0.f));
		}
	}

	// HP bar with the rank symbol on its left (as on the health bars).
	if (UResourceBarWidget* Bar = WidgetTree->ConstructWidget<UResourceBarWidget>(UResourceBarWidget::StaticClass()))
	{
		Bar->SetBarSize(FVector2D(CardSize.X - 60.f, 8.f));
		Bar->SetShowValueText(false);
		Bar->SetBadge(Row.RankSymbol, Row.RankColor);
		Bar->SetValues(static_cast<float>(Row.Health), static_cast<float>(FMath::Max(1, Row.MaxHealth)), /*bInstant*/ true);
		if (UVerticalBoxSlot* BarSlot = Lines->AddChildToVerticalBox(Bar))
		{
			BarSlot->SetPadding(FMargin(0.f, 16.f, 0.f, 0.f));
		}
	}
	AddText(MakeHealthText(Row, /*bDetail*/ false),
		S.FontBody, LineFontSize * 0.9f, S.Muted, 4.f);

	UButton* Button = WidgetTree->ConstructWidget<UButton>();
	if (!Button)
	{
		return nullptr;
	}
	const bool bSelected = Place == SelectedPlace;
	const FLinearColor Edge = bSelected ? S.Cyan : (bGolden ? S.GoldDim : S.Line);
	FButtonStyle CardStyle;
	CardStyle.SetNormal(UUIKitLibrary::MakeRoundedBrush(S.Panel.CopyWithNewOpacity(0.92f), Edge, bSelected ? 2.f : 1.f, S.SlotRadius));
	CardStyle.SetHovered(UUIKitLibrary::MakeRoundedBrush(S.Panel.CopyWithNewOpacity(0.96f), bSelected ? S.Cyan : S.Text.CopyWithNewOpacity(0.5f), bSelected ? 2.f : 1.f, S.SlotRadius));
	CardStyle.SetPressed(CardStyle.Hovered);
	CardStyle.NormalPadding = FMargin(16.f, 14.f);
	CardStyle.PressedPadding = CardStyle.NormalPadding;
	Button->SetStyle(CardStyle);
	Button->SetContent(Lines);
	Button->OnPressed.AddDynamic(this, &UDTArmyScreenWidget::HandleCardPressed);
	CardButtons[Place] = Button;
	Size->SetContent(Button);
	return Size;
}

void UDTArmyScreenWidget::Redraw()
{
	if (!Grid || !WidgetTree)
	{
		return;
	}
	const UUIKitStyle& S = GetStyle();
	if (Backdrop)
	{
		Backdrop->SetBrushColor(FLinearColor(0.01f, 0.02f, 0.025f, BackdropOpacity));
	}
	if (DetailFrame)
	{
		DetailFrame->SetBrush(UUIKitLibrary::MakeRoundedBrush(S.Panel.CopyWithNewOpacity(0.95f), S.Line, S.FrameWidth, S.SlotRadius));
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
	if (TabsBox)
	{
		TabsBox->ClearChildren();
		for (int32 Index = 0; Index < Tabs.Num(); ++Index)
		{
			UBorder* Tab = WidgetTree->ConstructWidget<UBorder>();
			UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>();
			if (!Tab || !Label)
			{
				continue;
			}
			const bool bActive = Index == 0;
			Tab->SetBrush(UUIKitLibrary::MakeRoundedBrush(bActive ? S.Cyan : FLinearColor::Transparent, bActive ? S.Cyan : S.Line, 1.f, 3.f));
			Tab->SetPadding(FMargin(14.f, 5.f));
			UUIKitLibrary::StyleText(Label, S.FontBold, LineFontSize, bActive ? S.Panel : S.Muted.CopyWithNewOpacity(0.7f), S);
			Label->SetText(Tabs[Index]);
			Tab->SetContent(Label);
			if (UHorizontalBoxSlot* TabSlot = TabsBox->AddChildToHorizontalBox(Tab))
			{
				TabSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
			}
		}
	}
	if (FooterLine)
	{
		UUIKitLibrary::StyleText(FooterLine, S.FontBody, LineFontSize, S.Muted, S);
		FooterLine->SetText(FooterText);
	}

	Grid->ClearChildren();
	CardButtons.Init(nullptr, Rows.Num());
	for (int32 Place = 0; Place < Rows.Num(); ++Place)
	{
		if (UWidget* Card = MakeCard(Place))
		{
			Grid->AddChildToUniformGrid(Card, Place / FMath::Max(1, Columns), Place % FMath::Max(1, Columns));
		}
	}
	RedrawSeals();
	RedrawDetail();
}

void UDTArmyScreenWidget::RedrawDetail()
{
	if (!DetailBox || !WidgetTree)
	{
		return;
	}
	DetailBox->ClearChildren();
	const UUIKitStyle& S = GetStyle();
	if (!Rows.IsValidIndex(SelectedPlace) || !Rows[SelectedPlace].Soldier.IsValid())
	{
		if (DetailFrame)
		{
			DetailFrame->SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}
	if (DetailFrame)
	{
		DetailFrame->SetVisibility(ESlateVisibility::Visible);
	}
	const FDTArmyPanelRow& Row = Rows[SelectedPlace];
	auto AddText = [&](const FText& Text, const FSlateFontInfo& Face, float FontSize, const FLinearColor& Color, float Top) -> UTextBlock*
	{
		UTextBlock* Line = WidgetTree->ConstructWidget<UTextBlock>();
		if (Line)
		{
			UUIKitLibrary::StyleText(Line, Face, FontSize, Color, S);
			Line->SetText(Text);
			Line->SetAutoWrapText(true);
			if (UVerticalBoxSlot* LineSlot = DetailBox->AddChildToVerticalBox(Line))
			{
				LineSlot->SetPadding(FMargin(0.f, Top, 0.f, 0.f));
			}
		}
		return Line;
	};
	AddText(Row.Name, S.FontDisplay, TitleFontSize * 0.9f, Row.bFallen ? S.Muted : S.Text, 0.f);
	const FText Place = FText::Format(NSLOCTEXT("DTArmyScreen", "Place", "{0} · place {1}{2}"), Row.Type, SelectedPlace + 1,
		SelectedPlace < GoldenPlaces ? FText::Format(NSLOCTEXT("DTArmyScreen", "PlaceGolden", " ({0})"), GoldenText) : FText::GetEmpty());
	AddText(Place, S.FontBody, LineFontSize, S.Muted, 2.f);
	{
		TArray<FText> Names;
		for (const int32 Group : Row.Groups)
		{
			Names.Add(GetGroupName(Group));
		}
		FFormatNamedArguments Args;
		Args.Add(TEXT("Groups"), Names.IsEmpty() ? NoGroupText : FText::Join(FText::FromString(TEXT(", ")), Names));
		AddText(FText::Format(GroupsLineFormat, Args), S.FontBody, LineFontSize, Names.IsEmpty() ? S.Muted : S.Text, 4.f);
	}
	// Canon: effective stat = base x grade x (1 + (rank number - 1) x 0.5).
	const float Multiplier = 1.f + (FMath::Max(1, Row.RankNumber) - 1) * 0.5f;
	AddText(FText::Format(NSLOCTEXT("DTArmyScreen", "RankLine", "{0} · stats ×{1}"), Row.Rank, FText::AsNumber(Multiplier)), S.FontBold, LineFontSize * 1.1f, Row.RankColor, 12.f);

	const int32 Values[3] = { Row.MaxHealth, Row.Damage, Row.Speed };
	for (int32 Index = 0; Index < Row.Grades.Num(); ++Index)
	{
		const FDTCorpseInfoGrade& Grade = Row.Grades[Index];
		UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>();
		UVerticalBox* Names = WidgetTree->ConstructWidget<UVerticalBox>();
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>();
		UTextBlock* Unit = WidgetTree->ConstructWidget<UTextBlock>();
		UTextBlock* Letter = WidgetTree->ConstructWidget<UTextBlock>();
		if (!Line || !Names || !Label || !Unit || !Letter)
		{
			continue;
		}
		UUIKitLibrary::StyleText(Label, S.FontBody, LineFontSize * 1.15f, S.Text, S);
		Label->SetText(Grade.Label);
		UUIKitLibrary::StyleText(Unit, S.FontBody, LineFontSize * 0.9f, S.Muted, S);
		Unit->SetText(StatUnits.IsValidIndex(Index) && Index < 3 ? FText::Format(StatUnits[Index], Values[Index]) : FText::GetEmpty());
		Names->AddChildToVerticalBox(Label);
		Names->AddChildToVerticalBox(Unit);
		UUIKitLibrary::StyleText(Letter, S.FontBold, GradeFontSize * 1.3f, DTArmyScreenLocal::GradeColor(Grade.Grade, S), S);
		Letter->SetText(Grade.GradeText);
		if (UHorizontalBoxSlot* NamesSlot = Line->AddChildToHorizontalBox(Names))
		{
			NamesSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
		if (UHorizontalBoxSlot* LetterSlot = Line->AddChildToHorizontalBox(Letter))
		{
			LetterSlot->SetVerticalAlignment(VAlign_Center);
		}
		if (UVerticalBoxSlot* LineSlot = DetailBox->AddChildToVerticalBox(Line))
		{
			LineSlot->SetPadding(FMargin(0.f, 12.f, 0.f, 0.f));
		}
	}
	if (UResourceBarWidget* Bar = WidgetTree->ConstructWidget<UResourceBarWidget>(UResourceBarWidget::StaticClass()))
	{
		Bar->SetBarSize(FVector2D(DetailWidth - 90.f, 12.f));
		Bar->SetShowValueText(false);
		Bar->SetBadge(Row.RankSymbol, Row.RankColor);
		Bar->SetValues(static_cast<float>(Row.Health), static_cast<float>(FMath::Max(1, Row.MaxHealth)), /*bInstant*/ true);
		if (UVerticalBoxSlot* BarSlot = DetailBox->AddChildToVerticalBox(Bar))
		{
			BarSlot->SetPadding(FMargin(0.f, 20.f, 0.f, 0.f));
		}
	}
	AddText(MakeHealthText(Row, /*bDetail*/ true),
		S.FontBody, LineFontSize, S.Muted, 6.f);
}

void UDTArmyScreenWidget::HandleCardPressed()
{
	for (int32 Place = 0; Place < CardButtons.Num(); ++Place)
	{
		if (CardButtons[Place] && CardButtons[Place]->IsPressed())
		{
			SelectPlace(Place);
			return;
		}
	}
}

// --- Group seals (W2-UI-09, "Les Sceaux") ---

UArmyComponent* UDTArmyScreenWidget::GetArmy() const
{
	return UArmyComponent::FindArmy(Commander.Get());
}

int32 UDTArmyScreenWidget::GetNumGroups() const
{
	const UArmyComponent* Army = GetArmy();
	return Army ? Army->NumGroups : 0;
}

FLinearColor UDTArmyScreenWidget::GetGroupColor(int32 Group) const
{
	return GroupColors.IsValidIndex(Group) ? GroupColors[Group] : GetStyle().Muted;
}

FText UDTArmyScreenWidget::GetGroupName(int32 Group) const
{
	return GroupNames.IsValidIndex(Group) ? GroupNames[Group] : FText::AsNumber(Group + 1);
}

UWidget* UDTArmyScreenWidget::MakeDisc(int32 Group, float Size, float FontSize)
{
	const UUIKitStyle& S = GetStyle();
	USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>();
	UBorder* Disc = WidgetTree->ConstructWidget<UBorder>();
	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>();
	if (!Box || !Disc || !Label)
	{
		return nullptr;
	}
	const bool bClear = Group == INDEX_NONE;
	Box->SetWidthOverride(Size);
	Box->SetHeightOverride(Size);
	Disc->SetBrush(UUIKitLibrary::MakeRoundedBrush(bClear ? S.Panel : GetGroupColor(Group), bClear ? S.Line : FLinearColor(0.f, 0.f, 0.f, 0.8f), 2.f, Size * 0.5f));
	Disc->SetHorizontalAlignment(HAlign_Center);
	Disc->SetVerticalAlignment(VAlign_Center);
	UUIKitLibrary::StyleText(Label, S.FontDisplay, FontSize, bClear ? S.Muted : S.Panel, S);
	Label->SetText(bClear ? FText::FromString(TEXT("×")) : GetGroupName(Group));
	Label->SetJustification(ETextJustify::Center);
	Disc->SetContent(Label);
	Box->SetContent(Disc);
	return Box;
}

void UDTArmyScreenWidget::RedrawSeals()
{
	if (!SealStrip || !WidgetTree)
	{
		return;
	}
	const UUIKitStyle& S = GetStyle();
	SealWidgets.Reset();
	const UArmyComponent* Army = GetArmy();
	const int32 NumGroups = GetNumGroups();
	SealStrip->SetHeightOverride(SealStripHeight);
	UBorder* Frame = WidgetTree->ConstructWidget<UBorder>();
	UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>();
	if (!Frame || !Line)
	{
		return;
	}
	Frame->SetBrush(UUIKitLibrary::MakeRoundedBrush(S.Panel.CopyWithNewOpacity(0.9f), S.Line, 1.f, S.SlotRadius));
	Frame->SetPadding(FMargin(22.f, 8.f));
	Frame->SetVerticalAlignment(VAlign_Center);
	Frame->SetContent(Line);
	SealStrip->SetContent(Frame);

	// One seal per group, then the clear seal; under each, its name and how many soldiers carry it.
	for (int32 Seal = 0; Seal <= NumGroups; ++Seal)
	{
		const bool bClear = Seal == NumGroups;
		UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
		UWidget* Disc = MakeDisc(bClear ? INDEX_NONE : Seal, SealSize, SealSize * 0.42f);
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>();
		if (!Column || !Disc || !Label)
		{
			continue;
		}
		if (Seal == SweepSeal)
		{
			Disc->SetRenderOpacity(0.35f);
		}
		if (UVerticalBoxSlot* DiscSlot = Column->AddChildToVerticalBox(Disc))
		{
			DiscSlot->SetHorizontalAlignment(HAlign_Center);
		}
		FFormatNamedArguments Args;
		Args.Add(TEXT("Group"), GetGroupName(Seal));
		Args.Add(TEXT("Count"), Army && !bClear ? Army->GetGroupMembers(Seal).Num() : 0);
		UUIKitLibrary::StyleText(Label, S.FontBody, LineFontSize * 0.9f, S.Muted, S);
		Label->SetText(bClear ? ClearSealText : FText::Format(SealLabelFormat, Args));
		if (UVerticalBoxSlot* LabelSlot = Column->AddChildToVerticalBox(Label))
		{
			LabelSlot->SetHorizontalAlignment(HAlign_Center);
			LabelSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 0.f));
		}
		if (UHorizontalBoxSlot* ColumnSlot = Line->AddChildToHorizontalBox(Column))
		{
			ColumnSlot->SetPadding(FMargin(0.f, 0.f, 34.f, 0.f));
			ColumnSlot->SetVerticalAlignment(VAlign_Center);
		}
		SealWidgets.Add(Disc);
	}
	if (UTextBlock* Help = WidgetTree->ConstructWidget<UTextBlock>())
	{
		UUIKitLibrary::StyleText(Help, S.FontBody, LineFontSize * 0.9f, S.Muted, S);
		Help->SetText(SealHelpText);
		Help->SetAutoWrapText(true);
		if (UHorizontalBoxSlot* HelpSlot = Line->AddChildToHorizontalBox(Help))
		{
			HelpSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			HelpSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
}

void UDTArmyScreenWidget::BeginSealSweep(int32 Seal)
{
	if (Seal < 0 || Seal > GetNumGroups())
	{
		return;
	}
	SweepSeal = Seal;
	SweepAdds = -1;
	StampedPlaces.Reset();
	if (DragGhost && WidgetTree)
	{
		DragGhost->SetContent(MakeDisc(Seal == GetNumGroups() ? INDEX_NONE : Seal, SealSize, SealSize * 0.42f));
		DragGhost->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	RedrawSeals();
}

void UDTArmyScreenWidget::StampPlace(int32 Place)
{
	UArmyComponent* Army = GetArmy();
	if (SweepSeal == INDEX_NONE || !Army || !Rows.IsValidIndex(Place) || StampedPlaces.Contains(Place))
	{
		return;
	}
	AActor* Soldier = Rows[Place].Soldier.Get();
	if (!Soldier)
	{
		return;
	}
	StampedPlaces.Add(Place);
	if (SweepSeal == GetNumGroups())
	{
		Army->ClearGroupsOf(Soldier);
	}
	else
	{
		if (SweepAdds < 0)
		{
			SweepAdds = Army->IsInGroup(Soldier, SweepSeal) ? 0 : 1;
		}
		Army->SetInGroup(Soldier, SweepSeal, SweepAdds == 1);
	}
	Refresh();
}

void UDTArmyScreenWidget::EndSealSweep()
{
	SweepSeal = INDEX_NONE;
	SweepAdds = -1;
	StampedPlaces.Reset();
	if (DragGhost)
	{
		DragGhost->SetVisibility(ESlateVisibility::Collapsed);
	}
	RedrawSeals();
}

void UDTArmyScreenWidget::ToggleGroupAt(int32 Place, int32 Group)
{
	UArmyComponent* Army = GetArmy();
	AActor* Soldier = Rows.IsValidIndex(Place) ? Rows[Place].Soldier.Get() : nullptr;
	if (!Army || !Soldier)
	{
		return;
	}
	if (Group == INDEX_NONE)
	{
		Army->ClearGroupsOf(Soldier);
	}
	else
	{
		Army->SetInGroup(Soldier, Group, !Army->IsInGroup(Soldier, Group));
	}
	Refresh();
}

void UDTArmyScreenWidget::MoveGhost(const FVector2D& ScreenPosition)
{
	if (!DragLayer || !DragGhost)
	{
		return;
	}
	if (UCanvasPanelSlot* GhostSlot = Cast<UCanvasPanelSlot>(DragGhost->Slot))
	{
		GhostSlot->SetPosition(DragLayer->GetCachedGeometry().AbsoluteToLocal(ScreenPosition));
	}
}

FReply UDTArmyScreenWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		const FVector2D Position = InMouseEvent.GetScreenSpacePosition();
		for (int32 Seal = 0; Seal < SealWidgets.Num(); ++Seal)
		{
			if (SealWidgets[Seal] && SealWidgets[Seal]->GetCachedGeometry().IsUnderLocation(Position))
			{
				BeginSealSweep(Seal);
				MoveGhost(Position);
				return FReply::Handled().CaptureMouse(TakeWidget());
			}
		}
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UDTArmyScreenWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (SweepSeal == INDEX_NONE)
	{
		return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
	}
	const FVector2D Position = InMouseEvent.GetScreenSpacePosition();
	MoveGhost(Position);
	// Every card the seal passes over is stamped once.
	for (int32 Place = 0; Place < CardButtons.Num(); ++Place)
	{
		if (CardButtons[Place] && CardButtons[Place]->GetCachedGeometry().IsUnderLocation(Position))
		{
			StampPlace(Place);
			break;
		}
	}
	return FReply::Handled();
}

FReply UDTArmyScreenWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (SweepSeal != INDEX_NONE && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		EndSealSweep();
		return FReply::Handled().ReleaseMouseCapture();
	}
	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}
