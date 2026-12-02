#include "DTSpellEffect_PowerOfBelow.h"
#include "DTCombatLibrary.h"
#include "DTPowerOfBelowComponent.h"
#include "CastingComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTPowerOfBelowSpell, Log, All);

FCastingBoost UDTSpellEffect_PowerOfBelow::MakeBoost() const
{
	FCastingBoost Boost;
	Boost.CastTimeScale = CastTimeScale;
	Boost.MaxGlobalCooldown = GlobalCooldown;
	Boost.InstantResourceTag = SpenderResource;
	if (SplintersSpell)
	{
		FCastingRechargeOverride Override;
		Override.Spell = SplintersSpell;
		Override.Cooldown = SplintersRecharge;
		Boost.RechargeOverrides.Add(Override);
	}
	return Boost;
}

void UDTSpellEffect_PowerOfBelow::Execute(const FSpellExecutionContext& Context) const
{
	AActor* Caster = Context.Caster;
	if (!Caster)
	{
		return;
	}
	if (!SplintersSpell)
	{
		UE_LOG(LogDTPowerOfBelowSpell, Error, TEXT("%s has no SplintersSpell: Splinters will not recharge faster."), *GetName());
	}
	// The shout's burst at the hero's feet.
	const FVector Feet = UDTCombatLibrary::FindGroundBelow(Caster->GetWorld(), Caster->GetActorLocation(), Caster);
	SpawnSystemAt(Caster, BurstSystem, Feet, FRotator::ZeroRotator, { { TEXT("Radius"), BurstRadius } });
	PlayCastSoundOnFire(Context, Caster->GetActorLocation());
	UDTPowerOfBelowComponent::Apply(Caster, this);
	UE_LOG(LogDTPowerOfBelowSpell, Log, TEXT("Power of Below on %s for %.1f s: GCD %.2f s, casts x%.2f, spenders instant, Splinters %.1f s."),
		*Caster->GetName(), Duration, GlobalCooldown, CastTimeScale, SplintersRecharge);
}

float UDTSpellEffect_PowerOfBelow::GetDurationFor(const AActor* Hero) const
{
	if (UDTCombatLibrary::HasVariant(Hero, LongVariant))
	{
		return LongDuration;
	}
	return UDTCombatLibrary::HasVariant(Hero, RageVariant) ? RageDuration : Duration;
}

void UDTSpellEffect_PowerOfBelow::ApplyVariantRules(AActor* Caster, UCastingComponent* Casting, USpellDefinition* Spell) const
{
	if (!Casting || !Spell)
	{
		return;
	}
	if (UDTCombatLibrary::HasVariant(Caster, LongVariant))
	{
		Casting->SetSpellOverride(Spell, LongCooldown, 0);
	}
	else
	{
		Casting->ClearSpellOverride(Spell);
	}
}
