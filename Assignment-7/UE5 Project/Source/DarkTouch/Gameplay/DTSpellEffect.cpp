#include "DTSpellEffect.h"
#include "DTProjectile.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "SpellDefinition.h"

int32 UDTSpellEffect::GetResourceCost(const AActor* Caster, const USpellDefinition* Spell) const
{
	return Spell ? Spell->ResourceCost : 0;
}

bool UDTSpellEffect::PlaysCastSoundOnFire(const USpellDefinition* Spell)
{
	return !Spell || Spell->IsInstant();
}

void UDTSpellEffect::PlayCastSoundOnFire(const FSpellExecutionContext& Context, const FVector& Location) const
{
	if (Context.Caster && PlaysCastSoundOnFire(Context.Spell))
	{
		PlayRandomSoundAt(Context.Caster, CastSounds, Location, CastVolume);
	}
}

void UDTSpellEffect::PlayRandomSoundAt(const UObject* WorldContext, const TArray<TObjectPtr<USoundBase>>& Sounds, const FVector& Location, float Volume)
{
	if (!WorldContext)
	{
		return;
	}
	if (USoundBase* Sound = ADTProjectile::PickRandomSound(Sounds))
	{
		UGameplayStatics::PlaySoundAtLocation(WorldContext, Sound, Location, Volume);
	}
}

void UDTSpellEffect::SpawnSystemAt(const UObject* WorldContext, UNiagaraSystem* System, const FVector& Location, const FRotator& Rotation,
	const TMap<FName, float>& FloatParams, const TMap<FName, FVector>& VectorParams)
{
	if (!WorldContext || !System)
	{
		return;
	}
	if (UNiagaraComponent* Comp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(WorldContext, System, Location, Rotation))
	{
		for (const TPair<FName, float>& Param : FloatParams)
		{
			Comp->SetVariableFloat(Param.Key, Param.Value);
		}
		for (const TPair<FName, FVector>& Param : VectorParams)
		{
			Comp->SetVariableVec3(Param.Key, Param.Value);
		}
	}
}
