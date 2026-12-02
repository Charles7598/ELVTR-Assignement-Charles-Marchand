#pragma once

#include "CoreMinimal.h"
#include "DTVisualMesh.generated.h"

class AActor;
class UStaticMesh;
class UStaticMeshComponent;
class USkeletalMesh;
class USkeletalMeshComponent;
class UIKRetargeter;

/** A mesh a character holds or wears (a sword in the hand, a shield on the forearm), attached to a bone. */
USTRUCT(BlueprintType)
struct DARKTOUCH_API FDTHeldItem
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Held Item")
	TObjectPtr<UStaticMesh> Mesh;

	/** Bone (or socket) of the shown body mesh it follows, e.g. hand_r, lowerarm_l. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Held Item")
	FName Bone;

	/** Placement relative to the bone (cm, degrees, scale). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Held Item")
	FTransform Offset;
};

/**
 * A character mesh on its own skeleton (an AccuRIG rig) shown in place of the animated body: the body component keeps
 * running the animation on the animation skeleton, hidden, and the visual component copies its pose every frame through
 * an IK Retargeter. Used by the player (the Hero) and the enemies (the Guard first).
 */
struct DARKTOUCH_API FDTVisualMesh
{
	/** Shows Visual on VisualComp, posed from AnimatedComp through Retargeter, and hides AnimatedComp (its pose still
	 *  updates). Without Visual or without Retargeter, AnimatedComp is shown and VisualComp is emptied.
	 *  Returns true when the visual mesh is used. */
	static bool Apply(USkeletalMeshComponent* AnimatedComp, USkeletalMeshComponent* VisualComp, USkeletalMesh* Visual, UIKRetargeter* Retargeter);

	/** Replaces InOutComponents with one static mesh component per item, attached to its bone on Parent (no collision).
	 *  Items without a mesh are skipped; a missing bone is logged and the item follows Parent's origin. */
	static void AttachHeldItems(AActor* Owner, USkeletalMeshComponent* Parent, const TArray<FDTHeldItem>& Items,
		TArray<TObjectPtr<UStaticMeshComponent>>& InOutComponents);
};
