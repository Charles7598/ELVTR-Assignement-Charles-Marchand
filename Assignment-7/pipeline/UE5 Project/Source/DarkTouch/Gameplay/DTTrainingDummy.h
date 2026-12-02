#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Engine/DataAsset.h"
#include "AimTargetable.h"
#include "DTTrainingDummy.generated.h"

class UHealthComponent;
class UHealthConfig;
class UOverheadBarComponent;
class UOverheadBarConfig;
class USkeletalMesh;
class UAnimInstance;
class UPoseableMeshComponent;

/** Training dummy numbers. */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTTrainingDummyConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dummy")
	TObjectPtr<UHealthConfig> Health;

	/** Seconds between death and respawn at full health. PLACEHOLDER (not in canon). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dummy", meta = (ClampMin = "0", Units = "s"))
	float RespawnDelay = 3.f;

	/** HP bar above the head: size, height, visibility distance, widget class (DA_OverheadBar_Enemy). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dummy|UI")
	TObjectPtr<UOverheadBarConfig> OverheadBar;
};

/**
 * A standing target with health. Dies (disappears) at 0 HP and respawns at full health after RespawnDelay.
 * No AI. Aim assist can lock onto it.
 */
UCLASS()
class DARKTOUCH_API ADTTrainingDummy : public ACharacter, public IAimTargetable
{
	GENERATED_BODY()

public:
	ADTTrainingDummy();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch")
	TObjectPtr<UDTTrainingDummyConfig> DummyConfig;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TObjectPtr<USkeletalMesh> BodyMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TSubclassOf<UAnimInstance> BodyAnimClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	FTransform BodyMeshOffset;

	/** Designer, 2026-11-16: a dummy wears the Guard's skin, frozen in a T-pose (arms level), so it is never taken
	 *  for an enemy. Shown on a poseable copy whose upper arms are raised level; the body mesh is hidden.
	 *  Empty = the body mesh is shown, animated. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TObjectPtr<USkeletalMesh> TPoseMesh;

	/** The upper-arm bones raised level, each aimed through the elbow bone at the same index. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TArray<FName> TPoseUpperArms = { FName(TEXT("upperarm_l")), FName(TEXT("upperarm_r")) };

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TArray<FName> TPoseElbows = { FName(TEXT("lowerarm_l")), FName(TEXT("lowerarm_r")) };

	/** True when the dummy shows the T-pose skin. */
	bool IsShownInTPose() const;

	/** How far the arm at Index (in TPoseUpperArms) points below level, in degrees: 0 in a T-pose. */
	float GetTPoseArmDrop(int32 Index) const;

	/** Health of the dummy, for an overhead HP bar (OnHealthChanged, GetHealth, GetMaxHealth). */
	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	UHealthComponent* GetHealth() const { return Health; }

	/** HP bar above the head (enemy HP, W1-UI-16). */
	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	UOverheadBarComponent* GetOverheadBar() const { return OverheadBar; }

	// IAimTargetable
	virtual bool IsAimTargetable() const override;
	virtual FVector GetAimTargetPoint() const override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleDeath(AActor* Killer);

	void Respawn();

	UFUNCTION()
	void HandleHealthChanged(int32 OldHealth, int32 NewHealth, int32 MaxHealth, AActor* InstigatorActor);

	UFUNCTION()
	void HandleRevived();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UHealthComponent> Health;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UOverheadBarComponent> OverheadBar;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPoseableMeshComponent> TPoseBody;

	/** Shows TPoseMesh with its arms raised level and hides the body mesh (or the reverse). */
	void ApplyTPoseLook();

	FTimerHandle RespawnTimer;
};
