#include "DTMainMenuWidget.h"
#include "DTBuildsWidget.h"
#include "DTGameUserSettings.h"
#include "DTMainMenuConfig.h"
#include "DTPauseMenuWidget.h"
#include "DTProgressSubsystem.h"
#include "UIKitLibrary.h"
#include "UIKitShapes.h"
#include "UIKitStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/FontFace.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Sound/SoundBase.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTMainMenu, Log, All);

namespace DTMainMenuLocal
{
	const EDTMainMenuEntry Order[] = {
		EDTMainMenuEntry::BeginRun, EDTMainMenuEntry::Builds, EDTMainMenuEntry::Collection, EDTMainMenuEntry::Talismans,
		EDTMainMenuEntry::Difficulty, EDTMainMenuEntry::Settings, EDTMainMenuEntry::Quit };

	/** A transparent button: the row draws its own selection. */
	FButtonStyle ClearButtonStyle(FButtonStyle Style)
	{
		FSlateBrush None;
		None.DrawAs = ESlateBrushDrawType::NoDrawType;
		Style.SetNormal(None);
		Style.SetHovered(None);
		Style.SetPressed(None);
		Style.SetDisabled(None);
		Style.SetNormalPadding(FMargin(0.f));
		Style.SetPressedPadding(FMargin(0.f));
		return Style;
	}

}

// --- Layout ---

