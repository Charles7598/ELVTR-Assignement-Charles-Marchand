#include "DTSwapSequence.h"
#include "AimingComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DTCombatLibrary.h"
#include "DTEnemyCharacter.h"
#include "DTSpellEffect_Swap.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"

namespace DTSwapLocal
{
	const FName OpacityParam(TEXT("Opacity"));


	float CapsuleHalfHeight(const AActor* Actor)
	{
		const ACharacter* Character = Cast<ACharacter>(Actor);
		const UCapsuleComponent* Capsule = Character ? Character->GetCapsuleComponent() : nullptr;
		return Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 0.f;
	}
}

ADTSwapSequence::ADTSwapSequence()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Link = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Link"));
	Link->SetupAttachment(Root);
	Link->SetUsingAbsoluteLocation(true);
	Link->SetUsingAbsoluteRotation(true);
	Link->SetUsingAbsoluteScale(true);
	Link->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Link->SetCastShadow(false);
	Link->SetVisibility(false);

	Rune = CreateDefaultSubobject<UDecalComponent>(TEXT("Rune"));
	Rune->SetupAttachment(Root);
	Rune->SetUsingAbsoluteLocation(true);
	Rune->SetUsingAbsoluteRotation(true);
	Rune->SetUsingAbsoluteScale(true);
	Rune->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
	Rune->SetVisibility(false);
}

FVector ADTSwapSequence::GetFeet(const AActor* Actor)
{
	return Actor ? Actor->GetActorLocation() - FVector(0.f, 0.f, DTSwapLocal::CapsuleHalfHeight(Actor)) : FVector::ZeroVector;
}

void ADTSwapSequence::Start(const UDTSpellEffect_Swap* InEffect, APawn* InCaster, ADTEnemyCharacter* InSoldier)
{
	UWorld* World = GetWorld();
	if (!InEffect || !InCaster || !InSoldier || !World)
	{
		Destroy();
		return;
	}
	Effect = InEffect;
	Caster = InCaster;
	Soldier = InSoldier;
	bStarted = true;

	// Both stop where they are: the exchange puts each one exactly where the other stood.
	if (UPawnMovementComponent* Move = InCaster->GetMovementComponent())
	{
		Move->StopMovementImmediately();
	}
	if (AController* SoldierController = InSoldier->GetController())
	{
		SoldierController->StopMovement();
	}
	// The soldier's AI would keep following the player: its movement is off until the exchange.
	if (UCharacterMovementComponent* SoldierMove = InSoldier->GetCharacterMovement())
	{
		SoldierMove->DisableMovement();
		bSoldierFrozen = true;
	}
	APlayerController* PC = Cast<APlayerController>(InCaster->GetController());
	if (PC)
	{
		PC->SetIgnoreMoveInput(true);
		bHoldsMoveInput = true;
	}

	// The thread from the arm, and the rune under the soldier.
	if (Effect->LinkMesh)
	{
		Link->SetStaticMesh(Effect->LinkMesh);
		if (Effect->LinkMaterial)
		{
			LinkMaterial = UMaterialInstanceDynamic::Create(Effect->LinkMaterial, this);
			Link->SetMaterial(0, LinkMaterial);
		}
		Link->SetVisibility(true);
		UpdateLink();
	}
	if (Effect->RuneMaterial && Effect->RuneRadius > 0.f)
	{
		Rune->SetDecalMaterial(Effect->RuneMaterial);
		Rune->DecalSize = FVector(100.f, Effect->RuneRadius, Effect->RuneRadius);
		Rune->SetWorldLocation(GetFeet(InSoldier));
		Rune->SetVisibility(true);
	}

	// Both sink into the smoke, born on the body the player sees (the mist's spawn reads its attach parent's mesh).
	if (Effect->SmokeSystem)
	{
		for (AActor* Body : { static_cast<AActor*>(InCaster), static_cast<AActor*>(InSoldier) })
		{
			USceneComponent* Parent = UDTCombatLibrary::FindVisibleBody(Body);
			if (!Parent)
			{
				Parent = Body->GetRootComponent();
			}
			if (UNiagaraComponent* Smoke = UNiagaraFunctionLibrary::SpawnSystemAttached(Effect->SmokeSystem, Parent, NAME_None,
				FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, /*bAutoDestroy*/ true))
			{
				for (const TPair<FName, FLinearColor>& Color : Effect->SmokeColors)
				{
					Smoke->SetVariableLinearColor(Color.Key, Color.Value);
				}
				for (const TPair<FName, float>& Value : Effect->SmokeFloats)
				{
					Smoke->SetVariableFloat(Value.Key, Value.Value);
				}
				Smokes.Add(Smoke);
			}
		}
	}

	// Canon: the camera travels to the soldier first. A camera of our own carries the view while the player's own
	// camera stays on the player; once they have swapped, the player's camera is where ours arrived.
	CameraTravel = GetFeet(InSoldier) - GetFeet(InCaster);
	if (Effect->bCameraTravels && PC && PC->IsLocalController() && PC->PlayerCameraManager)
	{
		CameraStart = PC->PlayerCameraManager->GetCameraLocation();
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		TravelCamera = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), CameraStart, PC->PlayerCameraManager->GetCameraRotation(), Params);
		if (TravelCamera)
		{
			if (UCameraComponent* Camera = TravelCamera->GetCameraComponent())
			{
				Camera->SetFieldOfView(PC->PlayerCameraManager->GetFOVAngle());
				Camera->bConstrainAspectRatio = false;
			}
			PC->SetViewTarget(TravelCamera);
		}
	}

	if (Effect->TravelTime <= 0.f)
	{
		DoSwap();
	}
}

