#include "CastBarWidget.h"
#include "CastingComponent.h"
#include "SpellDefinition.h"
#include "UIKitLibrary.h"
#include "UIKitShapes.h"
#include "UIKitStyle.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

namespace CastBarWidgetLocal
{
	UOverlaySlot* AddToOverlay(UOverlay* Overlay, UWidget* Widget, const FMargin& Padding = FMargin(0.f), EHorizontalAlignment H = HAlign_Fill, EVerticalAlignment V = VAlign_Fill)
	{
		if (!Overlay || !Widget)
		{
			return nullptr;
		}
		UOverlaySlot* OverlaySlot = Overlay->AddChildToOverlay(Widget);
		if (OverlaySlot)
		{
			OverlaySlot->SetPadding(Padding);
			OverlaySlot->SetHorizontalAlignment(H);
			OverlaySlot->SetVerticalAlignment(V);
		}
		return OverlaySlot;
	}
}

// --- Layout ---

void UCastBarWidget::BuildDefaultLayout()
{
	using CastBarWidgetLocal::AddToOverlay;

	USizeBox* Root = MakeWidget<USizeBox>(TEXT("Root"));
	UOverlay* Layers = MakeWidget<UOverlay>(TEXT("Layers"));
	UHorizontalBox* Row = MakeWidget<UHorizontalBox>(TEXT("Row"));
	USizeBox* IconBox = MakeWidget<USizeBox>(TEXT("IconBox"));
	UOverlay* IconLayers = MakeWidget<UOverlay>(TEXT("IconLayers"));
	USpacer* IconSpacer = MakeWidget<USpacer>(TEXT("IconSpacer"));
	USizeBox* BarBox = MakeWidget<USizeBox>(TEXT("BarBox"));
	UOverlay* BarRoot = MakeWidget<UOverlay>(TEXT("BarRoot"));
	UHorizontalBox* TextRow = MakeWidget<UHorizontalBox>(TEXT("TextRow"));
	USpacer* TextSpacer = MakeWidget<USpacer>(TEXT("TextSpacer"));
	if (!Root || !Layers || !Row || !IconBox || !IconLayers || !IconSpacer || !BarBox || !BarRoot || !TextRow || !TextSpacer)
	{
		return;
	}

	Root->SetWidthOverride(IconSize + IconGap + BarWidth);
	Root->SetHeightOverride(BarHeight);
	Root->SetContent(Layers);
	WidgetTree->RootWidget = Root;

	// Icon + bar row.
	AddToOverlay(Layers, Row);
	IconBox->SetWidthOverride(IconSize);
	IconBox->SetHeightOverride(IconSize);
	IconBox->SetContent(IconLayers);
	if (UHorizontalBoxSlot* IconSlot = Row->AddChildToHorizontalBox(IconBox))
	{
		IconSlot->SetVerticalAlignment(VAlign_Center);
	}
	IconSpacer->SetSize(FVector2D(IconGap, 1.0));
	Row->AddChildToHorizontalBox(IconSpacer);
	BarBox->SetWidthOverride(BarWidth);
	BarBox->SetHeightOverride(BarHeight);
	BarBox->SetContent(BarRoot);
	Row->AddChildToHorizontalBox(BarBox);

	IconBackground = MakeWidget<UUIKitRadialGradient>(TEXT("IconBackground"));
	SpellIcon = MakeWidget<UImage>(TEXT("SpellIcon"));
	PlaceholderGlyph = MakeWidget<UUIKitGlyph>(TEXT("PlaceholderGlyph"));
	IconFrame = MakeWidget<UImage>(TEXT("IconFrame"));
	AddToOverlay(IconLayers, IconBackground);
	AddToOverlay(IconLayers, SpellIcon, FMargin(FillPadding));
	AddToOverlay(IconLayers, PlaceholderGlyph, FMargin(FillPadding));
	AddToOverlay(IconLayers, IconFrame);

	// The bar: fill, spark and flash are clipped to it.
	BarRoot->SetClipping(EWidgetClipping::ClipToBounds);
	BarBackground = MakeWidget<UUIKitGradientBar>(TEXT("BarBackground"));
	Fill = MakeWidget<UUIKitGradientBar>(TEXT("Fill"));
	PushBlock = MakeWidget<UUIKitGradientBar>(TEXT("PushBlock"));
	Spark = MakeWidget<UUIKitRadialGradient>(TEXT("Spark"));
	SuccessFlash = MakeWidget<UImage>(TEXT("SuccessFlash"));
	BarFrame = MakeWidget<UImage>(TEXT("BarFrame"));
	SpellName = MakeWidget<UTextBlock>(TEXT("SpellName"));
	CastTime = MakeWidget<UTextBlock>(TEXT("CastTime"));
	StatusText = MakeWidget<UTextBlock>(TEXT("StatusText"));

	AddToOverlay(BarRoot, BarBackground);
	AddToOverlay(BarRoot, Fill, FMargin(FillPadding));
	AddToOverlay(BarRoot, PushBlock, FMargin(FillPadding));
	if (Spark)
	{
		Spark->bEllipse = true;
		Spark->SetDesiredSize(SparkSize);
		AddToOverlay(BarRoot, Spark, FMargin(0.f), HAlign_Left, VAlign_Center);
	}
	AddToOverlay(BarRoot, SuccessFlash);
	AddToOverlay(BarRoot, BarFrame);
	AddToOverlay(BarRoot, TextRow, FMargin(TextPadding, 0.f), HAlign_Fill, VAlign_Center);
	if (UHorizontalBoxSlot* NameSlot = TextRow->AddChildToHorizontalBox(SpellName))
	{
		NameSlot->SetVerticalAlignment(VAlign_Center);
	}
	if (UHorizontalBoxSlot* SpacerSlot = TextRow->AddChildToHorizontalBox(TextSpacer))
	{
		SpacerSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	if (UHorizontalBoxSlot* TimeSlot = TextRow->AddChildToHorizontalBox(CastTime))
	{
		TimeSlot->SetVerticalAlignment(VAlign_Center);
	}
	if (CastTime)
	{
		CastTime->SetJustification(ETextJustify::Right);
	}
	AddToOverlay(BarRoot, StatusText, FMargin(0.f), HAlign_Center, VAlign_Center);

	// Shard layer over the bar, not clipped, and the delta label in it.
	ShardLayer = MakeWidget<UCanvasPanel>(TEXT("ShardLayer"));
	AddToOverlay(Layers, ShardLayer, FMargin(IconSize + IconGap, 0.f, 0.f, 0.f));
	PushDelta = MakeWidget<UTextBlock>(TEXT("PushDelta"));
	if (ShardLayer && PushDelta)
	{
		if (UCanvasPanelSlot* DeltaSlot = ShardLayer->AddChildToCanvas(PushDelta))
		{
			DeltaSlot->SetAutoSize(true);
			DeltaSlot->SetPosition(FVector2D(BarWidth, 0.0) + PushDeltaOffset);
		}
	}
}

void UCastBarWidget::ApplyStyle()
{
	const UUIKitStyle& S = GetStyle();
	AppliedFrameColor = FLinearColor(0.f, 0.f, 0.f, -1.f);
	if (IconBackground)
	{
		IconBackground->SetGradient(S.IconBackground);
	}
	if (PlaceholderGlyph)
	{
		PlaceholderGlyph->SetGlyph(S.PlaceholderGlyphTriangles, S.PlaceholderGlyph);
	}
	if (IconFrame)
	{
		IconFrame->SetBrush(UUIKitLibrary::MakeRoundedBrush(FLinearColor::Transparent, S.GoldDim, S.FrameWidth, S.BarRadius));
	}
	if (BarBackground)
	{
		BarBackground->SetGradient(S.BarBackground);
	}
	if (PushBlock)
	{
		PushBlock->SetGradient(FUIKitGradient({ S.Push }));
	}
	if (Spark)
	{
		Spark->SetGradient(S.Spark);
	}
	if (SuccessFlash)
	{
		SuccessFlash->SetBrush(UUIKitLibrary::MakeRoundedBrush(S.CyanHi, FLinearColor::Transparent, 0.f, S.BarRadius));
	}
	UUIKitLibrary::StyleText(SpellName, S.FontDisplay, SpellNameFontSize, S.Text, S);
	UUIKitLibrary::StyleText(CastTime, S.FontNumbers, CastTimeFontSize, S.Text, S);
	UUIKitLibrary::StyleText(StatusText, S.FontDisplay, StatusFontSize, S.Text, S);
	UUIKitLibrary::StyleText(PushDelta, S.FontNumbers, PushDeltaFontSize, S.Push, S);

	const FSlateBrush Shard = ShardBrush.GetResourceObject()
		? ShardBrush
		: UUIKitLibrary::MakeRoundedBrush(S.Push, S.PushDeep, S.FrameWidth, S.FrameWidth);
	for (const FShard& Entry : Shards)
	{
		if (Entry.Image)
		{
			Entry.Image->SetBrush(Shard);
		}
	}
	OnStateChanged();
}

// --- Lifetime ---

void UCastBarWidget::NativeConstruct()
{
	Random.Initialize(0x5EED);
	CreateShardPool();
	Super::NativeConstruct(); // ApplyStyle (brushes of the pool included)
}

void UCastBarWidget::NativeDestruct()
{
	Unbind();
	Super::NativeDestruct();
}

void UCastBarWidget::CreateShardPool()
{
	if (!ShardLayer || Shards.Num() > 0)
	{
		return;
	}
	for (int32 Index = 0; Index < Timings.ShardPoolSize; ++Index)
	{
		UImage* Image = MakeWidget<UImage>(*FString::Printf(TEXT("Shard_%02d"), Index));
		if (!Image)
		{
			continue;
		}
		if (UCanvasPanelSlot* ShardSlot = ShardLayer->AddChildToCanvas(Image))
		{
			ShardSlot->SetAlignment(FVector2D(0.5, 0.5));
			ShardSlot->SetSize(Timings.ShardSize);
		}
		Image->SetVisibility(ESlateVisibility::Collapsed);
		ShardImages.Add(Image);
		FShard& Shard = Shards.AddDefaulted_GetRef();
		Shard.Image = Image;
	}
}

// --- Binding ---

void UCastBarWidget::BindToCastingComponent(UCastingComponent* InCasting)
{
	if (Casting.Get() == InCasting)
	{
		return;
	}
	Unbind();
	Casting = InCasting;
	if (!InCasting)
	{
		return;
	}
	InCasting->OnCastStarted.AddDynamic(this, &UCastBarWidget::HandleCastStarted);
	InCasting->OnCastPushedBack.AddDynamic(this, &UCastBarWidget::HandleCastPushedBack);
	InCasting->OnCastSucceeded.AddDynamic(this, &UCastBarWidget::HandleCastSucceeded);
	InCasting->OnCastCancelled.AddDynamic(this, &UCastBarWidget::HandleCastCancelled);
	InCasting->OnCastInterrupted.AddDynamic(this, &UCastBarWidget::HandleCastInterrupted);

	// HUD created mid-cast: show the running cast.
	if (InCasting->IsCasting())
	{
		HandleCastStarted(InCasting->GetCurrentSpell(), InCasting->GetCastDuration());
	}
}

void UCastBarWidget::Unbind()
{
	if (UCastingComponent* Old = Casting.Get())
	{
		Old->OnCastStarted.RemoveDynamic(this, &UCastBarWidget::HandleCastStarted);
		Old->OnCastPushedBack.RemoveDynamic(this, &UCastBarWidget::HandleCastPushedBack);
		Old->OnCastSucceeded.RemoveDynamic(this, &UCastBarWidget::HandleCastSucceeded);
		Old->OnCastCancelled.RemoveDynamic(this, &UCastBarWidget::HandleCastCancelled);
		Old->OnCastInterrupted.RemoveDynamic(this, &UCastBarWidget::HandleCastInterrupted);
	}
	Casting.Reset();
}

// --- Events ---

void UCastBarWidget::HandleCastStarted(USpellDefinition* Spell, float InCastTime)
{
	SetSpellDisplay(Spell);
	DisplayedTotal = InCastTime;
	DisplayedElapsed = 0.f;
	DisplayedProgress = 0.f;
	Model.Start();
	OnStateChanged();
}

void UCastBarWidget::HandleCastPushedBack(USpellDefinition* Spell, float AmountLost, float OldElapsed, float NewElapsed)
{
	if (Model.GetState() != ECastBarState::Casting)
	{
		return;
	}
	Model.Pushback(AmountLost);
	if (AmountLost > 0.f && DisplayedTotal > 0.f)
	{
		// The fill jumps back the same frame; the lost part bursts into shards.
		PushFrom = FMath::Clamp(NewElapsed / DisplayedTotal, 0.f, 1.f);
		PushTo = FMath::Clamp(OldElapsed / DisplayedTotal, 0.f, 1.f);
		DisplayedProgress = PushFrom;
		DisplayedElapsed = NewElapsed;
		SpawnBurst(PushFrom, PushTo);
		if (PushDelta)
		{
			PushDelta->SetText(FText::FromString(FCastingUIMath::FormatPushDelta(AmountLost)));
		}
	}
	OnPushbackBurst(AmountLost);
	UpdateVisuals(0.f);
}

void UCastBarWidget::HandleCastSucceeded(USpellDefinition* Spell)
{
	// Instant spells fire without a cast: no bar for them.
	if (Model.GetState() != ECastBarState::Casting || Spell != DisplayedSpell)
	{
		return;
	}
	DisplayedProgress = 1.f;
	DisplayedElapsed = DisplayedTotal;
	Model.Succeed();
	OnStateChanged();
}

void UCastBarWidget::HandleCastCancelled(USpellDefinition* Spell, FGameplayTag Reason)
{
	if (Model.GetState() == ECastBarState::Casting)
	{
		Model.Cancel();
		OnStateChanged();
	}
}

void UCastBarWidget::HandleCastInterrupted(USpellDefinition* Spell, FGameplayTag Reason)
{
	if (Model.GetState() == ECastBarState::Casting)
	{
		Model.Interrupt();
		OnStateChanged();
	}
}

// --- Display ---

void UCastBarWidget::SetSpellDisplay(USpellDefinition* Spell)
{
	DisplayedSpell = Spell;
	if (SpellName)
	{
		SpellName->SetText(Spell ? Spell->DisplayName : FText::GetEmpty());
	}
	UTexture2D* Texture = (Spell && !Spell->Icon.IsNull()) ? Spell->Icon.LoadSynchronous() : nullptr;
	if (SpellIcon)
	{
		if (Texture)
		{
			SpellIcon->SetBrushFromTexture(Texture);
		}
		SpellIcon->SetVisibility(Texture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (PlaceholderGlyph)
	{
		PlaceholderGlyph->SetVisibility(Texture ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}

float UCastBarWidget::GetFillWidth() const
{
	return FMath::Max(BarWidth - 2.f * FillPadding, 0.f);
}

void UCastBarWidget::SetLayoutPreview(bool bPreview)
{
	if (bLayoutPreview != bPreview)
	{
		bLayoutPreview = bPreview;
		OnStateChanged();
	}
}

bool UCastBarWidget::IsLayoutPreviewShown() const
{
	return bLayoutPreview && Model.GetState() == ECastBarState::Hidden;
}

void UCastBarWidget::OnStateChanged()
{
	const UUIKitStyle& S = GetStyle();
	const ECastBarState State = Model.GetState();
	const bool bEnded = State == ECastBarState::Interrupted || State == ECastBarState::Cancelled;

	const bool bPreviewShown = IsLayoutPreviewShown();
	if (bPreviewShown)
	{
		SetSpellDisplay(nullptr);
		DisplayedProgress = FMath::Clamp(LayoutPreviewElapsed / FMath::Max(LayoutPreviewTotal, KINDA_SMALL_NUMBER), 0.f, 1.f);
		if (SpellName)
		{
			SpellName->SetText(LayoutPreviewSpellName);
		}
		if (CastTime)
		{
			CastTime->SetText(FText::FromString(FCastingUIMath::FormatCastTime(LayoutPreviewElapsed, LayoutPreviewTotal, TimeFormat, false)));
		}
	}

	SetVisibility(State == ECastBarState::Hidden && !bPreviewShown ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	if (Fill)
	{
		Fill->SetGradient(State == ECastBarState::Interrupted ? S.InterruptedFill : State == ECastBarState::Cancelled ? S.CancelledFill : S.CastFill);
	}
	if (SpellName)
	{
		SpellName->SetVisibility(bEnded ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	if (CastTime)
	{
		CastTime->SetVisibility(!bEnded && bShowCastTime ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (StatusText)
	{
		StatusText->SetVisibility(bEnded ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		StatusText->SetText(State == ECastBarState::Interrupted ? StatusInterruptedText : StatusCancelledText);
		StatusText->SetColorAndOpacity(FSlateColor(State == ECastBarState::Interrupted ? S.Text : S.Muted));
	}
	if (Spark)
	{
		Spark->SetVisibility(State == ECastBarState::Casting ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	OnBarStateChanged(State);
	UpdateVisuals(0.f);
}

void UCastBarWidget::SpawnBurst(float FromFraction, float ToFraction)
{
	const float FillWidth = GetFillWidth();
	const int32 Count = FCastingUIMath::ComputeShardCount((ToFraction - FromFraction) * FillWidth, Timings.ShardPixelsPerShard, Timings.ShardMin, Timings.ShardMax);
	for (int32 Index = 0; Index < Count && Shards.Num() > 0; ++Index)
	{
		// A free shard, or recycle the oldest live one.
		int32 Pick = INDEX_NONE;
		float OldestAge = -1000.f;
		for (int32 Candidate = 0; Candidate < Shards.Num(); ++Candidate)
		{
			if (!Shards[Candidate].bLive)
			{
				Pick = Candidate;
				break;
			}
			if (Shards[Candidate].Age > OldestAge)
			{
				OldestAge = Shards[Candidate].Age;
				Pick = Candidate;
			}
		}
		FShard& Shard = Shards[Pick];
		const float Along = (static_cast<float>(Index) + 0.5f) / static_cast<float>(Count);
		Shard.Origin = FVector2D(FillPadding + FMath::Lerp(FromFraction, ToFraction, Along) * FillWidth, BarHeight * 0.5f);
		Shard.Seed.U = FCastingUIMath::ShardU(Index, Count);
		Shard.Seed.SpreadJitter = Random.FRandRange(-Timings.ShardSpreadRandom, Timings.ShardSpreadRandom);
		Shard.Seed.RiseExtra = Random.FRandRange(0.f, Timings.ShardRiseRandom);
		Shard.Seed.SpinJitter = Random.FRandRange(-Timings.ShardSpinRandom, Timings.ShardSpinRandom);
		Shard.Age = -Timings.PushFlashTime; // the solid block shows first, then it breaks
		Shard.bLive = true;
		if (Shard.Image)
		{
			if (UCanvasPanelSlot* ShardSlot = Cast<UCanvasPanelSlot>(Shard.Image->Slot))
			{
				ShardSlot->SetPosition(Shard.Origin);
				ShardSlot->SetSize(Timings.ShardSize);
			}
		}
	}
}

void UCastBarWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const UCastingComponent* Comp = Casting.Get();
	if (Model.GetState() == ECastBarState::Casting && Comp && Comp->IsCasting())
	{
		DisplayedProgress = Comp->GetCastProgress();
		DisplayedElapsed = Comp->GetCastElapsed();
		DisplayedTotal = Comp->GetCastDuration();
	}
	if (Model.Tick(InDeltaTime, Timings))
	{
		OnStateChanged();
	}
	UpdateVisuals(InDeltaTime);
}

void UCastBarWidget::UpdateVisuals(float DeltaSeconds)
{
	const UUIKitStyle& S = GetStyle();
	const ECastBarState State = Model.GetState();

	SetRenderOpacity(IsLayoutPreviewShown() ? 1.f : Model.GetOpacity(Timings));

	if (Fill)
	{
		Fill->SetSegment(0.f, DisplayedProgress);
	}
	if (Spark)
	{
		const float HeadX = FillPadding + DisplayedProgress * GetFillWidth();
		Spark->SetRenderTranslation(FVector2D(HeadX - SparkSize.X * 0.5f, 0.0));
	}
	if (CastTime && (State == ECastBarState::Casting || State == ECastBarState::Succeeded))
	{
		CastTime->SetText(FText::FromString(FCastingUIMath::FormatCastTime(DisplayedElapsed, DisplayedTotal, TimeFormat, State == ECastBarState::Succeeded)));
	}
	if (SuccessFlash)
	{
		const float FlashOpacity = Model.GetSuccessFlashOpacity(Timings);
		SuccessFlash->SetRenderOpacity(FlashOpacity);
		SuccessFlash->SetVisibility(FlashOpacity > 0.f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	// Frame: red when interrupted, amber just after a hit, gold-dim otherwise.
	const FLinearColor FrameColor = State == ECastBarState::Interrupted ? S.Stop : Model.IsPushTinted(Timings) ? S.Push : S.GoldDim;
	if (BarFrame && !FrameColor.Equals(AppliedFrameColor))
	{
		AppliedFrameColor = FrameColor;
		BarFrame->SetBrush(UUIKitLibrary::MakeRoundedBrush(FLinearColor::Transparent, FrameColor, S.FrameWidth, S.BarRadius));
	}

	// Solid block over the lost segment, before it breaks into shards.
	if (PushBlock)
	{
		const bool bBlock = Model.GetTimeSinceLoss() < Timings.PushFlashTime;
		PushBlock->SetSegment(PushFrom, bBlock ? PushTo : PushFrom);
	}

	// "-1.5 s" rises and fades.
	if (PushDelta)
	{
		const float T = Model.GetTimeSinceLoss() / FMath::Max(Timings.PushDeltaTime, KINDA_SMALL_NUMBER);
		const bool bVisible = T < 1.f;
		PushDelta->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bVisible)
		{
			PushDelta->SetRenderTranslation(FVector2D(0.0, -Timings.PushDeltaRise * T));
			PushDelta->SetRenderOpacity(1.f - T);
		}
	}

	// Optional shake (off by default).
	if (Timings.ShakeAmplitude > 0.f && Model.IsPushTinted(Timings) && Timings.PushFrameTintTime > 0.f)
	{
		const float T = Model.GetTimeSincePush();
		const float Decay = 1.f - T / Timings.PushFrameTintTime;
		SetRenderTranslation(BaseTranslation + FVector2D(Timings.ShakeAmplitude * Decay * FMath::Sin(T * 60.f), 0.0));
	}
	else
	{
		SetRenderTranslation(BaseTranslation);
	}

	// Shards.
	for (FShard& Shard : Shards)
	{
		if (!Shard.bLive || !Shard.Image)
		{
			continue;
		}
		Shard.Age += DeltaSeconds;
		if (Shard.Age > Timings.PushBurstTime)
		{
			Shard.bLive = false;
			Shard.Image->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}
		const FCastBarShardPose Pose = FCastingUIMath::EvaluateShard(Shard.Seed, Timings, Shard.Age);
		if (Pose.Opacity <= 0.f)
		{
			Shard.Image->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}
		FWidgetTransform Transform;
		Transform.Translation = Pose.Offset;
		Transform.Angle = Pose.AngleDegrees;
		Transform.Scale = FVector2D(Pose.Scale, Pose.Scale);
		Transform.Shear = FVector2D(Timings.ShardSkewDegrees, 0.0);
		Shard.Image->SetRenderTransform(Transform);
		Shard.Image->SetRenderOpacity(Pose.Opacity);
		Shard.Image->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}
