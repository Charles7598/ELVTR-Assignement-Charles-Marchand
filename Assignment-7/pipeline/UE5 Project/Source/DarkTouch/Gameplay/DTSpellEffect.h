#pragma once

#include "CoreMinimal.h"
#include "SpellEffect.h"
#include "DTSpellEffect.generated.h"

class USoundBase;
class USpellDefinition;
class UNiagaraSystem;
class UMaterialInterface;
class UStaticMesh;

/** The shape a spell takes in the air while it is being cast, at full size. */
struct FDTCastForm
{
	FVector Location = FVector::ZeroVector;
	FRotator Rotation = FRotator::ZeroRotator;
	FVector Scale = FVector::OneVector;
	UStaticMesh* Mesh = nullptr;
	UMaterialInterface* Material = nullptr;
};

/** The ground zone a spell shows while it is being cast. */
struct FDTCastZone
{
	FVector Center = FVector::ZeroVector;
	float Radius = 0.f;
	/** How far above and below the centre the zone is projected, in cm. */
	float ProjectionDepth = 0.f;
	UMaterialInterface* Material = nullptr;
};

/**
 * Base of every Dark Touch spell effect: the cast sound (played by the caster at cast start, or when an instant
 * spell fires) and helpers shared by the effects. All numbers live in the asset.
 */
UCLASS(Abstract, BlueprintType)
class DARKTOUCH_API UDTSpellEffect : public USpellEffect
{
	GENERATED_BODY()

public:
	/** Played on the caster when the cast starts (one picked at random each cast); for an instant spell, when it fires.
	 *  Fades out if the cast is cancelled or interrupted (designer, 2026-11-07, W1-SND-01). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> CastSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0"))
	float CastVolume = 1.f;

	/** Fade-out of the cast sound when the cast is cancelled or interrupted. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0", Units = "s"))
	float CastSoundCancelFadeOut = 0.15f;

	/** Pressing the spell's key shows its zone on the ground; a left click then launches it (designer 2026-11-09, W2-GP-25). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Targeting")
	bool bPlacedWithClick = false;

	/** True when the cast sound plays as the spell fires (instant spells); cast-time spells play it at cast start. */
	static bool PlaysCastSoundOnFire(const USpellDefinition* Spell);

	/** Where this spell would land right now, to show it during the cast. False = this spell shows no zone. */
	virtual bool GetCastZone(const AActor* Caster, FDTCastZone& OutZone) const { return false; }

	/** The shape this spell takes in the air during the cast, right now. False = it shows none. */
	virtual bool GetCastForm(const AActor* Caster, FDTCastForm& OutForm) const { return false; }

	/** Sets or clears the lasting rules this spell's variants change on the caster (its charges, its cooldown), from
	 *  the variants the caster has equipped. Called when the variants are set (run start). */
	virtual void ApplyVariantRules(AActor* Caster, class UCastingComponent* Casting, USpellDefinition* Spell) const {}

	/** What casting Spell costs Caster right now, in its ResourceTag. The spell's ResourceCost unless the effect knows
	 *  better (Raise: the price of the corpse it targets). MAX_int32 = it cannot be paid (its target is gone). */
	virtual int32 GetResourceCost(const AActor* Caster, const USpellDefinition* Spell) const;

protected:
	/** Plays the cast sound at Location if this spell is instant (cast-time spells played it at cast start). */
	void PlayCastSoundOnFire(const FSpellExecutionContext& Context, const FVector& Location) const;

	/** Plays one sound picked at random from Sounds at Location. */
	static void PlayRandomSoundAt(const UObject* WorldContext, const TArray<TObjectPtr<USoundBase>>& Sounds, const FVector& Location, float Volume);

	/** Spawns a Niagara system at Location (null system = nothing), with optional float and vector user parameters. */
	static void SpawnSystemAt(const UObject* WorldContext, UNiagaraSystem* System, const FVector& Location, const FRotator& Rotation,
		const TMap<FName, float>& FloatParams = TMap<FName, float>(), const TMap<FName, FVector>& VectorParams = TMap<FName, FVector>());
};
