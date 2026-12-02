#include "DarkTouchHUDWidget.h"
#include "AbilitySlotWidget.h"
#include "AimingComponent.h"
#include "ActionBarComponent.h"
#include "ArmyComponent.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "CastBarWidget.h"
#include "CastingComponent.h"
#include "CrosshairWidget.h"
#include "DTInputConfig.h"
#include "DTPlayerCharacter.h"
#include "DTPlayerConfig.h"
#include "DTPlayerController.h"
#include "EnhancedInputComponent.h"
#include "HealthComponent.h"
#include "ResourceBarWidget.h"
#include "PipBarWidget.h"
#include "ResourcePoolComponent.h"
#include "DTGameplayTags.h"
#include "DTHUDLayout.h"
#include "DTPlayerCombatComponent.h"
#include "SpellDefinition.h"
#include "UIKitLibrary.h"
#include "UIKitStyle.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SafeZone.h"
#include "Components/TextBlock.h"
#include "Components/ScaleBox.h"
#include "GameFramework/Pawn.h"

const UDTHUDLayout& UDarkTouchHUDWidget::GetLayout() const
{
	return HUDLayout ? *HUDLayout : *GetDefault<UDTHUDLayout>();
}

UScaleBox* UDarkTouchHUDWidget::MakeHolder(UCanvasPanel* Canvas, const TCHAR* Name, UWidget* Content, const FVector2D& Anchor)
{
	UScaleBox* Holder = MakeWidget<UScaleBox>(Name);
	if (!Canvas || !Holder || !Content)
	{
		return Holder;
	}
	Holder->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	Holder->SetContent(Content);
	if (UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Holder))
	{
		CanvasSlot->SetAnchors(FAnchors(Anchor.X, Anchor.Y));
		CanvasSlot->SetAlignment(Anchor);
		CanvasSlot->SetAutoSize(true);
	}
	return Holder;
}

void UDarkTouchHUDWidget::ApplyLayout()
{
	const UDTHUDLayout& Layout = GetLayout();
	UUIKitLibrary::ApplyElementLayout(CrosshairHolder, FUIKitElementLayout(FVector2D::ZeroVector, Layout.CrosshairScale));
	UUIKitLibrary::ApplyElementLayout(HealthHolder, Layout.Health);
	UUIKitLibrary::ApplyElementLayout(SoulsHolder, Layout.Souls);
	UUIKitLibrary::ApplyElementLayout(SpiritHolder, Layout.Spirit);
	UUIKitLibrary::ApplyElementLayout(MessageHolder, Layout.Message);
	if (SpiritBar)
	{
		SpiritBar->ValueFontSize = Layout.SpiritValueFontSize;
		SpiritBar->SetBarSize(Layout.SpiritBarSize);
	}
	UUIKitLibrary::ApplyElementLayout(CastBarHolder, Layout.CastBar);
	UUIKitLibrary::ApplyElementLayout(ActionBarHolder, Layout.ActionBar);
	UUIKitLibrary::ApplyElementLayout(OrderBannerHolder, Layout.OrderBanner);

	if (SoulsBar)
	{
		SoulsBar->GainFlashTime = Layout.SoulsGainFlashTime;
		SoulsBar->GainFlashScale = Layout.SoulsGainFlashScale;
		SoulsBar->ReservedOpacity = Layout.SoulsCostPreviewOpacity;
		SoulsBar->ReservedPulseOpacity = Layout.SoulsCostPreviewPulseOpacity;
		SoulsBar->ReservedPulsesPerSecond = Layout.SoulsCostPreviewPulsesPerSecond;
	}
	if (HealthBar)
	{
		HealthBar->ValueFontSize = Layout.HealthValueFontSize;
	}
	if (CastBar)
	{
		CastBar->SpellNameFontSize = Layout.SpellNameFontSize;
		CastBar->CastTimeFontSize = Layout.CastTimeFontSize;
		CastBar->StatusFontSize = Layout.StatusFontSize;
		CastBar->PushDeltaFontSize = Layout.PushDeltaFontSize;
		CastBar->SetLayoutPreview(Layout.bPreviewCastBar);
	}
	for (UAbilitySlotWidget* SlotWidget : Slots)
	{
		if (SlotWidget)
		{
			SlotWidget->KeyLabelFontSize = Layout.KeyLabelFontSize;
			SlotWidget->ChargeLabelFontSize = Layout.ChargeLabelFontSize;
		}
	}
}

