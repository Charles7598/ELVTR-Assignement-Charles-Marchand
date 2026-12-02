#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "AnimNodes/AnimNode_RetargetPoseFromMesh.h"
#include "RetargetFromParentAnimInstance.generated.h"

class UIKRetargeter;

/** Runs a single "Retarget Pose From Mesh" node as the root of the pose (no anim graph). */
struct CHARACTERANIMATION_API FRetargetFromParentAnimInstanceProxy : public FAnimInstanceProxy
{
	FRetargetFromParentAnimInstanceProxy() = default;
	FRetargetFromParentAnimInstanceProxy(UAnimInstance* InAnimInstance, FAnimNode_RetargetPoseFromMesh* InRetargetNode)
		: FAnimInstanceProxy(InAnimInstance), RetargetNode(InRetargetNode) {}

	virtual FAnimNode_Base* GetCustomRootNode() override { return RetargetNode; }
	virtual void GetCustomNodes(TArray<FAnimNode_Base*>& OutNodes) override { OutNodes.Add(RetargetNode); }

	FAnimNode_RetargetPoseFromMesh* RetargetNode = nullptr;
};

/**
 * Anim instance for a visible mesh on its own skeleton that copies the pose of the skeletal mesh component it is
 * attached to (the animated "driver" on the animation skeleton) through an IK Retargeter. No anim graph: assign the
 * retargeter with SetRetargeter (or in an Animation Blueprint subclass's Class Defaults).
 */
UCLASS(Blueprintable)
class CHARACTERANIMATION_API URetargetFromParentAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	/** Retargeter whose source is the parent mesh's skeleton and whose target is this mesh's skeleton. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Retarget")
	TObjectPtr<UIKRetargeter> Retargeter;

	UFUNCTION(BlueprintCallable, Category = "Retarget")
	void SetRetargeter(UIKRetargeter* InRetargeter);

	/** The skeletal mesh component the pose is copied from (valid once the first update has run). */
	UFUNCTION(BlueprintPure, Category = "Retarget")
	USkeletalMeshComponent* GetSourceMeshComponent() const;

protected:
	virtual void NativeInitializeAnimation() override;
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;

	UPROPERTY(Transient)
	FAnimNode_RetargetPoseFromMesh RetargetNode;
};
