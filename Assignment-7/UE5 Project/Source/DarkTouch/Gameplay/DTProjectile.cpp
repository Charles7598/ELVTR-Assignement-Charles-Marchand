#include "DTProjectile.h"
#include "ArmyComponent.h"
#include "DTCombatLibrary.h"
#include "DTPlayerCombatComponent.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Engine/StaticMesh.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTProjectile, Log, All);

ADTProjectile::ADTProjectile()
{
	// Only ticks while it shrinks.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	Collision->SetGenerateOverlapEvents(false);
	Collision->CanCharacterStepUpOn = ECB_No;
	RootComponent = Collision;

	Visual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual"));
	Visual->SetupAttachment(Collision);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Visual->SetCastShadow(false);

	Trail = CreateDefaultSubobject<UNiagaraComponent>(TEXT("Trail"));
	Trail->SetupAttachment(Collision);
	Trail->SetAutoActivate(false);

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->UpdatedComponent = Collision;
	Movement->ProjectileGravityScale = 0.f;
	Movement->bRotationFollowsVelocity = true;
	Movement->bShouldBounce = false;
	Movement->bAutoActivate = false;
}

void ADTProjectile::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (Collision)
	{
		Collision->SetSphereRadius(CollisionRadius);
	}
	if (Visual)
	{
		if (VisualMesh)
		{
			Visual->SetStaticMesh(VisualMesh);
		}
		if (VisualMaterial)
		{
			Visual->SetMaterial(0, VisualMaterial);
		}
		Visual->SetRelativeScale3D(VisualScale);
	}
}

void ADTProjectile::BeginPlay()
{
	Super::BeginPlay();
	if (Collision)
	{
		Collision->OnComponentHit.AddUniqueDynamic(this, &ADTProjectile::HandleHit);
		if (AActor* Shooter = GetInstigator())
		{
			Collision->IgnoreActorWhenMoving(Shooter, true);
			// The shooters soldiers: a spell flies through its own army (it never hurts them).
			if (const UArmyComponent* Army = UArmyComponent::FindArmy(Shooter))
			{
				for (AActor* Soldier : Army->GetMembers())
				{
					Collision->IgnoreActorWhenMoving(Soldier, true);
				}
			}
		}
	}
	if (Trail && TrailSystem)
	{
		Trail->SetAsset(TrailSystem);
		Trail->Activate(true);
	}
}

void ADTProjectile::InitProjectile(float InDamage, float Speed, float Lifetime, const FVector& Direction)
{
	Damage = InDamage;
	if (Lifetime > 0.f)
	{
		SetLifeSpan(Lifetime);
	}
	if (Movement)
	{
		Movement->InitialSpeed = Speed;
		Movement->MaxSpeed = Speed;
		Movement->Velocity = Direction.GetSafeNormal() * Speed;
		Movement->Activate(true);
	}
}

void ADTProjectile::SetImpactSounds(const TArray<TObjectPtr<USoundBase>>& Sounds, float Volume)
{
	ImpactSounds = Sounds;
	ImpactVolume = Volume;
}

void ADTProjectile::StartFlightSound(USoundBase* Sound, float Volume, float FadeOutOnImpact)
{
	if (IsValid(FlightAudio))
	{
		FlightAudio->Stop();
	}
	FlightAudio = nullptr;
	FlightSound = Sound;
	FlightFadeOut = FadeOutOnImpact;
	if (Sound)
	{
		FlightAudio = UGameplayStatics::SpawnSoundAttached(Sound, GetRootComponent(), NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, true, Volume);
	}
}

USoundBase* ADTProjectile::PickRandomSound(const TArray<TObjectPtr<USoundBase>>& Sounds)
{
	TArray<USoundBase*, TInlineAllocator<8>> Valid;
	for (USoundBase* Sound : Sounds)
	{
		if (Sound)
		{
			Valid.Add(Sound);
		}
	}
	return Valid.Num() > 0 ? Valid[FMath::RandRange(0, Valid.Num() - 1)] : nullptr;
}

void ADTProjectile::HandleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (bHasHit || OtherActor == GetInstigator())
	{
		return;
	}
	bHasHit = true;
	UE_LOG(LogDTProjectile, Verbose, TEXT("%s hit %s (%s) for %.1f damage."), *GetName(), *GetNameSafe(OtherActor), *GetNameSafe(OtherComp), Damage);
	HitEnemy(OtherActor, Hit.ImpactPoint, Hit.ImpactNormal);
	OnImpact.Broadcast(OtherActor, Hit.ImpactPoint);
	if (bStickOnImpact)
	{
		StickInto(OtherActor, OtherComp, Hit);
	}
	else
	{
		StopAfterImpact();
	}
}

