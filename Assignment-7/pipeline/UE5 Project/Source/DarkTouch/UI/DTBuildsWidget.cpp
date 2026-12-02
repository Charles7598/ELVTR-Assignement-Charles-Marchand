#include "DTBuildsWidget.h"
#include "DTInputConfig.h"
#include "DTKeyboardLayout.h"
#include "DTMainMenuConfig.h"
#include "DTPlayerConfig.h"
#include "DTProgressSubsystem.h"
#include "ActionBarLayout.h"
#include "SpellDefinition.h"
#include "UIKitLibrary.h"
#include "UIKitShapes.h"
#include "UIKitStyle.h"
#include "VariantCatalog.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/FontFace.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "InputAction.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTBuilds, Log, All);

namespace DTBuildsLocal
{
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

	TSharedPtr<const FCompositeFont> MakeComposite(const UFontFace* Face)
	{
		if (!Face)
		{
			return nullptr;
		}
		TSharedRef<FStandaloneCompositeFont> Composite = MakeShared<FStandaloneCompositeFont>();
		FTypefaceEntry& Entry = Composite->DefaultTypeface.Fonts.Emplace_GetRef(TEXT("Regular"));
		Entry.Font = FFontData(Face);
		return Composite;
	}

	void FillSlot(UPanelSlot* Slot)
	{
		if (UOverlaySlot* OverlaySlot = Cast<UOverlaySlot>(Slot))
		{
			OverlaySlot->SetHorizontalAlignment(HAlign_Fill);
			OverlaySlot->SetVerticalAlignment(VAlign_Fill);
		}
		else if (UButtonSlot* ButtonSlot = Cast<UButtonSlot>(Slot))
		{
			ButtonSlot->SetHorizontalAlignment(HAlign_Fill);
			ButtonSlot->SetVerticalAlignment(VAlign_Fill);
			ButtonSlot->SetPadding(FMargin(0.f));
		}
	}

	UTexture2D* LoadIcon(const USpellDefinition* Spell)
	{
		return Spell ? Spell->Icon.LoadSynchronous() : nullptr;
	}
}

// --- Setup ---

void UDTBuildsWidget::SetConfig(UDTMainMenuConfig* InConfig)
{
	Config = InConfig;
	TitleComposite = DTBuildsLocal::MakeComposite(Config ? Config->TitleFont.Get() : nullptr);
	TextComposite = DTBuildsLocal::MakeComposite(Config ? Config->TextFont.Get() : nullptr);

	// The bar: the player's action bar, empty slots skipped.
	BarSpells.Reset();
	BarIndices.Reset();
	const UActionBarLayout* Layout = Config && Config->PlayerConfig ? Config->PlayerConfig->ActionBar.Get() : nullptr;
	if (Layout)
	{
		for (int32 Index = 0; Index < Layout->Slots.Num(); ++Index)
		{
			if (USpellDefinition* Spell = Layout->Slots[Index].Get())
			{
				BarSpells.Add(Spell);
				BarIndices.Add(Index);
			}
		}
	}
	else if (Config)
	{
		UE_LOG(LogDTBuilds, Error, TEXT("Builds: no PlayerConfig (or no ActionBar on it) on the main menu config: the bar is empty."));
	}
	if (Config && !Config->Variants)
	{
		UE_LOG(LogDTBuilds, Error, TEXT("Builds: no Variants catalog on the main menu config (DA_Variants)."));
	}
	SelectedSpell = BarSpells.Num() > 0 ? BarSpells[0] : nullptr;

	// A level lowered (debug) or a catalog changed: the saved loadout keeps only what is allowed.
	UDTProgressSubsystem* Progress = GetProgress();
	if (Progress && GetCatalog())
	{
		if (UVariantLoadoutLibrary::Prune(Progress->GetVariants(), GetCatalog(), GetPlayerLevel()) > 0)
		{
			Progress->Save();
		}
	}
	BuildBar();
	RebuildCards();
	ApplyStyle();
	RefreshAll();
}

const UVariantCatalog* UDTBuildsWidget::GetCatalog() const
{
	return Config ? Config->Variants.Get() : nullptr;
}

UDTProgressSubsystem* UDTBuildsWidget::GetProgress() const
{
	return UDTProgressSubsystem::Get(this);
}

int32 UDTBuildsWidget::GetPlayerLevel() const
{
	const UDTProgressSubsystem* Progress = GetProgress();
	return Progress ? Progress->GetPlayerLevel() : 1;
}

int32 UDTBuildsWidget::FindBarIndex(const USpellDefinition* Spell) const
{
	return BarSpells.IndexOfByKey(Spell);
}

// --- Layout ---

