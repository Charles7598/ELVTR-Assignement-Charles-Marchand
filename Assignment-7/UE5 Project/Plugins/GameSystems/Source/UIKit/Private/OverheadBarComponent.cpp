#include "OverheadBarComponent.h"
#include "ResourceBarWidget.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

UOverheadBarComponent::UOverheadBarComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetWidgetSpace(EWidgetSpace::Screen);
	SetDrawAtDesiredSize(true);
	SetPivot(FVector2D(0.5, 1.0)); // Bottom-centre of the bar on the anchor point.
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	CanCharacterStepUpOn = ECB_No;
	SetCastShadow(false);
}

bool UOverheadBarComponent::ShouldShowBar(bool bIsDead, bool bHideWhenDead, float DistanceToViewer, float MaxVisibleDistance)
{
	if (bIsDead && bHideWhenDead)
	{
		return false;
	}
	if (MaxVisibleDistance > 0.f && DistanceToViewer >= 0.f && DistanceToViewer > MaxVisibleDistance)
	{
		return false;
	}
	return true;
}

UResourceBarWidget* UOverheadBarComponent::GetBarWidget() const
{
	return Cast<UResourceBarWidget>(GetUserWidgetObject());
}

void UOverheadBarComponent::ApplyConfig()
{
	if (!Config)
	{
		return;
	}
	SetWidgetClass(Config->WidgetClass ? Config->WidgetClass : TSubclassOf<UUserWidget>(UResourceBarWidget::StaticClass()));
	SetDrawSize(Config->BarSize);
	SetRelativeLocation(FVector(0.f, 0.f, Config->HeightOffset));
}

void UOverheadBarComponent::BeginPlay()
{
	ApplyConfig(); // Before the widget is created by the base class.
	Super::BeginPlay();
	if (UResourceBarWidget* Bar = GetBarWidget())
	{
		ApplyStateToWidget(Bar);
	}
	UpdateShown();
}

void UOverheadBarComponent::ApplyStateToWidget(UResourceBarWidget* Bar)
{
	if (!Bar)
	{
		return;
	}
	PushedWidget = Bar;	if (Config)
	{
		Bar->SetBarSize(Config->BarSize);
		Bar->SetShowValueText(Config->bShowValueText);
	}
	Bar->SetValues(CurrentValue, MaxValue, /*bInstant*/ true);
	Bar->SetBadge(BadgeShape, BadgeColor);
	UpdateDrawLayout(Bar);
}

void UOverheadBarComponent::UpdateDrawLayout(const UResourceBarWidget* Bar)
{
	const FVector2D BarSize = Config ? Config->BarSize : (Bar ? Bar->BarSize : GetDrawSize());
	const bool bHasBadge = BadgeShape != EUIKitBadgeShape::None && Bar;
	const double BadgeWidth = bHasBadge ? Bar->BadgeSize + Bar->BadgeGap : 0.0;
	const FVector2D Size(BarSize.X + BadgeWidth, bHasBadge ? FMath::Max(BarSize.Y, static_cast<double>(Bar->BadgeSize)) : BarSize.Y);
	SetDrawSize(Size);
	// The bar (not bar + badge) stays centred over the owner; the badge hangs to its left.
	SetPivot(FVector2D(Size.X > 0.0 ? (BadgeWidth + BarSize.X * 0.5) / Size.X : 0.5, 1.0));
}

void UOverheadBarComponent::SetBadge(EUIKitBadgeShape Shape, FLinearColor Color)
{
	BadgeShape = Shape;
	BadgeColor = Color;
	if (UResourceBarWidget* Bar = GetBarWidget())
	{
		Bar->SetBadge(BadgeShape, BadgeColor);
		UpdateDrawLayout(Bar);
	}
}

void UOverheadBarComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	// The widget may be created after BeginPlay (no local player yet then): give a new widget the kept state.
	if (UResourceBarWidget* Bar = GetBarWidget(); Bar && Bar != PushedWidget.Get())
	{
		ApplyStateToWidget(Bar);
	}
	UpdateShown();
}

void UOverheadBarComponent::SetValues(float Current, float Max, bool bInstant)
{
	CurrentValue = Current;
	MaxValue = Max;
	PushValues(bInstant);
}

void UOverheadBarComponent::SetDead(bool bInDead)
{
	bDead = bInDead;
	UpdateShown();
}

void UOverheadBarComponent::PushValues(bool bInstant)
{
	if (UResourceBarWidget* Bar = GetBarWidget())
	{
		Bar->SetValues(CurrentValue, MaxValue, bInstant);
	}
}

float UOverheadBarComponent::GetViewerDistance() const
{
	const UWorld* World = GetWorld();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	const APlayerCameraManager* Camera = PC ? PC->PlayerCameraManager.Get() : nullptr;
	return Camera ? static_cast<float>(FVector::Dist(Camera->GetCameraLocation(), GetComponentLocation())) : -1.f;
}

void UOverheadBarComponent::UpdateShown()
{
	const bool bHideWhenDead = Config ? Config->bHideWhenDead : true;
	const float MaxDistance = Config ? Config->MaxVisibleDistance : 0.f;
	const bool bNewShown = ShouldShowBar(bDead, bHideWhenDead, GetViewerDistance(), MaxDistance);
	const bool bChanged = bNewShown != bShown;
	bShown = bNewShown;
	if (bChanged)
	{
		SetHiddenInGame(!bShown);
	}
	if (UUserWidget* BarWidget = GetUserWidgetObject())
	{
		const ESlateVisibility Wanted = bShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
		if (BarWidget->GetVisibility() != Wanted)
		{
			BarWidget->SetVisibility(Wanted);
		}
	}
}
