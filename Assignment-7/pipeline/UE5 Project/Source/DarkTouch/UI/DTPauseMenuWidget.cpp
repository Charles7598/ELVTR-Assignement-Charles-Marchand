#include "DTPauseMenuWidget.h"
#include "DTGameUserSettings.h"
#include "DTPlayerController.h"
#include "DTPlayerCharacter.h"
#include "DTPlayerConfig.h"
#include "DTEnemyCharacter.h"
#include "ArmyComponent.h"
#include "HealthComponent.h"
#include "ResourcePoolComponent.h"
#include "UIKitLibrary.h"
#include "UIKitStyle.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Sound/SoundBase.h"

namespace DTPauseMenuLocal
{
	constexpr int32 MainPageIndex = 0;
	constexpr int32 SettingsPageIndex = 1;
	constexpr int32 DebugPageIndex = 2;
	constexpr int32 ControlsPageIndex = 3;
}

// --- Layout ---

void UDTPauseMenuWidget::BuildDefaultLayout()
{
	UOverlay* Root = MakeWidget<UOverlay>(TEXT("Root"));
	Dim = MakeWidget<UImage>(TEXT("Dim"));
	Panel = MakeWidget<UBorder>(TEXT("Panel"));
	USizeBox* PanelSize = MakeWidget<USizeBox>(TEXT("PanelSize"));
	UVerticalBox* PanelBox = MakeWidget<UVerticalBox>(TEXT("PanelBox"));
	Title = MakeWidget<UTextBlock>(TEXT("Title"));
	Pages = MakeWidget<UWidgetSwitcher>(TEXT("Pages"));
	UVerticalBox* MainPage = MakeWidget<UVerticalBox>(TEXT("MainPage"));
	UVerticalBox* SettingsPage = MakeWidget<UVerticalBox>(TEXT("SettingsPage"));
	UVerticalBox* DebugPage = MakeWidget<UVerticalBox>(TEXT("DebugPage"));
	UVerticalBox* ControlsPage = MakeWidget<UVerticalBox>(TEXT("ControlsPage"));
	if (!Root || !Dim || !Panel || !PanelSize || !PanelBox || !Title || !Pages || !MainPage || !SettingsPage || !DebugPage || !ControlsPage)
	{
		return;
	}
	WidgetTree->RootWidget = Root;

	if (UOverlaySlot* DimSlot = Root->AddChildToOverlay(Dim))
	{
		DimSlot->SetHorizontalAlignment(HAlign_Fill);
		DimSlot->SetVerticalAlignment(VAlign_Fill);
	}
	if (UOverlaySlot* PanelSlot = Root->AddChildToOverlay(PanelSize))
	{
		PanelSlot->SetHorizontalAlignment(HAlign_Center);
		PanelSlot->SetVerticalAlignment(VAlign_Center);
	}
	PanelSize->SetWidthOverride(PanelWidth);
	PanelSize->SetContent(Panel);
	Panel->SetPadding(PanelPadding);
	Panel->SetContent(PanelBox);

	if (UVerticalBoxSlot* TitleSlot = PanelBox->AddChildToVerticalBox(Title))
	{
		TitleSlot->SetHorizontalAlignment(HAlign_Center);
		TitleSlot->SetPadding(FMargin(0.f, 0.f, 0.f, RowGap * 2.f));
	}
	PanelBox->AddChildToVerticalBox(Pages);
	Pages->AddChild(MainPage);
	Pages->AddChild(SettingsPage);
	Pages->AddChild(DebugPage);
	Pages->AddChild(ControlsPage);

	if (UButton* Continue = MakeMenuButton(MainPage, TEXT("Continue"), ContinueLabel))
	{
		Continue->OnClicked.AddDynamic(this, &UDTPauseMenuWidget::HandleContinueClicked);
	}
	if (UButton* Controls = MakeMenuButton(MainPage, TEXT("Controls"), ControlsLabel))
	{
		Controls->OnClicked.AddDynamic(this, &UDTPauseMenuWidget::HandleControlsClicked);
	}

	// The controls page: an intro line, then one row per action (label left, keys right), then Back / Play.
	ControlsIntroText = MakeWidget<UTextBlock>(TEXT("ControlsIntro"));
	if (ControlsIntroText)
	{
		ControlsIntroText->SetText(ControlsIntro);
		ControlsIntroText->SetAutoWrapText(true);
		ControlsIntroText->SetJustification(ETextJustify::Center);
		ControlsIntroText->SetVisibility(ControlsIntro.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		if (UVerticalBoxSlot* IntroSlot = ControlsPage->AddChildToVerticalBox(ControlsIntroText))
		{
			IntroSlot->SetPadding(FMargin(0.f, 0.f, 0.f, RowGap));
		}
	}
	for (int32 RowIndex = 0; RowIndex < ControlsRows.Num(); ++RowIndex)
	{
		UHorizontalBox* Row = MakeWidget<UHorizontalBox>(*FString::Printf(TEXT("ControlsRow%d"), RowIndex));
		UTextBlock* LabelText = MakeWidget<UTextBlock>(*FString::Printf(TEXT("ControlsRow%d_Label"), RowIndex));
		USizeBox* KeysSize = MakeWidget<USizeBox>(*FString::Printf(TEXT("ControlsRow%d_KeysSize"), RowIndex));
		UTextBlock* KeysText = MakeWidget<UTextBlock>(*FString::Printf(TEXT("ControlsRow%d_Keys"), RowIndex));
		if (!Row || !LabelText || !KeysSize || !KeysText)
		{
			continue;
		}
		LabelText->SetText(ControlsRows[RowIndex].Label);
		RowTexts.Add(LabelText);
		AccentTexts.Add(KeysText);
		ControlsKeyTexts.Add(KeysText);
		KeysText->SetJustification(ETextJustify::Right);
		KeysText->SetAutoWrapText(true);
		if (UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(LabelText))
		{
			LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			LabelSlot->SetVerticalAlignment(VAlign_Center);
		}
		KeysSize->SetWidthOverride(ControlsKeysWidth);
		KeysSize->SetContent(KeysText);
		if (UHorizontalBoxSlot* KeysSlot = Row->AddChildToHorizontalBox(KeysSize))
		{
			KeysSlot->SetVerticalAlignment(VAlign_Center);
		}
		if (UVerticalBoxSlot* BoxSlot = ControlsPage->AddChildToVerticalBox(Row))
		{
			BoxSlot->SetPadding(FMargin(0.f, RowGap * 0.25f));
		}
	}
	if (UButton* ControlsBack = MakeMenuButton(ControlsPage, TEXT("ControlsBack"), BackLabel))
	{
		ControlsBack->OnClicked.AddDynamic(this, &UDTPauseMenuWidget::HandleBackClicked);
		ControlsBackButton = ControlsBack;
		ControlsBackText = Cast<UTextBlock>(ControlsBack->GetContent());
		if (UVerticalBoxSlot* BackSlot = Cast<UVerticalBoxSlot>(ControlsBack->GetParent() ? ControlsBack->GetParent()->Slot : nullptr))
		{
			BackSlot->SetPadding(FMargin(0.f, RowGap, 0.f, 0.f));
		}
	}
	if (UButton* Settings = MakeMenuButton(MainPage, TEXT("Settings"), SettingsLabel))
	{
		Settings->OnClicked.AddDynamic(this, &UDTPauseMenuWidget::HandleSettingsClicked);
	}
	DebugButton = MakeMenuButton(MainPage, TEXT("Debug"), DebugLabel);
	if (DebugButton)
	{
		DebugButton->OnClicked.AddDynamic(this, &UDTPauseMenuWidget::HandleDebugClicked);
	}
	if (UButton* Quit = MakeMenuButton(MainPage, TEXT("Quit"), QuitLabel))
	{
		Quit->OnClicked.AddDynamic(this, &UDTPauseMenuWidget::HandleQuitClicked);
	}

	AddSliderRow(SettingsPage, TEXT("Sensitivity"), SensitivityLabel, SensitivitySlider, SensitivityValue);
	AddSliderRow(SettingsPage, TEXT("Volume"), VolumeLabel, VolumeSlider, VolumeValue);
	AddCycleRow(SettingsPage, TEXT("Quality"), QualityLabel, QualityButton, QualityValue);
	AddCycleRow(SettingsPage, TEXT("Display"), DisplayModeLabel, DisplayButton, DisplayValue);
	if (SensitivitySlider)
	{
		SensitivitySlider->SetMinValue(MinSensitivity);
		SensitivitySlider->SetMaxValue(MaxSensitivity);
		SensitivitySlider->OnValueChanged.AddDynamic(this, &UDTPauseMenuWidget::HandleSensitivityChanged);
	}
	if (VolumeSlider)
	{
		VolumeSlider->OnValueChanged.AddDynamic(this, &UDTPauseMenuWidget::HandleVolumeChanged);
	}
	if (QualityButton)
	{
		QualityButton->OnClicked.AddDynamic(this, &UDTPauseMenuWidget::HandleQualityClicked);
	}
	if (DisplayButton)
	{
		DisplayButton->OnClicked.AddDynamic(this, &UDTPauseMenuWidget::HandleDisplayClicked);
	}
	if (UButton* Back = MakeMenuButton(SettingsPage, TEXT("Back"), BackLabel))
	{
		Back->OnClicked.AddDynamic(this, &UDTPauseMenuWidget::HandleBackClicked);
	}

	// The Debug page: one button per action, the rank of the next summoned soldier, a status line.
	struct FDebugAction { const TCHAR* Name; FText Label; FName Handler; };
	const FDebugAction BeforeRank[] = {
		{ TEXT("DebugHeal"), DebugHealLabel, GET_FUNCTION_NAME_CHECKED(UDTPauseMenuWidget, HandleDebugHealClicked) },
		{ TEXT("DebugSpirit"), DebugSpiritLabel, GET_FUNCTION_NAME_CHECKED(UDTPauseMenuWidget, HandleDebugSpiritClicked) },
		{ TEXT("DebugSouls"), DebugSoulsLabel, GET_FUNCTION_NAME_CHECKED(UDTPauseMenuWidget, HandleDebugSoulsClicked) } };
	const FDebugAction AfterRank[] = {
		{ TEXT("DebugSummon"), DebugSummonLabel, GET_FUNCTION_NAME_CHECKED(UDTPauseMenuWidget, HandleDebugSummonClicked) },
		{ TEXT("DebugCooldowns"), DebugCooldownsLabel, GET_FUNCTION_NAME_CHECKED(UDTPauseMenuWidget, HandleDebugCooldownsClicked) },
		{ TEXT("DebugKill"), DebugKillLabel, GET_FUNCTION_NAME_CHECKED(UDTPauseMenuWidget, HandleDebugKillClicked) },
		{ TEXT("DebugResetEnemies"), DebugResetEnemiesLabel, GET_FUNCTION_NAME_CHECKED(UDTPauseMenuWidget, HandleDebugResetEnemiesClicked) } };
	auto AddActions = [this, DebugPage](TConstArrayView<FDebugAction> Actions)
	{
		for (const FDebugAction& Action : Actions)
		{
			if (UButton* Button = MakeMenuButton(DebugPage, Action.Name, Action.Label, DebugButtonHeight))
			{
				FScriptDelegate Delegate;
				Delegate.BindUFunction(this, Action.Handler);
				Button->OnClicked.Add(Delegate);
				if (Action.Handler == GET_FUNCTION_NAME_CHECKED(UDTPauseMenuWidget, HandleDebugSpiritClicked))
				{
					DebugSpiritText = Cast<UTextBlock>(Button->GetContent()); // Its amount is written when the page opens.
				}
			}
		}
	};
	AddActions(BeforeRank);
	AddCycleRow(DebugPage, TEXT("DebugRank"), DebugRankLabel, DebugRankButton, DebugRankValue);
	if (DebugRankButton)
	{
		DebugRankButton->OnClicked.AddDynamic(this, &UDTPauseMenuWidget::HandleDebugRankClicked);
	}
	AddActions(AfterRank);
	DebugStatusText = MakeWidget<UTextBlock>(TEXT("DebugStatus"));
	if (DebugStatusText)
	{
		DebugStatusText->SetJustification(ETextJustify::Center);
		RowTexts.Add(DebugStatusText);
		if (UVerticalBoxSlot* StatusSlot = DebugPage->AddChildToVerticalBox(DebugStatusText))
		{
			StatusSlot->SetHorizontalAlignment(HAlign_Center);
			StatusSlot->SetPadding(FMargin(0.f, RowGap * 0.5f));
		}
	}
	if (UButton* Back = MakeMenuButton(DebugPage, TEXT("DebugBack"), BackLabel))
	{
		Back->OnClicked.AddDynamic(this, &UDTPauseMenuWidget::HandleBackClicked);
	}
	RefreshDebugPage();
}

UTextBlock* UDTPauseMenuWidget::MakeButtonText(UButton* Button, const TCHAR* Name, const FText& Label)
{
	UTextBlock* Text = MakeWidget<UTextBlock>(*FString::Printf(TEXT("%s_Text"), Name));
	if (Button && Text)
	{
		Text->SetText(Label);
		Button->SetContent(Text);
		ButtonTexts.Add(Text);
	}
	return Text;
}

UButton* UDTPauseMenuWidget::MakeMenuButton(UVerticalBox* Page, const TCHAR* Name, const FText& Label, float Height)
{
	USizeBox* Size = MakeWidget<USizeBox>(*FString::Printf(TEXT("%s_Size"), Name));
	UButton* Button = MakeWidget<UButton>(*FString::Printf(TEXT("%s_Button"), Name));
	if (!Page || !Size || !Button)
	{
		return nullptr;
	}
	Size->SetHeightOverride(Height > 0.f ? Height : ButtonHeight);
	Size->SetContent(Button);
	MakeButtonText(Button, Name, Label);
	AllButtons.Add(Button);
	if (UVerticalBoxSlot* BoxSlot = Page->AddChildToVerticalBox(Size))
	{
		BoxSlot->SetPadding(FMargin(0.f, RowGap * 0.5f));
	}
	return Button;
}

void UDTPauseMenuWidget::AddSliderRow(UVerticalBox* Page, const TCHAR* Name, const FText& Label, TObjectPtr<USlider>& OutSlider, TObjectPtr<UTextBlock>& OutValue)
{
	UHorizontalBox* Row = MakeWidget<UHorizontalBox>(*FString::Printf(TEXT("%s_Row"), Name));
	UTextBlock* LabelText = MakeWidget<UTextBlock>(*FString::Printf(TEXT("%s_Label"), Name));
	USizeBox* ControlSize = MakeWidget<USizeBox>(*FString::Printf(TEXT("%s_ControlSize"), Name));
	USizeBox* ValueSize = MakeWidget<USizeBox>(*FString::Printf(TEXT("%s_ValueSize"), Name));
	OutSlider = MakeWidget<USlider>(*FString::Printf(TEXT("%s_Slider"), Name));
	OutValue = MakeWidget<UTextBlock>(*FString::Printf(TEXT("%s_Value"), Name));
	if (!Page || !Row || !LabelText || !ControlSize || !ValueSize || !OutSlider || !OutValue)
	{
		return;
	}
	LabelText->SetText(Label);
	RowTexts.Add(LabelText);
	RowTexts.Add(OutValue);
	if (UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(LabelText))
	{
		LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		LabelSlot->SetVerticalAlignment(VAlign_Center);
	}
	ControlSize->SetWidthOverride(ControlWidth - ValueWidth);
	ControlSize->SetContent(OutSlider);
	if (UHorizontalBoxSlot* ControlSlot = Row->AddChildToHorizontalBox(ControlSize))
	{
		ControlSlot->SetVerticalAlignment(VAlign_Center);
	}
	ValueSize->SetWidthOverride(ValueWidth);
	ValueSize->SetContent(OutValue);
	OutValue->SetJustification(ETextJustify::Right);
	if (UHorizontalBoxSlot* ValueSlot = Row->AddChildToHorizontalBox(ValueSize))
	{
		ValueSlot->SetVerticalAlignment(VAlign_Center);
	}
	if (UVerticalBoxSlot* BoxSlot = Page->AddChildToVerticalBox(Row))
	{
		BoxSlot->SetPadding(FMargin(0.f, RowGap * 0.5f));
	}
}

void UDTPauseMenuWidget::AddCycleRow(UVerticalBox* Page, const TCHAR* Name, const FText& Label, TObjectPtr<UButton>& OutButton, TObjectPtr<UTextBlock>& OutValue)
{
	UHorizontalBox* Row = MakeWidget<UHorizontalBox>(*FString::Printf(TEXT("%s_Row"), Name));
	UTextBlock* LabelText = MakeWidget<UTextBlock>(*FString::Printf(TEXT("%s_Label"), Name));
	USizeBox* ControlSize = MakeWidget<USizeBox>(*FString::Printf(TEXT("%s_ControlSize"), Name));
	OutButton = MakeWidget<UButton>(*FString::Printf(TEXT("%s_Button"), Name));
	if (!Page || !Row || !LabelText || !ControlSize || !OutButton)
	{
		return;
	}
	LabelText->SetText(Label);
	RowTexts.Add(LabelText);
	AllButtons.Add(OutButton);
	OutValue = MakeButtonText(OutButton, Name, FText::GetEmpty());
	if (UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(LabelText))
	{
		LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		LabelSlot->SetVerticalAlignment(VAlign_Center);
	}
	ControlSize->SetWidthOverride(ControlWidth);
	ControlSize->SetContent(OutButton);
	Row->AddChildToHorizontalBox(ControlSize);
	if (UVerticalBoxSlot* BoxSlot = Page->AddChildToVerticalBox(Row))
	{
		BoxSlot->SetPadding(FMargin(0.f, RowGap * 0.5f));
	}
}

void UDTPauseMenuWidget::ApplyStyle()
{
	const UUIKitStyle& S = GetStyle();
	if (Dim)
	{
		Dim->SetBrush(UUIKitLibrary::MakeRoundedBrush(S.Ink.CopyWithNewOpacity(DimOpacity), FLinearColor::Transparent, 0.f, 0.f));
	}
	if (Panel)
	{
		Panel->SetBrush(UUIKitLibrary::MakeRoundedBrush(S.Panel, S.GoldDim, S.FrameWidth, S.SlotRadius));
	}
	UUIKitLibrary::StyleText(Title, S.FontDisplay, TitleFontSize, S.Text, S);

	for (UButton* Button : AllButtons)
	{
		if (Button)
		{
			FButtonStyle ButtonStyle = Button->GetStyle();
			ButtonStyle.SetNormal(UUIKitLibrary::MakeRoundedBrush(S.Panel2, S.Line, S.FrameWidth, S.SlotRadius));
			ButtonStyle.SetHovered(UUIKitLibrary::MakeRoundedBrush(S.Panel2, S.Gold, S.FrameWidth, S.SlotRadius));
			ButtonStyle.SetPressed(UUIKitLibrary::MakeRoundedBrush(S.SlotBackground, S.Gold, S.FrameWidth, S.SlotRadius));
			Button->SetStyle(ButtonStyle);
		}
	}
	for (UTextBlock* Text : ButtonTexts)
	{
		UUIKitLibrary::StyleText(Text, S.FontDisplay, ButtonFontSize, S.Text, S);
	}
	for (UTextBlock* Text : RowTexts)
	{
		UUIKitLibrary::StyleText(Text, S.FontBody, RowFontSize, S.Text, S);
	}
	for (UTextBlock* Text : AccentTexts)
	{
		UUIKitLibrary::StyleText(Text, S.FontBody, RowFontSize, S.Cyan, S);
	}
	UUIKitLibrary::StyleText(ControlsIntroText, S.FontBody, RowFontSize, S.Muted, S);
	for (USlider* Slider : TArray<USlider*>{ SensitivitySlider, VolumeSlider })
	{
		if (Slider)
		{
			Slider->SetSliderBarColor(S.Line);
			Slider->SetSliderHandleColor(S.Cyan);
		}
	}
}

void UDTPauseMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);
	if (bSettingsOnly)
	{
		ShowSettingsPage();
	}
	else
	{
		ShowMainPage();
	}
	RefreshSettingsDisplay();
}

