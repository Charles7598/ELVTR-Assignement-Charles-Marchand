#include "DTSpellEffect_GroundBurst.h"
#include "AimingComponent.h"
#include "DTCombatLibrary.h"
#include "DTVariantLooks.h"
#include "DTEnemyCharacter.h"
#include "DTSpellZone.h"
#include "HealthComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTGroundBurst, Log, All);

FVector UDTSpellEffect_GroundBurst::ResolveCenter(const AActor* Caster, const FVector& AimPoint) const
{
	if (!Caster)
	{
		return AimPoint;
	}
	const FVector From = Caster->GetActorLocation();
	FVector Center = AimPoint;
	const FVector Flat(AimPoint.X - From.X, AimPoint.Y - From.Y, 0.f);
	if (MaxRange > 0.f && Flat.Size() > MaxRange)
	{
		const FVector Clamped = From + Flat.GetSafeNormal() * MaxRange;
		Center = FVector(Clamped.X, Clamped.Y, FMath::Min(AimPoint.Z, From.Z));
	}
	return UDTCombatLibrary::FindGroundBelow(Caster->GetWorld(), Center, Caster);
}

FVector UDTSpellEffect_GroundBurst::ResolveAimedCenter(const AActor* Caster) const
{
	if (!Caster)
	{
		return FVector::ZeroVector;
	}
	FVector AimPoint = Caster->GetActorLocation() + Caster->GetActorForwardVector() * MaxRange;
	if (const UAimingComponent* Aiming = Caster->FindComponentByClass<UAimingComponent>())
	{
		AimPoint = Aiming->ComputeAim().AimPoint;
	}
	return ResolveCenter(Caster, AimPoint);
}

bool UDTSpellEffect_GroundBurst::GetCastZone(const AActor* Caster, FDTCastZone& OutZone) const
{
	if (!Caster || !Caster->GetWorld() || !ZoneMaterial)
	{
		return false;
	}
	OutZone.Center = ResolveAimedCenter(Caster);
	OutZone.Radius = Radius;
	OutZone.ProjectionDepth = ZoneProjectionDepth;
	OutZone.Material = ZoneMaterial;
	return true;
}

void UDTSpellEffect_GroundBurst::Execute(const FSpellExecutionContext& Context) const
{
	AActor* Caster = Context.Caster;
	if (!Caster || !Caster->GetWorld())
	{
		UE_LOG(LogDTGroundBurst, Warning, TEXT("%s: no caster world."), *GetName());
		return;
	}

	const FVector Center = ResolveAimedCenter(Caster);
	const bool bSecondHit = UDTCombatLibrary::HasVariant(Caster, SecondHitVariant);
	BurstAt(Context, Center, GetVariantDamageScale(Caster) * (bSecondHit ? FirstHitScale : 1.f));
	PlayCastSoundOnFire(Context, Caster->GetActorLocation());

	// The look of the equipped variant: its colour on the circle.
	UDTVariantLookStyle::AccentAny(Caster, { SecondHitVariant, GuardVariant }, Center, Radius);

	// Slow Nova: the same circle hits again, harder, a moment later; its ring waits on the ground until then.
	if (bSecondHit)
	{
		const UDTVariantLookStyle* Looks = UDTVariantLookStyle::Get(Caster);
		FLinearColor Tint;
		if (Looks && UDTVariantLookStyle::GetTint(Caster, SecondHitVariant, Tint))
		{
			ADTVariantDecal::Show(Caster, Center, Looks->PendingPattern, Tint, Radius * 0.85f, Radius, SecondHitDelay, Looks->ZoneOpacity);
		}
		TWeakObjectPtr<const UDTSpellEffect_GroundBurst> WeakThis = this;
		const FSpellExecutionContext Later = Context;
		const float Scale = GetVariantDamageScale(Caster) * SecondHitScale;
		ADTSpellZone::Start(Caster, Center, SecondHitDelay, 0.f, false, nullptr, [WeakThis, Later, Center, Scale](ADTSpellZone& Zone)
		{
			if (const UDTSpellEffect_GroundBurst* Effect = WeakThis.Get())
			{
				if (Zone.GetCaster() == Later.Caster)
				{
					Effect->BurstAt(Later, Center, Scale);
				}
			}
		});
	}
	// Guarding Nova: the caster's soldiers in the circle get a shield.
	if (UDTCombatLibrary::HasVariant(Caster, GuardVariant))
	{
		for (ADTEnemyCharacter* Soldier : UDTCombatLibrary::GatherSoldiersInRadius(Caster, Center, Radius))
		{
			if (UHealthComponent* Health = Soldier->GetHealth())
			{
				Health->SetShield(GuardVariant, FMath::FloorToInt(Health->GetMaxHealth() * GuardShieldFraction), GuardDuration);
			}
			UDTVariantLookComponent::ShowRing(Soldier, Caster, EDTVariantLook::Shield, GuardDuration);
		}
	}
	OnBurst(Context, Center);
}

void UDTSpellEffect_GroundBurst::BurstAt(const FSpellExecutionContext& Context, const FVector& Center, float DamageScale) const
{
	AActor* Caster = Context.Caster;
	if (!Caster)
	{
		return;
	}
	// Rule: every living enemy in the circle takes the damage once.
	TArray<AActor*> Enemies;
	UDTCombatLibrary::GatherEnemiesInRadius(Caster, Center, Radius, Enemies);
	for (AActor* Enemy : Enemies)
	{
		if (UDTCombatLibrary::DealSpellDamage(Caster, Enemy, Damage * DamageScale, Context.Spell, Caster))
		{
			SpawnSystemAt(Caster, HitSystem, Enemy->GetActorLocation(), FRotator::ZeroRotator);
			OnEnemyHit(Context, Enemy);
		}
	}
	SpawnSystemAt(Caster, BurstSystem, Center, FRotator::ZeroRotator, { { TEXT("Radius"), Radius } });
	PlayRandomSoundAt(Caster, ImpactSounds, Center, ImpactVolume);
	UE_LOG(LogDTGroundBurst, Verbose, TEXT("%s hit %d enemies at %s (x%.2f)."), *GetName(), Enemies.Num(), *Center.ToString(), DamageScale);
}