void ADTSwapSequence::UpdateLink()
{
	const APawn* From = Caster.Get();
	const ADTEnemyCharacter* To = Soldier.Get();
	if (!Link->IsVisible() || !From || !To)
	{
		return;
	}
	const UAimingComponent* Aiming = From->FindComponentByClass<UAimingComponent>();
	const FVector Start = Aiming ? Aiming->GetAimOrigin() : From->GetActorLocation();
	const FVector End = To->GetActorLocation();
	const FVector Along = End - Start;
	const float Length = Along.Size();
	if (Length < KINDA_SMALL_NUMBER)
	{
		return;
	}
	const float Width = Effect ? Effect->LinkWidth / 100.f : 0.04f;
	Link->SetWorldLocationAndRotation((Start + End) * 0.5f, FRotationMatrix::MakeFromZ(Along / Length).Rotator());
	Link->SetWorldScale3D(FVector(Width, Width, Length / 100.f));
}

void ADTSwapSequence::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bStarted || !Effect)
	{
		return;
	}
	if (!bSwapped)
	{
		APawn* From = Caster.Get();
		ADTEnemyCharacter* To = Soldier.Get();
		if (!From || !UDTCombatLibrary::IsAlive(From) || !UDTCombatLibrary::IsStandingSoldierOf(To, From))
		{
			Abort();
			return;
		}
		Elapsed += DeltaSeconds;
		const float Alpha = Effect->TravelTime > 0.f ? FMath::Clamp(Elapsed / Effect->TravelTime, 0.f, 1.f) : 1.f;
		if (TravelCamera)
		{
			TravelCamera->SetActorLocation(CameraStart + CameraTravel * FMath::SmoothStep(0.f, 1.f, Alpha));
		}
		if (LinkMaterial)
		{
			LinkMaterial->SetScalarParameterValue(DTSwapLocal::OpacityParam, 1.f - Alpha * 0.5f);
		}
		UpdateLink();
		if (Alpha >= 1.f)
		{
			DoSwap();
		}
		return;
	}

	SinceSwap += DeltaSeconds;
	if (!bSmokeStopped && SinceSwap >= Effect->SmokeAfterSwap)
	{
		bSmokeStopped = true;
		for (UNiagaraComponent* Smoke : Smokes)
		{
			if (IsValid(Smoke))
			{
				Smoke->Deactivate(); // Stops spawning; the smoke left thins out by itself.
			}
		}
	}
	// The travelling camera goes once the view has fully blended back to the player (never in the middle of the blend).
	if (TravelCamera)
	{
		const APawn* From = Caster.Get();
		const APlayerController* PC = From ? Cast<APlayerController>(From->GetController()) : nullptr;
		if (!PC || PC->GetViewTarget() != TravelCamera)
		{
			TravelCamera->Destroy();
			TravelCamera = nullptr;
		}
	}
	const float Fade = Effect->AfterimageTime > 0.f ? FMath::Clamp(SinceSwap / Effect->AfterimageTime, 0.f, 1.f) : 1.f;
	for (UMaterialInstanceDynamic* Material : AfterimageMaterials)
	{
		if (Material)
		{
			Material->SetScalarParameterValue(DTSwapLocal::OpacityParam, 1.f - Fade);
		}
	}
	if (SinceSwap >= GetLifetimeAfterSwap() && !TravelCamera)
	{
		Destroy();
	}
}

float ADTSwapSequence::GetLifetimeAfterSwap() const
{
	return Effect ? FMath::Max3(Effect->AfterimageTime, Effect->SmokeAfterSwap, Effect->CameraReturnBlend) : 0.f;
}

