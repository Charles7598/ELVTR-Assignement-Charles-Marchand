#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "HealthConfig.generated.h"

/** Health numbers for one kind of actor (player, training dummy, a creature type...). */
UCLASS(BlueprintType)
class HEALTH_API UHealthConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Maximum (and starting) health, a whole number. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health", meta = (ClampMin = "1"))
	int32 MaxHealth = 100;
};
