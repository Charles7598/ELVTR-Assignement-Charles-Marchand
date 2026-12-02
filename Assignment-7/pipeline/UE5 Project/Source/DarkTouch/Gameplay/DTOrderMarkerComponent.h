#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ArmyComponent.h"
#include "DTOrderMarkerComponent.generated.h"

class ADTEnemyCharacter;
class ADTOrderMarker;
class UDTOrderMarkerStyle;

/**
 * The world markers of the army orders on the player (designer, 2026-11-19, W2-UI-12; look in UDTOrderMarkerStyle):
 * - while a command group is selected (the order bar is open), an aim ring follows the crosshair on the ground, a
 *   dotted line from the hand to it; greyed when an order could not go there (out of range);
 * - an order given leaves its marker: Move, a banner where the group holds; Attack, crossed blades under the enemy;
 *   Protect, a pulse at the hero's feet. One marker per group: a new order replaces it; it fades when the order ends
 *   (the enemy falls, the group has no soldier on it any more);
 * - the corpse a corpse spell aims at gets a ring of thorns in its rank colour.
 * ADTPlayerCharacter drives it; it only shows, it never changes an order.
 */
UCLASS(ClassGroup = (DarkTouch), meta = (BlueprintSpawnableComponent))
class DARKTOUCH_API UDTOrderMarkerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDTOrderMarkerComponent();

	/** The look (DA_OrderMarkerStyle). Null = no marker at all. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Orders")
	TObjectPtr<UDTOrderMarkerStyle> Style;

	/** The aim ring of group Group (INDEX_NONE hides it) at Ground, the line from Hand; bValid: an order could go there. */
	void UpdateAim(int32 Group, const FVector& Ground, const FVector& Hand, bool bValid);

	/** An order was given to Group: its marker (Move at Place, Attack under Target, Protect at the owner's feet). */
	void ShowOrder(int32 Group, EArmyOrder Order, AActor* Target, const FVector& Place);

	/** The corpse a corpse spell aims at now (null = none). */
	void SetAimedCorpse(ADTEnemyCharacter* Corpse);

	ADTOrderMarker* GetAimMarker() const { return AimMarker; }
	ADTOrderMarker* GetCorpseMarker() const { return CorpseMarker; }
	/** The marker of Group's last order, if it still shows. */
	ADTOrderMarker* GetGroupMarker(int32 Group) const;

	/** Ends the markers of orders that no longer hold (called by TickComponent; tests call it directly). */
	void CheckOrders();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	ADTOrderMarker* SpawnMarker(int32 Kind, const FVector& Location, const FLinearColor& Color);
	void PlayOrderSound(EArmyOrder Order, const FVector& Location) const;

	UPROPERTY(Transient)
	TObjectPtr<ADTOrderMarker> AimMarker;

	UPROPERTY(Transient)
	TObjectPtr<ADTOrderMarker> CorpseMarker;

	/** One per command group (index = group). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<ADTOrderMarker>> GroupMarkers;

	/** What each group's marker shows (to know when its order ends). */
	TArray<EArmyOrder> GroupOrders;
	TArray<FVector> GroupPlaces;
};