void UDTMainMenuWidget::BuildDefaultLayout()
{
	UOverlay* Root = MakeWidget<UOverlay>(TEXT("Root"));
	Backdrop = MakeWidget<UImage>(TEXT("Backdrop"));
	UVerticalBox* Column = MakeWidget<UVerticalBox>(TEXT("Column"));
	LogoTopText = MakeWidget<UTextBlock>(TEXT("LogoTop"));
	LogoBottomText = MakeWidget<UTextBlock>(TEXT("LogoBottom"));
	LevelText = MakeWidget<UTextBlock>(TEXT("Level"));
	USizeBox* DividerSize = MakeWidget<USizeBox>(TEXT("DividerSize"));
	UOverlay* Divider = MakeWidget<UOverlay>(TEXT("Divider"));
	DividerLine = MakeWidget<UUIKitGradientBar>(TEXT("DividerLine"));
	DividerDiamond = MakeWidget<UUIKitGlyph>(TEXT("DividerDiamond"));
	UVerticalBox* EntryBox = MakeWidget<UVerticalBox>(TEXT("Entries"));
	StatusText = MakeWidget<UTextBlock>(TEXT("Status"));
	USizeBox* ViewSize = MakeWidget<USizeBox>(TEXT("ViewSize"));
	ViewButton = MakeWidget<UButton>(TEXT("ViewButton"));
	ViewButtonText = MakeWidget<UTextBlock>(TEXT("ViewButtonText"));
	if (!Root || !Backdrop || !Column || !LogoTopText || !LogoBottomText || !LevelText || !DividerSize || !Divider
		|| !DividerLine || !DividerDiamond || !EntryBox || !StatusText || !ViewSize || !ViewButton || !ViewButtonText)
	{
		return;
	}
	WidgetTree->RootWidget = Root;

	// The 2D version: the painted concept under everything, covering the screen at its own proportions (cropped, the
	// hero on the right kept in view).
	UScaleBox* BackdropScale = MakeWidget<UScaleBox>(TEXT("BackdropScale"));
	if (BackdropScale)
	{
		BackdropScale->SetStretch(EStretch::ScaleToFill);
		BackdropScale->SetContent(Backdrop);
		if (UScaleBoxSlot* ImageSlot = Cast<UScaleBoxSlot>(Backdrop->Slot))
		{
			ImageSlot->SetHorizontalAlignment(HAlign_Right);
			ImageSlot->SetVerticalAlignment(VAlign_Center);
		}
		if (UOverlaySlot* BackdropSlot = Root->AddChildToOverlay(BackdropScale))
		{
			BackdropSlot->SetHorizontalAlignment(HAlign_Fill);
			BackdropSlot->SetVerticalAlignment(VAlign_Fill);
		}
	}

	// The left column: logo, level, divider, entries, status.
	if (UOverlaySlot* ColumnSlot = Root->AddChildToOverlay(Column))
	{
		ColumnSlot->SetHorizontalAlignment(HAlign_Left);
		ColumnSlot->SetVerticalAlignment(VAlign_Top);
		ColumnSlot->SetPadding(FMargin(MenuLeft, MenuTop, 0.f, 0.f));
	}
	Column->AddChildToVerticalBox(LogoTopText);
	if (UVerticalBoxSlot* BottomSlot = Column->AddChildToVerticalBox(LogoBottomText))
	{
		BottomSlot->SetPadding(FMargin(0.f, -LogoLineOverlap, 0.f, 0.f));
	}
	if (UVerticalBoxSlot* LevelSlot = Column->AddChildToVerticalBox(LevelText))
	{
		LevelSlot->SetPadding(FMargin(LevelIndent, 6.f, 0.f, 4.f));
	}
	DividerSize->SetWidthOverride(DividerWidth);
	DividerSize->SetHeightOverride(14.f);
	DividerSize->SetContent(Divider);
	if (UOverlaySlot* LineSlot = Divider->AddChildToOverlay(DividerLine))
	{
		LineSlot->SetHorizontalAlignment(HAlign_Fill);
		LineSlot->SetVerticalAlignment(VAlign_Center);
	}
	DividerLine->SetDesiredSize(FVector2D(DividerWidth, 1.0));
	if (UOverlaySlot* DiamondSlot = Divider->AddChildToOverlay(DividerDiamond))
	{
		DiamondSlot->SetHorizontalAlignment(HAlign_Center);
		DiamondSlot->SetVerticalAlignment(VAlign_Center);
	}
	DividerDiamond->SetDesiredSize(FVector2D(10.0, 12.0));
	if (UVerticalBoxSlot* DividerSlot = Column->AddChildToVerticalBox(DividerSize))
	{
		DividerSlot->SetPadding(FMargin(LevelIndent * 0.5f, 0.f, 0.f, EntriesTopGap));
		// Its own width (DividerWidth), not the column's: a long status line widens the column, not the divider.
		DividerSlot->SetHorizontalAlignment(HAlign_Left);
	}

	Column->AddChildToVerticalBox(EntryBox);
	Entries.Reset();
	for (const EDTMainMenuEntry Entry : DTMainMenuLocal::Order)
	{
		AddEntryRow(EntryBox, Entry);
	}
	if (UVerticalBoxSlot* StatusSlot = Column->AddChildToVerticalBox(StatusText))
	{
		StatusSlot->SetPadding(FMargin(EntryTextIndent, 18.f, 0.f, 0.f));
	}

	// The view switch, bottom right.
	ViewSize->SetWidthOverride(ViewButtonSize.X);
	ViewSize->SetHeightOverride(ViewButtonSize.Y);
	ViewSize->SetContent(ViewButton);
	ViewButton->SetContent(ViewButtonText);
	ViewButtonText->SetJustification(ETextJustify::Center);
	ViewButton->OnClicked.AddDynamic(this, &UDTMainMenuWidget::HandleViewClicked);
	if (UOverlaySlot* ViewSlot = Root->AddChildToOverlay(ViewSize))
	{
		ViewSlot->SetHorizontalAlignment(HAlign_Right);
		ViewSlot->SetVerticalAlignment(VAlign_Bottom);
		ViewSlot->SetPadding(FMargin(0.f, 0.f, ViewButtonMargin, ViewButtonMargin));
	}

	RefreshTexts();
	RefreshSelection();
	RefreshView();
}

