#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DTRotCurseComponent.generated.h"

class UDTSpellEffect_Rot;
class UMaterialInstanceDynamic;
class UNiagaraComponent;
class USkeletalMeshComponent;
class USkinnedMeshComponent;
class USpellDefinition;

/**
 * Rot's curse on one enemy (see UDTSpellEffect_Rot for the rule and every number): a tick of damage every
 * TickInterval until Duration is spent, veins spreading from the strike and flashing at each tick, smoke on the body.
 * Added by UDTSpellEffect_Rot::Execute through Apply(); casting Rot again on the same enemy refreshes it (no stack).
 * It goes by itself when the curse is over (after the veins fade) or when its enemy dies.
 */
UCLASS(ClassGroup = (DarkTouch))
class DARKTOUCH_API UDTRotCurseComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDTRotCurseComponent();

	/** Curses Target (or refreshes its curse). Returns the curse, or null if Target cannot be cursed. */
	static UDTRotCurseComponent* Apply(AActor* Target, AActor* Caster, const UDTSpellEffect_Rot* Effect, const USpellDefinition* Spell, const FVector& Strike);

	/** The live curse on Actor, or null. */
	static UDTRotCurseComponent* Find(const AActor* Actor);

	/** Still dealing damage (false while the veins fade out after the last tick). */
	bool IsCursing() const { return TicksLeft > 0; }
	int32 GetTicksLeft() const { return TicksLeft; }
	int32 GetTicksDealt() const { return TicksDealt; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Start(AActor* InCaster, const UDTSpellEffect_Rot* InEffect, const USpellDefinition* InSpell, const FVector& Strike);
	void DealTick();
	/** Damage is over: the veins fade, then the curse goes. bAtOnce: the enemy died, nothing to fade. */
	void Finish(bool bAtOnce);
	void ClearLook();
	FVector GetStrikeWorld() const;

	UPROPERTY(Transient)
	TObjectPtr<const UDTSpellEffect_Rot> Effect;

	UPROPERTY(Transient)
	TObjectPtr<const USpellDefinition> Spell;

	TWeakObjectPtr<AActor> Caster;

	UPROPERTY(Transient)
	TObjectPtr<USkinnedMeshComponent> Body;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Veins;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> Mist;

	/** The smoke spike of the first strike, while it is still coming. */
	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> StrikeSmoke;

	/** Spawns a smoke system on the body with the curse's colours. */
	UNiagaraComponent* SpawnSmoke(class UNiagaraSystem* System) const;

	/** The strike, in the body's own space, so the veins keep growing from it when the body moves. */
	FVector StrikeLocal = FVector::ZeroVector;
	int32 TicksLeft = 0;
	int32 TicksDealt = 0;
	float UntilNextTick = 0.f;
	float SinceApplied = 0.f;
	float SincePulse = 0.f;
	float SinceFinished = 0.f;
	bool bFirstHitPending = true;
	bool bFinished = false;
};
