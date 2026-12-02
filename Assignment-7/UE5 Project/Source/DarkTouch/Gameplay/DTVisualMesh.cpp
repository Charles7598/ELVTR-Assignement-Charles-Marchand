#include "DTVisualMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "RetargetFromParentAnimInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTVisualMesh, Log, All);

bool FDTVisualMesh::Apply(USkeletalMeshComponent* AnimatedComp, USkeletalMeshComponent* VisualComp, USkeletalMesh* Visual, UIKRetargeter* Retargeter)
{
	if (!AnimatedComp || !VisualComp)
	{
		return false;
	}
	const bool bRetarget = Visual && Retargeter;

	// The animated body stays hidden under the visual mesh but keeps evaluating its pose every frame.
	AnimatedComp->SetVisibility(!bRetarget);
	AnimatedComp->VisibilityBasedAnimTickOption = bRetarget
		? EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones
		: EVisibilityBasedAnimTickOption::AlwaysTickPose;
	VisualComp->SetVisibility(bRetarget);
	if (!bRetarget)
	{
		VisualComp->SetSkeletalMeshAsset(nullptr);
		return false;
	}
	VisualComp->SetSkeletalMeshAsset(Visual);
	VisualComp->SetRelativeTransform(FTransform::Identity);
	VisualComp->SetAnimInstanceClass(URetargetFromParentAnimInstance::StaticClass());
	VisualComp->AddTickPrerequisiteComponent(AnimatedComp);
	if (URetargetFromParentAnimInstance* Retarget = Cast<URetargetFromParentAnimInstance>(VisualComp->GetAnimInstance()))
	{
		Retarget->SetRetargeter(Retargeter);
	}
	return true;
}

void FDTVisualMesh::AttachHeldItems(AActor* Owner, USkeletalMeshComponent* Parent, const TArray<FDTHeldItem>& Items,
	TArray<TObjectPtr<UStaticMeshComponent>>& InOutComponents)
{
	for (UStaticMeshComponent* Old : InOutComponents)
	{
		if (Old)
		{
			Old->DestroyComponent();
		}
	}
	InOutComponents.Reset();
	if (!Owner || !Parent)
	{
		return;
	}
	for (const FDTHeldItem& Item : Items)
	{
		if (!Item.Mesh)
		{
			continue;
		}
		if (!Item.Bone.IsNone() && !Parent->DoesSocketExist(Item.Bone))
		{
			UE_LOG(LogDTVisualMesh, Error, TEXT("%s: held item %s needs bone %s, missing on %s."), *Owner->GetName(),
				*Item.Mesh->GetName(), *Item.Bone.ToString(), *GetNameSafe(Parent->GetSkeletalMeshAsset()));
		}
		UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(Owner, NAME_None, RF_Transient);
		Comp->SetStaticMesh(Item.Mesh);
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetupAttachment(Parent, Item.Bone);
		Comp->SetRelativeTransform(Item.Offset);
		Comp->RegisterComponent();
		InOutComponents.Add(Comp);
	}
}
