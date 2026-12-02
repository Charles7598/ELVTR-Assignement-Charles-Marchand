#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DTSwapSequence.generated.h"

class ACameraActor;
class ADTEnemyCharacter;
class APawn;
class UDecalComponent;
class UDTSpellEffect_Swap;
class UMaterialInstanceDynamic;
class UNiagaraComponent;
class UPoseableMeshComponent;
class UStaticMeshComponent;

/**
 * One Swap, from the cast to the last fading afterimage (see UDTSpellEffect_Swap for the look; every number there):
 * - cast: thread from the arm to the soldier, rune under it, both sink into smoke, the camera starts to travel;
 * - after TravelTime: the two exchange places (feet on feet), flash halfway, a ring at each arrival point, a shadow
 *   afterimage at each starting point, the view settles back on the player;
 * - then the smoke thins out and the afterimages fade; the actor goes.
 * Spawned by the effect; nothing to set on it.
 */
UCLASS(NotBlueprintable)
class DARKTOUCH_API ADTSwapSequence : public AActor
{
	GENERATED_BODY()

public:
	ADTSwapSequence();

	/** Starts the swap of Caster with Soldier. */
	void Start(const UDTSpellEffect_Swap* InEffect, APawn* InCaster, ADTEnemyCharacter* InSoldier);

	virtual void Tick(float DeltaSeconds) override;

	bool HasSwapped() const { return bSwapped; }
	int32 GetNumAfterimages() const { return Afterimages.Num(); }
	ACameraActor* GetTravelCamera() const { return TravelCamera; }

	/** Where an actor stands on the ground (bottom of its capsule). */
	static FVector GetFeet(const AActor* Actor);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void DoSwap();
	/** Something went away before the exchange: give the view and the controls back and go. */
	void Abort();
	void UpdateLink();
	void SpawnAfterimage(const AActor* From);
	void ReleaseControl();
	float GetLifetimeAfterSwap() const;

	UPROPERTY(Transient)
	TObjectPtr<const UDTSpellEffect_Swap> Effect;

	TWeakObjectPtr<APawn> Caster;
	TWeakObjectPtr<ADTEnemyCharacter> Soldier;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Link;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UDecalComponent> Rune;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> LinkMaterial;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UNiagaraComponent>> Smokes;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPoseableMeshComponent>> Afterimages;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> AfterimageMaterials;

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> TravelCamera;

	FVector CameraStart = FVector::ZeroVector;
	FVector CameraTravel = FVector::ZeroVector;
	float Elapsed = 0.f;
	float SinceSwap = 0.f;
	bool bStarted = false;
	bool bSwapped = false;
	bool bSmokeStopped = false;
	bool bHoldsMoveInput = false;
	bool bSoldierFrozen = false;
};
