#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DTFrenzyBuffComponent.generated.h"

class ADTEnemyCharacter;
class UDecalComponent;
class UDTSpellEffect_Frenzy;
class UMaterialInstanceDynamic;
class UNiagaraComponent;

/**
 * Frenzy on one soldier (added by UDTSpellEffect_Frenzy, numbers in that asset): from the cast its swings deal more and
 * come faster for Duration seconds; when the shout's wave reaches it (Delay), its raging aura and the red circle at
 * its feet fade in, and fade out when the rage ends. A new Frenzy restarts it. It ends early if the soldier falls or
 * leaves the army; then the component goes.
 */
UCLASS(ClassGroup = (DarkTouch), NotBlueprintable)
class DARKTOUCH_API UDTFrenzyBuffComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDTFrenzyBuffComponent();

	/** Starts (or restarts) Frenzy on Soldier, its look appearing Delay seconds from now. Returns its component. */
	static UDTFrenzyBuffComponent* Apply(ADTEnemyCharacter* Soldier, const UDTSpellEffect_Frenzy* Effect, float Delay, float BonusOverride = -1.f);

	bool IsRaging() const { return TimeLeft > 0.f; }
	float GetTimeLeft() const { return TimeLeft; }
	/** The look is shown (the wave has reached it, the rage is on). */
	bool IsLookShown() const { return bLookShown; }

	/** Advances the rage (called by TickComponent; tests call it directly). */
	void AdvanceTime(float DeltaSeconds);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Start(const UDTSpellEffect_Frenzy* InEffect, float Delay, float BonusOverride = -1.f);
	void ShowLook();
	void SetLookFade(float Fade);
	void EndRage();
	void ClearLook();

	UPROPERTY(Transient)
	TObjectPtr<const UDTSpellEffect_Frenzy> Effect;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> Aura;

	UPROPERTY(Transient)
	TObjectPtr<UDecalComponent> Circle;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> CircleMaterial;

	float TimeLeft = 0.f;
	float LookDelay = 0.f;
	float Fade = 0.f;
	float CircleIntensity = 1.f;
	float CircleFill = 1.f;
	bool bLookShown = false;
};