void UDTMainMenuWidget::AddEntryRow(UVerticalBox* Box, EDTMainMenuEntry Entry)
{
	const int32 Index = Entries.Num();
	const FString Base = FString::Printf(TEXT("Entry%d"), Index);
	USizeBox* Size = MakeWidget<USizeBox>(*(Base + TEXT("_Size")));
	UButton* Button = MakeWidget<UButton>(*(Base + TEXT("_Button")));
	UOverlay* Row = MakeWidget<UOverlay>(*(Base + TEXT("_Row")));
	UUIKitRadialGradient* Glow = MakeWidget<UUIKitRadialGradient>(*(Base + TEXT("_Glow")));
	UUIKitRadialGradient* Line = MakeWidget<UUIKitRadialGradient>(*(Base + TEXT("_Line")));
	UUIKitGlyph* Marker = MakeWidget<UUIKitGlyph>(*(Base + TEXT("_Marker")));
	UTextBlock* Text = MakeWidget<UTextBlock>(*(Base + TEXT("_Text")));
	if (!Box || !Size || !Button || !Row || !Glow || !Line || !Marker || !Text)
	{
		return;
	}
	Size->SetWidthOverride(EntryWidth);
	Size->SetHeightOverride(EntryHeight);
	Size->SetContent(Button);
	Button->SetContent(Row);
	if (UButtonSlot* RowSlot = Cast<UButtonSlot>(Row->Slot))
	{
		RowSlot->SetHorizontalAlignment(HAlign_Fill);
		RowSlot->SetVerticalAlignment(VAlign_Fill);
		RowSlot->SetPadding(FMargin(0.f));
	}
	Button->SetStyle(DTMainMenuLocal::ClearButtonStyle(Button->GetStyle()));
	Button->OnHovered.AddDynamic(this, &UDTMainMenuWidget::HandleEntryHovered);
	Button->OnClicked.AddDynamic(this, &UDTMainMenuWidget::HandleEntryClicked);

	// The glow: a wide flat ellipse behind the text; the line under it; the diamond at the left.
	if (UOverlaySlot* GlowSlot = Row->AddChildToOverlay(Glow))
	{
		GlowSlot->SetHorizontalAlignment(HAlign_Fill);
		GlowSlot->SetVerticalAlignment(VAlign_Fill);
	}
	Glow->bEllipse = true;
	if (UOverlaySlot* LineSlot = Row->AddChildToOverlay(Line))
	{
		LineSlot->SetHorizontalAlignment(HAlign_Fill);
		LineSlot->SetVerticalAlignment(VAlign_Bottom);
		LineSlot->SetPadding(FMargin(EntryTextIndent * 0.5f, 0.f, 0.f, 4.f));
	}
	Line->bEllipse = true;
	Line->SetDesiredSize(FVector2D(EntryWidth, 3.0));
	if (UOverlaySlot* MarkerSlot = Row->AddChildToOverlay(Marker))
	{
		MarkerSlot->SetHorizontalAlignment(HAlign_Left);
		MarkerSlot->SetVerticalAlignment(VAlign_Center);
		MarkerSlot->SetPadding(FMargin(EntryTextIndent * 0.5f - MarkerSize * 0.5f, 0.f, 0.f, 0.f));
	}
	Marker->SetDesiredSize(FVector2D(MarkerSize, MarkerSize));
	if (UOverlaySlot* TextSlot = Row->AddChildToOverlay(Text))
	{
		TextSlot->SetHorizontalAlignment(HAlign_Left);
		TextSlot->SetVerticalAlignment(VAlign_Center);
		TextSlot->SetPadding(FMargin(EntryTextIndent, 0.f, 0.f, 0.f));
	}
	if (UVerticalBoxSlot* RowSlot = Box->AddChildToVerticalBox(Size))
	{
		RowSlot->SetHorizontalAlignment(HAlign_Left);   // its own width (EntryWidth), whatever the column's
	}

	FEntryRow& NewRow = Entries.AddDefaulted_GetRef();
	NewRow.Entry = Entry;
	NewRow.Button = Button;
	NewRow.Text = Text;
	NewRow.Glow = Glow;
	NewRow.Line = Line;
	NewRow.Marker = Marker;
	EntryWidgets.Append({ Size, Button, Row, Glow, Line, Marker, Text });
}

