#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "CastCostPayer.generated.h"

class USpellDefinition;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UCastCostPayer : public UInterface
{
	GENERATED_BODY()
};

/**
 * Pays the resource cost of a spell (mana, souls, rage...) and receives what it gives back.
 * Implemented by the caster actor or by one of its components; the CastingComponent finds it on its owner.
 * The CastingComponent only asks; the payer owns the resource and its rules (free casts, bonuses...).
 *
 * Order when a spell fires: PayCastCost, then the effect runs, then GainCastResource.
 */
class CASTING_API ICastCostPayer
{
	GENERATED_BODY()

public:
	/** Can the caster pay this spell now? Asked when the cast starts and again when it fires. */
	virtual bool CanPayCastCost(const USpellDefinition* Spell) const = 0;

	/** The spell fires: take its cost. */
	virtual void PayCastCost(const USpellDefinition* Spell) = 0;

	/** The spell fired and its effect ran: give what it generates. */
	virtual void GainCastResource(const USpellDefinition* Spell) = 0;
};