void UDTBuildsWidget::BuildDefaultLayout()
{
	UOverlay* Root = MakeWidget<UOverlay>(TEXT("Root"));
	Dim = MakeWidget<UImage>(TEXT("Dim"));
	UOverlay* Screen = MakeWidget<UOverlay>(TEXT("Screen"));
	UVerticalBox* TitleBox = MakeWidget<UVerticalBox>(TEXT("TitleBox"));
	TitleText = MakeWidget<UTextBlock>(TEXT("Title"));
	SubtitleText = MakeWidget<UTextBlock>(TEXT("Subtitle"));
	UVerticalBox* SlotsBox = MakeWidget<UVerticalBox>(TEXT("SlotsBox"));
	SlotsText = MakeWidget<UTextBlock>(TEXT("SlotsText"));
	SlotGems = MakeWidget<UHorizontalBox>(TEXT("SlotGems"));
	USizeBox* PanelSizeBox = MakeWidget<USizeBox>(TEXT("PanelSize"));
	Panel = MakeWidget<UBorder>(TEXT("Panel"));
	UVerticalBox* PanelBox = MakeWidget<UVerticalBox>(TEXT("PanelBox"));
	UHorizontalBox* PanelHeader = MakeWidget<UHorizontalBox>(TEXT("PanelHeader"));
	SpellNameText = MakeWidget<UTextBlock>(TEXT("SpellName"));
	SpellHintText = MakeWidget<UTextBlock>(TEXT("SpellHint"));
	RuleBar = MakeWidget<UUIKitGradientBar>(TEXT("Rule"));
	CardBox = MakeWidget<UHorizontalBox>(TEXT("Cards"));
	UVerticalBox* BottomBox = MakeWidget<UVerticalBox>(TEXT("BottomBox"));
	BarFrame = MakeWidget<UBorder>(TEXT("BarFrame"));
	BarBox = MakeWidget<UHorizontalBox>(TEXT("Bar"));
	HelpTextBlock = MakeWidget<UTextBlock>(TEXT("Help"));
	MessageText = MakeWidget<UTextBlock>(TEXT("Message"));
	BackButton = MakeWidget<UButton>(TEXT("Back"));
	BackText = MakeWidget<UTextBlock>(TEXT("BackText"));
	if (!Root || !Dim || !Screen || !TitleBox || !TitleText || !SubtitleText || !SlotsBox || !SlotsText || !SlotGems || !PanelSizeBox
		|| !Panel || !PanelBox || !PanelHeader || !SpellNameText || !SpellHintText || !RuleBar || !CardBox || !BottomBox || !BarFrame
		|| !BarBox || !HelpTextBlock || !MessageText || !BackButton || !BackText)
	{
		return;
	}
	WidgetTree->RootWidget = Root;
	DTBuildsLocal::FillSlot(Root->AddChildToOverlay(Dim));
	if (UOverlaySlot* ScreenSlot = Root->AddChildToOverlay(Screen))
	{
		DTBuildsLocal::FillSlot(ScreenSlot);
		ScreenSlot->SetPadding(ScreenPadding);
	}

	// Title, top left.
	TitleBox->AddChildToVerticalBox(TitleText);
	TitleBox->AddChildToVerticalBox(SubtitleText);
	if (UOverlaySlot* TitleSlot = Screen->AddChildToOverlay(TitleBox))
	{
		TitleSlot->SetHorizontalAlignment(HAlign_Left);
		TitleSlot->SetVerticalAlignment(VAlign_Top);
	}
	TitleText->SetText(TitleLabel);

	// Variant slots, top right.
	SlotsText->SetJustification(ETextJustify::Right);
	if (UVerticalBoxSlot* SlotsTextSlot = SlotsBox->AddChildToVerticalBox(SlotsText))
	{
		SlotsTextSlot->SetHorizontalAlignment(HAlign_Right);
	}
	if (UVerticalBoxSlot* GemsSlot = SlotsBox->AddChildToVerticalBox(SlotGems))
	{
		GemsSlot->SetHorizontalAlignment(HAlign_Right);
		GemsSlot->SetPadding(FMargin(0.f, 12.f, 0.f, 0.f));
	}
	if (UOverlaySlot* SlotsSlot = Screen->AddChildToOverlay(SlotsBox))
	{
		SlotsSlot->SetHorizontalAlignment(HAlign_Right);
		SlotsSlot->SetVerticalAlignment(VAlign_Top);
		SlotsSlot->SetPadding(FMargin(0.f, 10.f, 0.f, 0.f));
	}

	// The card panel, in the middle (a little above centre: the bar is below).
	PanelSizeBox->SetWidthOverride(PanelSize.X);
	PanelSizeBox->SetHeightOverride(PanelSize.Y);
	PanelSizeBox->SetContent(Panel);
	Panel->SetPadding(FMargin(34.f, 26.f));
	Panel->SetContent(PanelBox);
	if (UOverlaySlot* PanelSlot = Screen->AddChildToOverlay(PanelSizeBox))
	{
		PanelSlot->SetHorizontalAlignment(HAlign_Center);
		PanelSlot->SetVerticalAlignment(VAlign_Center);
		PanelSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 50.f));   // under the title, above the bar
	}
	PanelHeader->AddChildToHorizontalBox(SpellNameText);
	if (UHorizontalBoxSlot* HintSlot = PanelHeader->AddChildToHorizontalBox(SpellHintText))
	{
		HintSlot->SetVerticalAlignment(VAlign_Bottom);
		HintSlot->SetPadding(FMargin(18.f, 0.f, 0.f, 6.f));
	}
	PanelBox->AddChildToVerticalBox(PanelHeader);
	if (UVerticalBoxSlot* RuleSlot = PanelBox->AddChildToVerticalBox(RuleBar))
	{
		RuleSlot->SetPadding(FMargin(0.f, 10.f, 0.f, 18.f));
	}
	RuleBar->SetDesiredSize(FVector2D(PanelSize.X, 1.0));
	PanelBox->AddChildToVerticalBox(CardBox);

	// The bar, bottom centre, with the help line under it.
	BarFrame->SetPadding(FMargin(18.f, 14.f));
	BarFrame->SetContent(BarBox);
	if (UVerticalBoxSlot* BarSlot = BottomBox->AddChildToVerticalBox(BarFrame))
	{
		BarSlot->SetHorizontalAlignment(HAlign_Center);
	}
	if (UVerticalBoxSlot* HelpSlot = BottomBox->AddChildToVerticalBox(HelpTextBlock))
	{
		HelpSlot->SetHorizontalAlignment(HAlign_Center);
		HelpSlot->SetPadding(FMargin(0.f, 12.f, 0.f, 0.f));
	}
	HelpTextBlock->SetText(HelpText);
	if (UOverlaySlot* BottomSlot = Screen->AddChildToOverlay(BottomBox))
	{
		BottomSlot->SetHorizontalAlignment(HAlign_Center);
		BottomSlot->SetVerticalAlignment(VAlign_Bottom);
	}

	// The refusal message, top centre.
	MessageText->SetJustification(ETextJustify::Center);
	if (UOverlaySlot* MessageSlot = Screen->AddChildToOverlay(MessageText))
	{
		MessageSlot->SetHorizontalAlignment(HAlign_Center);
		MessageSlot->SetVerticalAlignment(VAlign_Top);
		MessageSlot->SetPadding(FMargin(0.f, 70.f, 0.f, 0.f));
	}

	// Back, bottom left.
	BackButton->SetContent(BackText);
	BackButton->OnClicked.AddDynamic(this, &UDTBuildsWidget::HandleBackClicked);
	BackText->SetText(BackLabel);
	if (UOverlaySlot* BackSlot = Screen->AddChildToOverlay(BackButton))
	{
		BackSlot->SetHorizontalAlignment(HAlign_Left);
		BackSlot->SetVerticalAlignment(VAlign_Bottom);
	}
}

