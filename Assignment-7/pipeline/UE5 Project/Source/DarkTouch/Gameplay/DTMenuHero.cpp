#include "DTMenuHero.h"
#include "DTPlayerCharacter.h"
#include "DTVisualMesh.h"
#include "Animation/AnimationAsset.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTMenuHero, Log, All);

ADTMenuHero::ADTMenuHero()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	BodyMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(Root);
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	VisualMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("VisualMesh"));
	VisualMesh->SetupAttachment(BodyMesh);
	VisualMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ArmAura = CreateDefaultSubobject<UNiagaraComponent>(TEXT("ArmAura"));
	ArmAura->SetupAttachment(VisualMesh);
	ArmAura->SetAutoActivate(false);
}

void ADTMenuHero::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyHeroLook();
}

void ADTMenuHero::BeginPlay()
{
	Super::BeginPlay();
	ApplyHeroLook();
	if (!HasHeroLook())
	{
		UE_LOG(LogDTMenuHero, Error, TEXT("%s: HeroClass is empty or has no BodyMesh: the main menu shows no hero."), *GetName());
	}
}

bool ADTMenuHero::HasHeroLook() const
{
	return BodyMesh && BodyMesh->GetSkeletalMeshAsset() != nullptr;
}

void ADTMenuHero::ApplyHeroLook()
{
	if (!BodyMesh || !VisualMesh || !ArmAura)
	{
		return;
	}
	const ADTPlayerCharacter* Hero = HeroClass ? HeroClass->GetDefaultObject<ADTPlayerCharacter>() : nullptr;
	if (!Hero || !Hero->BodyMesh)
	{
		return;
	}

	BodyMesh->SetSkeletalMeshAsset(Hero->BodyMesh);
	// The player's offset places the feet at the bottom of its capsule; this actor's origin is the ground.
	FTransform Offset = Hero->BodyMeshOffset;
	if (const UCapsuleComponent* Capsule = Hero->GetCapsuleComponent())
	{
		Offset.AddToTranslation(FVector(0.0, 0.0, Capsule->GetUnscaledCapsuleHalfHeight()));
	}
	BodyMesh->SetRelativeTransform(Offset);
	if (IdleAnimation)
	{
		BodyMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		BodyMesh->PlayAnimation(IdleAnimation, /*bLooping*/ true);
		BodyMesh->SetPlayRate(IdlePlayRate);
	}
	else if (Hero->BodyAnimClass)
	{
		BodyMesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		BodyMesh->SetAnimInstanceClass(Hero->BodyAnimClass);
	}

	const bool bRetarget = FDTVisualMesh::Apply(BodyMesh, VisualMesh, Hero->VisualBodyMesh, Hero->VisualRetargeter);
	USkeletalMeshComponent* Shown = bRetarget ? VisualMesh.Get() : BodyMesh.Get();

	// Same placement as the player's aura (ADTPlayerCharacter::ApplyArmAura): on the arm bone of the mesh one sees.
	if (!Hero->ArmAuraSystem)
	{
		ArmAura->Deactivate();
		ArmAura->SetAsset(nullptr);
		return;
	}
	const FName Socket = Shown->DoesSocketExist(Hero->ArmAuraAttachBone) ? Hero->ArmAuraAttachBone : NAME_None;
	if (ArmAura->GetAttachParent() != Shown || ArmAura->GetAttachSocketName() != Socket)
	{
		ArmAura->AttachToComponent(Shown, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Socket);
	}
	if (ArmAura->GetAsset() != Hero->ArmAuraSystem)
	{
		ArmAura->SetAsset(Hero->ArmAuraSystem);
	}
	if (!ArmAura->IsActive())
	{
		ArmAura->Activate(true);
	}
}
