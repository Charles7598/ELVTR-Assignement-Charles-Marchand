#include "DTSpellEffect_Swap.h"
#include "DTCombatLibrary.h"
#include "DTEnemyCharacter.h"
#include "DTGameplayTags.h"
#include "DTPlayerCombatComponent.h"
#include "DTSwapSequence.h"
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
