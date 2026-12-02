#include "DTSpellEffect_Cone.h"
#include "AimingComponent.h"
#include "Components/CapsuleComponent.h"
#include "DTCombatLibrary.h"
#include "DTVariantLooks.h"
#include "DTSpellZone.h"
#include "DTStatusComponent.h"
#include "CastingComponent.h"
#include "DTPlayerCombatComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTCone, Log, All);

float UDTSpellEffect_Cone::GetBaseWidth(const AActor* Caster) const
{
	float CasterWidth = 68.f; // Engine default capsule diameter, if the caster has none.
	if (const ACharacter* Character = Cast<ACharacter>(Caster))
	{
		if (const UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
		{
			CasterWidth = Capsule->GetScaledCapsuleRadius() * 2.f;
		}
	}
	return CasterWidth * BaseWidthInCasterWidths;
}

float UDTSpellEffect_Cone::ComputeApexDistance(float BaseHalfWidth, float AngleDeg)
{
	const float HalfAngleRad = FMath::DegreesToRadians(FMath::Clamp(AngleDeg, 0.f, 180.f) * 0.5f);
	if (HalfAngleRad >= HALF_PI - KINDA_SMALL_NUMBER)
	{
		return 0.f;
	}
	const float Tan = FMath::Tan(HalfAngleRad);
	if (Tan <= KINDA_SMALL_NUMBER)
	{
		return MaxApexDistance;
	}
	return FMath::Min(FMath::Max(BaseHalfWidth, 0.f) / Tan, MaxApexDistance);
}

FVector UDTSpellEffect_Cone::GetVisualOrigin(const AActor* Caster) const
{
	if (!Caster)
	{
		return FVector::ZeroVector;
	}
	FVector VisualOrigin = Caster->GetActorLocation();
	if (const ACharacter* Character = Cast<ACharacter>(Caster))
	{
		if (const UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
		{
			VisualOrigin.Z -= Capsule->GetScaledCapsuleHalfHeight();
		}
	}
	VisualOrigin.Z += VisualHeightAboveFeet;
	return VisualOrigin;
}

void UDTSpellEffect_Cone::GatherTargets(const AActor* Caster, const FVector& Origin, const FVector& Direction, TArray<AActor*>& OutTargets, float WidthScale) const
{
	OutTargets.Reset();
	TArray<AActor*> Candidates;
	UDTCombatLibrary::GatherEnemiesInRadius(Caster, Origin, Length, Candidates);
	const float BaseWidth = GetBaseWidth(Caster) * WidthScale;
	for (AActor* Candidate : Candidates)
	{
		float TargetRadius = 0.f;
		if (const ACharacter* Character = Cast<ACharacter>(Candidate))
		{
			if (const UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
			{
				TargetRadius = Capsule->GetScaledCapsuleRadius();
			}
		}
		if (UDTCombatLibrary::IsInCone(Origin, Direction, Length, AngleDeg * WidthScale * 0.5f, BaseWidth, MaxHeight, Candidate->GetActorLocation(), TargetRadius))
		{
			OutTargets.Add(Candidate);
		}
	}
}

void UDTSpellEffect_Cone::Execute(const FSpellExecutionContext& Context) const
{
	AActor* Caster = Context.Caster;
	if (!Caster || !Caster->GetWorld())
	{
		UE_LOG(LogDTCone, Warning, TEXT("%s: no caster world."), *GetName());
		return;
	}

	const FVector Origin = Caster->GetActorLocation();
	FVector Direction = Caster->GetActorForwardVector();
	if (const UAimingComponent* Aiming = Caster->FindComponentByClass<UAimingComponent>())
	{
		const FVector ToAim = Aiming->ComputeAim().AimPoint - Origin;
		if (!FVector(ToAim.X, ToAim.Y, 0.f).IsNearlyZero())
		{
			Direction = ToAim;
		}
	}
	Direction = FVector(Direction.X, Direction.Y, 0.f).GetSafeNormal();

	// Rule: an empowered Splinters (proc) does double damage; the proc is used up even if nothing is hit.
	float Multiplier = 1.f;
	UDTPlayerCombatComponent* Combat = Caster->FindComponentByClass<UDTPlayerCombatComponent>();
	if (Combat)
	{
		Multiplier = Combat->ConsumeSplintersEmpower();
	}

	// Heavy Splinters: a cone half as wide, damage doubled (its single charge is set by ApplyVariantRules).
	const bool bHeavy = UDTCombatLibrary::HasVariant(Caster, HeavyVariant);
	const float WidthScale = bHeavy ? HeavyWidthScale : 1.f;
	Multiplier *= bHeavy ? HeavyDamageScale : 1.f;

	TArray<AActor*> Targets;
	GatherTargets(Caster, Origin, Direction, Targets, WidthScale);
	int32 SoundsPlayed = 0;
	bool bHitSomeone = false;
	for (AActor* Target : Targets)
	{
		if (!UDTCombatLibrary::DealSpellDamage(Caster, Target, Damage * Multiplier, Context.Spell, Caster))
		{
			continue;
		}
		bHitSomeone = true;
		SpawnSystemAt(Caster, HitSystem, Target->GetActorLocation(), FRotator::ZeroRotator);
		if (SoundsPlayed < MaxHitSounds)
		{
			PlayRandomSoundAt(Caster, HitSounds, Target->GetActorLocation(), HitVolume);
			++SoundsPlayed;
		}
	}
	// Rule: one gain per cast, only if the cone hit someone.
	if (Combat && bHitSomeone)
	{
		Combat->GainSoulsOnHit(Context.Spell);
	}

	// The visual reads the same numbers as the area that hits, so the two always match (designer 2026-11-10).
	// The shards are born on a small spot at the torso (W2-GP-31) and fly away from the point behind it where the cone's
	// sides meet, so they open at the cone's angle and each side of the spot gives its side of the cone (W2-GP-30).
	const float BaseHalfWidth = GetBaseWidth(Caster) * WidthScale * 0.5f;
	const float StartHalfWidth = FMath::Max(VisualStartHalfWidth, 0.f);
	const float VisualAngle = AngleDeg * WidthScale;
	SpawnSystemAt(Caster, ConeSystem, GetVisualOrigin(Caster), Direction.Rotation(), {
		{ TEXT("Length"), Length },
		{ TEXT("Angle"), VisualAngle },
		{ TEXT("BaseHalfWidth"), BaseHalfWidth },
		{ TEXT("StartHalfWidth"), StartHalfWidth },
		{ TEXT("Empowered"), Multiplier / (bHeavy ? FMath::Max(HeavyDamageScale, KINDA_SMALL_NUMBER) : 1.f) > 1.f ? 1.f : 0.f } }, {
		{ TEXT("ApexOffset"), FVector(-ComputeApexDistance(StartHalfWidth, VisualAngle), 0.f, 0.f) } });

	// The look of the equipped variant: its colour in the middle of the cone.
	UDTVariantLookStyle::AccentAny(Caster, { HeavyVariant, GraveVariant }, Origin + Direction * Length * 0.5f, Length * 0.35f);

	// Grave Splinters: the shards stay in the ground and slow the enemies walking in the cone.
	if (UDTCombatLibrary::HasVariant(Caster, GraveVariant) && GraveDuration > 0.f)
	{
		TWeakObjectPtr<const UDTSpellEffect_Cone> WeakThis = this;
		const FName Source = GraveVariant;
		const float Slow = GraveSlowScale;
		const float Pulse = GravePulse;
		ADTSpellZone::Start(Caster, Origin, GraveDuration, Pulse, /*bPulseAtStart*/ true,
			[WeakThis, Origin, Direction, WidthScale, Source, Slow, Pulse](ADTSpellZone& Zone)
			{
				const UDTSpellEffect_Cone* Effect = WeakThis.Get();
				AActor* ZoneCaster = Zone.GetCaster();
				if (!Effect || !ZoneCaster)
				{
					return;
				}
				TArray<AActor*> Inside;
				Effect->GatherTargets(ZoneCaster, Origin, Direction, Inside, WidthScale);
				for (AActor* Enemy : Inside)
				{
					// A little longer than a pulse, so it holds while the enemy stays in.
					if (UDTStatusComponent* Status = UDTStatusComponent::Get(Enemy, /*bCreate*/ true))
					{
						Status->SetStatus(EDTStatus::MoveSpeed, Source, Slow, Pulse * 1.5f);
					}
					UDTVariantLookComponent::ShowRing(Enemy, ZoneCaster, EDTVariantLook::Slow, Pulse * 1.5f);
				}
			});
		// The shards left in the ground: rings along the cone, as wide as the cone there, in the variant's colour.
		const UDTVariantLookStyle* Looks = UDTVariantLookStyle::Get(Caster);
		FLinearColor Tint;
		if (Looks && UDTVariantLookStyle::GetTint(Caster, GraveVariant, Tint))
		{
			const float HalfAngle = FMath::DegreesToRadians(VisualAngle * 0.5f);
			for (const float Along : { 0.3f, 0.55f, 0.8f })
			{
				const float Distance = Length * Along;
				const float HalfWidth = BaseHalfWidth + Distance * FMath::Tan(HalfAngle);
				ADTVariantDecal::Show(Caster, Origin + Direction * Distance, Looks->ZonePattern, Tint, HalfWidth, HalfWidth, GraveDuration, Looks->ZoneOpacity);
			}
		}
	}
	PlayCastSoundOnFire(Context, Origin);
	UE_LOG(LogDTCone, Verbose, TEXT("%s hit %d enemies (x%.1f)."), *GetName(), Targets.Num(), Multiplier);
}

void UDTSpellEffect_Cone::ApplyVariantRules(AActor* Caster, UCastingComponent* Casting, USpellDefinition* Spell) const
{
	if (!Casting || !Spell)
	{
		return;
	}
	if (UDTCombatLibrary::HasVariant(Caster, HeavyVariant))
	{
		Casting->SetSpellOverride(Spell, -1.f, HeavyCharges);
	}
	else
	{
		Casting->ClearSpellOverride(Spell);
	}
}