void UDTBuildsWidget::BuildBar()
{
	if (!BarBox || !WidgetTree)
	{
		return;
	}
	BarBox->ClearChildren();
	BarSlots.Reset();
	BarWidgets.Reset();
	for (int32 Index = 0; Index < BarSpells.Num(); ++Index)
	{
		const FString Base = FString::Printf(TEXT("Bar%d"), Index);
		USizeBox* Size = MakeWidget<USizeBox>(*(Base + TEXT("_Size")));
		UButton* Button = MakeWidget<UButton>(*(Base + TEXT("_Button")));
		UOverlay* Content = MakeWidget<UOverlay>(*(Base + TEXT("_Content")));
		UBorder* Frame = MakeWidget<UBorder>(*(Base + TEXT("_Frame")));
		UImage* Icon = MakeWidget<UImage>(*(Base + TEXT("_Icon")));
		UTextBlock* Key = MakeWidget<UTextBlock>(*(Base + TEXT("_Key")));
		UUIKitGlyph* Gem = MakeWidget<UUIKitGlyph>(*(Base + TEXT("_Gem")));
		UBorder* Badge = MakeWidget<UBorder>(*(Base + TEXT("_Badge")));
		UTextBlock* BadgeText = MakeWidget<UTextBlock>(*(Base + TEXT("_BadgeText")));
		if (!Size || !Button || !Content || !Frame || !Icon || !Key || !Gem || !Badge || !BadgeText)
		{
			continue;
		}
		Size->SetWidthOverride(BarSlotSize);
		Size->SetHeightOverride(BarSlotSize);
		Size->SetContent(Button);
		Button->SetStyle(DTBuildsLocal::ClearButtonStyle(Button->GetStyle()));
		Button->SetContent(Content);
		DTBuildsLocal::FillSlot(Content->Slot);
		Button->OnHovered.AddDynamic(this, &UDTBuildsWidget::HandleBarHovered);
		Button->OnClicked.AddDynamic(this, &UDTBuildsWidget::HandleBarClicked);

		DTBuildsLocal::FillSlot(Content->AddChildToOverlay(Frame));
		if (UOverlaySlot* IconSlot = Content->AddChildToOverlay(Icon))
		{
			DTBuildsLocal::FillSlot(IconSlot);
			IconSlot->SetPadding(FMargin(4.f));
		}
		if (UTexture2D* Texture = DTBuildsLocal::LoadIcon(BarSpells[Index]))
		{
			Icon->SetBrushFromTexture(Texture, /*bMatchSize*/ false);
		}
		if (UOverlaySlot* KeySlot = Content->AddChildToOverlay(Key))
		{
			KeySlot->SetHorizontalAlignment(HAlign_Left);
			KeySlot->SetVerticalAlignment(VAlign_Top);
			KeySlot->SetPadding(FMargin(7.f, 4.f, 0.f, 0.f));
		}
		Key->SetText(GetKeyLabel(BarIndices.IsValidIndex(Index) ? BarIndices[Index] : INDEX_NONE));
		if (UOverlaySlot* GemSlot = Content->AddChildToOverlay(Gem))
		{
			GemSlot->SetHorizontalAlignment(HAlign_Center);
			GemSlot->SetVerticalAlignment(VAlign_Top);
			// On the top edge of the frame, half above it (designer, 2026-12-01).
			GemSlot->SetPadding(FMargin(0.f, -11.f, 0.f, 0.f));
		}
		Gem->SetDesiredSize(FVector2D(22.0, 22.0));
		Badge->SetContent(BadgeText);
		Badge->SetPadding(FMargin(7.f, 1.f));
		BadgeText->SetText(NewBadgeText);
		if (UOverlaySlot* BadgeSlot = Content->AddChildToOverlay(Badge))
		{
			BadgeSlot->SetHorizontalAlignment(HAlign_Right);
			BadgeSlot->SetVerticalAlignment(VAlign_Top);
			BadgeSlot->SetPadding(FMargin(0.f, 4.f, 4.f, 0.f));
		}
		if (UHorizontalBoxSlot* BarSlot = BarBox->AddChildToHorizontalBox(Size))
		{
			BarSlot->SetPadding(FMargin(Index > 0 ? BarSlotGap : 0.f, 0.f, 0.f, 0.f));
		}

		FBarSlot& Row = BarSlots.AddDefaulted_GetRef();
		Row.Spell = BarSpells[Index];
		Row.Button = Button;
		Row.Frame = Frame;
		Row.Icon = Icon;
		Row.Gem = Gem;
		Row.Badge = Badge;
		Row.Key = Key;
		BarWidgets.Append({ Size, Button, Content, Frame, Icon, Key, Gem, Badge, BadgeText });
	}
}

