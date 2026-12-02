#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DTStatusComponent.generated.h"

/** What a timed status changes on a character. */
enum class EDTStatus : uint8
{
	/** Movement speed: multiplied (0.7 = slowed by 30%, 1.2 = 20% faster). */
	MoveSpeed,
	/** Damage the character deals with its attacks: multiplied. */
	DamageDealt,
	/** Part of the damage the character deals that heals it: added (0.1 = 10%). */
	Lifesteal
};

/**
 * Timed statuses from spell variants on a character (an enemy, a soldier or the player): slows and hastes, a weaker or
 * stronger attack, healing on hit. One value per source and kind (setting it again replaces it and refreshes its
 * time); values of one kind multiply (Lifesteal: add). Added to the character the first time a status is set.
 */
UCLASS(ClassGroup = (DarkTouch))
class DARKTOUCH_API UDTStatusComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDTStatusComponent();

	/** The character's statuses; bCreate: adds the component when it has none. */
	static UDTStatusComponent* Get(AActor* Actor, bool bCreate);

	/** Sets a status for Duration seconds (0 or less = until removed). */
	void SetStatus(EDTStatus Kind, FName Source, float Value, float Duration);

	void RemoveStatus(EDTStatus Kind, FName Source);

	/** MoveSpeed and DamageDealt: the product of the live values (1 when none). Lifesteal: their sum (0 when none). */
	float GetValue(EDTStatus Kind) const;

	/** GetValue of the character's statuses, the neutral value when it has none. */
	static float GetValueOf(const AActor* Actor, EDTStatus Kind);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Seconds of play this component counts (statuses expire with it; tests advance it). */
	void AdvanceTime(float DeltaSeconds);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	struct FStatus
	{
		EDTStatus Kind = EDTStatus::MoveSpeed;
		FName Source;
		float Value = 1.f;
		/** Seconds left; 0 or less = until removed. */
		float TimeLeft = 0.f;
		bool bTimed = false;
	};

	/** Applies the speed to the owner's movement: its own speed x the live MoveSpeed values. */
	void ApplySpeed();

	TArray<FStatus> Statuses;

	/** The owner's speed without statuses, and the speed this component last set (another change since = a new base). */
	float BaseSpeed = -1.f;
	float AppliedSpeed = -1.f;
};
