#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DTGraspHands.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

/** How the ghost arms of a root look. Lives in the spell effect asset. */
USTRUCT(BlueprintType)
struct DARKTOUCH_API FDTGraspHandsSettings
{
	GENERATED_BODY()

	/** One arm: origin where it leaves the ground, forearm along +Z, palm toward +X. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hands")
	TObjectPtr<UStaticMesh> ArmMesh;

	/** Empty = the mesh's own material. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hands")
	TObjectPtr<UMaterialInterface> ArmMaterial;

	/** Pairs of arms around each target (designer 2026-11-10, W2-GP-27: 3). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hands", meta = (ClampMin = "1"))
	int32 PairCount = 3;

	/** Angle between the two arms of a pair, seen from above. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hands", meta = (ClampMin = "0", ClampMax = "120", Units = "deg"))
	float PairSpread = 40.f;

	/** Half height of the capsule of a mob of normal size, in cm: bigger mobs get proportionally bigger arms. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hands", meta = (ClampMin = "1", Units = "cm"))
	float ReferenceHalfHeight = 89.f;

	/** Size of an arm on a mob of normal size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hands", meta = (ClampMin = "0.01"))
	float ArmScale = 1.35f;

	/** How far from the mob's centre an arm leaves the ground, on a mob of normal size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hands", meta = (ClampMin = "0", Units = "cm"))
	float ArmDistance = 55.f;

	/** How much the arm leans toward the mob. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hands", meta = (ClampMin = "0", ClampMax = "80", Units = "deg"))
	float ArmLean = 30.f;

	/** How deep an arm starts under the ground, on a mob of normal size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hands", meta = (ClampMin = "0", Units = "cm"))
	float BuriedDepth = 80.f;

	/** Seconds an arm takes to burst out of the ground. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hands", meta = (ClampMin = "0.01", Units = "s"))
	float RiseTime = 0.25f;

	/** Seconds an arm takes to go back under once the root ends. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hands", meta = (ClampMin = "0.01", Units = "s"))
	float SinkTime = 0.4f;

	/** Delay between one arm coming out and the next. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hands", meta = (ClampMin = "0", Units = "s"))
	float ArmStagger = 0.04f;
};

/**
 * The ghost arms holding one target while it is rooted. They rise out of the ground around its legs, hold, then sink.
 * Purely visual: the root itself is on the enemy. There is at most one per target; a new root extends it.
 */
UCLASS(NotBlueprintable)
class DARKTOUCH_API ADTGraspHands : public AActor
{
	GENERATED_BODY()

public:
	ADTGraspHands();

	/** Shows the arms on Target for Duration seconds, or extends the ones it already has. */
	static ADTGraspHands* ShowOn(AActor* Target, const FDTGraspHandsSettings& Settings, float Duration);

	/** How far out of the ground an arm is, 0 (buried) to 1 (out), at Age seconds. HoldEnd = when it starts to sink. */
	static float ComputeRise(float Age, float HoldEnd, float RiseTime, float SinkTime);

	/** How much bigger the arms are on a target of this half height than on a mob of normal size. */
	static float ComputeSizeFactor(float TargetHalfHeight, float ReferenceHalfHeight);

	const TArray<TObjectPtr<UStaticMeshComponent>>& GetArms() const { return Arms; }
	float GetArmRise(int32 Index) const;
	float GetHoldEnd() const { return HoldEnd; }
	float GetSizeFactor() const { return SizeFactor; }
	AActor* GetTarget() const { return Target.Get(); }

	virtual void Tick(float DeltaSeconds) override;

private:
	void Setup(AActor* InTarget, const FDTGraspHandsSettings& InSettings, float Duration);
	void Extend(float Duration);
	void PlaceArms();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Arms;

	UPROPERTY(Transient)
	FDTGraspHandsSettings Settings;

	TWeakObjectPtr<AActor> Target;
	TArray<FTransform> ArmRestTransforms;
	float Age = 0.f;
	float HoldEnd = 0.f;
	float SizeFactor = 1.f;
};
