#include "DTSpellEffect_Projectile.h"
#include "AimingComponent.h"
#include "DTProjectile.h"
#include "DTCombatLibrary.h"
#include "DTVariantLooks.h"
#include "DTEnemyCharacter.h"
#include "DTPlayerCombatComponent.h"
#include "HealthComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "SpellDefinition.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTSpellEffect, Log, All);

void UDTSpellEffect_Projectile::Execute(const FSpellExecutionContext& Context) const
{
	AActor* Caster = Context.Caster;
	UWorld* World = Caster ? Caster->GetWorld() : nullptr;
	if (!World || !ProjectileClass)
	{
		UE_LOG(LogDTSpellEffect, Warning, TEXT("%s: cannot fire (no caster world or no ProjectileClass)."), *GetName());
		return;
	}

	FVector Origin;
	FVector Direction;
	GetLaunch(*Caster, Origin, Direction);

	FActorSpawnParameters Params;
	Params.Owner = Caster;
	Params.Instigator = Cast<APawn>(Caster);
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ADTProjectile* Projectile = World->SpawnActor<ADTProjectile>(ProjectileClass, Origin, Direction.Rotation(), Params);
	if (!Projectile)
	{
		UE_LOG(LogDTSpellEffect, Warning, TEXT("%s: projectile spawn failed."), *GetName());
		return;
	}
	// Variants.
	float LaunchDamage = Damage;
	UDTPlayerCombatComponent* Combat = Caster->FindComponentByClass<UDTPlayerCombatComponent>();
	if (Combat && UDTCombatLibrary::HasVariant(Caster, BuildUpVariant))
	{
		LaunchDamage *= 1.f + BuildUpBonusPerStack * Combat->TakeStacksAndAddOne(BuildUpVariant, BuildUpWindow);
	}
	Projectile->InitProjectile(LaunchDamage, ProjectileSpeed, ProjectileLifetime, Direction);
	if (UDTCombatLibrary::HasVariant(Caster, PierceVariant))
	{
		Projectile->SetPierce(PierceExtraTargets, PierceDamageScale);
	}
	if (UDTCombatLibrary::HasVariant(Caster, ExecuteVariant))
	{
		const float Threshold = ExecuteHealthThreshold;
		const float Scale = ExecuteDamageScale;
		Projectile->HitDamageScale = [Threshold, Scale](const AActor* Target)
		{
			const UHealthComponent* Health = Target ? Target->FindComponentByClass<UHealthComponent>() : nullptr;
			return Health && Health->GetHealthPercent() < Threshold ? Scale : 1.f;
		};
	}
	const bool bMark = UDTCombatLibrary::HasVariant(Caster, MarkVariant);
	const bool bPin = UDTCombatLibrary::HasVariant(Caster, PinVariant);
	const bool bRefund = UDTCombatLibrary::HasVariant(Caster, ExecuteVariant) && ExecuteSoulsOnKill > 0;
	// The variant's colour where the projectile hits (its look), whichever variant of this spell is equipped.
	FName Equipped;
	for (const FName Id : { PierceVariant, MarkVariant, PinVariant, ExecuteVariant, BuildUpVariant })
	{
		Equipped = Equipped.IsNone() && UDTCombatLibrary::HasVariant(Caster, Id) ? Id : Equipped;
	}
	if (!Equipped.IsNone())
	{
		TWeakObjectPtr<AActor> WeakCaster = Caster;
		TWeakObjectPtr<UDTPlayerCombatComponent> WeakCombat = Combat;
		const FName MarkSource = MarkVariant;
		const float MarkScale = MarkSoldierDamageScale;
		const float MarkTime = MarkDuration;
		const float PinTime = PinDuration;
		const int32 Refund = ExecuteSoulsOnKill;
		Projectile->OnTargetHit = [=](AActor* Target, bool bKilled)
		{
			UDTVariantLookStyle::Accent(WeakCaster.Get(), Equipped, Target->GetActorLocation());
			if (bKilled)
			{
				if (bRefund && WeakCombat.IsValid())
				{
					WeakCombat->GainSouls(Refund);
				}
				return;
			}
			if (bMark)
			{
				if (UHealthComponent* Health = Target->FindComponentByClass<UHealthComponent>())
				{
					// Only the hits of the caster's soldiers (its side, not the caster itself) are raised.
					Health->SetDamageTakenModifier(MarkSource, MarkScale, MarkTime, [WeakCaster](const AActor* Instigator)
					{
						const AActor* Owner = WeakCaster.Get();
						return Owner && Instigator && Instigator != Owner && !UDTCombatLibrary::IsHostile(Owner, Instigator);
					});
				}
				UDTVariantLookComponent::ShowRing(Target, WeakCaster.Get(), EDTVariantLook::Vulnerable, MarkTime);
			}
			if (bPin)
			{
				if (ADTEnemyCharacter* Enemy = Cast<ADTEnemyCharacter>(Target))
				{
					Enemy->ApplyRoot(PinTime);
				}
				UDTVariantLookComponent::ShowRing(Target, WeakCaster.Get(), EDTVariantLook::Slow, PinTime);
			}
		};
	}
	Projectile->SetSourceSpell(Context.Spell);
	Projectile->SetImpactSounds(ImpactSounds, ImpactVolume);
	Projectile->StartFlightSound(ADTProjectile::PickRandomSound(FlightSounds), FlightVolume, FlightSoundImpactFadeOut);

	// Cast-time spells already played their cast sound at cast start (the caster does it).
	PlayCastSoundOnFire(Context, Origin);
}

void UDTSpellEffect_Projectile::GetLaunch(const AActor& Caster, FVector& OutOrigin, FVector& OutDirection) const
{
	const UAimingComponent* Aiming = Caster.FindComponentByClass<UAimingComponent>();
	if (bFormsAboveCaster)
	{
		OutOrigin = Caster.GetActorTransform().TransformPosition(FormOffset);
		OutDirection = Aiming ? Aiming->GetAimDirectionFrom(OutOrigin) : Caster.GetActorForwardVector();
		return;
	}
	OutOrigin = Aiming ? Aiming->GetAimOrigin() : Caster.GetActorLocation();
	OutDirection = Aiming ? Aiming->GetAimDirectionFromOrigin() : Caster.GetActorForwardVector();
}

bool UDTSpellEffect_Projectile::GetCastForm(const AActor* Caster, FDTCastForm& OutForm) const
{
	const ADTProjectile* Defaults = ProjectileClass ? ProjectileClass->GetDefaultObject<ADTProjectile>() : nullptr;
	if (!bFormsAboveCaster || !Caster || !Defaults || !Defaults->VisualMesh)
	{
		return false;
	}
	FVector Direction;
	GetLaunch(*Caster, OutForm.Location, Direction);
	OutForm.Rotation = (Direction.Rotation().Quaternion() * FormRotation.Quaternion()).Rotator();
	OutForm.Scale = Defaults->VisualScale;
	OutForm.Mesh = Defaults->VisualMesh;
	OutForm.Material = Defaults->VisualMaterial;
	return true;
}
