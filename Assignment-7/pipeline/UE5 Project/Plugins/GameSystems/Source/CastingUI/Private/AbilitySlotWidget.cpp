#include "AbilitySlotWidget.h"
#include "CastBarModel.h"
#include "CastingComponent.h"
#include "SpellDefinition.h"
#include "UIKitLibrary.h"
#include "UIKitShapes.h"
#include "UIKitStyle.h"
#include "Blueprint/DragDropOperation.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"

namespace AbilitySlotLocal
{
	void AddToOverlay(UOverlay* Overlay, UWidget* Widget, const FMargin& Padding = FMargin(0.f), EHorizontalAlignment H = HAlign_Fill, EVerticalAlignment V = VAlign_Fill)
	{
		if (!Overlay || !Widget)
		{
			return;
		}
		if (UOverlaySlot* OverlaySlot = Overlay->AddChildToOverlay(Widget))
		{
			OverlaySlot->SetPadding(Padding);
			OverlaySlot->SetHorizontalAlignment(H);
			OverlaySlot->SetVerticalAlignment(V);
		}
	}

	ESlateVisibility Shown(bool bShow)
	{
		return bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
	}
}

// --- Layout ---

void UAbilitySlotWidget::BuildDefaultLayout()
{
	using AbilitySlotLocal::AddToOverlay;

	USizeBox* Root = MakeWidget<USizeBox>(TEXT("Root"));
	UOverlay* Layers = MakeWidget<UOverlay>(TEXT("Layers"));
	if (!Root || !Layers)
	{
		return;
	}
	Root->SetWidthOverride(SlotSize);
	Root->SetHeightOverride(SlotSize);
	Root->SetContent(Layers);
	WidgetTree->RootWidget = Root;

	SlotBackground = MakeWidget<UImage>(TEXT("SlotBackground"));
	IconRoot = MakeWidget<UOverlay>(TEXT("IconRoot"));
	IconBackground = MakeWidget<UUIKitRadialGradient>(TEXT("IconBackground"));
	Icon = MakeWidget<UImage>(TEXT("Icon"));
	PlaceholderGlyph = MakeWidget<UUIKitGlyph>(TEXT("PlaceholderGlyph"));
	FailTint = MakeWidget<UImage>(TEXT("FailTint"));
	CooldownSwipe = MakeWidget<UUIKitRadialSwipe>(TEXT("CooldownSwipe"));
	SwipeHand = MakeWidget<UUIKitGradientBar>(TEXT("SwipeHand"));
	CastGlow = MakeWidget<UImage>(TEXT("CastGlow"));
	CastRing = MakeWidget<UImage>(TEXT("CastRing"));
	QueuedRing = MakeWidget<UImage>(TEXT("QueuedRing"));
	SlotFrame = MakeWidget<UImage>(TEXT("SlotFrame"));
	KeyLabel = MakeWidget<UTextBlock>(TEXT("KeyLabel"));
	ChargeLabel = MakeWidget<UTextBlock>(TEXT("ChargeLabel"));
	ProcGlow = MakeWidget<UImage>(TEXT("ProcGlow"));

	AddToOverlay(Layers, SlotBackground);
	AddToOverlay(Layers, IconRoot, FMargin(IconInset));
	AddToOverlay(IconRoot, IconBackground);
	AddToOverlay(IconRoot, Icon);
	AddToOverlay(IconRoot, PlaceholderGlyph, FMargin(IconInset));
	AddToOverlay(IconRoot, FailTint);
	AddToOverlay(Layers, CooldownSwipe, FMargin(IconInset));
	if (SwipeHand)
	{
		SwipeHand->SetDesiredSize(SwipeHandSize);
		SwipeHand->SetRenderTransformPivot(FVector2D(0.5, 1.0));
		AddToOverlay(Layers, SwipeHand, FMargin(0.f), HAlign_Center, VAlign_Center);
	}
	AddToOverlay(Layers, CastGlow);
	AddToOverlay(Layers, CastRing);
	AddToOverlay(Layers, QueuedRing);
	AddToOverlay(Layers, ProcGlow);
	AddToOverlay(Layers, SlotFrame);
	AddToOverlay(Layers, KeyLabel, KeyLabelPadding, HAlign_Right, VAlign_Top);
	AddToOverlay(Layers, ChargeLabel, ChargeLabelPadding, HAlign_Right, VAlign_Bottom);
}

