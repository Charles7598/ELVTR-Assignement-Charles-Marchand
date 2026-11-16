#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SpellEffect.generated.h"

class USpellDefinition;

/** What a spell effect receives when its spell fires. */
USTRUCT(BlueprintType)
struct CASTING_API FSpellExecutionContext
{
	GENERATED_BODY()

	/** The actor that cast the spell (owner of the CastingComponent). */
	UPROPERTY(BlueprintReadOnly, Category = "Casting")
	TObjectPtr<AActor> Caster = nullptr;

	/** The spell that fired. */
	UPROPERTY(BlueprintReadOnly, Category = "Casting")
	TObjectPtr<const USpellDefinition> Spell = nullptr;
};

/**
 * What a spell does when it fires (spawn a projectile, heal, buff...).
 * A data asset: each game subclasses it in C++ and the numbers live in the asset.
 * Effects are stateless: Execute must not change the asset.
 */
UCLASS(Abstract, BlueprintType)
class CASTING_API USpellEffect : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Runs the effect. Called by the CastingComponent when the spell fires. */
	virtual void Execute(const FSpellExecutionContext& Context) const PURE_VIRTUAL(USpellEffect::Execute, );
};
