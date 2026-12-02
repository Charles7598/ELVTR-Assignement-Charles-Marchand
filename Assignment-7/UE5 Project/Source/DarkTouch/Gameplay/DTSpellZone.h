#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DTSpellZone.generated.h"

/**
 * A spell that stays on the ground for a while after it is cast (spell variants: Grave Splinters' slowing shards,
 * Creeping Hands' growing circle, Slow Nova's second hit). Runs OnPulse every Interval seconds (and once at the start
 * when bPulseAtStart) for Duration seconds, then OnEnd, then goes. The variant code gives the callbacks.
 */
UCLASS(NotBlueprintable)
class DARKTOUCH_API ADTSpellZone : public AActor
{
	GENERATED_BODY()

public:
	ADTSpellZone();

	using FPulse = TFunction<void(ADTSpellZone& Zone)>;

	/** Spawns a zone at Center. Interval 0 or less = no pulses (only OnEnd after Duration). */
	static ADTSpellZone* Start(AActor* Caster, const FVector& Center, float Duration, float Interval, bool bPulseAtStart, FPulse OnPulse, FPulse OnEnd = nullptr);

	AActor* GetCaster() const { return Caster.Get(); }

	/** Seconds since the zone started, and its whole duration. */
	float GetElapsed() const { return Elapsed; }
	float GetDuration() const { return Duration; }

	/** 0..1 through the zone's life. */
	float GetProgress() const { return Duration > 0.f ? FMath::Clamp(Elapsed / Duration, 0.f, 1.f) : 1.f; }

	/** Actors the zone already acted on (a pulse can skip them: "roots whoever walks in" once). */
	bool HasTouched(const AActor* Actor) const;
	void MarkTouched(AActor* Actor);

	virtual void Tick(float DeltaSeconds) override;

	/** Moves the zone's clock (Tick does it; tests call it). */
	void AdvanceTime(float DeltaSeconds);

private:
	TWeakObjectPtr<AActor> Caster;
	FPulse OnPulse;
	FPulse OnEnd;
	float Duration = 0.f;
	float Interval = 0.f;
	float Elapsed = 0.f;
	float UntilPulse = 0.f;
	bool bEnded = false;
	TArray<TWeakObjectPtr<AActor>> Touched;
};
