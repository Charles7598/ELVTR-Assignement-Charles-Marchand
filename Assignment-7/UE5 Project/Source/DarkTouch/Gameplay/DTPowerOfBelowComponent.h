#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DTPowerOfBelowComponent.generated.h"

class UDecalComponent;
class UDTSpellEffect_PowerOfBelow;
class UMaterialInstanceDynamic;
class UNiagaraComponent;

/**
 * Power of Below on the hero (added by UDTSpellEffect_PowerOfBelow, numbers in that asset): turns the casting boost on
 * for Duration seconds and shows the aura over the body and the cyan circle under the feet, faded in and out. A recast
 * restarts the time. When it ends the boost goes off; it ends at once if the hero dies.
 */
UCLASS(ClassGroup = (DarkTouch), NotBlueprintable)
class DARKTOUCH_API UDTPowerOfBelowComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDTPowerOfBelowComponent();

	/** The casting boost's source name on the hero's UCastingComponent. */
	static const FName BoostSource;

	/** Starts (or restarts) Power of Below on Hero. Returns its component. */
	static UDTPowerOfBelowComponent* Apply(AActor* Hero, const UDTSpellEffect_PowerOfBelow* Effect);

	bool IsActive() const { return TimeLeft > 0.f; }

	/** Rage from Below: the damage multiplier of Spell cast by Hero right now (1 when it does not apply). */
	static float GetSpellDamageScale(const AActor* Hero, const class USpellDefinition* Spell);
	float GetTimeLeft() const { return TimeLeft; }

	/** Advances it (called by TickComponent; tests call it directly). */
	void AdvanceTime(float DeltaSeconds);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Start(const UDTSpellEffect_PowerOfBelow* InEffect);
	void ShowLook();
	void SetLookFade(float InFade);
	void End();
	void ClearLook();

	UPROPERTY(Transient)
	TObjectPtr<const UDTSpellEffect_PowerOfBelow> Effect;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> Aura;

	UPROPERTY(Transient)
	TObjectPtr<UDecalComponent> Circle;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> CircleMaterial;

	float TimeLeft = 0.f;
	float Fade = 0.f;
	float CircleIntensity = 1.f;
	float CircleFill = 1.f;
};
