#include "DTSpellEffect_GroundRoot.h"
#include "DTCombatLibrary.h"
#include "DTVariantLooks.h"
#include "DTEnemyCharacter.h"
#include "DTSpellZone.h"
#include "HealthComponent.h"

float UDTSpellEffect_GroundRoot::GetRootDuration(const AActor* Caster) const
{
	return UDTCombatLibrary::HasVariant(Caster, ThornedVariant) ? ThornedRootDuration : RootDuration;
}

float UDTSpellEffect_GroundRoot::GetVariantDamageScale(const AActor* Caster) const
{
	return UDTCombatLibrary::HasVariant(Caster, ThornedVariant) ? ThornedDamageScale : 1.f;
}

void UDTSpellEffect_GroundRoot::OnEnemyHit(const FSpellExecutionContext& Context, AActor* Enemy) const
{
	// The damage may just have killed it: nothing left to hold.
	if (!Enemy || !UDTCombatLibrary::IsAlive(Enemy))
	{
		return;
	}
	RootEnemy(Context.Caster, Enemy, GetRootDuration(Context.Caster));
}

void UDTSpellEffect_GroundRoot::RootEnemy(const AActor* Caster, AActor* Enemy, float Duration) const
{
	if (!Enemy || Duration <= 0.f)
	{
		return;
	}
	if (ADTEnemyCharacter* Unit = Cast<ADTEnemyCharacter>(Enemy))
	{
		Unit->ApplyRoot(Duration);
	}
	ADTGraspHands::ShowOn(Enemy, Hands, Duration);
	// Greedy Hands: every source hits it harder while it is held.
	if (UDTCombatLibrary::HasVariant(Caster, GreedyVariant))
	{
		if (UHealthComponent* Health = Enemy->FindComponentByClass<UHealthComponent>())
		{
			Health->SetDamageTakenModifier(GreedyVariant, GreedyDamageTakenScale, Duration);
		}
		UDTVariantLookComponent::ShowRing(Enemy, Caster, EDTVariantLook::Vulnerable, Duration);
	}
}

void UDTSpellEffect_GroundRoot::OnBurst(const FSpellExecutionContext& Context, const FVector& Center) const
{
	AActor* Caster = Context.Caster;
	// The look of the equipped variant: its colour on the circle.
	UDTVariantLookStyle::AccentAny(Caster, { GreedyVariant, ThornedVariant, CreepingVariant }, Center, Radius);
	if (!UDTCombatLibrary::HasVariant(Caster, CreepingVariant))
	{
		return;
	}
	// Its ring on the ground grows with the circle.
	const UDTVariantLookStyle* Looks = UDTVariantLookStyle::Get(Caster);
	FLinearColor Tint;
	if (Looks && UDTVariantLookStyle::GetTint(Caster, CreepingVariant, Tint))
	{
		ADTVariantDecal::Show(Caster, Center, Looks->ZonePattern, Tint, Radius, Radius * (1.f + CreepingGrowth), GetRootDuration(Caster), Looks->ZoneOpacity);
	}
	// Creeping Hands: the circle widens until the root ends and holds whoever walks in, for the time left.
	TWeakObjectPtr<const UDTSpellEffect_GroundRoot> WeakThis = this;
	const float Duration = GetRootDuration(Caster);
	ADTSpellZone::Start(Caster, Center, Duration, CreepingPulse, /*bPulseAtStart*/ false, [WeakThis, Center, Duration](ADTSpellZone& Zone)
	{
		const UDTSpellEffect_GroundRoot* Effect = WeakThis.Get();
		AActor* ZoneCaster = Zone.GetCaster();
		if (!Effect || !ZoneCaster)
		{
			return;
		}
		const float Reach = Effect->Radius * (1.f + Effect->CreepingGrowth * Zone.GetProgress());
		TArray<AActor*> Inside;
		UDTCombatLibrary::GatherEnemiesInRadius(ZoneCaster, Center, Reach, Inside);
		for (AActor* Enemy : Inside)
		{
			const ADTEnemyCharacter* Unit = Cast<ADTEnemyCharacter>(Enemy);
			if (Zone.HasTouched(Enemy) || (Unit && Unit->IsRooted()))
			{
				continue;
			}
			Zone.MarkTouched(Enemy);
			Effect->RootEnemy(ZoneCaster, Enemy, Duration - Zone.GetElapsed());
		}
	});
}
