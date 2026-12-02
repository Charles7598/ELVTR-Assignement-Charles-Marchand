#include "DTSpellEffect_Frenzy.h"
#include "ArmyComponent.h"
#include "DTCombatLibrary.h"
#include "DTEnemyCharacter.h"
#include "DTFrenzyBuffComponent.h"
#include "SpellEffect.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTFrenzySpell, Log, All);

TArray<ADTEnemyCharacter*> UDTSpellEffect_Frenzy::FindSoldiers(const AActor* Caster) const
{
	TArray<ADTEnemyCharacter*> Soldiers;
	const UArmyComponent* Army = Caster ? Caster->FindComponentByClass<UArmyComponent>() : nullptr;
	if (!Army)
	{
		return Soldiers;
	}
	for (AActor* Member : Army->GetMembers())
	{
		ADTEnemyCharacter* Soldier = Cast<ADTEnemyCharacter>(Member);
		if (UDTCombatLibrary::IsStandingSoldierOf(Soldier, Caster)
			&& (Range <= 0.f || FVector::Dist(Soldier->GetActorLocation(), Caster->GetActorLocation()) <= Range))
		{
			Soldiers.Add(Soldier);
		}
	}
	return Soldiers;
}

void UDTSpellEffect_Frenzy::Execute(const FSpellExecutionContext& Context) const
{
	AActor* Caster = Context.Caster;
	if (!Caster)
	{
		return;
	}
	const FVector Origin = Caster->GetActorLocation();
	// The shout's wave at the hero's feet.
	const FVector Feet = UDTCombatLibrary::FindGroundBelow(Caster->GetWorld(), Origin, Caster);
	SpawnSystemAt(Caster, ShoutSystem, Feet, FRotator::ZeroRotator, { { TEXT("Radius"), ShoutRadius } });
	PlayCastSoundOnFire(Context, Origin);

	const TArray<ADTEnemyCharacter*> Soldiers = FindSoldiers(Caster);
	for (ADTEnemyCharacter* Soldier : Soldiers)
	{
		// Each soldier lights up when the wave reaches it.
		const float Delay = WaveSpeed > 0.f ? FVector::Dist(Soldier->GetActorLocation(), Origin) / WaveSpeed : 0.f;
		UDTFrenzyBuffComponent::Apply(Soldier, this, Delay);
	}
	UE_LOG(LogDTFrenzySpell, Log, TEXT("Frenzy: %d soldiers rage for %.1f s."), Soldiers.Num(), Duration);
}