FText UDTBuildsWidget::GetKeyLabel(int32 BarIndex) const
{
	const UDTInputConfig* Input = Config && Config->PlayerConfig ? Config->PlayerConfig->Input.Get() : nullptr;
	const UInputAction* Action = Input && Input->SlotActions.IsValidIndex(BarIndex) ? Input->SlotActions[BarIndex].Get() : nullptr;
	if (!Action)
	{
		return FText::GetEmpty();
	}
	for (const FDTKeyBinding& Binding : Input->Bindings)
	{
		if (Binding.Action == Action)
		{
			const FKey Key = Binding.bPhysicalPosition ? DTKeyboardLayout::TranslatePhysicalKey(Binding.Key, Input->LayoutMode) : Binding.Key;
			return UUIKitLibrary::FormatKeyLabel(Key, Binding.bWithShift, Style);
		}
	}
	return FText::GetEmpty();
}

UWidget* UDTBuildsWidget::MakeCard(int32 Index, const FVariantInfo* Variant)
{
	const UUIKitStyle& S = GetStyle();
	const UVariantCatalog* Catalog = GetCatalog();
	const UDTProgressSubsystem* Progress = GetProgress();
	const int32 Level = GetPlayerLevel();
	const FVariantLoadout Empty;
	const FVariantLoadout& Loadout = Progress ? Progress->GetVariants() : Empty;
	const FName Equipped = UVariantLoadoutLibrary::GetEquippedVariant(Loadout, Catalog, SelectedSpell);
	const bool bSpellOpen = Catalog ? Catalog->GetSpellUnlockLevel(SelectedSpell) <= Level : true;
	const bool bLocked = Variant && (!Catalog || !Catalog->IsUnlocked(*Variant, Level));
	const bool bOn = Variant ? Equipped == Variant->Id : Equipped.IsNone();
	const FLinearColor Tint = Variant ? Variant->Tint : S.GoldDim;

	const FString Base = FString::Printf(TEXT("Card%d"), Index);
	USizeBox* Size = MakeWidget<USizeBox>(*(Base + TEXT("_Size")));
	UButton* Button = MakeWidget<UButton>(*(Base + TEXT("_Button")));
	UBorder* Frame = MakeWidget<UBorder>(*(Base + TEXT("_Frame")));
	UVerticalBox* Box = MakeWidget<UVerticalBox>(*(Base + TEXT("_Box")));
	USizeBox* BandSize = MakeWidget<USizeBox>(*(Base + TEXT("_BandSize")));
	UOverlay* Band = MakeWidget<UOverlay>(*(Base + TEXT("_Band")));
	UUIKitRadialGradient* Glow = MakeWidget<UUIKitRadialGradient>(*(Base + TEXT("_Glow")));
	USizeBox* IconSize = MakeWidget<USizeBox>(*(Base + TEXT("_IconSize")));
	UImage* Icon = MakeWidget<UImage>(*(Base + TEXT("_Icon")));
	UTextBlock* Name = MakeWidget<UTextBlock>(*(Base + TEXT("_Name")));
	UTextBlock* Kind = MakeWidget<UTextBlock>(*(Base + TEXT("_Kind")));
	UTextBlock* Body = MakeWidget<UTextBlock>(*(Base + TEXT("_Body")));
	UTextBlock* Foot = MakeWidget<UTextBlock>(*(Base + TEXT("_Foot")));
	if (!Size || !Button || !Frame || !Box || !BandSize || !Band || !Glow || !IconSize || !Icon || !Name || !Kind || !Body || !Foot)
	{
		return nullptr;
	}
	Size->SetWidthOverride(CardSize.X);
	Size->SetHeightOverride(CardSize.Y);
	Size->SetContent(Button);
	Button->SetStyle(DTBuildsLocal::ClearButtonStyle(Button->GetStyle()));
	Button->SetContent(Frame);
	DTBuildsLocal::FillSlot(Frame->Slot);
	Button->OnClicked.AddDynamic(this, &UDTBuildsWidget::HandleCardClicked);
	Frame->SetBrush(UUIKitLibrary::MakeRoundedBrush(S.Ink.CopyWithNewOpacity(0.92f), bOn ? Tint : Bronze, bOn ? 2.f : 1.f, 2.f));
	Frame->SetPadding(FMargin(1.f));
	Frame->SetContent(Box);

	BandSize->SetHeightOverride(120.f);
	BandSize->SetContent(Band);
	Box->AddChildToVerticalBox(BandSize);
	DTBuildsLocal::FillSlot(Band->AddChildToOverlay(Glow));
	Glow->bEllipse = true;
	Glow->SetGradient(FUIKitGradient({ Tint.CopyWithNewOpacity(0.55f), Tint.CopyWithNewOpacity(0.f) }));
	IconSize->SetWidthOverride(CardIconSize);
	IconSize->SetHeightOverride(CardIconSize);
	IconSize->SetContent(Icon);
	if (UTexture2D* Texture = DTBuildsLocal::LoadIcon(SelectedSpell))
	{
		Icon->SetBrushFromTexture(Texture, /*bMatchSize*/ false);
	}
	if (UOverlaySlot* IconSlot = Band->AddChildToOverlay(IconSize))
	{
		IconSlot->SetHorizontalAlignment(HAlign_Center);
		IconSlot->SetVerticalAlignment(VAlign_Center);
	}

	const FText SpellName = SelectedSpell ? SelectedSpell->DisplayName : FText::GetEmpty();
	Name->SetText(Variant ? Variant->DisplayName : SpellName);
	Kind->SetText(Variant ? FText::Format(VariantKindFormat, SpellName) : BaseSpellKind);
	const FVariantSpellInfo* SpellInfo = Catalog ? Catalog->FindSpell(SelectedSpell) : nullptr;
	Body->SetText(Variant ? Variant->Description : (SpellInfo ? SpellInfo->BaseDescription : FText::GetEmpty()));
	Body->SetAutoWrapText(true);
	Name->SetAutoWrapText(true);
	FText FootText;
	FLinearColor FootColor = S.Gold;
	if (!Variant)
	{
		FootText = bOn ? BaseInUseText : UseBaseText;
	}
	else if (bLocked)
	{
		FootText = FText::Format(RequiresLevelFormat, FText::AsNumber(FMath::Max(Variant->UnlockLevel, Catalog ? Catalog->GetSpellUnlockLevel(SelectedSpell) : 1)));
		FootColor = Refusal;
	}
	else
	{
		FootText = bOn ? EquippedText : (Equipped.IsNone() ? EquipText : ReplaceText);
		FootColor = bOn ? S.CyanHi : S.Gold;
	}
	Foot->SetText(FootText);
	Foot->SetAutoWrapText(true);   // "EQUIPPED · CLICK TO REMOVE" is wider than a card
	StyleText(Name, EFace::Title, CardNameFontSize, Variant ? S.CyanHi : S.Text);
	StyleText(Kind, EFace::Body, CardSmallFontSize, S.Muted);
	StyleText(Body, EFace::Body, CardTextFontSize, S.Text);
	StyleText(Foot, EFace::Label, CardSmallFontSize, FootColor, 40);
	if (UVerticalBoxSlot* NameSlot = Box->AddChildToVerticalBox(Name)) { NameSlot->SetPadding(FMargin(18.f, 14.f, 18.f, 2.f)); }
	if (UVerticalBoxSlot* KindSlot = Box->AddChildToVerticalBox(Kind)) { KindSlot->SetPadding(FMargin(18.f, 0.f)); }
	if (UVerticalBoxSlot* BodySlot = Box->AddChildToVerticalBox(Body))
	{
		BodySlot->SetPadding(FMargin(18.f, 12.f));
		BodySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	if (UVerticalBoxSlot* FootSlot = Box->AddChildToVerticalBox(Foot)) { FootSlot->SetPadding(FMargin(18.f, 10.f, 18.f, 14.f)); }
	Size->SetRenderOpacity(bLocked || !bSpellOpen ? 0.55f : 1.f);

	FCard& Card = Cards.AddDefaulted_GetRef();
	Card.VariantId = Variant ? Variant->Id : NAME_None;
	Card.Button = Button;
	CardWidgets.Append({ Size, Button, Frame, Box, BandSize, Band, Glow, IconSize, Icon, Name, Kind, Body, Foot });
	return Size;
}

void UDTBuildsWidget::RebuildCards()
{
	if (!CardBox)
	{
		return;
	}
	CardBox->ClearChildren();
	Cards.Reset();
	CardWidgets.Reset();
	const UVariantCatalog* Catalog = GetCatalog();
	const TArray<const FVariantInfo*> Variants = Catalog ? Catalog->GetVariantsOf(SelectedSpell) : TArray<const FVariantInfo*>();
	if (!SelectedSpell)
	{
		return;
	}
	if (Variants.Num() == 0)
	{
		UTextBlock* None = MakeWidget<UTextBlock>(TEXT("NoVariant"));
		if (None)
		{
			None->SetText(NoVariantText);
			StyleText(None, EFace::Body, CardTextFontSize + 2.f, GetStyle().Muted);
			CardBox->AddChildToHorizontalBox(None);
			CardWidgets.Add(None);
		}
		return;
	}
	for (int32 Index = 0; Index <= Variants.Num(); ++Index)
	{
		UWidget* Card = MakeCard(Index, Index == 0 ? nullptr : Variants[Index - 1]);
		if (!Card)
		{
			continue;
		}
		if (UHorizontalBoxSlot* CardSlot = CardBox->AddChildToHorizontalBox(Card))
		{
			CardSlot->SetPadding(FMargin(Index > 0 ? CardGap : 0.f, 0.f, 0.f, 0.f));
		}
	}
}

// --- Style and refresh ---

void UDTBuildsWidget::StyleText(UTextBlock* Text, EFace Face, float Size, const FLinearColor& Color, int32 Spacing) const
{
	if (!Text)
	{
		return;
	}
	const UUIKitStyle& S = GetStyle();
	UUIKitLibrary::StyleText(Text, Face == EFace::Title ? S.FontBold : (Face == EFace::Label ? S.FontDisplay : S.FontBody), Size, Color, S);
	const TSharedPtr<const FCompositeFont> Composite = Face == EFace::Title ? TitleComposite : (Face == EFace::Label ? TextComposite : nullptr);
	FSlateFontInfo Font = Composite.IsValid() ? FSlateFontInfo(Composite, Size) : Text->GetFont();
	Font.LetterSpacing = Spacing;
	Text->SetFont(Font);
}

void UDTBuildsWidget::ApplyStyle()
{
	const UUIKitStyle& S = GetStyle();
	if (Dim)
	{
		Dim->SetBrush(UUIKitLibrary::MakeRoundedBrush(S.Ink.CopyWithNewOpacity(DimOpacity), FLinearColor::Transparent, 0.f, 0.f));
	}
	if (Panel)
	{
		Panel->SetBrush(UUIKitLibrary::MakeRoundedBrush(S.Panel.CopyWithNewOpacity(0.96f), Bronze, 1.f, 2.f));
	}
	if (RuleBar)
	{
		RuleBar->SetGradient(FUIKitGradient({ Bronze * 2.f, Bronze * 2.f }));
	}
	if (BarFrame)
	{
		BarFrame->SetBrush(UUIKitLibrary::MakeRoundedBrush(S.Ink.CopyWithNewOpacity(0.95f), Bronze, 1.f, 2.f));
	}
	StyleText(TitleText, EFace::Title, TitleFontSize, S.Gold, 80);
	StyleText(SubtitleText, EFace::Body, SubtitleFontSize, S.Muted);
	StyleText(SlotsText, EFace::Title, SlotsFontSize, S.Gold, 60);
	StyleText(SpellNameText, EFace::Title, SpellNameFontSize, S.Gold);
	StyleText(SpellHintText, EFace::Body, SubtitleFontSize - 2.f, S.Muted);
	StyleText(HelpTextBlock, EFace::Body, SubtitleFontSize - 4.f, S.Muted);
	StyleText(MessageText, EFace::Body, MessageFontSize, FLinearColor(1.f, 0.78f, 0.74f, 1.f));
	StyleText(BackText, EFace::Label, SubtitleFontSize - 3.f, S.Muted, 60);
	if (BackButton)
	{
		BackButton->SetStyle(DTBuildsLocal::ClearButtonStyle(BackButton->GetStyle()));
	}
	for (const FBarSlot& Row : BarSlots)
	{
		StyleText(Row.Key.Get(), EFace::Label, KeyFontSize, S.Text);
		if (UBorder* Badge = Row.Badge.Get())
		{
			Badge->SetBrush(UUIKitLibrary::MakeRoundedBrush(S.Cyan, S.CyanHi, 1.f, 9.f));
			if (UTextBlock* BadgeText = Cast<UTextBlock>(Badge->GetContent()))
			{
				StyleText(BadgeText, EFace::Label, BadgeFontSize, S.Ink, 60);
			}
		}
	}
	RefreshAll();
}

void UDTBuildsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);
	RefreshAll();
}

