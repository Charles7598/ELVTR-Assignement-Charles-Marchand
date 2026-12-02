#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "AimTargetable.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UAimTargetable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Implement on any actor that aim assist (soft targeting) may lock onto: enemies, dummies, corpses...
 */
class AIMING_API IAimTargetable
{
	GENERATED_BODY()

public:
	/** False when the actor must be ignored right now (dead, hidden...). */
	virtual bool IsAimTargetable() const { return true; }

	/** The world point aim assist should aim at (e.g. the chest). */
	virtual FVector GetAimTargetPoint() const = 0;
};
