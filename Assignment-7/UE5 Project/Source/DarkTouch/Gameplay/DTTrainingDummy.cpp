#include "DTTrainingDummy.h"
#include "HealthComponent.h"
#include "OverheadBarComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTDummy, Log, All);

ADTTrainingDummy::ADTTrainingDummy()
{
	PrimaryActorTick.bCanEverTick = false;
	AutoPossessAI = EAutoPossessAI::Disabled;
	AIControllerClass = nullptr;
	Health = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));
	OverheadBar = CreateDefaultSubobject<UOverheadBarComponent>(TEXT("OverheadBar"));
	OverheadBar->SetupAttachment(RootComponent);
	TPoseBody = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("TPoseBody"));
	TPoseBody->SetupAttachment(RootComponent);
	TPoseBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TPoseBody->SetGenerateOverlapEvents(false);
	TPoseBody->SetCanEverAffectNavigation(false);
}

bool ADTTrainingDummy::IsShownInTPose() const
{
	return TPoseBody && TPoseBody->GetSkinnedAsset() != nullptr && TPoseBody->IsVisible();
}

float ADTTrainingDummy::GetTPoseArmDrop(int32 Index) const
{
	if (!TPoseBody || !TPoseUpperArms.IsValidIndex(Index) || !TPoseElbows.IsValidIndex(Index))
	{
		return 90.f;
	}
	const FVector Arm = TPoseBody->GetBoneLocationByName(TPoseElbows[Index], EBoneSpaces::ComponentSpace)
		- TPoseBody->GetBoneLocationByName(TPoseUpperArms[Index], EBoneSpaces::ComponentSpace);
	return FMath::RadiansToDegrees(FMath::Atan2(-Arm.Z, FVector2D(Arm.X, Arm.Y).Size()));
}

void ADTTrainingDummy::ApplyTPoseLook()
{
	const bool bTPose = TPoseMesh && TPoseBody;
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetVisibility(!bTPose);
	}
	if (!TPoseBody)
	{
		return;
	}
	TPoseBody->SetVisibility(bTPose);
	if (!bTPose)
	{
		return;
	}
	if (TPoseBody->GetSkinnedAsset() != TPoseMesh)
	{
		TPoseBody->SetSkinnedAssetAndUpdate(TPoseMesh, /*bReinitPose*/ true);
	}
	TPoseBody->SetRelativeTransform(BodyMeshOffset);
	// The mesh's reference pose is an A-pose: each upper arm turns until the elbow is level with the shoulder.
	for (int32 Index = 0; Index < TPoseUpperArms.Num() && Index < TPoseElbows.Num(); ++Index)
	{
		const FName Upper = TPoseUpperArms[Index];
		const FName Elbow = TPoseElbows[Index];
		if (TPoseBody->GetBoneIndex(Upper) == INDEX_NONE || TPoseBody->GetBoneIndex(Elbow) == INDEX_NONE)
		{
			UE_LOG(LogDTDummy, Warning, TEXT("%s: bone %s or %s is not on %s, that arm stays down."), *GetName(), *Upper.ToString(), *Elbow.ToString(), *GetNameSafe(TPoseMesh));
			continue;
		}
		const FVector Arm = TPoseBody->GetBoneLocationByName(Elbow, EBoneSpaces::ComponentSpace) - TPoseBody->GetBoneLocationByName(Upper, EBoneSpaces::ComponentSpace);
		const FVector Level(Arm.X, Arm.Y, 0.f);
		if (Arm.IsNearlyZero() || Level.IsNearlyZero())
		{
			continue;
		}
		const FQuat Raise = FQuat::FindBetweenNormals(Arm.GetSafeNormal(), Level.GetSafeNormal());
		const FQuat Current = TPoseBody->GetBoneRotationByName(Upper, EBoneSpaces::ComponentSpace).Quaternion();
		TPoseBody->SetBoneRotationByName(Upper, (Raise * Current).Rotator(), EBoneSpaces::ComponentSpace);
	}
}

void ADTTrainingDummy::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (MeshComp && BodyMesh)
	{
		MeshComp->SetSkeletalMeshAsset(BodyMesh);
		MeshComp->SetRelativeTransform(BodyMeshOffset);
		if (BodyAnimClass)
		{
			MeshComp->SetAnimInstanceClass(BodyAnimClass);
		}
	}
	ApplyTPoseLook();
}

void ADTTrainingDummy::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	if (!DummyConfig)
	{
		UE_LOG(LogDTDummy, Error, TEXT("%s has no DummyConfig: assign DA_TrainingDummyConfig in the Blueprint."), *GetName());
		return;
	}
	if (Health)
	{
		Health->Config = DummyConfig->Health;
	}
	if (OverheadBar)
	{
		OverheadBar->Config = DummyConfig->OverheadBar;
	}
}

void ADTTrainingDummy::BeginPlay()
{
	Super::BeginPlay();
	// Again at BeginPlay: a dummy placed in the level is copied into the play world without OnConstruction.
	ApplyTPoseLook();
	if (Health)
	{
		Health->OnDeath.AddUniqueDynamic(this, &ADTTrainingDummy::HandleDeath);
		Health->OnHealthChanged.AddUniqueDynamic(this, &ADTTrainingDummy::HandleHealthChanged);
		Health->OnRevived.AddUniqueDynamic(this, &ADTTrainingDummy::HandleRevived);
		if (OverheadBar)
		{
			OverheadBar->SetValues(static_cast<float>(Health->GetHealth()), static_cast<float>(Health->GetMaxHealth()), /*bInstant*/ true);
			OverheadBar->SetDead(Health->IsDead());
		}
	}
}

bool ADTTrainingDummy::IsAimTargetable() const
{
	return Health && !Health->IsDead() && !IsHidden();
}

FVector ADTTrainingDummy::GetAimTargetPoint() const
{
	return GetActorLocation(); // Capsule centre (chest height).
}

void ADTTrainingDummy::HandleDeath(AActor* Killer)
{
	if (OverheadBar)
	{
		OverheadBar->SetDead(true);
	}
	UE_LOG(LogDTDummy, Log, TEXT("%s died, respawn in %.1f s."), *GetName(), DummyConfig ? DummyConfig->RespawnDelay : 0.f);
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	const float Delay = DummyConfig ? DummyConfig->RespawnDelay : 0.f;
	if (Delay > 0.f)
	{
		GetWorldTimerManager().SetTimer(RespawnTimer, this, &ADTTrainingDummy::Respawn, Delay, false);
	}
	else
	{
		Respawn();
	}
}

void ADTTrainingDummy::Respawn()
{
	if (Health)
	{
		Health->Revive();
	}
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
}

void ADTTrainingDummy::HandleHealthChanged(int32 OldHealth, int32 NewHealth, int32 MaxHealth, AActor* InstigatorActor)
{
	if (OverheadBar)
	{
		OverheadBar->SetValues(static_cast<float>(NewHealth), static_cast<float>(MaxHealth));
	}
}

void ADTTrainingDummy::HandleRevived()
{
	if (OverheadBar && Health)
	{
		OverheadBar->SetValues(static_cast<float>(Health->GetHealth()), static_cast<float>(Health->GetMaxHealth()), /*bInstant*/ true);
		OverheadBar->SetDead(false);
	}
}