void UDTBuildsWidget::RefreshAll()
{
	RefreshHeader();
	RefreshBar();
}

void UDTBuildsWidget::RefreshHeader()
{
	const UVariantCatalog* Catalog = GetCatalog();
	const UDTProgressSubsystem* Progress = GetProgress();
	const int32 Level = GetPlayerLevel();
	const int32 Open = Catalog ? Catalog->GetOpenSlots(Level) : 0;
	const FVariantLoadout Empty;
	const FVariantLoadout& Loadout = Progress ? Progress->GetVariants() : Empty;
	if (SubtitleText)
	{
		SubtitleText->SetText(FText::Format(SubtitleFormat, FText::AsNumber(Level)));
	}
	if (SlotsText)
	{
		SlotsText->SetText(FText::Format(SlotsFormat, FText::AsNumber(Loadout.Equipped.Num()), FText::AsNumber(Open)));
	}
	if (SpellNameText)
	{
		SpellNameText->SetText(SelectedSpell ? SelectedSpell->DisplayName : FText::GetEmpty());
	}
	if (SpellHintText)
	{
		const int32 SpellLevel = Catalog ? Catalog->GetSpellUnlockLevel(SelectedSpell) : 1;
		const int32 BarIndex = FindBarIndex(SelectedSpell);
		SpellHintText->SetText(SpellLevel > Level ? FText::Format(SpellLockedFormat, FText::AsNumber(SpellLevel))
			: FText::Format(SpellHintFormat, GetKeyLabel(BarIndices.IsValidIndex(BarIndex) ? BarIndices[BarIndex] : INDEX_NONE)));
	}

	// The slot gems: used (the variant's colour), empty, locked (dim, its level under it).
	if (SlotGems && WidgetTree && Catalog)
	{
		SlotGems->ClearChildren();
		GemWidgets.Reset();
		const UUIKitStyle& S = GetStyle();
		const TArray<FVector2D> Outer = UUIKitLibrary::MakeBadgeTriangles(EUIKitBadgeShape::Rhombus);
		const TArray<FVector2D> Inner = UUIKitLibrary::MakeBadgeTriangles(EUIKitBadgeShape::Rhombus, 0.18f);
		for (int32 Index = 0; Index < Catalog->SlotUnlockLevels.Num(); ++Index)
		{
			const bool bOpen = Catalog->SlotUnlockLevels[Index] <= Level;
			const FVariantInfo* Variant = bOpen && Loadout.Equipped.IsValidIndex(Index) ? Catalog->FindVariant(Loadout.Equipped[Index]) : nullptr;
			UOverlay* GemBox = WidgetTree->ConstructWidget<UOverlay>();
			UUIKitGlyph* Rim = WidgetTree->ConstructWidget<UUIKitGlyph>();
			UUIKitGlyph* Core = WidgetTree->ConstructWidget<UUIKitGlyph>();
			UTextBlock* LevelText = WidgetTree->ConstructWidget<UTextBlock>();
			if (!GemBox || !Rim || !Core || !LevelText)
			{
				continue;
			}
			Rim->SetDesiredSize(FVector2D(SlotGemSize, SlotGemSize));
			Core->SetDesiredSize(FVector2D(SlotGemSize, SlotGemSize));
			Rim->SetGlyph(Outer, FUIKitGradient({ Variant ? Variant->Tint : (bOpen ? S.GoldDim : Bronze * 0.6f) }));
			Core->SetGlyph(Inner, FUIKitGradient({ Variant ? Variant->Tint : S.Ink, Variant ? Variant->Tint * 0.5f : S.Ink }));
			GemBox->AddChildToOverlay(Rim);
			GemBox->AddChildToOverlay(Core);
			if (!bOpen)
			{
				LevelText->SetText(FText::AsNumber(Catalog->SlotUnlockLevels[Index]));
				StyleText(LevelText, EFace::Label, 12.f, S.Muted);
				if (UOverlaySlot* LevelSlot = GemBox->AddChildToOverlay(LevelText))
				{
					LevelSlot->SetHorizontalAlignment(HAlign_Center);
					LevelSlot->SetVerticalAlignment(VAlign_Center);
				}
			}
			if (UHorizontalBoxSlot* GemSlot = SlotGems->AddChildToHorizontalBox(GemBox))
			{
				GemSlot->SetPadding(FMargin(Index > 0 ? 10.f : 0.f, 0.f, 0.f, 0.f));
			}
			GemWidgets.Append({ GemBox, Rim, Core, LevelText });
		}
	}
}