void UDTMainMenuWidget::ApplyStyle()
{
	const UUIKitStyle& S = GetStyle();
	StyleMenuText(LogoTopText, true, S.FontBold, LogoFontSize, S.Gold, LogoLetterSpacing);
	StyleMenuText(LogoBottomText, true, S.FontBold, LogoFontSize, S.Gold, LogoLetterSpacing);
	StyleMenuText(LevelText, false, S.FontDisplay, LevelFontSize, S.GoldDim);
	StyleMenuText(StatusText, false, S.FontBody, StatusFontSize, S.Muted);
	if (DividerLine)
	{
		DividerLine->SetGradient(FUIKitGradient({ S.GoldDim, S.GoldDim }));
	}
	const TArray<FVector2D> Rhombus = UUIKitLibrary::MakeBadgeTriangles(EUIKitBadgeShape::Rhombus);
	if (DividerDiamond)
	{
		DividerDiamond->SetGlyph(Rhombus, FUIKitGradient({ S.Gold, S.GoldDim }));
	}
	for (const FEntryRow& Row : Entries)
	{
		if (UUIKitGlyph* Marker = Row.Marker.Get())
		{
			Marker->SetGlyph(Rhombus, FUIKitGradient({ S.CyanHi, S.Cyan }));
		}
		if (UUIKitRadialGradient* Glow = Row.Glow.Get())
		{
			Glow->SetGradient(FUIKitGradient({ S.Cyan.CopyWithNewOpacity(GlowOpacity), S.Cyan.CopyWithNewOpacity(0.f) }));
		}
		if (UUIKitRadialGradient* Line = Row.Line.Get())
		{
			Line->SetGradient(FUIKitGradient({ S.CyanHi, S.Cyan.CopyWithNewOpacity(0.f) }));
		}
	}
	if (ViewButton)
	{
		FButtonStyle ButtonStyle = ViewButton->GetStyle();
		ButtonStyle.SetNormal(UUIKitLibrary::MakeRoundedBrush(S.Panel.CopyWithNewOpacity(0.7f), S.GoldDim, S.FrameWidth * 0.5f, S.SlotRadius));
		ButtonStyle.SetHovered(UUIKitLibrary::MakeRoundedBrush(S.Panel2, S.Gold, S.FrameWidth * 0.5f, S.SlotRadius));
		ButtonStyle.SetPressed(UUIKitLibrary::MakeRoundedBrush(S.SlotBackground, S.Cyan, S.FrameWidth * 0.5f, S.SlotRadius));
		ViewButton->SetStyle(ButtonStyle);
	}
	StyleMenuText(ViewButtonText, false, S.FontDisplay, ViewButtonFontSize, S.Text);
	RefreshSelection();
}

void UDTMainMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);
	if (const UDTGameUserSettings* Settings = UDTGameUserSettings::Get())
	{
		b2DView = Settings->GetMainMenu2D();
	}
	RefreshTexts();
	RefreshView();
	RefreshSelection();
}

void UDTMainMenuWidget::SetConfig(UDTMainMenuConfig* InConfig)
{
	Config = InConfig;
	RebuildFonts();
	ApplyStyle();
	RefreshTexts();
	RefreshView();
}

// --- Selection ---

EDTMainMenuEntry UDTMainMenuWidget::GetEntryAt(int32 Index) const
{
	return Entries.IsValidIndex(Index) ? Entries[Index].Entry : EDTMainMenuEntry::BeginRun;
}

bool UDTMainMenuWidget::IsEntryReady(EDTMainMenuEntry Entry)
{
	return Entry == EDTMainMenuEntry::BeginRun || Entry == EDTMainMenuEntry::Builds || Entry == EDTMainMenuEntry::Settings
		|| Entry == EDTMainMenuEntry::Quit;
}

void UDTMainMenuWidget::SelectIndex(int32 Index)
{
	if (Entries.Num() == 0)
	{
		return;
	}
	const int32 Clamped = FMath::Clamp(Index, 0, Entries.Num() - 1);
	if (Clamped != SelectedIndex)
	{
		SelectedIndex = Clamped;
		PlaySound(Config ? Config->HoverSound.Get() : nullptr);
	}
	RefreshSelection();
}

void UDTMainMenuWidget::MoveSelection(int32 Delta)
{
	const int32 Count = Entries.Num();
	if (Count > 0)
	{
		SelectIndex(((SelectedIndex + Delta) % Count + Count) % Count);
	}
}