void ADTSwapSequence::DoSwap()
{
	APawn* From = Caster.Get();
	ADTEnemyCharacter* To = Soldier.Get();
	UWorld* World = GetWorld();
	if (!From || !To || !World || !Effect)
	{
		Abort();
		return;
	}
	bSwapped = true;

	// A shadow is left where each one stood.
	SpawnAfterimage(From);
	SpawnAfterimage(To);

	const FVector FeetFrom = GetFeet(From);
	const FVector FeetTo = GetFeet(To);
	const FVector Middle = (From->GetActorLocation() + To->GetActorLocation()) * 0.5f;
	const FRotator Across = (To->GetActorLocation() - From->GetActorLocation()).Rotation();
	From->SetActorLocation(FeetTo + FVector(0.f, 0.f, DTSwapLocal::CapsuleHalfHeight(From)), false, nullptr, ETeleportType::TeleportPhysics);
	To->SetActorLocation(FeetFrom + FVector(0.f, 0.f, DTSwapLocal::CapsuleHalfHeight(To)), false, nullptr, ETeleportType::TeleportPhysics);

	if (Effect->FlashSystem)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, Effect->FlashSystem, Middle, Across);
	}
	for (const FVector& Arrival : { FeetTo, FeetFrom })
	{
		if (Effect->ArrivalSystem)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, Effect->ArrivalSystem, Arrival, FRotator::ZeroRotator);
		}
		Effect->PlaySwapSound(this, Arrival);
	}
	Link->SetVisibility(false);
	Rune->SetVisibility(false);
	Effect->ApplyArrivalVariants(From, To);

	// The player's own camera is now where the travelling one arrived: hand the view back.
	APlayerController* PC = Cast<APlayerController>(From->GetController());
	if (PC && TravelCamera && PC->GetViewTarget() == TravelCamera)
	{
		PC->SetViewTargetWithBlend(From, Effect->CameraReturnBlend);
	}
	ReleaseControl();
}

void ADTSwapSequence::SpawnAfterimage(const AActor* From)
{
	USkeletalMeshComponent* Body = UDTCombatLibrary::FindVisibleBody(From);
	if (!Effect || !Effect->AfterimageMaterial || !Body)
	{
		return;
	}
	UPoseableMeshComponent* Ghost = NewObject<UPoseableMeshComponent>(this);
	if (!Ghost)
	{
		return;
	}
	Ghost->SetupAttachment(Root);
	Ghost->SetUsingAbsoluteLocation(true);
	Ghost->SetUsingAbsoluteRotation(true);
	Ghost->SetUsingAbsoluteScale(true);
	Ghost->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Ghost->SetCastShadow(false);
	Ghost->RegisterComponent();
	Ghost->SetSkinnedAssetAndUpdate(Body->GetSkinnedAsset());
	Ghost->SetWorldTransform(Body->GetComponentTransform());
	Ghost->CopyPoseFromSkeletalComponent(Body);
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Effect->AfterimageMaterial, this);
	for (int32 Index = 0; Index < Ghost->GetNumMaterials(); ++Index)
	{
		Ghost->SetMaterial(Index, Material);
	}
	Afterimages.Add(Ghost);
	AfterimageMaterials.Add(Material);
}

void ADTSwapSequence::ReleaseControl()
{
	if (bSoldierFrozen)
	{
		bSoldierFrozen = false;
		ADTEnemyCharacter* To = Soldier.Get();
		if (UCharacterMovementComponent* SoldierMove = To ? To->GetCharacterMovement() : nullptr)
		{
			SoldierMove->SetDefaultMovementMode();
		}
	}
	if (!bHoldsMoveInput)
	{
		return;
	}
	bHoldsMoveInput = false;
	const APawn* From = Caster.Get();
	if (APlayerController* PC = From ? Cast<APlayerController>(From->GetController()) : nullptr)
	{
		PC->SetIgnoreMoveInput(false);
	}
}

void ADTSwapSequence::Abort()
{
	APawn* From = Caster.Get();
	APlayerController* PC = From ? Cast<APlayerController>(From->GetController()) : nullptr;
	if (PC && TravelCamera && PC->GetViewTarget() == TravelCamera)
	{
		PC->SetViewTarget(From);
	}
	ReleaseControl();
	Destroy();
}

void ADTSwapSequence::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ReleaseControl();
	for (UNiagaraComponent* Smoke : Smokes)
	{
		if (IsValid(Smoke))
		{
			Smoke->Deactivate();
		}
	}
	if (TravelCamera)
	{
		TravelCamera->Destroy();
		TravelCamera = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}
