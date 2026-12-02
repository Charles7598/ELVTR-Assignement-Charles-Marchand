#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CastingConfig.generated.h"

/**
 * Rules shared by every spell of a caster: global cooldown, pushback, spell queue.
 */
UCLASS(BlueprintType)
class CASTING_API UCastingConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Default global cooldown in seconds, started at the beginning of the cast. A spell can set its own (USpellDefinition). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casting", meta = (ClampMin = "0", Units = "s"))
	float GlobalCooldown = 1.f;

	/** Seconds of progress the current cast loses on each hit taken. No cap per cast; progress stops at 0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casting", meta = (ClampMin = "0", Units = "s"))
	float PushbackPerHit = 1.5f;

	/** After a pushback, the cast cannot be pushed back again for this many seconds: hits taken meanwhile cost
	 *  nothing (designer, 2026-11-07). 0 = every hit pushes back. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casting", meta = (ClampMin = "0", Units = "s"))
	float PushbackLockout = 0.5f;

	/** Spell queue: a spell pressed this many seconds (or less) before the end of the global cooldown or of the
	 *  current cast is remembered and fires as soon as possible. 0 = no queue. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casting", meta = (ClampMin = "0", Units = "s"))
	float SpellQueueWindow = 0.4f;
};
