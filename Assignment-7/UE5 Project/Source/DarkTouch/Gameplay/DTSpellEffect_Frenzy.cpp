#include "DTSpellEffect_Frenzy.h"
#include "ArmyComponent.h"
#include "DTCombatLibrary.h"
#include "DTVariantLooks.h"
#include "DTEnemyCharacter.h"
#include "DTFrenzyBuffComponent.h"
#include "DTStatusComponent.h"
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

	TArray<ADTEnemyCharacter*> Soldiers = FindSoldiers(Caster);
	// Focused Frenzy: one soldier only, the one aimed at (else the nearest), with a bigger bonus.
	const bool bFocused = UDTCombatLibrary::HasVariant(Caster, FocusedVariant);
	if (bFocused && Soldiers.Num() > 1)
	{
		ADTEnemyCharacter* Chosen = UDTCombatLibrary::FindAimedSoldier(Caster, Range > 0.f ? Range : 10000.f, 10.f, 150.f);
		if (!Soldiers.Contains(Chosen))
		{
			Soldiers.Sort([Origin](const ADTEnemyCharacter& A, const ADTEnemyCharacter& B)
			{
				return FVector::DistSquared(A.GetActorLocation(), Origin) < FVector::DistSquared(B.GetActorLocation(), Origin);
			});
			Chosen = Soldiers[0];
		}
		Soldiers = { Chosen };
	}
	const bool bVoracious = UDTCombatLibrary::HasVariant(Caster, VoraciousVariant);
	for (ADTEnemyCharacter* Soldier : Soldiers)
	{
		// Each soldier lights up when the wave reaches it.
		const float Delay = WaveSpeed > 0.f ? FVector::Dist(Soldier->GetActorLocation(), Origin) / WaveSpeed : 0.f;
		UDTFrenzyBuffComponent::Apply(Soldier, this, Delay, bFocused ? FocusedBonus : -1.f);
		if (bVoracious)
		{
			if (UDTStatusComponent* Status = UDTStatusComponent::Get(Soldier, /*bCreate*/ true))
			{
				Status->SetStatus(EDTStatus::Lifesteal, VoraciousVariant, VoraciousLifesteal, Duration);
			}
			UDTVariantLookComponent::ShowRing(Soldier, Caster, EDTVariantLook::Lifesteal, Duration);
		}
		if (bFocused)
		{
			UDTVariantLookComponent::ShowRing(Soldier, Caster, EDTVariantLook::Empowered, Duration);
		}
	}
	// The look of the equipped variant: its colour at the hero's feet.
	UDTVariantLookStyle::AccentAny(Caster, { VoraciousVariant, WarCryVariant, FocusedVariant }, Origin, WarCryRadius * 0.5f);
	// War Cry: the cry slows the enemies near the hero.
	if (UDTCombatLibrary::HasVariant(Caster, WarCryVariant))
	{
		TArray<AActor*> Enemies;
		UDTCombatLibrary::GatherEnemiesInRadius(Caster, Origin, WarCryRadius, Enemies);
		for (AActor* Enemy : Enemies)
		{
			if (UDTStatusComponent* Status = UDTStatusComponent::Get(Enemy, /*bCreate*/ true))
			{
				Status->SetStatus(EDTStatus::MoveSpeed, WarCryVariant, WarCrySlowScale, WarCryDuration);
			}
			UDTVariantLookComponent::ShowRing(Enemy, Caster, EDTVariantLook::Slow, WarCryDuration);
		}
	}
	UE_LOG(LogDTFrenzySpell, Log, TEXT("Frenzy: %d soldiers rage for %.1f s."), Soldiers.Num(), Duration);
}
