#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DTMenuHero.generated.h"

class ADTPlayerCharacter;
class UNiagaraComponent;
class USceneComponent;
class USkeletalMeshComponent;
class UAnimationAsset;

/**
 * The hero shown on the main menu (designer, 2026-11-30, concept "Smoke Throne"): the player's own look, taken from
 * HeroClass (body, animation, visual mesh, arm aura), standing idle. No input, no gameplay: a display piece placed in
 * the menu map.
 */
UCLASS()
class DARKTOUCH_API ADTMenuHero : public AActor
{
	GENERATED_BODY()

public:
	ADTMenuHero();

	/** The player Blueprint whose look is shown (BP_DTPlayerCharacter). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu Hero")
	TSubclassOf<ADTPlayerCharacter> HeroClass;

	/** Looping pose of the hero (A_Player_Idle). None = the player's BodyAnimClass. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu Hero")
	TObjectPtr<UAnimationAsset> IdleAnimation;

	/** Speed of the idle pose (1 = as authored). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu Hero", meta = (ClampMin = "0"))
	float IdlePlayRate = 1.f;

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	USkeletalMeshComponent* GetBodyMesh() const { return BodyMesh; }
	USkeletalMeshComponent* GetVisualMesh() const { return VisualMesh; }
	UNiagaraComponent* GetArmAura() const { return ArmAura; }

	/** True when HeroClass gave a body mesh. */
	bool HasHeroLook() const;

private:
	void ApplyHeroLook();

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	/** Runs the animation (hidden when the visual mesh is used). */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> BodyMesh;

	/** The mesh the player sees, posed from BodyMesh through the retargeter. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> VisualMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UNiagaraComponent> ArmAura;
};
