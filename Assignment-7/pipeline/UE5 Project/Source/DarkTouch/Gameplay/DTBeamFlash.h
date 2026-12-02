#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DTBeamFlash.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * A thin beam of light from one point to another that fades out and goes (Rot's thread from the arm to its target).
 * The mesh is 100 cm tall along Z and 100 cm wide (the engine cylinder); the material's scalar "Opacity" fades it.
 * Spawn it with Show(); nothing to set on the actor.
 */
UCLASS(NotBlueprintable)
class DARKTOUCH_API ADTBeamFlash : public AActor
{
	GENERATED_BODY()

public:
	ADTBeamFlash();

	/** Spawns a beam from Start to End, Width cm thick, fading over Duration seconds. Null if it could not spawn. */
	static ADTBeamFlash* Show(UWorld* World, const FVector& Start, const FVector& End, UStaticMesh* Mesh, UMaterialInterface* Material, float Width, float Duration);

	virtual void Tick(float DeltaSeconds) override;

	UStaticMeshComponent* GetBeam() const { return Beam; }

private:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Beam;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Material;

	float Duration = 0.f;
	float Elapsed = 0.f;
};
