#include "DTSpellEffect_Rot.h"
#include "AimingComponent.h"
#include "DTBeamFlash.h"
#include "DTCombatLibrary.h"
#include "DTVariantLooks.h"
#include "DTRotCurseComponent.h"
#include "Engine/World.h"
#include "NiagaraFunctionLibrary.h"
#include "SpellDefinition.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTRot, Log, All);

AActor* UDTSpellEffect_Rot::FindTarget(const AActor* Caster, FVector* OutStrike) const
{
	const UAimingComponent* Aiming = Caster ? Caster->FindComponentByClass<UAimingComponent>() : nullptr;
	if (!Aiming)
	{
		return nullptr;
	}
	const FAimResult Aim = Aiming->ComputeAim();
	AActor* Target = Aim.Target.Get();
	const bool bUnderCrosshair = Target && UDTCombatLibrary::IsAlive(Target) && UDTCombatLibrary::IsHostile(Caster, Target)
		&& FVector::Dist(Caster->GetActorLocation(), Target->GetActorLocation()) <= Range;
	if (bUnderCrosshair)
	{
		if (OutStrike)
		{
			// The raw crosshair gives the point it hit; an assisted target is struck at its centre.
			*OutStrike = Aim.bAssisted ? Target->GetActorLocation() : Aim.AimPoint;
		}
		return Target;
	}
	// A little tolerance around the crosshair, like the corpse spells: an enemy just beside it is still taken.
	Target = UDTCombatLibrary::FindAimedEnemy(Caster, Range, AimAngle, AimRadius);
	if (Target && OutStrike)
	{
		*OutStrike = Target->GetActorLocation();
	}
	return Target;
}

void UDTSpellEffect_Rot::PlaySoundAt(const UObject* WorldContext, const TArray<TObjectPtr<USoundBase>>& Sounds, const FVector& Location, float Volume) const
{
	PlayRandomSoundAt(WorldContext, Sounds, Location, Volume);
}

void UDTSpellEffect_Rot::Execute(const FSpellExecutionContext& Context) const
{
	AActor* Caster = Context.Caster;
	UWorld* World = Caster ? Caster->GetWorld() : nullptr;
	FVector Strike = FVector::ZeroVector;
	AActor* Target = FindTarget(Caster, &Strike);
	if (!World || !Target)
	{
		UE_LOG(LogDTRot, Verbose, TEXT("%s: no enemy under the crosshair."), *GetName());
		return;
	}
	const UAimingComponent* Aiming = Caster->FindComponentByClass<UAimingComponent>();
	const FVector Hand = Aiming ? Aiming->GetAimOrigin() : Caster->GetActorLocation();
	ADTBeamFlash::Show(World, Hand, Strike, ThreadMesh, ThreadMaterial, ThreadWidth, ThreadTime);
	if (StrikeSystem)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, StrikeSystem, Strike, (Hand - Strike).Rotation());
	}
	PlaySoundAt(Caster, StrikeSounds, Strike, StrikeVolume);
	UDTRotCurseComponent::Apply(Target, Caster, this, Context.Spell, Strike);
	UDTVariantLookStyle::AccentAny(Caster, { ContagionVariant, WeakeningVariant }, Strike);
	PlayCastSoundOnFire(Context, Caster->GetActorLocation());
}