void UDTBuildsWidget::RefreshBar()
{
	const UUIKitStyle& S = GetStyle();
	const UVariantCatalog* Catalog = GetCatalog();
	const UDTProgressSubsystem* Progress = GetProgress();
	const int32 Level = GetPlayerLevel();
	const FVariantLoadout Empty;
	const FVariantLoadout& Loadout = Progress ? Progress->GetVariants() : Empty;
	const TArray<FVector2D> Rhombus = UUIKitLibrary::MakeBadgeTriangles(EUIKitBadgeShape::Rhombus);
	for (const FBarSlot& Row : BarSlots)
	{
		const bool bSelected = Row.Spell == SelectedSpell;
		const bool bOpen = Catalog ? Catalog->GetSpellUnlockLevel(Row.Spell) <= Level : true;
		const FVariantInfo* Equipped = Catalog ? Catalog->FindVariant(UVariantLoadoutLibrary::GetEquippedVariant(Loadout, Catalog, Row.Spell)) : nullptr;
		if (UBorder* Frame = Row.Frame.Get())
		{
			// An equipped variant colours the frame (thicker when selected); otherwise gold when selected, bronze else.
			const FLinearColor Edge = Equipped ? Equipped->Tint : (bSelected ? S.Gold : Bronze);
			const float Width = Equipped ? (bSelected ? 4.f : 3.f) : (bSelected ? 3.f : 2.f);
			Frame->SetBrush(UUIKitLibrary::MakeRoundedBrush(S.Ink, Edge, Width, 2.f));
		}
		if (UImage* Icon = Row.Icon.Get())
		{
			Icon->SetColorAndOpacity(bOpen ? FLinearColor::White : FLinearColor(0.22f, 0.22f, 0.22f, 1.f));
		}
		if (UUIKitGlyph* Gem = Row.Gem.Get())
		{
			Gem->SetVisibility(Equipped ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
			if (Equipped)
			{
				Gem->SetGlyph(Rhombus, FUIKitGradient({ Equipped->Tint.CopyWithNewOpacity(1.f), Equipped->Tint.CopyWithNewOpacity(1.f) }));
			}
		}
		if (UBorder* Badge = Row.Badge.Get())
		{
			const bool bNew = UVariantLoadoutLibrary::HasNewVariant(Loadout, Catalog, Level, Row.Spell);
			Badge->SetVisibility(bNew ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
	}
}

bool UDTBuildsWidget::ShowsNewBadge(const USpellDefinition* Spell) const
{
	const UDTProgressSubsystem* Progress = GetProgress();
	return Progress && UVariantLoadoutLibrary::HasNewVariant(Progress->GetVariants(), GetCatalog(), GetPlayerLevel(), Spell);
}

// --- Actions ---

void UDTBuildsWidget::SelectSpell(USpellDefinition* Spell)
{
	if (!Spell || Spell == SelectedSpell)
	{
		return;
	}
	SelectedSpell = Spell;
	PlaySound(Config ? Config->ClickSound.Get() : nullptr);
	RebuildCards();
	RefreshAll();
}

void UDTBuildsWidget::HoverSpell(USpellDefinition* Spell)
{
	UDTProgressSubsystem* Progress = GetProgress();
	if (Progress && UVariantLoadoutLibrary::MarkSpellSeen(Progress->GetVariants(), GetCatalog(), GetPlayerLevel(), Spell))
	{
		Progress->Save();
		RefreshBar();
	}
	PlaySound(Config ? Config->HoverSound.Get() : nullptr);
}

EVariantEquipResult UDTBuildsWidget::ClickVariant(FName VariantId)
{
	UDTProgressSubsystem* Progress = GetProgress();
	const UVariantCatalog* Catalog = GetCatalog();
	if (!Progress || !Catalog)
	{
		UE_LOG(LogDTBuilds, Error, TEXT("Builds: no progress or no variant catalog: the variant is not equipped."));
		return EVariantEquipResult::Unknown;
	}
	const int32 Level = GetPlayerLevel();
	const EVariantEquipResult Result = UVariantLoadoutLibrary::ToggleVariant(Progress->GetVariants(), Catalog, Level, VariantId);
	const FVariantInfo* Variant = Catalog->FindVariant(VariantId);
	switch (Result)
	{
	case EVariantEquipResult::Equipped:
	case EVariantEquipResult::Replaced:
		PlaySound(Config && Config->EquipSound ? Config->EquipSound.Get() : (Config ? Config->ClickSound.Get() : nullptr));
		SetMessage(FText::GetEmpty(), false);
		Progress->Save();
		break;
	case EVariantEquipResult::Removed:
		PlaySound(Config ? Config->ClickSound.Get() : nullptr);
		SetMessage(FText::GetEmpty(), false);
		Progress->Save();
		break;
	case EVariantEquipResult::Locked:
		SetMessage(FText::Format(LockedFormat, Variant ? Variant->DisplayName : FText::GetEmpty(),
			FText::AsNumber(Variant ? FMath::Max(Variant->UnlockLevel, Catalog->GetSpellUnlockLevel(Variant->Spell)) : 0)), true);
		break;
	case EVariantEquipResult::NoFreeSlot:
		SetMessage(FText::Format(NoFreeSlotFormat, FText::AsNumber(Catalog->GetOpenSlots(Level))), true);
		break;
	default:
		break;
	}
	RebuildCards();
	RefreshAll();
	return Result;
}

void UDTBuildsWidget::ClickBaseSpell()
{
	UDTProgressSubsystem* Progress = GetProgress();
	if (Progress && UVariantLoadoutLibrary::ClearSpell(Progress->GetVariants(), GetCatalog(), SelectedSpell))
	{
		PlaySound(Config ? Config->ClickSound.Get() : nullptr);
		Progress->Save();
	}
	RebuildCards();
	RefreshAll();
}

void UDTBuildsWidget::Close()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MessageTimer);
	}
	PlaySound(Config ? Config->ClickSound.Get() : nullptr);
	RemoveFromParent();
	OnClosed.Broadcast();
}

