#include "DTCorpseInfoWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "UIKitLibrary.h"
#include "UIKitStyle.h"

void UDTCorpseInfoWidget::BuildDefaultLayout()
{
	Frame = MakeWidget<UBorder>(TEXT("Frame"));
	UVerticalBox* Column = MakeWidget<UVerticalBox>(TEXT("Column"));
	NameText = MakeWidget<UTextBlock>(TEXT("NameText"));
	RankText = MakeWidget<UTextBlock>(TEXT("RankText"));
	GradesBox = MakeWidget<UHorizontalBox>(TEXT("GradesBox"));
	CostText = MakeWidget<UTextBlock>(TEXT("CostText"));
	if (!Frame || !Column || !NameText || !RankText || !GradesBox || !CostText)
	{
		return;
	}
	WidgetTree->RootWidget = Frame;
	Frame->SetPadding(FMargin(10.f, 6.f));
	Frame->SetContent(Column);
	for (UWidget* Line : TArray<UWidget*>{ NameText, RankText, GradesBox, CostText })
	{
		if (UVerticalBoxSlot* LineSlot = Column->AddChildToVerticalBox(Line))
		{
			LineSlot->SetHorizontalAlignment(HAlign_Center);
			LineSlot->SetPadding(FMargin(0.f, 1.f));
		}
	}
	NameText->SetJustification(ETextJustify::Center);
	RankText->SetJustification(ETextJustify::Center);
	CostText->SetJustification(ETextJustify::Center);
}

void UDTCorpseInfoWidget::ApplyStyle()
{
	Refresh();
}

void UDTCorpseInfoWidget::SetInfo(const FDTCorpseInfo& InInfo)
{
	Info = InInfo;
	Refresh();
}

void UDTCorpseInfoWidget::Refresh()
{
	const UUIKitStyle& S = GetStyle();
	if (Frame)
	{
		// Canon: a gold outline for an elite.
		Frame->SetBrush(UUIKitLibrary::MakeRoundedBrush(S.Panel.CopyWithNewOpacity(0.85f), Info.bElite ? S.Gold : S.Line, Info.bElite ? S.FrameWidth * 1.5f : S.FrameWidth, S.SlotRadius));
	}
	if (NameText)
	{
		UUIKitLibrary::StyleText(NameText, S.FontDisplay, NameFontSize, S.Text, S);
		NameText->SetText(Info.Name);
		NameText->SetVisibility(Info.Name.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	if (RankText)
	{
		UUIKitLibrary::StyleText(RankText, S.FontBold, LineFontSize, Info.RankColor, S);
		RankText->SetText(Info.Rank);
	}
	if (GradesBox)
	{
		GradesBox->ClearChildren();
		for (int32 Index = 0; Index < Info.Grades.Num(); ++Index)
		{
			const FDTCorpseInfoGrade& Grade = Info.Grades[Index];
			UTextBlock* Label = NewObject<UTextBlock>(this);
			UTextBlock* Value = NewObject<UTextBlock>(this);
			UUIKitLibrary::StyleText(Label, S.FontBody, LineFontSize, S.Muted, S);
			// S reads gold, A plain, B dim.
			const FLinearColor GradeColor = Grade.Grade == EStatGrade::S ? S.Gold : (Grade.Grade == EStatGrade::B ? S.Muted : S.Text);
			UUIKitLibrary::StyleText(Value, S.FontBold, LineFontSize, GradeColor, S);
			Label->SetText(Grade.Label);
			Value->SetText(Grade.GradeText);
			if (UHorizontalBoxSlot* LabelSlot = GradesBox->AddChildToHorizontalBox(Label))
			{
				LabelSlot->SetPadding(FMargin(Index > 0 ? 10.f : 0.f, 0.f, 3.f, 0.f));
			}
			GradesBox->AddChildToHorizontalBox(Value);
		}
	}
	if (CostText)
	{
		UUIKitLibrary::StyleText(CostText, S.FontBody, LineFontSize, S.Cyan, S);
		CostText->SetText(Info.CostLine);
		CostText->SetVisibility(Info.CostLine.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}