#if WITH_EDITOR
void UDarkTouchHUDWidget::HandleObjectPropertyChanged(UObject* Object, FPropertyChangedEvent& Event)
{
	if (Object && Object == HUDLayout)
	{
		ApplyStyle(); // Places the elements and redraws the texts at their new size.
	}
}
#endif

void UDarkTouchHUDWidget::BuildDefaultLayout()
{
	USafeZone* SafeZone = MakeWidget<USafeZone>(TEXT("SafeZone"));
	UCanvasPanel* Canvas = MakeWidget<UCanvasPanel>(TEXT("Canvas"));
	if (!SafeZone || !Canvas)
	{
		return;
	}
	SafeZone->SetContent(Canvas);
	WidgetTree->RootWidget = SafeZone;

	Crosshair = MakeWidget<UCrosshairWidget>(TEXT("Crosshair"), CrosshairClass);
	HealthBar = MakeWidget<UResourceBarWidget>(TEXT("HealthBar"), ResourceBarClass);
	CastBar = MakeWidget<UCastBarWidget>(TEXT("CastBar"), CastBarClass);
	ActionBarFrame = MakeWidget<UBorder>(TEXT("ActionBarFrame"));
	ActionBar = MakeWidget<UHorizontalBox>(TEXT("ActionBar"));
	SoulsBar = MakeWidget<UPipBarWidget>(TEXT("SoulsBar"), SoulsBarClass);
	SpiritBar = MakeWidget<UResourceBarWidget>(TEXT("SpiritBar"), ResourceBarClass);
	if (SpiritBar)
	{
		SpiritBar->FillName = TEXT("Spirit");
	}
	MessageText = MakeWidget<UTextBlock>(TEXT("MessageText"));
	if (MessageText)
	{
		MessageText->SetJustification(ETextJustify::Center);
		MessageText->SetVisibility(ESlateVisibility::Collapsed);
	}

	const FVector2D ScreenCentre(0.5, 0.5);
	const FVector2D BottomCentre(0.5, 1.0);
	CrosshairHolder = MakeHolder(Canvas, TEXT("CrosshairHolder"), Crosshair, ScreenCentre);
	HealthHolder = MakeHolder(Canvas, TEXT("HealthHolder"), HealthBar, BottomCentre);
	SoulsHolder = MakeHolder(Canvas, TEXT("SoulsHolder"), SoulsBar, BottomCentre);
	SpiritHolder = MakeHolder(Canvas, TEXT("SpiritHolder"), SpiritBar, BottomCentre);
	MessageHolder = MakeHolder(Canvas, TEXT("MessageHolder"), MessageText, ScreenCentre);
	CastBarHolder = MakeHolder(Canvas, TEXT("CastBarHolder"), CastBar, BottomCentre);
	ActionBarHolder = MakeHolder(Canvas, TEXT("ActionBarHolder"), ActionBarFrame, BottomCentre);

	// The order bar's banner (W2-UI-11): shown while a command group is selected.
	OrderBanner = MakeWidget<UBorder>(TEXT("OrderBanner"));
	OrderBannerText = MakeWidget<UTextBlock>(TEXT("OrderBannerText"));
	if (OrderBanner && OrderBannerText)
	{
		OrderBannerText->SetJustification(ETextJustify::Center);
		OrderBanner->SetPadding(FMargin(14.f, 5.f));
		OrderBanner->SetContent(OrderBannerText);
		OrderBanner->SetVisibility(ESlateVisibility::Collapsed);
	}
	OrderBannerHolder = MakeHolder(Canvas, TEXT("OrderBannerHolder"), OrderBanner, BottomCentre);

	if (ActionBarFrame && ActionBar)
	{
		ActionBarFrame->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		ActionBarFrame->SetPadding(FMargin(ActionBarPadding));
		ActionBarFrame->SetContent(ActionBar);
		for (int32 Index = 0; Index < ActionBarSlotIndices.Num(); ++Index)
		{
			UAbilitySlotWidget* SlotWidget = MakeWidget<UAbilitySlotWidget>(*FString::Printf(TEXT("Slot_%02d"), Index + 1), AbilitySlotClass);
			if (!SlotWidget)
			{
				continue;
			}
			if (UHorizontalBoxSlot* BoxSlot = ActionBar->AddChildToHorizontalBox(SlotWidget))
			{
				BoxSlot->SetPadding(FMargin(Index > 0 ? ActionSlotGap : 0.f, 0.f, 0.f, 0.f));
			}
		}
	}
}