void UAbilitySlotWidget::ApplyStyle()
{
	const UUIKitStyle& S = GetStyle();
	if (SlotBackground)
	{
		SlotBackground->SetBrush(UUIKitLibrary::MakeRoundedBrush(S.SlotBackground, FLinearColor::Transparent, 0.f, S.SlotRadius));
	}
	if (IconBackground)
	{
		IconBackground->SetGradient(S.IconBackground);
	}
	if (PlaceholderGlyph)
	{
		PlaceholderGlyph->SetGlyph(S.PlaceholderGlyphTriangles, S.PlaceholderGlyph);
	}
	if (FailTint)
	{
		FailTint->SetBrush(UUIKitLibrary::MakeRoundedBrush(S.Stop, FLinearColor::Transparent, 0.f, S.IconRadius));
	}
	if (CooldownSwipe)
	{
		CooldownSwipe->SetColor(S.SwipeDark);
	}
	if (SwipeHand)
	{
		SwipeHand->SetGradient(FUIKitGradient({ S.CyanHi, S.CyanHi.CopyWithNewOpacity(0.f) }));
	}
	if (CastGlow)
	{
		CastGlow->SetBrush(UUIKitLibrary::MakeRoundedBrush(FLinearColor::Transparent, S.Cyan.CopyWithNewOpacity(CastGlowOpacity), CastGlowWidth, S.SlotRadius));
	}
	if (CastRing)
	{
		CastRing->SetBrush(UUIKitLibrary::MakeRoundedBrush(FLinearColor::Transparent, S.Cyan, S.FrameWidth, S.SlotRadius));
	}
	if (QueuedRing)
	{
		QueuedRing->SetBrush(UUIKitLibrary::MakeRoundedBrush(FLinearColor::Transparent, S.Gold, S.FrameWidth, S.SlotRadius));
	}
	if (SlotFrame)
	{
		SlotFrame->SetBrush(UUIKitLibrary::MakeRoundedBrush(FLinearColor::Transparent, S.Line, S.FrameWidth, S.SlotRadius));
	}
	if (ProcGlow)
	{
		ProcGlow->SetBrush(UUIKitLibrary::MakeRoundedBrush(FLinearColor::Transparent, S.Gold, ProcGlowWidth, S.SlotRadius));
	}
	UUIKitLibrary::StyleText(KeyLabel, S.FontNumbers, KeyLabelFontSize, S.Text, S);
	UUIKitLibrary::StyleText(ChargeLabel, S.FontNumbers, ChargeLabelFontSize, S.Text, S);
	RefreshSpellDisplay();
}

void UAbilitySlotWidget::SetProcHighlight(bool bOn)
{
	bProcHighlight = bOn;
	RefreshRings();
}

// --- Lifetime ---

void UAbilitySlotWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(bDragEnabled ? ESlateVisibility::Visible : ESlateVisibility::HitTestInvisible);
	RefreshKeyLabel();
}

void UAbilitySlotWidget::NativeDestruct()
{
	UnbindCasting();
	UnbindInput();
	Super::NativeDestruct();
}

// --- Setup ---

void UAbilitySlotWidget::SetSpell(USpellDefinition* InSpell)
{
	Spell = InSpell;
	const UCastingComponent* Comp = Casting.Get();
	bCasting = Comp && Spell && Comp->GetCurrentSpell() == Spell;
	bQueued = Comp && Spell && Comp->GetQueuedSpell() == Spell;
	RefreshSpellDisplay();
}

void UAbilitySlotWidget::SetInputAction(UInputAction* InAction)
{
	if (InputAction == InAction)
	{
		return;
	}
	UEnhancedInputComponent* Input = BoundInputComponent.Get();
	UnbindInput();
	InputAction = InAction;
	BindToInputComponent(Input);
	RefreshKeyLabel();
}

