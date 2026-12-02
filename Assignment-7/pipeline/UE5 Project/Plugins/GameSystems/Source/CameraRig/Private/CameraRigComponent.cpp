#include "CameraRigComponent.h"
#include "CameraRigConfig.h"
#include "GameFramework/Actor.h"
#include "GameFramework/SpringArmComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogCameraRig, Log, All);

UCameraRigComponent::UCameraRigComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UCameraRigComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!SpringArm)
	{
		if (AActor* Owner = GetOwner())
		{
			SpringArm = Owner->FindComponentByClass<USpringArmComponent>();
		}
	}
	if (!SpringArm)
	{
		UE_LOG(LogCameraRig, Warning, TEXT("%s: CameraRigComponent found no SpringArmComponent."), *GetNameSafe(GetOwner()));
	}
	ApplyConfig();
}

void UCameraRigComponent::SetSpringArm(USpringArmComponent* InSpringArm)
{
	SpringArm = InSpringArm;
	ApplyConfig();
}

void UCameraRigComponent::ApplyConfig()
{
	if (!Config)
	{
		UE_LOG(LogCameraRig, Warning, TEXT("%s: CameraRigComponent has no Config asset."), *GetNameSafe(GetOwner()));
		return;
	}
	WantedArmLength = FMath::Clamp(Config->DefaultArmLength, Config->MinArmLength, Config->MaxArmLength);
	if (SpringArm)
	{
		SpringArm->SocketOffset = Config->SocketOffset;
		SpringArm->TargetOffset = Config->TargetOffset;
		SpringArm->TargetArmLength = WantedArmLength;
		SpringArm->bUsePawnControlRotation = true;
		SpringArm->bDoCollisionTest = Config->bDoCollisionTest;
	}
}

float UCameraRigComponent::ComputeZoomedArmLength(const UCameraRigConfig& InConfig, float CurrentLength, float Notches)
{
	return FMath::Clamp(CurrentLength - Notches * InConfig.ZoomStep, InConfig.MinArmLength, InConfig.MaxArmLength);
}

void UCameraRigComponent::AddZoomInput(float Notches)
{
	if (!Config || FMath::IsNearlyZero(Notches))
	{
		return;
	}
	const float NewLength = ComputeZoomedArmLength(*Config, WantedArmLength, Notches);
	if (!FMath::IsNearlyEqual(NewLength, WantedArmLength))
	{
		WantedArmLength = NewLength;
		OnZoomChanged.Broadcast(WantedArmLength);
	}
}

void UCameraRigComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!SpringArm || !Config)
	{
		return;
	}
	SpringArm->TargetArmLength = Config->ZoomInterpSpeed > 0.f
		? FMath::FInterpTo(SpringArm->TargetArmLength, WantedArmLength, DeltaTime, Config->ZoomInterpSpeed)
		: WantedArmLength;
}