void ADTProjectile::StopFlight()
{
	if (IsValid(FlightAudio))
	{
		FlightAudio->FadeOut(FlightFadeOut, 0.f);
	}
	FlightAudio = nullptr;
	if (Movement)
	{
		Movement->StopMovementImmediately();
		Movement->Deactivate();
	}
	if (Collision)
	{
		Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

void ADTProjectile::StopAfterImpact()
{
	StopFlight();
	if (Visual)
	{
		Visual->SetVisibility(false);
	}
	if (!Trail || !TrailSystem || TrailFadeTime <= 0.f)
	{
		Destroy();
		return;
	}
	Trail->Deactivate(); // Stops spawning; the live particles finish their life.
	SetLifeSpan(TrailFadeTime);
}

void ADTProjectile::StickInto(AActor* OtherActor, UPrimitiveComponent* OtherComp, const FHitResult& Hit)
{
	StopFlight();
	if (Trail)
	{
		Trail->Deactivate();
	}

	// The collision sphere may have touched before the mesh reached the wanted depth: place it exactly.
	if (const UStaticMesh* Mesh = Visual ? Visual->GetStaticMesh().Get() : nullptr)
	{
		const FBox Bounds = Mesh->GetBoundingBox();
		const float Scale = VisualScale.X;
		const float Length = Bounds.GetSize().X * Scale;
		const float TipFromPivot = Bounds.Max.X * Scale;
		SetActorLocation(Hit.ImpactPoint + GetActorForwardVector() * (Length * EmbedFraction - TipFromPivot));
	}

	// Follow what can move: an enemy carries it on its body. Walls and floors stay as they are.
	if (IsValid(OtherActor))
	{
		USkeletalMeshComponent* Body = OtherActor->FindComponentByClass<USkeletalMeshComponent>();
		if (Body && !StuckBoneName.IsNone() && Body->DoesSocketExist(StuckBoneName))
		{
			AttachToComponent(Body, FAttachmentTransformRules::KeepWorldTransform, StuckBoneName);
		}
		else if (IsValid(OtherComp) && OtherComp->Mobility != EComponentMobility::Static)
		{
			AttachToComponent(OtherComp, FAttachmentTransformRules::KeepWorldTransform);
		}
	}

	SetLifeSpan(0.f); // The flight clean-up no longer applies.
	if (StuckDuration > 0.f)
	{
		GetWorldTimerManager().SetTimer(StuckTimer, this, &ADTProjectile::StartShrinking, StuckDuration, false);
	}
	else
	{
		StartShrinking();
	}
}

void ADTProjectile::StartShrinking()
{
	if (ShrinkDuration <= 0.f)
	{
		Destroy();
		return;
	}
	bShrinking = true;
	ShrinkElapsed = 0.f;
	SetActorTickEnabled(true);
}

void ADTProjectile::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bShrinking)
	{
		return;
	}
	ShrinkElapsed += DeltaSeconds;
	if (ShrinkElapsed >= ShrinkDuration)
	{
		Destroy();
		return;
	}
	if (Visual)
	{
		Visual->SetRelativeScale3D(VisualScale * (1.f - ShrinkElapsed / ShrinkDuration));
	}
}

bool ADTProjectile::HitEnemy(AActor* OtherActor, const FVector& Point, const FVector& Normal)
{
	// Damage plus the caster's procs (a Deathbolt or Unholy Impale hit may grant a Splinters charge). A wall has no
	// health: it counts as a miss and gives no Soul. A pierced enemy after the first takes less (PierceDamageScale).
	bool bHurt = false;
	if (OtherActor && UDTCombatLibrary::IsAlive(OtherActor))
	{
		float Dealt = Damage * FMath::Pow(PierceDamageScale, static_cast<float>(TargetsHit));
		if (HitDamageScale)
		{
			Dealt *= HitDamageScale(OtherActor);
		}
		bHurt = UDTCombatLibrary::DealSpellDamage(GetInstigator(), OtherActor, Dealt, SourceSpell, this);
	}
	if (bHurt)
	{
		const APawn* Shooter = GetInstigator();
		UDTPlayerCombatComponent* Combat = Shooter ? Shooter->FindComponentByClass<UDTPlayerCombatComponent>() : nullptr;
		if (Combat && TargetsHit == 0)
		{
			Combat->GainSoulsOnHit(SourceSpell); // One gain per cast, even when it pierces.
		}
		++TargetsHit;
		if (OnTargetHit)
		{
			OnTargetHit(OtherActor, !UDTCombatLibrary::IsAlive(OtherActor));
		}
	}
	if (ImpactSystem)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, ImpactSystem, Point, Normal.Rotation());
	}
	// Random impact sound from the spell's list (set by the spell effect); the single ImpactSound is the fallback.
	if (USoundBase* Sound = PickRandomSound(ImpactSounds))
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, Point, ImpactVolume);
	}
	else if (ImpactSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ImpactSound, Point);
	}
	return bHurt;
}

void ADTProjectile::SetPierce(int32 ExtraTargets, float DamageScale)
{
	PierceLeft = FMath::Max(0, ExtraTargets);
	PierceDamageScale = FMath::Max(0.f, DamageScale);
	if (PierceLeft > 0 && Collision)
	{
		// Pawns no longer stop it: they are hit as it passes through; walls still block.
		Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
		Collision->SetGenerateOverlapEvents(true);
		Collision->OnComponentBeginOverlap.AddUniqueDynamic(this, &ADTProjectile::HandlePierceOverlap);
	}
}

void ADTProjectile::HandlePierceOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bHasHit || !OtherActor || OtherActor == GetInstigator() || !UDTCombatLibrary::IsAlive(OtherActor)
		|| !UDTCombatLibrary::IsHostile(GetInstigator(), OtherActor)
		|| PiercedActors.ContainsByPredicate([OtherActor](const TWeakObjectPtr<AActor>& Entry) { return Entry.Get() == OtherActor; }))
	{
		return;
	}
	PiercedActors.Add(OtherActor);
	const FVector Point = bFromSweep ? FVector(SweepResult.ImpactPoint) : OtherActor->GetActorLocation();
	HitEnemy(OtherActor, Point, -GetVelocity().GetSafeNormal());
	OnImpact.Broadcast(OtherActor, Point);
	if (TargetsHit > PierceLeft)
	{
		bHasHit = true;
		StopAfterImpact();
	}
}