void UAbilitySlotWidget::BindToCastingComponent(UCastingComponent* InCasting)
{
	if (Casting.Get() == InCasting)
	{
		return;
	}
	UnbindCasting();
	Casting = InCasting;
	if (!InCasting)
	{
		bCasting = false;
		bQueued = false;
		RefreshRings();
		return;
	}
	InCasting->OnCastStarted.AddDynamic(this, &UAbilitySlotWidget::HandleCastStarted);
	InCasting->OnCastSucceeded.AddDynamic(this, &UAbilitySlotWidget::HandleCastSucceeded);
	InCasting->OnCastCancelled.AddDynamic(this, &UAbilitySlotWidget::HandleCastEnded);
	InCasting->OnCastInterrupted.AddDynamic(this, &UAbilitySlotWidget::HandleCastEnded);
	InCasting->OnCastFailed.AddDynamic(this, &UAbilitySlotWidget::HandleCastFailed);
	InCasting->OnQueuedSpellChanged.AddDynamic(this, &UAbilitySlotWidget::HandleQueuedSpellChanged);
	bCasting = Spell && InCasting->GetCurrentSpell() == Spell;
	bQueued = Spell && InCasting->GetQueuedSpell() == Spell;
	RefreshRings();
}

void UAbilitySlotWidget::UnbindCasting()
{
	if (UCastingComponent* Old = Casting.Get())
	{
		Old->OnCastStarted.RemoveDynamic(this, &UAbilitySlotWidget::HandleCastStarted);
		Old->OnCastSucceeded.RemoveDynamic(this, &UAbilitySlotWidget::HandleCastSucceeded);
		Old->OnCastCancelled.RemoveDynamic(this, &UAbilitySlotWidget::HandleCastEnded);
		Old->OnCastInterrupted.RemoveDynamic(this, &UAbilitySlotWidget::HandleCastEnded);
		Old->OnCastFailed.RemoveDynamic(this, &UAbilitySlotWidget::HandleCastFailed);
		Old->OnQueuedSpellChanged.RemoveDynamic(this, &UAbilitySlotWidget::HandleQueuedSpellChanged);
	}
	Casting.Reset();
}

void UAbilitySlotWidget::BindToInputComponent(UEnhancedInputComponent* InInput)
{
	UnbindInput();
	BoundInputComponent = InInput;
	if (InInput && InputAction)
	{
		PressBindingHandle = InInput->BindAction(InputAction, ETriggerEvent::Started, this, &UAbilitySlotWidget::HandlePressed).GetHandle();
	}
}

void UAbilitySlotWidget::UnbindInput()
{
	if (UEnhancedInputComponent* Old = BoundInputComponent.Get())
	{
		if (PressBindingHandle != 0)
		{
			Old->RemoveBindingByHandle(PressBindingHandle);
		}
	}
	PressBindingHandle = 0;
	BoundInputComponent.Reset();
}

void UAbilitySlotWidget::SetKeyBinding(FKey Key, bool bWithShift)
{
	SetKeyBindingWithLabel(Key, bWithShift, FText::GetEmpty());
}

void UAbilitySlotWidget::SetKeyBindingWithLabel(FKey Key, bool bWithShift, FText KeycapText)
{
	ExplicitKeycapText = KeycapText;
	ExplicitKey = Key;
	bExplicitShift = bWithShift;
	bHasExplicitKey = Key.IsValid();
	RefreshKeyLabel();
}

bool UAbilitySlotWidget::RefreshKeyLabel()
{
	FKey Key = ExplicitKey;
	bool bShift = bExplicitShift;
	FText KeycapText = ExplicitKeycapText;
	if (!bHasExplicitKey)
	{
		KeycapText = FText::GetEmpty();
		Key = EKeys::Invalid;
		bShift = false;
		const ULocalPlayer* LocalPlayer = GetOwningLocalPlayer();
		const UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer ? LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
		if (Subsystem && InputAction)
		{
			const TArray<FKey> Keys = Subsystem->QueryKeysMappedToAction(InputAction);
			if (Keys.Num() > 0)
			{
				Key = Keys[0];
			}
		}
	}
	CurrentKeyLabel = UUIKitLibrary::FormatKeycapLabel(Key, KeycapText, bShift, Style);
	if (KeyLabel)
	{
		KeyLabel->SetText(CurrentKeyLabel);
		KeyLabel->SetVisibility(AbilitySlotLocal::Shown(bShowKeyLabel && Key.IsValid()));
	}
	return Key.IsValid();
}

// --- Events ---

void UAbilitySlotWidget::HandleCastStarted(USpellDefinition* InSpell, float CastTime)
{
	bCasting = Spell && InSpell == Spell;
	RefreshRings();
}

