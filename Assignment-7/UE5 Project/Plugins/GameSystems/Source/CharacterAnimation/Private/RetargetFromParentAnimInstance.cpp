#include "RetargetFromParentAnimInstance.h"

#include "Retargeter/IKRetargeter.h"

void URetargetFromParentAnimInstance::SetRetargeter(UIKRetargeter* InRetargeter)
{
	Retargeter = InRetargeter;
	RetargetNode.IKRetargeterAsset = InRetargeter;
}

USkeletalMeshComponent* URetargetFromParentAnimInstance::GetSourceMeshComponent() const
{
	return RetargetNode.SourceMeshComponent.Get();
}

void URetargetFromParentAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	RetargetNode.RetargetFrom = ERetargetSourceMode::ParentSkeletalMeshComponent;
	RetargetNode.IKRetargeterAsset = Retargeter;
}

FAnimInstanceProxy* URetargetFromParentAnimInstance::CreateAnimInstanceProxy()
{
	RetargetNode.RetargetFrom = ERetargetSourceMode::ParentSkeletalMeshComponent;
	RetargetNode.IKRetargeterAsset = Retargeter;
	return new FRetargetFromParentAnimInstanceProxy(this, &RetargetNode);
}