void UDTBuildsWidget::SetMessage(const FText& InMessage, bool bRefusal)
{
	Message = InMessage;
	if (MessageText)
	{
		MessageText->SetText(Message);
	}
	if (bRefusal)
	{
		PlaySound(Config ? Config->ErrorSound.Get() : nullptr);
	}
	UWorld* World = GetWorld();
	if (World && !Message.IsEmpty() && MessageSeconds > 0.f)
	{
		World->GetTimerManager().SetTimer(MessageTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { SetMessage(FText::GetEmpty(), false); }), MessageSeconds, false);
	}
}

void UDTBuildsWidget::PlaySound(USoundBase* Sound) const
{
	if (Sound)
	{
		UGameplayStatics::PlaySound2D(this, Sound);
	}
}

// --- Input ---

void UDTBuildsWidget::HandleBarHovered()
{
	for (const FBarSlot& Row : BarSlots)
	{
		if (Row.Button.IsValid() && Row.Button->IsHovered())
		{
			HoverSpell(Row.Spell);
			return;
		}
	}
}

void UDTBuildsWidget::HandleBarClicked()
{
	for (const FBarSlot& Row : BarSlots)
	{
		if (Row.Button.IsValid() && Row.Button->IsHovered())
		{
			SelectSpell(Row.Spell);
			return;
		}
	}
}

void UDTBuildsWidget::HandleCardClicked()
{
	for (const FCard& Card : Cards)
	{
		if (Card.Button.IsValid() && Card.Button->IsHovered())
		{
			const FName Id = Card.VariantId;
			if (Id.IsNone())
			{
				ClickBaseSpell();
			}
			else
			{
				ClickVariant(Id);
			}
			return;
		}
	}
}

void UDTBuildsWidget::HandleBackClicked()
{
	Close();
}

FReply UDTBuildsWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right)
	{
		Close();
		return FReply::Handled();
	}
	const int32 Index = FindBarIndex(SelectedSpell);
	if ((Key == EKeys::Left || Key == EKeys::Right) && BarSpells.Num() > 0)
	{
		const int32 Count = BarSpells.Num();
		const int32 Next = ((Index + (Key == EKeys::Right ? 1 : -1)) % Count + Count) % Count;
		HoverSpell(BarSpells[Next]);
		SelectSpell(BarSpells[Next]);
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}