void UAbilitySlotWidget::HandleCastSucceeded(USpellDefinition* InSpell)
{
	if (InSpell == Spell)
	{
		bCasting = false;
		RefreshRings();
	}
}

void UAbilitySlotWidget::HandleCastEnded(USpellDefinition* InSpell, FGameplayTag Reason)
{
	if (InSpell == Spell)
	{
		bCasting = false;
		RefreshRings();
	}
}

void UAbilitySlotWidget::HandleCastFailed(USpellDefinition* InSpell, FGameplayTag Reason)
{
	if (Spell && InSpell == Spell)
	{
		FailAge = 0.f;
		OnSlotFailed(Reason);
	}
}

void UAbilitySlotWidget::HandleQueuedSpellChanged(USpellDefinition* QueuedSpell)
{
	bQueued = Spell && QueuedSpell == Spell;
	RefreshRings();
}

void UAbilitySlotWidget::HandlePressed(const FInputActionValue& Value)
{
	PlayPressed();
}

void UAbilitySlotWidget::PlayPressed()
{
	if (Spell)
	{
		PressAge = 0.f;
		OnSlotPressed();
	}
}

// --- Display ---

void UAbilitySlotWidget::RefreshSpellDisplay()
{
	using AbilitySlotLocal::Shown;
	const bool bHasSpell = Spell != nullptr;
	UTexture2D* Texture = (Spell && !Spell->Icon.IsNull()) ? Spell->Icon.LoadSynchronous() : nullptr;
	if (Icon)
	{
		if (Texture)
		{
			Icon->SetBrushFromTexture(Texture);
		}
		Icon->SetVisibility(Shown(Texture != nullptr));
	}
	if (IconBackground)
	{
		IconBackground->SetVisibility(Shown(bHasSpell));
	}
	if (PlaceholderGlyph)
	{
		PlaceholderGlyph->SetVisibility(Shown(bHasSpell && !Texture));
	}
	RefreshOpacity();
	RefreshKeyLabel();
	RefreshRings();
	UpdateSwipe();
}

void UAbilitySlotWidget::RefreshOpacity()
{
	if (bIsDragVisual)
	{
		SetRenderOpacity(DragVisualOpacity);
	}
	else if (bBeingDragged)
	{
		SetRenderOpacity(DragSourceOpacity);
	}
	else
	{
		SetRenderOpacity(Spell ? 1.f : EmptyOpacity);
	}
}

// --- Drag and drop ---

void UAbilitySlotWidget::SetDragEnabled(bool bEnabled)
{
	bDragEnabled = bEnabled;
	SetVisibility(bEnabled ? ESlateVisibility::Visible : ESlateVisibility::HitTestInvisible);
	if (!bEnabled)
	{
		SetBeingDragged(false);
	}
}

void UAbilitySlotWidget::SetBeingDragged(bool bDragged)
{
	bBeingDragged = bDragged;
	RefreshOpacity();
}

FReply UAbilitySlotWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bDragEnabled && Spell && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		return UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton).NativeReply;
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UAbilitySlotWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
	if (!bDragEnabled || !Spell)
	{
		return;
	}
	UDragDropOperation* Operation = UWidgetBlueprintLibrary::CreateDragDropOperation(UDragDropOperation::StaticClass());
	if (!Operation)
	{
		return;
	}
	if (UAbilitySlotWidget* Visual = CreateWidget<UAbilitySlotWidget>(this, GetClass()))
	{
		Visual->bIsDragVisual = true;
		Visual->SetStyle(Style);
		Visual->SetSpell(Spell);
		Operation->DefaultDragVisual = Visual;
	}
	Operation->Payload = this;
	Operation->Pivot = EDragPivot::CenterCenter;
	OutOperation = Operation;
	SetBeingDragged(true);
}

bool UAbilitySlotWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	UAbilitySlotWidget* Source = InOperation ? Cast<UAbilitySlotWidget>(InOperation->Payload) : nullptr;
	if (!bDragEnabled || !Source)
	{
		return false;
	}
	Source->SetBeingDragged(false);
	if (Source != this)
	{
		OnSpellDropped.Broadcast(Source, this);
	}
	return true;
}

void UAbilitySlotWidget::NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDragCancelled(InDragDropEvent, InOperation);
	SetBeingDragged(false);
}

