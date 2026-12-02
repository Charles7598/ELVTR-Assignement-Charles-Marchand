#include "DTSpellEffect_Swap.h"
#include "DTCombatLibrary.h"
#include "DTVariantLooks.h"
#include "DTEnemyCharacter.h"
#include "DTGameplayTags.h"
#include "DTPlayerCombatComponent.h"
#include "DTSwapSequence.h"
#include "DTStatusComponent.h"
#include "HealthComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Sound/SoundBase.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTSwap, Log, All);

void UDTSpellEffect_Swap::PlaySwapSound(const UObject* WorldContext, const FVector& Location) const
{
	PlayRandomSoundAt(WorldContext, SwapSounds, Location, SwapVolume);
}

void UDTSpellEffect_Swap::Execute(const FSpellExecutionContext& Context) const
{
	APawn* Caster = Cast<APawn>(Context.Caster);
	UWorld* World = Caster ? Caster->GetWorld() : nullptr;
	ADTEnemyCharacter* Soldier = GetLockedSoldier(Caster);
	if (!World || !Soldier)
	{
		UE_LOG(LogDTSwap, Warning, TEXT("%s: no soldier to swap with."), *GetName());
		return;
	}
	FActorSpawnParameters Params;
	Params.Owner = Caster;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADTSwapSequence* Sequence = World->SpawnActor<ADTSwapSequence>(ADTSwapSequence::StaticClass(), Caster->GetActorTransform(), Params);
	if (!Sequence)
	{
		UE_LOG(LogDTSwap, Warning, TEXT("%s: could not start the swap."), *GetName());
		return;
	}
	Sequence->Start(this, Caster, Soldier);
	PlayCastSoundOnFire(Context, Caster->GetActorLocation());
}

void UDTSpellEffect_Swap::ApplyArrivalVariants(APawn* Hero, ADTEnemyCharacter* Soldier) const
{
	if (!Hero || !Soldier)
	{
		return;
	}
	// The look of the equipped variant: its colour where each one arrives.
	for (const AActor* Arrived : TArray<const AActor*>{ Hero, Soldier })
	{
		UDTVariantLookStyle::AccentAny(Hero, { SmokeVariant, ProtectiveVariant }, Arrived->GetActorLocation());
	}
	if (UDTCombatLibrary::HasVariant(Hero, SmokeVariant))
	{
		for (AActor* Runner : TArray<AActor*>{ Hero, Soldier })
		{
			if (UDTStatusComponent* Status = UDTStatusComponent::Get(Runner, /*bCreate*/ true))
			{
				Status->SetStatus(EDTStatus::MoveSpeed, SmokeVariant, SmokeSpeedScale, SmokeDuration);
			}
			UDTVariantLookComponent::ShowRing(Runner, Hero, EDTVariantLook::Haste, SmokeDuration);
		}
	}
	if (UDTCombatLibrary::HasVariant(Hero, ProtectiveVariant))
	{
		if (UHealthComponent* Health = Soldier->GetHealth())
		{
			Health->SetShield(ProtectiveVariant, FMath::FloorToInt(Health->GetMaxHealth() * ProtectiveShieldFraction), ProtectiveDuration);
		}
		UDTVariantLookComponent::ShowRing(Soldier, Hero, EDTVariantLook::Shield, ProtectiveDuration);
	}
}
