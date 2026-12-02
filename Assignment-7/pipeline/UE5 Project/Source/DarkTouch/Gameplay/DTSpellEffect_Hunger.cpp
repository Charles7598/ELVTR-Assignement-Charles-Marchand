#include "DTSpellEffect_Hunger.h"
#include "DTEnemyCharacter.h"
#include "DTCombatLibrary.h"
#include "DTHungerSequence.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HealthComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTHunger, Log, All);

float FDTRankFractions::Get(EDTRank Rank) const
{
	switch (Rank)
	{
	case EDTRank::Asset: return Asset;
	case EDTRank::Ace: return Ace;
	case EDTRank::General: return General;
	default: return Shadow;
	}
}

int32 UDTSpellEffect_Hunger::ComputeHeal(const AActor* Caster, const ADTEnemyCharacter* Soldier) const
{
	const UHealthComponent* CasterHealth = Caster ? Caster->FindComponentByClass<UHealthComponent>() : nullptr;
	const UHealthComponent* SoldierHealth = Soldier ? Soldier->GetHealth() : nullptr;
	if (!CasterHealth || !SoldierHealth)
	{
		return 0;
	}
	// Canon: the soldier's remaining health, capped by its rank (30 / 40 / 50 / 60 % of the player's max health).
	const float Bonus = UDTCombatLibrary::HasVariant(Caster, FeastVariant) ? FeastCapBonus : 0.f;
	const int32 Cap = FMath::FloorToInt(CasterHealth->GetMaxHealth() * (HealCap.Get(Soldier->Rank) + Bonus));
	return FMath::Min(SoldierHealth->GetHealth(), Cap);
}

void UDTSpellEffect_Hunger::PlaySoundAt(const UObject* WorldContext, const TArray<TObjectPtr<USoundBase>>& Sounds, const FVector& Location) const
{
	PlayRandomSoundAt(WorldContext, Sounds, Location, Volume);
}

void UDTSpellEffect_Hunger::Execute(const FSpellExecutionContext& Context) const
{
	APawn* Caster = Cast<APawn>(Context.Caster);
	UWorld* World = Caster ? Caster->GetWorld() : nullptr;
	ADTEnemyCharacter* Soldier = GetLockedSoldier(Caster);
	if (!World || !Soldier)
	{
		UE_LOG(LogDTHunger, Warning, TEXT("%s: no soldier to eat."), *GetName());
		return;
	}
	FActorSpawnParameters Params;
	Params.Owner = Caster;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADTHungerSequence* Sequence = World->SpawnActor<ADTHungerSequence>(ADTHungerSequence::StaticClass(), Soldier->GetActorTransform(), Params);
	if (!Sequence)
	{
		UE_LOG(LogDTHunger, Warning, TEXT("%s: could not start the bite."), *GetName());
		return;
	}
	Sequence->Start(this, Caster, Soldier);
	PlayCastSoundOnFire(Context, Caster->GetActorLocation());
}