void UDTMainMenuWidget::RefreshSelection()
{
	const UUIKitStyle& S = GetStyle();
	for (int32 Index = 0; Index < Entries.Num(); ++Index)
	{
		const FEntryRow& Row = Entries[Index];
		const bool bSelected = Index == SelectedIndex;
		const ESlateVisibility Shown = bSelected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden;
		if (UUIKitRadialGradient* Glow = Row.Glow.Get()) { Glow->SetVisibility(Shown); }
		if (UUIKitRadialGradient* Line = Row.Line.Get()) { Line->SetVisibility(Shown); }
		if (UUIKitGlyph* Marker = Row.Marker.Get()) { Marker->SetVisibility(Shown); }
		if (UTextBlock* Text = Row.Text.Get())
		{
			StyleMenuText(Text, false, S.FontDisplay, EntryFontSize, bSelected ? S.CyanHi : S.Text, EntryLetterSpacing);
		}
	}
}

int32 UDTMainMenuWidget::FindHoveredEntry() const
{
	for (int32 Index = 0; Index < Entries.Num(); ++Index)
	{
		const UButton* Button = Entries[Index].Button.Get();
		if (Button && Button->IsHovered())
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

void UDTMainMenuWidget::HandleEntryHovered()
{
	const int32 Hovered = FindHoveredEntry();
	if (Hovered != INDEX_NONE)
	{
		SelectIndex(Hovered);
	}
}

void UDTMainMenuWidget::HandleEntryClicked()
{
	const int32 Hovered = FindHoveredEntry();
	if (Hovered != INDEX_NONE)
	{
		SelectIndex(Hovered);
	}
	ActivateSelected();
}

FReply UDTMainMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up)
	{
		MoveSelection(-1);
		return FReply::Handled();
	}
	if (Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down)
	{
		MoveSelection(1);
		return FReply::Handled();
	}
	if (Key == EKeys::Enter || Key == EKeys::Gamepad_FaceButton_Bottom)
	{
		ActivateSelected();
		return FReply::Handled();
	}
	if (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right)
	{
		if (!CloseBuilds())
		{
			CloseSettings();
		}
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

// --- Choices ---

void UDTMainMenuWidget::ActivateSelected()
{
	if (Entries.IsValidIndex(SelectedIndex))
	{
		Activate(Entries[SelectedIndex].Entry);
	}
}

void UDTMainMenuWidget::Activate(EDTMainMenuEntry Entry)
{
	const int32 LabelIndex = static_cast<int32>(Entry);
	const FText Label = EntryLabels.IsValidIndex(LabelIndex) ? EntryLabels[LabelIndex] : FText::GetEmpty();
	OnEntryActivated.Broadcast(Entry);

	switch (Entry)
	{
	case EDTMainMenuEntry::BeginRun:
	{
		if (!Config || Config->RunLevel.IsNull())
		{
			UE_LOG(LogDTMainMenu, Error, TEXT("Begin Run: no RunLevel on the main menu config (DA_MainMenu)."));
			SetStatus(NoRunLevelText);
			return;
		}
		PlaySound(Config->BeginRunSound ? Config->BeginRunSound.Get() : Config->ClickSound.Get());
		bRunRequested = true;
		UE_LOG(LogDTMainMenu, Log, TEXT("Begin Run: opening %s"), *Config->RunLevel.ToSoftObjectPath().ToString());
		UGameplayStatics::OpenLevelBySoftObjectPtr(this, Config->RunLevel);
		return;
	}
	case EDTMainMenuEntry::Builds:
		PlaySound(Config ? Config->ClickSound.Get() : nullptr);
		OpenBuildsPage();
		return;
	case EDTMainMenuEntry::Settings:
		PlaySound(Config ? Config->ClickSound.Get() : nullptr);
		OpenSettingsPage();
		return;
	case EDTMainMenuEntry::Quit:
		PlaySound(Config ? Config->ClickSound.Get() : nullptr);
		if (UDTGameUserSettings* Settings = UDTGameUserSettings::Get())
		{
			Settings->SaveSettings();
		}
		UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, /*bIgnorePlatformRestrictions*/ false);
		return;
	default:
		PlaySound(Config ? Config->ClickSound.Get() : nullptr);
		SetStatus(FText::Format(NotReadyFormat, Label));
		return;
	}
}

void UDTMainMenuWidget::OpenSettingsPage()
{
	if (OpenSettings)
	{
		return;
	}
	TSubclassOf<UDTPauseMenuWidget> SettingsClass = Config && Config->SettingsClass ? Config->SettingsClass : TSubclassOf<UDTPauseMenuWidget>(UDTPauseMenuWidget::StaticClass());
	APlayerController* Owner = GetOwningPlayer();
	UDTPauseMenuWidget* Settings = Owner ? CreateWidget<UDTPauseMenuWidget>(Owner, SettingsClass)
		: (GetWorld() ? CreateWidget<UDTPauseMenuWidget>(GetWorld(), SettingsClass) : nullptr);
	if (!Settings)
	{
		UE_LOG(LogDTMainMenu, Error, TEXT("Settings: could not create the settings page."));
		return;
	}
	Settings->SetSettingsOnly(true);
	Settings->OnSettingsOnlyClosed.AddUObject(this, &UDTMainMenuWidget::HandleSettingsClosed);
	OpenSettings = Settings;
	if (Owner)
	{
		Settings->AddToViewport(SettingsZOrder);
		Settings->SetKeyboardFocus();
	}
	else
	{
		Settings->ShowSettingsPage();
	}
}

bool UDTMainMenuWidget::CloseSettings()
{
	if (!OpenSettings)
	{
		return false;
	}
	OpenSettings->GoBack();
	return true;
}

void UDTMainMenuWidget::HandleSettingsClosed()
{
	OpenSettings = nullptr;
	if (GetOwningPlayer())
	{
		SetKeyboardFocus();
	}
}

// --- View ---

void UDTMainMenuWidget::Set2DView(bool bIn2DView, bool bRemember)
{
	const bool bChanged = b2DView != bIn2DView;
	b2DView = bIn2DView;
	if (bRemember)
	{
		if (UDTGameUserSettings* Settings = UDTGameUserSettings::Get())
		{
			Settings->SetMainMenu2D(b2DView);
			Settings->SaveSettings();
		}
	}
	RefreshView();
	if (bChanged)
	{
		OnViewChanged.Broadcast(b2DView);
	}
}

void UDTMainMenuWidget::ToggleView()
{
	Set2DView(!b2DView);
}

void UDTMainMenuWidget::HandleViewClicked()
{
	PlaySound(Config ? Config->ClickSound.Get() : nullptr);
	ToggleView();
}

void UDTMainMenuWidget::RefreshView()
{
	UTexture2D* Texture = Config ? Config->Backdrop2D.Get() : nullptr;
	if (Backdrop)
	{
		if (Texture)
		{
			Backdrop->SetBrushFromTexture(Texture, /*bMatchSize*/ true);
		}
		Backdrop->SetVisibility(b2DView && Texture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (ViewButtonText)
	{
		ViewButtonText->SetText(b2DView ? Switch3DLabel : Switch2DLabel);
	}
	if (b2DView && !Texture && Config)
	{
		UE_LOG(LogDTMainMenu, Warning, TEXT("2D view: no Backdrop2D on the main menu config: the 3D scene stays visible."));
	}
}

// --- Text and sound ---

void UDTMainMenuWidget::RefreshTexts()
{
	if (LogoTopText) { LogoTopText->SetText(LogoTop); }
	if (LogoBottomText) { LogoBottomText->SetText(LogoBottom); }
	if (LevelText)
	{
		LevelText->SetText(FText::Format(LevelFormat, FText::AsNumber(UDTProgressSubsystem::Get(this) ? UDTProgressSubsystem::Get(this)->GetPlayerLevel() : 1)));
	}
	for (const FEntryRow& Row : Entries)
	{
		const int32 LabelIndex = static_cast<int32>(Row.Entry);
		if (UTextBlock* Text = Row.Text.Get())
		{
			Text->SetText(EntryLabels.IsValidIndex(LabelIndex) ? EntryLabels[LabelIndex] : FText::GetEmpty());
		}
	}
	if (StatusText)
	{
		StatusText->SetText(Status);
	}
}

void UDTMainMenuWidget::SetStatus(const FText& InStatus)
{
	Status = InStatus;
	if (StatusText)
	{
		StatusText->SetText(Status);
	}
}

FText UDTMainMenuWidget::GetStatus() const
{
	return Status;
}

void UDTMainMenuWidget::PlaySound(USoundBase* Sound) const
{
	if (Sound)
	{
		UGameplayStatics::PlaySound2D(this, Sound);
	}
}

bool UDTMainMenuWidget::IsBackdropShown() const
{
	return Backdrop && Backdrop->GetVisibility() != ESlateVisibility::Collapsed && Backdrop->GetVisibility() != ESlateVisibility::Hidden
		&& Backdrop->GetBrush().GetResourceObject() != nullptr;
}

// --- Fonts ---

void UDTMainMenuWidget::RebuildFonts()
{
	auto MakeComposite = [](const UFontFace* Face) -> TSharedPtr<const FCompositeFont>
	{
		if (!Face)
		{
			return nullptr;
		}
		TSharedRef<FStandaloneCompositeFont> Composite = MakeShared<FStandaloneCompositeFont>();
		FTypefaceEntry& Entry = Composite->DefaultTypeface.Fonts.Emplace_GetRef(TEXT("Regular"));
		Entry.Font = FFontData(Face);
		return Composite;
	};
	TitleComposite = MakeComposite(Config ? Config->TitleFont.Get() : nullptr);
	TextComposite = MakeComposite(Config ? Config->TextFont.Get() : nullptr);
}

void UDTMainMenuWidget::StyleMenuText(UTextBlock* Text, bool bTitle, const FSlateFontInfo& Fallback, float Size, const FLinearColor& Color, int32 Spacing) const
{
	if (!Text)
	{
		return;
	}
	UUIKitLibrary::StyleText(Text, Fallback, Size, Color, GetStyle());
	const TSharedPtr<const FCompositeFont>& Composite = bTitle ? TitleComposite : TextComposite;
	FSlateFontInfo Font = Composite.IsValid() ? FSlateFontInfo(Composite, Size) : Text->GetFont();
	Font.LetterSpacing = Spacing;
	Text->SetFont(Font);
}

FSlateFontInfo UDTMainMenuWidget::GetLogoFont() const
{
	return LogoTopText ? LogoTopText->GetFont() : FSlateFontInfo();
}

// --- Builds ---

void UDTMainMenuWidget::OpenBuildsPage()
{
	if (OpenBuilds)
	{
		return;
	}
	const TSubclassOf<UDTBuildsWidget> BuildsClass = Config && Config->BuildsClass ? Config->BuildsClass : TSubclassOf<UDTBuildsWidget>(UDTBuildsWidget::StaticClass());
	APlayerController* Owner = GetOwningPlayer();
	UDTBuildsWidget* Builds = Owner ? CreateWidget<UDTBuildsWidget>(Owner, BuildsClass)
		: (GetWorld() ? CreateWidget<UDTBuildsWidget>(GetWorld(), BuildsClass) : nullptr);
	if (!Builds)
	{
		UE_LOG(LogDTMainMenu, Error, TEXT("Builds: could not create the Builds screen."));
		return;
	}
	Builds->SetConfig(Config);
	Builds->OnClosed.AddUObject(this, &UDTMainMenuWidget::HandleBuildsClosed);
	OpenBuilds = Builds;
	if (Owner)
	{
		Builds->AddToViewport(SettingsZOrder);
		Builds->SetKeyboardFocus();
	}
	// The menu (its logo and entries) would show through the Builds screen: hidden until it closes.
	SetVisibility(ESlateVisibility::Hidden);
}

bool UDTMainMenuWidget::CloseBuilds()
{
	if (!OpenBuilds)
	{
		return false;
	}
	OpenBuilds->Close();
	return true;
}

void UDTMainMenuWidget::HandleBuildsClosed()
{
	OpenBuilds = nullptr;
	SetVisibility(ESlateVisibility::Visible);
	RefreshTexts();
	if (GetOwningPlayer())
	{
		SetKeyboardFocus();
	}
}
