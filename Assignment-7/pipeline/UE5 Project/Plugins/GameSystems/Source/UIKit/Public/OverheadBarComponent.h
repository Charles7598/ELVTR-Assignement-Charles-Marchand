#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "Engine/DataAsset.h"
#include "UIKitTypes.h"
#include "OverheadBarComponent.generated.h"

class UResourceBarWidget;

/** Numbers of an overhead bar (enemy HP above the head). One asset per kind of bar. */
UCLASS(BlueprintType)
class UIKIT_API UOverheadBarConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** The bar widget (a thin WBP of UResourceBarWidget). None = the C++ default layout. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overhead Bar")
	TSubclassOf<UResourceBarWidget> WidgetClass;

	/** Size of the bar on screen, reference pixels at 1080p (the bar keeps this size at any distance). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overhead Bar")
	FVector2D BarSize = FVector2D(120.0, 12.0);

	/** Height of the bar's bottom edge above the owner's root (capsule centre for a character), cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overhead Bar", meta = (Units = "cm"))
	float HeightOffset = 125.f;

	/** The bar hides beyond this distance from the camera, cm. 0 = no limit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overhead Bar", meta = (ClampMin = "0", Units = "cm"))
	float MaxVisibleDistance = 3000.f;

	/** Hide the bar while the owner is dead. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overhead Bar")
	bool bHideWhenDead = true;

	/** Show "current / max" on the bar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overhead Bar")
	bool bShowValueText = false;
};

/**
 * A resource bar drawn above an actor (enemy HP), in screen space so it keeps its pixel size and stays readable.
 * Generic: it never reads gameplay. The owner calls SetValues on a change and SetDead on death / revive.
 * Hides when dead (config) and beyond MaxVisibleDistance from the local player's camera.
 */
UCLASS(ClassGroup = (UI), meta = (BlueprintSpawnableComponent))
class UIKIT_API UOverheadBarComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	UOverheadBarComponent();

	/** Size, height, visibility distance and widget class. Set before BeginPlay (the owner may set it from its own data). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overhead Bar")
	TObjectPtr<UOverheadBarConfig> Config;

	/** New values. bInstant: no damage trail (first bind, revive). */
	UFUNCTION(BlueprintCallable, Category = "Overhead Bar")
	void SetValues(float Current, float Max, bool bInstant = false);

	/** The owner died (true) or came back (false). */
	UFUNCTION(BlueprintCallable, Category = "Overhead Bar")
	void SetDead(bool bInDead);

	/** A symbol left of the bar (a unit's rank), in Color. None hides it. Kept until the widget exists. */
	UFUNCTION(BlueprintCallable, Category = "Overhead Bar")
	void SetBadge(EUIKitBadgeShape Shape, FLinearColor Color);

	UFUNCTION(BlueprintPure, Category = "Overhead Bar")
	EUIKitBadgeShape GetBadgeShape() const { return BadgeShape; }

	UFUNCTION(BlueprintPure, Category = "Overhead Bar")
	FLinearColor GetBadgeColor() const { return BadgeColor; }

	UFUNCTION(BlueprintPure, Category = "Overhead Bar")
	bool IsBarShown() const { return bShown; }

	UFUNCTION(BlueprintPure, Category = "Overhead Bar")
	bool IsOwnerDead() const { return bDead; }

	/** Current / Max, 0..1. */
	UFUNCTION(BlueprintPure, Category = "Overhead Bar")
	float GetFraction() const { return MaxValue > 0.f ? FMath::Clamp(CurrentValue / MaxValue, 0.f, 1.f) : 0.f; }

	/** The bar widget, once created (null before BeginPlay or without a local player). */
	UResourceBarWidget* GetBarWidget() const;

	/**
	 * The visibility rule. DistanceToViewer < 0 = no viewer known (shown). MaxVisibleDistance 0 = no distance limit.
	 * Shown at exactly MaxVisibleDistance.
	 */
	static bool ShouldShowBar(bool bIsDead, bool bHideWhenDead, float DistanceToViewer, float MaxVisibleDistance);

	/** Applies the config: widget class, size, height. Called on BeginPlay. */
	void ApplyConfig();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/** Distance from the local player's camera, cm; -1 when there is none. */
	float GetViewerDistance() const;

	void UpdateShown();
	void PushValues(bool bInstant);

	/** Gives a widget everything kept here: size, value text, values (no trail), badge. */
	void ApplyStateToWidget(UResourceBarWidget* Bar);

	/** Draw size = bar + badge; pivot keeps the bar itself centred over the owner. */
	void UpdateDrawLayout(const UResourceBarWidget* Bar);

	/** The widget that last got the full state (a new one gets it on the next tick). */
	TWeakObjectPtr<UResourceBarWidget> PushedWidget;

	float CurrentValue = 1.f;
	float MaxValue = 1.f;
	bool bDead = false;
	bool bShown = true;
	EUIKitBadgeShape BadgeShape = EUIKitBadgeShape::None;
	FLinearColor BadgeColor = FLinearColor::White;
};