void UDarkTouchHUDWidget::CollectSlots()
{
	Slots.Reset();
	if (!ActionBar)
	{
		return;
	}
	for (UWidget* Child : ActionBar->GetAllChildren())
	{
		if (UAbilitySlotWidget* SlotWidget = Cast<UAbilitySlotWidget>(Child))
		{
			Slots.Add(SlotWidget);
		}
	}
}

void UDarkTouchHUDWidget::ApplyStyle()
{
	const UUIKitStyle& S = GetStyle();
	CollectSlots();
	ApplyLayout(); // Before the children's SetStyle: they read the text sizes set here.
	if (MessageText)
	{
		UUIKitLibrary::StyleText(MessageText, S.FontBold, GetLayout().MessageFontSize, S.Text, S);
	}
	if (OrderBannerText)
	{
		UUIKitLibrary::StyleText(OrderBannerText, S.FontBold, GetLayout().OrderBannerFontSize, S.Text, S);
	}
	for (UUIKitUserWidget* Child : TArray<UUIKitUserWidget*>{ Crosshair, HealthBar, CastBar, SoulsBar, SpiritBar })
	{
		if (Child)
		{
			Child->SetStyle(Style);
		}
	}
	for (UAbilitySlotWidget* SlotWidget : Slots)
	{
		if (SlotWidget)
		{
			SlotWidget->SetStyle(Style);
		}
	}
	if (ActionBarFrame)
	{
		ActionBarFrame->SetBrush(UUIKitLibrary::MakeRoundedBrush(S.Panel.CopyWithNewOpacity(ActionBarPanelOpacity), S.GoldDim, S.FrameWidth, S.SlotRadius));
	}
	RefreshOrderBar(); // The frame and banner in the selected group's colour, if any.
	// Self only: the action slots below must be able to receive the mouse in cursor mode.
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UDarkTouchHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
#if WITH_EDITOR
	ObjectPropertyChangedHandle = FCoreUObjectDelegates::OnObjectPropertyChanged.AddUObject(this, &UDarkTouchHUDWidget::HandleObjectPropertyChanged);
#endif
	if (ADTPlayerController* Controller = Cast<ADTPlayerController>(GetOwningPlayer()))
	{
		Controller->OnCursorModeChanged.AddUniqueDynamic(this, &UDarkTouchHUDWidget::HandleCursorModeChanged);
		HandleCursorModeChanged(Controller->IsCursorModeActive());
	}
}

void UDarkTouchHUDWidget::NativeDestruct()
{
#if WITH_EDITOR
	FCoreUObjectDelegates::OnObjectPropertyChanged.Remove(ObjectPropertyChangedHandle);
#endif
	if (ADTPlayerController* Controller = Cast<ADTPlayerController>(GetOwningPlayer()))
	{
		Controller->OnCursorModeChanged.RemoveDynamic(this, &UDarkTouchHUDWidget::HandleCursorModeChanged);
	}
	BindToPawn(nullptr);
	Super::NativeDestruct();
}

void UDarkTouchHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// Rebind when the controlled pawn changes (possess, respawn).
	APawn* Pawn = GetOwningPlayerPawn();
	if (Pawn != BoundPawn.Get())
	{
		BindToPawn(Pawn);
	}

	TickMessage(InDeltaTime);

	// The input mapping can be built after the HUD: retry the key labels until they resolve.
	if (bKeyLabelsMissing)
	{
		KeyLabelRetryTimer -= InDeltaTime;
		if (KeyLabelRetryTimer <= 0.f)
		{
			RefreshKeyLabels();
		}
	}
}

