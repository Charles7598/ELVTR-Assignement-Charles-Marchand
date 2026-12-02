#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DTHungerSequence.generated.h"

class ADTEnemyCharacter;
class APawn;
class UDTSpellEffect_Hunger;
class UMaterialInstanceDynamic;
class UNiagaraComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;

/**
 * One Hunger, from the cast to the end of the hero's glow (see UDTSpellEffect_Hunger for the look; every number there):
 * - cast: two jaws of fangs appear open around the soldier, facing the hero, and close on it;
 * - BiteTime: they snap shut in a flash, the soldier falls (a corpse again, still in the army), its life leaves it;
 * - wisps of the soldier's smoke fly from its body to the hero's hand; when the last arrives he is healed and glows;
 * - then the jaws and the glow fade; the actor goes. Spawned by the effect; nothing to set on it.
 */
UCLASS(NotBlueprintable)
class DARKTOUCH_API ADTHungerSequence : public AActor
{
	GENERATED_BODY()

public:
	ADTHungerSequence();

	/** Starts eating Soldier for Caster. */
	void Start(const UDTSpellEffect_Hunger* InEffect, APawn* InCaster, ADTEnemyCharacter* InSoldier);

	virtual void Tick(float DeltaSeconds) override;

	bool HasBitten() const { return bBitten; }
	bool HasHealed() const { return bHealed; }
	/** The health the bite took for the hero (given when the stream arrives). */
	int32 GetHeal() const { return Heal; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Bite();
	void Arrive();
	void PlaceJaws(float Closed, float Opacity, float Scale = 1.f);
	FVector GetHand() const;
	/** Where the wisps end in the hero (his chest). */
	FVector GetDrainTarget() const;
	void ClearGlow();

	UPROPERTY(Transient)
	TObjectPtr<const UDTSpellEffect_Hunger> Effect;

	TWeakObjectPtr<APawn> Caster;
	TWeakObjectPtr<ADTEnemyCharacter> Soldier;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> UpperJaw;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> LowerJaw;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> JawMaterial;

	/** The wisps of the soldier's smoke flying to the hero (null before a wisp leaves and once it has arrived). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UNiagaraComponent>> Wisps;

	/** Where each wisp leaves from, the side its arc swings to, and whether it has arrived. */
	TArray<FVector> WispStarts;
	TArray<FVector> WispSides;
	TArray<FVector> WispLast;
	TArray<bool> WispArrived;
	FLinearColor DrainAura = FLinearColor::Black;
	FLinearColor DrainEdge = FLinearColor::White;

	void UpdateWisps(float DeltaSeconds);

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> GlowBody;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GlowMaterial;

	/** Where the fangs meet (the soldier's chest when cast), and the way the jaws face (toward the hero). */
	FVector BitePoint = FVector::ZeroVector;
	FRotator JawFacing = FRotator::ZeroRotator;
	int32 Heal = 0;
	float Elapsed = 0.f;
	float SinceBite = 0.f;
	float SinceArrive = 0.f;
	bool bStarted = false;
	bool bBitten = false;
	bool bHealed = false;
};