void UAbilitySlotWidget::RefreshRings()
{
	using AbilitySlotLocal::Shown;
	if (CastRing)
	{
		CastRing->SetVisibility(Shown(bCasting));
	}
	if (CastGlow)
	{
		CastGlow->SetVisibility(Shown(bCasting));
	}
	if (QueuedRing)
	{
		QueuedRing->SetVisibility(Shown(bQueued));
	}
	if (ProcGlow)
	{
		ProcGlow->SetVisibility(Shown(bProcHighlight && Spell != nullptr));
	}
}

void UAbilitySlotWidget::UpdateSwipe()
{
	const UCastingComponent* Comp = Casting.Get();
	float Percent = 0.f;
	if (Comp && Spell)
	{
		const float GCDRemaining = Spell->bCastableDuringGlobalCooldown ? 0.f : Comp->GetGCDRemaining();
		const float CooldownRemaining = Spell->Cooldown > 0.f ? Comp->GetCooldownRemaining(Spell) : 0.f;
		Percent = CooldownRemaining > GCDRemaining
			? FCastingUIMath::ComputeSwipePercent(CooldownRemaining, Spell->Cooldown)
			: FCastingUIMath::ComputeSwipePercent(GCDRemaining, Comp->GetGCDDuration());
	}
	if (CooldownSwipe)
	{
		CooldownSwipe->SetPercent(Percent);
		CooldownSwipe->SetVisibility(AbilitySlotLocal::Shown(Percent > 0.f));
	}
	if (SwipeHand)
	{
		const bool bHand = bShowSwipeHand && Percent > 0.f;
		SwipeHand->SetVisibility(AbilitySlotLocal::Shown(bHand));
		if (bHand)
		{
			FWidgetTransform Transform;
			Transform.Translation = FVector2D(0.0, -SwipeHandSize.Y * 0.5);
			Transform.Angle = FCastingUIMath::ComputeSwipeHandAngle(Percent);
			SwipeHand->SetRenderTransform(Transform);
		}
	}
}

void UAbilitySlotWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Clock += InDeltaTime;
	PressAge += InDeltaTime;
	FailAge += InDeltaTime;

	UpdateSwipe();

	if (IconRoot)
	{
		const float Scale = PressAge < PressTime ? PressScale : 1.f;
		IconRoot->SetRenderScale(FVector2D(Scale, Scale));
	}
	if (FailTint)
	{
		const float Alpha = FailFlashTime > 0.f && FailAge < FailFlashTime ? FailFlashOpacity * (1.f - FailAge / FailFlashTime) : 0.f;
		FailTint->SetRenderOpacity(Alpha);
		FailTint->SetVisibility(AbilitySlotLocal::Shown(Alpha > 0.f));
	}
	if (QueuedRing && bQueued)
	{
		const float Wave = 0.5f + 0.5f * FMath::Cos(TWO_PI * Clock / FMath::Max(QueuedPulsePeriod, KINDA_SMALL_NUMBER));
		QueuedRing->SetRenderOpacity(FMath::Lerp(QueuedPulseMinOpacity, 1.f, Wave));
	}
	if (ProcGlow && bProcHighlight)
	{
		const float Wave = 0.5f + 0.5f * FMath::Cos(TWO_PI * Clock / FMath::Max(ProcPulsePeriod, KINDA_SMALL_NUMBER));
		ProcGlow->SetRenderOpacity(FMath::Lerp(QueuedPulseMinOpacity, 1.f, Wave));
	}

	// Charges of a charged spell, and a dim icon while its cost cannot be paid.
	const UCastingComponent* Comp = Casting.Get();
	if (ChargeLabel)
	{
		const bool bCharged = Spell && Comp && Comp->UsesCharges(Spell);
		if (bCharged)
		{
			ChargeLabel->SetText(FText::AsNumber(Comp->GetCharges(Spell)));
		}
		ChargeLabel->SetVisibility(AbilitySlotLocal::Shown(bCharged));
	}
	const bool bUnpayable = Spell && Comp && !Comp->CanPayCost(Spell);
	const float Brightness = bUnpayable ? UnpayableIconBrightness : (bQueued ? QueuedIconBrightness : 1.f);
	const FLinearColor IconTint(Brightness, Brightness, Brightness, 1.f);
	if (Icon)
	{
		Icon->SetColorAndOpacity(IconTint);
	}
	if (PlaceholderGlyph)
	{
		PlaceholderGlyph->SetTint(IconTint);
	}
}