// --- Pages ---

void UDTPauseMenuWidget::ShowMainPage()
{
	bControlsFirstRun = false;
	if (Pages)
	{
		Pages->SetActiveWidgetIndex(DTPauseMenuLocal::MainPageIndex);
	}
	if (Title)
	{
		Title->SetText(TitleLabel);
	}
	if (DebugButton && DebugButton->GetParent())
	{
		DebugButton->GetParent()->SetVisibility(bShowDebugPage ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

void UDTPauseMenuWidget::ShowDebugPage()
{
	if (!bShowDebugPage)
	{
		return;
	}
	RefreshDebugPage();
	SetDebugStatus(FText::GetEmpty());
	if (Pages)
	{
		Pages->SetActiveWidgetIndex(DTPauseMenuLocal::DebugPageIndex);
	}
	if (Title)
	{
		Title->SetText(DebugLabel);
	}
}

bool UDTPauseMenuWidget::IsDebugPageShown() const
{
	return Pages && Pages->GetActiveWidgetIndex() == DTPauseMenuLocal::DebugPageIndex;
}

void UDTPauseMenuWidget::ShowControlsPage(bool bFirstRunCard)
{
	bControlsFirstRun = bFirstRunCard;
	RefreshControlsPage();
	if (ControlsBackText)
	{
		ControlsBackText->SetText(bFirstRunCard ? PlayLabel : BackLabel);
	}
	if (ControlsBackButton)
	{
		ControlsBackButton->SetIsEnabled(true);
	}
	if (Pages)
	{
		Pages->SetActiveWidgetIndex(DTPauseMenuLocal::ControlsPageIndex);
	}
	if (Title)
	{
		Title->SetText(ControlsLabel);
	}
}

bool UDTPauseMenuWidget::IsControlsPageShown() const
{
	return Pages && Pages->GetActiveWidgetIndex() == DTPauseMenuLocal::ControlsPageIndex;
}

TArray<FText> UDTPauseMenuWidget::GetControlsKeys() const
{
	const ADTPlayerController* Controller = Cast<ADTPlayerController>(GetOwningPlayer());
	const ADTPlayerCharacter* Player = GetDebugPlayer();
	const UDTInputConfig* Input = Player && Player->PlayerConfig ? Player->PlayerConfig->Input.Get() : nullptr;
	const EDTKeyboardLayoutMode Mode = Input ? Input->LayoutMode : EDTKeyboardLayoutMode::Auto;
	const FKey PauseKey = Controller ? Controller->PauseKey : EKeys::Escape;
	TArray<FText> Keys;
	for (const FDTControlsRow& Row : ControlsRows)
	{
		Keys.Add(DTControlsCard::GetRowKeys(Row, Input, Mode, PauseKey));
	}
	return Keys;
}

void UDTPauseMenuWidget::RefreshControlsPage()
{
	const TArray<FText> Keys = GetControlsKeys();
	for (int32 Index = 0; Index < ControlsKeyTexts.Num() && Index < Keys.Num(); ++Index)
	{
		if (ControlsKeyTexts[Index])
		{
			ControlsKeyTexts[Index]->SetText(Keys[Index]);
		}
	}
}

bool UDTPauseMenuWidget::CanLeaveFirstRunCard() const
{
	const ADTPlayerController* Controller = Cast<ADTPlayerController>(GetOwningPlayer());
	return !Controller || !Controller->IsWarmingUpEffects();
}

void UDTPauseMenuWidget::RefreshFirstRunButton()
{
	if (!IsFirstRunCard())
	{
		return;
	}
	const bool bReady = CanLeaveFirstRunCard();
	if (ControlsBackText)
	{
		ControlsBackText->SetText(bReady ? PlayLabel : PreparingLabel);
	}
	if (ControlsBackButton)
	{
		ControlsBackButton->SetIsEnabled(bReady);
	}
}

void UDTPauseMenuWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	RefreshFirstRunButton();
}

void UDTPauseMenuWidget::HandleControlsClicked()
{
	PlayClick();
	ShowControlsPage(/*bFirstRunCard*/ false);
}

void UDTPauseMenuWidget::ShowSettingsPage()
{
	RefreshSettingsDisplay();
	if (Pages)
	{
		Pages->SetActiveWidgetIndex(DTPauseMenuLocal::SettingsPageIndex);
	}
	if (Title)
	{
		Title->SetText(SettingsTitleLabel);
	}
}

bool UDTPauseMenuWidget::IsSettingsPageShown() const
{
	return Pages && Pages->GetActiveWidgetIndex() == DTPauseMenuLocal::SettingsPageIndex;
}

bool UDTPauseMenuWidget::GoBack()
{
	if (bSettingsOnly)
	{
		SaveSettings();
		RemoveFromParent();
		OnSettingsOnlyClosed.Broadcast();
		return true;
	}
	if (IsSettingsPageShown())
	{
		SaveSettings();
	}
	else if (IsControlsPageShown())
	{
		if (bControlsFirstRun)
		{
			return false; // The first-run card has no main page behind it: the controller closes the menu.
		}
	}
	else if (!IsDebugPageShown())
	{
		return false;
	}
	ShowMainPage();
	return true;
}

// --- Buttons ---

void UDTPauseMenuWidget::PlayClick() const
{
	if (ClickSound)
	{
		UGameplayStatics::PlaySound2D(this, ClickSound);
	}
}

void UDTPauseMenuWidget::HandleContinueClicked()
{
	PlayClick();
	if (ADTPlayerController* Controller = Cast<ADTPlayerController>(GetOwningPlayer()))
	{
		Controller->ClosePauseMenu();
	}
}

void UDTPauseMenuWidget::HandleSettingsClicked()
{
	PlayClick();
	ShowSettingsPage();
}

void UDTPauseMenuWidget::HandleDebugClicked()
{
	PlayClick();
	ShowDebugPage();
}

void UDTPauseMenuWidget::HandleQuitClicked()
{
	PlayClick();
	SaveSettings();
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, /*bIgnorePlatformRestrictions*/ false);
}

void UDTPauseMenuWidget::HandleBackClicked()
{
	if (IsFirstRunCard() && !CanLeaveFirstRunCard())
	{
		return;
	}
	PlayClick();
	if (!GoBack())
	{
		// Nothing behind this page (the first-run card's Play): the game starts.
		if (ADTPlayerController* Controller = Cast<ADTPlayerController>(GetOwningPlayer()))
		{
			Controller->ClosePauseMenu();
		}
	}
}

// --- Settings ---

void UDTPauseMenuWidget::RefreshSettingsDisplay()
{
	const UDTGameUserSettings* Settings = UDTGameUserSettings::Get();
	if (!Settings)
	{
		return;
	}
	if (SensitivitySlider)
	{
		SensitivitySlider->SetValue(Settings->GetMouseSensitivity());
	}
	if (SensitivityValue)
	{
		FNumberFormattingOptions TwoDecimals;
		TwoDecimals.SetMinimumFractionalDigits(2).SetMaximumFractionalDigits(2);
		SensitivityValue->SetText(FText::AsNumber(Settings->GetMouseSensitivity(), &TwoDecimals));
	}
	if (VolumeSlider)
	{
		VolumeSlider->SetValue(Settings->GetMasterVolume());
	}
	if (VolumeValue)
	{
		VolumeValue->SetText(FText::AsPercent(Settings->GetMasterVolume()));
	}
	if (QualityValue)
	{
		const int32 Level = Settings->GetOverallScalabilityLevel();
		QualityValue->SetText(QualityNames.IsValidIndex(Level) ? QualityNames[Level] : CustomQualityName);
	}
	if (DisplayValue)
	{
		DisplayValue->SetText(Settings->GetFullscreenMode() == EWindowMode::Windowed ? WindowedName : FullscreenName);
	}
}

void UDTPauseMenuWidget::HandleSensitivityChanged(float Value)
{
	if (UDTGameUserSettings* Settings = UDTGameUserSettings::Get())
	{
		Settings->SetMouseSensitivity(Value);
		RefreshSettingsDisplay();
	}
}

void UDTPauseMenuWidget::HandleVolumeChanged(float Value)
{
	if (UDTGameUserSettings* Settings = UDTGameUserSettings::Get())
	{
		Settings->SetMasterVolume(Value);
		Settings->ApplyMasterVolume(GetWorld());
		RefreshSettingsDisplay();
	}
}

void UDTPauseMenuWidget::HandleQualityClicked()
{
	PlayClick();
	UDTGameUserSettings* Settings = UDTGameUserSettings::Get();
	if (!Settings || QualityNames.Num() == 0)
	{
		return;
	}
	Settings->SetOverallScalabilityLevel((Settings->GetOverallScalabilityLevel() + 1) % QualityNames.Num());
	Settings->ApplyNonResolutionSettings();
	RefreshSettingsDisplay();
}

void UDTPauseMenuWidget::HandleDisplayClicked()
{
	PlayClick();
	UDTGameUserSettings* Settings = UDTGameUserSettings::Get();
	if (!Settings)
	{
		return;
	}
	Settings->SetFullscreenMode(Settings->GetFullscreenMode() == EWindowMode::Windowed ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
	// Inside the editor the window belongs to the editor: the choice is kept and applies in the real game.
	if (!GIsEditor)
	{
		Settings->ApplyResolutionSettings(false);
	}
	RefreshSettingsDisplay();
}

void UDTPauseMenuWidget::SaveSettings() const
{
	if (UDTGameUserSettings* Settings = UDTGameUserSettings::Get())
	{
		Settings->SaveSettings();
	}
}

// --- Debug page ---

ADTPlayerCharacter* UDTPauseMenuWidget::GetDebugPlayer() const
{
	return Cast<ADTPlayerCharacter>(GetOwningPlayerPawn());
}

FText UDTPauseMenuWidget::GetDebugStatus() const
{
	return DebugStatusText ? DebugStatusText->GetText() : FText::GetEmpty();
}

void UDTPauseMenuWidget::SetDebugStatus(const FText& Status)
{
	if (DebugStatusText)
	{
		DebugStatusText->SetText(Status);
	}
}

void UDTPauseMenuWidget::RefreshDebugPage()
{
	if (DebugRankValue)
	{
		DebugRankValue->SetText(StaticEnum<EDTRank>()->GetDisplayNameTextByValue(static_cast<int64>(DebugRank)));
	}
	const ADTPlayerCharacter* Player = GetDebugPlayer();
	if (DebugSpiritText)
	{
		DebugSpiritText->SetText(FText::Format(DebugSpiritLabel, Player && Player->PlayerConfig ? Player->PlayerConfig->DebugSpiritAmount : 0));
	}
}

void UDTPauseMenuWidget::DebugHeal()
{
	ADTPlayerCharacter* Player = GetDebugPlayer();
	const UHealthComponent* PlayerHealth = Player ? Player->GetHealth() : nullptr;
	if (!PlayerHealth)
	{
		return;
	}
	Player->DebugRevive();
	SetDebugStatus(FText::Format(DebugHealStatus, PlayerHealth->GetHealth(), PlayerHealth->GetMaxHealth()));
}

void UDTPauseMenuWidget::DebugGiveSpirit()
{
	ADTPlayerCharacter* Player = GetDebugPlayer();
	const UResourcePoolComponent* Spirit = Player ? Player->GetSpirit() : nullptr;
	if (!Spirit || !Player->PlayerConfig)
	{
		return;
	}
	Player->DebugGiveSpirit(Player->PlayerConfig->DebugSpiritAmount);
	SetDebugStatus(FText::Format(DebugSpiritStatus, Spirit->GetValue(), Spirit->GetMaxValue()));
}

void UDTPauseMenuWidget::DebugFillSouls()
{
	ADTPlayerCharacter* Player = GetDebugPlayer();
	const UResourcePoolComponent* Souls = Player ? Player->GetSouls() : nullptr;
	if (!Souls)
	{
		return;
	}
	Player->DebugFillSouls();
	SetDebugStatus(FText::Format(DebugSoulsStatus, Souls->GetValue(), Souls->GetMaxValue()));
}

void UDTPauseMenuWidget::DebugCycleRank()
{
	DebugRank = static_cast<EDTRank>((static_cast<int32>(DebugRank) + 1) % (static_cast<int32>(EDTRank::General) + 1));
	RefreshDebugPage();
}

void UDTPauseMenuWidget::DebugSummonSoldier()
{
	ADTPlayerCharacter* Player = GetDebugPlayer();
	const UArmyComponent* Army = Player ? Player->GetArmy() : nullptr;
	if (!Army)
	{
		return;
	}
	if (Army->IsFull())
	{
		SetDebugStatus(DebugArmyFullStatus);
		return;
	}
	if (Player->DebugSummonSoldier(DebugRank))
	{
		SetDebugStatus(FText::Format(DebugSummonStatus, StaticEnum<EDTRank>()->GetDisplayNameTextByValue(static_cast<int64>(DebugRank)),
			Army->GetNumMembers(), Army->MaxMembers));
	}
}

void UDTPauseMenuWidget::DebugResetCooldowns()
{
	if (ADTPlayerCharacter* Player = GetDebugPlayer())
	{
		Player->DebugResetCooldowns();
		SetDebugStatus(DebugCooldownsStatus);
	}
}

void UDTPauseMenuWidget::DebugKillEnemies()
{
	if (ADTPlayerCharacter* Player = GetDebugPlayer(); Player && Player->PlayerConfig)
	{
		SetDebugStatus(FText::Format(DebugKillStatus, Player->DebugKillEnemies(Player->PlayerConfig->DebugKillRadius)));
	}
}

void UDTPauseMenuWidget::DebugResetEnemies()
{
	if (ADTPlayerCharacter* Player = GetDebugPlayer())
	{
		SetDebugStatus(FText::Format(DebugResetEnemiesStatus, Player->DebugResetEnemies(/*bAlsoSoldiers*/ false)));
	}
}

void UDTPauseMenuWidget::HandleDebugHealClicked() { PlayClick(); DebugHeal(); }
void UDTPauseMenuWidget::HandleDebugSpiritClicked() { PlayClick(); DebugGiveSpirit(); }
void UDTPauseMenuWidget::HandleDebugSoulsClicked() { PlayClick(); DebugFillSouls(); }
void UDTPauseMenuWidget::HandleDebugRankClicked() { PlayClick(); DebugCycleRank(); }
void UDTPauseMenuWidget::HandleDebugSummonClicked() { PlayClick(); DebugSummonSoldier(); }
void UDTPauseMenuWidget::HandleDebugCooldownsClicked() { PlayClick(); DebugResetCooldowns(); }
void UDTPauseMenuWidget::HandleDebugKillClicked() { PlayClick(); DebugKillEnemies(); }
void UDTPauseMenuWidget::HandleDebugResetEnemiesClicked() { PlayClick(); DebugResetEnemies(); }