void UDarkTouchHUDWidget::BindToPawn(APawn* Pawn)
{
	if (UHealthComponent* OldHealth = BoundHealth.Get())
	{
		OldHealth->OnHealthChanged.RemoveDynamic(this, &UDarkTouchHUDWidget::HandleHealthChanged);
	}
	BoundHealth.Reset();
	if (UAimingComponent* OldAiming = BoundAiming.Get())
	{
		OldAiming->OnCrosshairScreenPositionChanged.RemoveDynamic(this, &UDarkTouchHUDWidget::HandleCrosshairScreenPositionChanged);
	}
	BoundAiming.Reset();
	if (ADTPlayerCharacter* OldPlayer = Cast<ADTPlayerCharacter>(BoundPawn.Get()))
	{
		OldPlayer->OnControlsRebuilt.RemoveDynamic(this, &UDarkTouchHUDWidget::HandleControlsRebuilt);
		OldPlayer->OnPlayerMessage.RemoveDynamic(this, &UDarkTouchHUDWidget::HandlePlayerMessage);
		OldPlayer->OnChoiceChanged.RemoveDynamic(this, &UDarkTouchHUDWidget::HandleChoiceChanged);
	}
	if (UResourcePoolComponent* OldSpirit = BoundSpirit.Get())
	{
		OldSpirit->OnValueChanged.RemoveDynamic(this, &UDarkTouchHUDWidget::HandleSpiritChanged);
	}
	BoundSpirit.Reset();
	if (UResourcePoolComponent* OldSouls = BoundSouls.Get())
	{
		OldSouls->OnValueChanged.RemoveDynamic(this, &UDarkTouchHUDWidget::HandleSoulsChanged);
	}
	BoundSouls.Reset();
	if (UDTPlayerCombatComponent* OldCombat = BoundCombat.Get())
	{
		OldCombat->OnEmpoweredChargesChanged.RemoveDynamic(this, &UDarkTouchHUDWidget::HandleEmpoweredChanged);
		OldCombat->OnFreeSpenderChanged.RemoveDynamic(this, &UDarkTouchHUDWidget::HandleFreeSpenderChanged);
	}
	BoundCombat.Reset();
	if (UCastingComponent* OldCasting = BoundCastingForSouls.Get())
	{
		OldCasting->OnCastStarted.RemoveDynamic(this, &UDarkTouchHUDWidget::HandleCastStartedForSouls);
		OldCasting->OnCastSucceeded.RemoveDynamic(this, &UDarkTouchHUDWidget::HandleCastSucceededForSouls);
		OldCasting->OnCastCancelled.RemoveDynamic(this, &UDarkTouchHUDWidget::HandleCastEndedForSouls);
		OldCasting->OnCastInterrupted.RemoveDynamic(this, &UDarkTouchHUDWidget::HandleCastEndedForSouls);
	}
	BoundCastingForSouls.Reset();
	SoulsCostSpell.Reset();
	if (UActionBarComponent* OldBar = BoundActionBar.Get())
	{
		OldBar->OnActionBarChanged.RemoveDynamic(this, &UDarkTouchHUDWidget::HandleActionBarChanged);
	}
	if (UArmyComponent* OldArmy = BoundArmy.Get())
	{
		OldArmy->OnGroupSelected.RemoveDynamic(this, &UDarkTouchHUDWidget::HandleGroupSelected);
	}
	BoundArmy.Reset();
	ShownOrderGroup = INDEX_NONE;
	BoundActionBar.Reset();
	BoundPawn = Pawn;

	// Souls gauge and proc highlights.
	if (ADTPlayerCharacter* SoulsOwner = Cast<ADTPlayerCharacter>(Pawn))
	{
		if (UResourcePoolComponent* Souls = SoulsOwner->GetSouls())
		{
			Souls->OnValueChanged.AddDynamic(this, &UDarkTouchHUDWidget::HandleSoulsChanged);
			BoundSouls = Souls;
		}
		if (UDTPlayerCombatComponent* Combat = SoulsOwner->GetCombat())
		{
			Combat->OnEmpoweredChargesChanged.AddDynamic(this, &UDarkTouchHUDWidget::HandleEmpoweredChanged);
			Combat->OnFreeSpenderChanged.AddDynamic(this, &UDarkTouchHUDWidget::HandleFreeSpenderChanged);
			BoundCombat = Combat;
		}
		if (UCastingComponent* Casting = SoulsOwner->GetCasting())
		{
			Casting->OnCastStarted.AddDynamic(this, &UDarkTouchHUDWidget::HandleCastStartedForSouls);
			Casting->OnCastSucceeded.AddDynamic(this, &UDarkTouchHUDWidget::HandleCastSucceededForSouls);
			Casting->OnCastCancelled.AddDynamic(this, &UDarkTouchHUDWidget::HandleCastEndedForSouls);
			// Not OnCastFailed: that is a refused attempt (a key pressed during the cast), the running cast goes on.
			Casting->OnCastInterrupted.AddDynamic(this, &UDarkTouchHUDWidget::HandleCastEndedForSouls);
			BoundCastingForSouls = Casting;
		}
	}
	if (SoulsBar)
	{
		const UResourcePoolComponent* Souls = BoundSouls.Get();
		SoulsBar->SetValues(Souls ? Souls->GetValue() : 0, Souls ? Souls->GetMaxValue() : 0);
		SoulsBar->SetVisibility(Souls ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		RefreshSoulsCostPreview();
	}

	// Crosshair: placed where the aim ray goes (the AimingComponent owns the position).
	UAimingComponent* Aiming = Pawn ? Pawn->FindComponentByClass<UAimingComponent>() : nullptr;
	if (Aiming)
	{
		Aiming->OnCrosshairScreenPositionChanged.AddDynamic(this, &UDarkTouchHUDWidget::HandleCrosshairScreenPositionChanged);
		BoundAiming = Aiming;
	}
	HandleCrosshairScreenPositionChanged(Aiming ? Aiming->GetCrosshairScreenPosition() : FVector2D(0.5, 0.5));
	if (ADTPlayerCharacter* NewPlayer = Cast<ADTPlayerCharacter>(Pawn))
	{
		NewPlayer->OnControlsRebuilt.AddDynamic(this, &UDarkTouchHUDWidget::HandleControlsRebuilt);
		NewPlayer->OnPlayerMessage.AddDynamic(this, &UDarkTouchHUDWidget::HandlePlayerMessage);
		NewPlayer->OnChoiceChanged.AddDynamic(this, &UDarkTouchHUDWidget::HandleChoiceChanged);
		if (UResourcePoolComponent* SpiritPool = NewPlayer->GetSpirit())
		{
			SpiritPool->OnValueChanged.AddDynamic(this, &UDarkTouchHUDWidget::HandleSpiritChanged);
			BoundSpirit = SpiritPool;
		}
	}
	if (SpiritBar)
	{
		const UResourcePoolComponent* SpiritPool = BoundSpirit.Get();
		SpiritBar->SetValues(SpiritPool ? static_cast<float>(SpiritPool->GetValue()) : 0.f, SpiritPool ? static_cast<float>(SpiritPool->GetMaxValue()) : 0.f, /*bInstant*/ true);
		SpiritBar->SetVisibility(SpiritPool ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	ShowMessage(FText::GetEmpty(), false, false);

	UCastingComponent* Casting = Pawn ? Pawn->FindComponentByClass<UCastingComponent>() : nullptr;
	UHealthComponent* Health = Pawn ? Pawn->FindComponentByClass<UHealthComponent>() : nullptr;
	UEnhancedInputComponent* Input = Pawn ? Cast<UEnhancedInputComponent>(Pawn->InputComponent) : nullptr;
	const ADTPlayerCharacter* PlayerCharacter = Cast<ADTPlayerCharacter>(Pawn);
	const UDTPlayerConfig* Config = PlayerCharacter ? PlayerCharacter->PlayerConfig.Get() : nullptr;
	const UDTInputConfig* InputConfig = Config ? Config->Input.Get() : nullptr;
	if (UActionBarComponent* Bar = Pawn ? Pawn->FindComponentByClass<UActionBarComponent>() : nullptr)
	{
		Bar->OnActionBarChanged.AddDynamic(this, &UDarkTouchHUDWidget::HandleActionBarChanged);
		BoundActionBar = Bar;
	}

	if (CastBar)
	{
		CastBar->BindToCastingComponent(Casting);
	}

	if (HealthBar)
	{
		if (Health)
		{
			Health->OnHealthChanged.AddDynamic(this, &UDarkTouchHUDWidget::HandleHealthChanged);
			BoundHealth = Health;
			HealthBar->SetValues(static_cast<float>(Health->GetHealth()), static_cast<float>(Health->GetMaxHealth()), /*bInstant*/ true);
		}
		HealthBar->SetVisibility(Health ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	CollectSlots();
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		UAbilitySlotWidget* SlotWidget = Slots[Index];
		if (!SlotWidget)
		{
			continue;
		}
		const int32 BarIndex = ActionBarSlotIndices.IsValidIndex(Index) ? ActionBarSlotIndices[Index] : INDEX_NONE;
		UInputAction* Action = (InputConfig && InputConfig->SlotActions.IsValidIndex(BarIndex)) ? InputConfig->SlotActions[BarIndex].Get() : nullptr;
		SlotWidget->SetInputAction(Action);
		SlotWidget->BindToCastingComponent(Casting);
		SlotWidget->BindToInputComponent(Input);
		SlotWidget->OnSpellDropped.AddUniqueDynamic(this, &UDarkTouchHUDWidget::HandleSpellDropped);
	}
	// Command groups: a selected group flips the bar to the order bar.
	if (ADTPlayerCharacter* Commander = Cast<ADTPlayerCharacter>(Pawn))
	{
		if (UArmyComponent* Army = Commander->GetArmy())
		{
			Army->OnGroupSelected.AddDynamic(this, &UDarkTouchHUDWidget::HandleGroupSelected);
			BoundArmy = Army;
			ShownOrderGroup = Army->GetSelectedGroup();
		}
	}
	RefreshOrderBar();
}

void UDarkTouchHUDWidget::RefreshSlotSpells()
{
	const UActionBarComponent* Bar = BoundActionBar.Get();
	const ADTPlayerCharacter* OrderCommander = Cast<ADTPlayerCharacter>(BoundPawn.Get());
	for (UAbilitySlotWidget* SlotWidget : Slots)
	{
		if (SlotWidget)
		{
			const int32 BarIndex = GetBarIndexOfButton(SlotWidget);
			if (ShownOrderGroup != INDEX_NONE)
			{
				// The order bar: the orders in their slots, every other slot empty.
				FDTOrderSlot OrderSlot;
				const bool bOrder = OrderCommander && OrderCommander->GetOrderInSlot(BarIndex, OrderSlot);
				SlotWidget->SetSpell(bOrder ? OrderSlot.Display.Get() : nullptr);
				continue;
			}
			SlotWidget->SetSpell(Bar ? Bar->GetSpellInSlot(BarIndex) : nullptr);
		}
	}
	RefreshKeyLabels();
	RefreshProcHighlights();
}

int32 UDarkTouchHUDWidget::GetBarIndexOfButton(const UAbilitySlotWidget* Button) const
{
	const int32 ButtonIndex = Slots.IndexOfByKey(Button);
	return ActionBarSlotIndices.IsValidIndex(ButtonIndex) ? ActionBarSlotIndices[ButtonIndex] : INDEX_NONE;
}

void UDarkTouchHUDWidget::HandleCursorModeChanged(bool bCursorActive)
{
	if (!bCursorActive && UWidgetBlueprintLibrary::IsDragDropping())
	{
		UWidgetBlueprintLibrary::CancelDragDrop();
	}
	for (UAbilitySlotWidget* SlotWidget : Slots)
	{
		if (SlotWidget)
		{
			SlotWidget->SetDragEnabled(bCursorActive);
		}
	}
}

void UDarkTouchHUDWidget::HandleSpellDropped(UAbilitySlotWidget* Source, UAbilitySlotWidget* Target)
{
	if (ShownOrderGroup != INDEX_NONE)
	{
		return; // The orders stay where they are.
	}
	if (UActionBarComponent* Bar = BoundActionBar.Get())
	{
		Bar->SwapSlots(GetBarIndexOfButton(Source), GetBarIndexOfButton(Target));
	}
}

void UDarkTouchHUDWidget::HandleActionBarChanged()
{
	RefreshSlotSpells();
}

void UDarkTouchHUDWidget::HandleSpiritChanged(int32 OldValue, int32 NewValue, int32 MaxValue)
{
	if (SpiritBar)
	{
		SpiritBar->SetValues(static_cast<float>(NewValue), static_cast<float>(MaxValue));
	}
}

void UDarkTouchHUDWidget::HandlePlayerMessage(FText Message, bool bError)
{
	// The Reap prompt (not an error) stays while its choice waits; HandleChoiceChanged clears it.
	const ADTPlayerCharacter* Player = Cast<ADTPlayerCharacter>(BoundPawn.Get());
	const bool bStay = !bError && Player && Player->GetChoiceSpell();
	ShowMessage(Message, bError, bStay);
}

void UDarkTouchHUDWidget::HandleChoiceChanged(USpellDefinition* ChoiceSpell)
{
	if (!ChoiceSpell && bMessageStays)
	{
		ShowMessage(FText::GetEmpty(), false, false);
	}
}

void UDarkTouchHUDWidget::ShowMessage(const FText& Message, bool bError, bool bStay)
{
	if (!MessageText)
	{
		return;
	}
	const UUIKitStyle& S = GetStyle();
	MessageText->SetText(Message);
	MessageText->SetColorAndOpacity(FSlateColor(bError ? S.Push : S.Text));
	MessageText->SetRenderOpacity(1.f);
	MessageText->SetVisibility(Message.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	bMessageStays = bStay && !Message.IsEmpty();
	MessageTimeLeft = Message.IsEmpty() ? 0.f : GetLayout().MessageTime + GetLayout().MessageFadeTime;
}

void UDarkTouchHUDWidget::TickMessage(float DeltaSeconds)
{
	if (!MessageText || bMessageStays || MessageTimeLeft <= 0.f)
	{
		return;
	}
	MessageTimeLeft -= DeltaSeconds;
	const float Fade = GetLayout().MessageFadeTime;
	MessageText->SetRenderOpacity(Fade > 0.f ? FMath::Clamp(MessageTimeLeft / Fade, 0.f, 1.f) : 1.f);
	if (MessageTimeLeft <= 0.f)
	{
		MessageText->SetVisibility(ESlateVisibility::Collapsed);
	}
}

FText UDarkTouchHUDWidget::GetShownMessage() const
{
	return MessageText && MessageText->GetVisibility() != ESlateVisibility::Collapsed ? MessageText->GetText() : FText::GetEmpty();
}

void UDarkTouchHUDWidget::HandleSoulsChanged(int32 OldValue, int32 NewValue, int32 MaxValue)
{
	if (SoulsBar)
	{
		SoulsBar->SetValues(NewValue, MaxValue);
	}
}

void UDarkTouchHUDWidget::HandleCastStartedForSouls(USpellDefinition* Spell, float CastTime)
{
	SoulsCostSpell = Spell;
	RefreshSoulsCostPreview();
}

void UDarkTouchHUDWidget::HandleCastSucceededForSouls(USpellDefinition* Spell)
{
	// An instant spell woven during the cast also succeeds: only the spell being previewed ends the preview.
	if (Spell == SoulsCostSpell.Get())
	{
		SoulsCostSpell.Reset();
		RefreshSoulsCostPreview();
	}
}

void UDarkTouchHUDWidget::HandleCastEndedForSouls(USpellDefinition* Spell, FGameplayTag Reason)
{
	if (Spell == SoulsCostSpell.Get())
	{
		SoulsCostSpell.Reset();
		RefreshSoulsCostPreview();
	}
}

void UDarkTouchHUDWidget::RefreshSoulsCostPreview()
{
	if (!SoulsBar)
	{
		return;
	}
	const USpellDefinition* Spell = SoulsCostSpell.Get();
	const UDTPlayerCombatComponent* Combat = BoundCombat.Get();
	const bool bPaysSouls = Spell && Spell->ResourceTag == DTGameplayTags::Resource_Souls && !(Combat && Combat->HasFreeSpender());
	SoulsBar->SetReservedCount(bPaysSouls ? Spell->ResourceCost : 0);
}

void UDarkTouchHUDWidget::HandleEmpoweredChanged(int32 EmpoweredCharges)
{
	RefreshProcHighlights();
}

void UDarkTouchHUDWidget::HandleFreeSpenderChanged(bool bHasFreeSpender)
{
	RefreshProcHighlights();
	RefreshSoulsCostPreview();
}

void UDarkTouchHUDWidget::RefreshProcHighlights()
{
	const UDTPlayerCombatComponent* Combat = BoundCombat.Get();
	const USpellDefinition* Splinters = Combat ? Combat->GetSplintersSpell() : nullptr;
	for (UAbilitySlotWidget* SlotWidget : Slots)
	{
		if (!SlotWidget)
		{
			continue;
		}
		const USpellDefinition* SlotSpell = SlotWidget->Spell;
		const bool bEmpowered = Combat && SlotSpell && SlotSpell == Splinters && Combat->GetEmpoweredSplinters() > 0;
		const bool bFree = Combat && SlotSpell && SlotSpell->ResourceCost > 0 && Combat->HasFreeSpender();
		SlotWidget->SetProcHighlight(bEmpowered || bFree);
	}
}

void UDarkTouchHUDWidget::RefreshKeyLabels()
{
	bKeyLabelsMissing = false;
	KeyLabelRetryTimer = KeyLabelRetryInterval;
	const ADTPlayerController* Controller = Cast<ADTPlayerController>(GetOwningPlayer());
	const ADTPlayerCharacter* Player = Cast<ADTPlayerCharacter>(BoundPawn.Get());
	for (UAbilitySlotWidget* SlotWidget : Slots)
	{
		if (!SlotWidget || !SlotWidget->InputAction)
		{
			continue;
		}
		FKey Key;
		bool bWithShift = false;
		if (Controller && Controller->GetActionKeyBinding(SlotWidget->InputAction, Key, bWithShift))
		{
			// The keycap text, not the engine key name: AZERTY number-row 3 sends Quote, the keycap shows "3".
			SlotWidget->SetKeyBindingWithLabel(Key, bWithShift, Player ? Player->GetKeycapLabel(Key) : FText::GetEmpty());
		}
		else if (!SlotWidget->RefreshKeyLabel())
		{
			bKeyLabelsMissing = true;
		}
	}
}

void UDarkTouchHUDWidget::HandleCrosshairScreenPositionChanged(FVector2D NormalizedScreenPosition)
{
	if (UCanvasPanelSlot* CanvasSlot = CrosshairHolder ? Cast<UCanvasPanelSlot>(CrosshairHolder->Slot) : nullptr)
	{
		// Centre of the crosshair exactly on the aim point.
		CanvasSlot->SetAnchors(FAnchors(NormalizedScreenPosition.X, NormalizedScreenPosition.Y));
		CanvasSlot->SetAlignment(FVector2D(0.5, 0.5));
		CanvasSlot->SetPosition(FVector2D::ZeroVector);
	}
}

void UDarkTouchHUDWidget::HandleControlsRebuilt()
{
	RefreshKeyLabels();
}

void UDarkTouchHUDWidget::HandleHealthChanged(int32 OldHealth, int32 NewHealth, int32 MaxHealth, AActor* InstigatorActor)
{
	if (HealthBar)
	{
		HealthBar->SetValues(static_cast<float>(NewHealth), static_cast<float>(MaxHealth));
	}
}

void UDarkTouchHUDWidget::HandleGroupSelected(int32 Group)
{
	ShownOrderGroup = Group;
	RefreshOrderBar();
}

void UDarkTouchHUDWidget::RefreshOrderBar()
{
	RefreshSlotSpells();
	const UUIKitStyle& S = GetStyle();
	const bool bOrders = ShownOrderGroup != INDEX_NONE;
	const FLinearColor GroupColor = GroupColors.IsValidIndex(ShownOrderGroup) ? GroupColors[ShownOrderGroup] : S.GoldDim;
	const FLinearColor Panel = S.Panel.CopyWithNewOpacity(ActionBarPanelOpacity);
	if (ActionBarFrame)
	{
		// "La Bascule": the whole bar takes the group's colour.
		ActionBarFrame->SetBrush(UUIKitLibrary::MakeRoundedBrush(Panel, bOrders ? GroupColor : S.GoldDim, bOrders ? OrderBarFrameWidth : S.FrameWidth, S.SlotRadius));
	}
	if (OrderBanner)
	{
		OrderBanner->SetBrush(UUIKitLibrary::MakeRoundedBrush(Panel, GroupColor, OrderBarFrameWidth, S.SlotRadius));
		OrderBanner->SetVisibility(bOrders ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (OrderBannerText)
	{
		OrderBannerText->SetText(GetOrderBannerText());
		OrderBannerText->SetColorAndOpacity(FSlateColor(GroupColor));
	}
}

USpellDefinition* UDarkTouchHUDWidget::GetSpellOnButton(int32 ButtonIndex) const
{
	const UAbilitySlotWidget* SlotWidget = Slots.IsValidIndex(ButtonIndex) ? Slots[ButtonIndex].Get() : nullptr;
	return SlotWidget ? SlotWidget->Spell.Get() : nullptr;
}

FText UDarkTouchHUDWidget::GetOrderBannerText() const
{
	const UArmyComponent* Army = BoundArmy.Get();
	if (ShownOrderGroup == INDEX_NONE || !Army)
	{
		return FText::GetEmpty();
	}
	FFormatNamedArguments Args;
	Args.Add(TEXT("Name"), GroupNames.IsValidIndex(ShownOrderGroup) ? GroupNames[ShownOrderGroup] : FText::AsNumber(ShownOrderGroup + 1));
	Args.Add(TEXT("Count"), FText::AsNumber(Army->GetGroupMembers(ShownOrderGroup).Num()));
	Args.Add(TEXT("Key"), FText::AsNumber(ShownOrderGroup + 1));
	return FText::Format(OrderBannerFormat, Args);
}
