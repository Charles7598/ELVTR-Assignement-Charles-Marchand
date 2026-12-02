#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/EngineTypes.h"
#include "AimingConfig.generated.h"

class UAimResolver;

/** Crosshair aiming setup: trace, spell origin socket and the resolvers the player can switch between. */
UCLASS(BlueprintType)
class AIMING_API UAimingConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Length of the crosshair ray from the camera, in cm ("infinite" range in practice). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aiming", meta = (ClampMin = "100", Units = "cm"))
	float TraceDistance = 100000.f;

	/**
	 * Where the crosshair sits on screen, as a fraction of the viewport: (0, 0) = top-left, (0.5, 0.5) = centre,
	 * (1, 1) = bottom-right. The aim ray goes from the camera THROUGH this point. The HUD crosshair reads this value
	 * from the AimingComponent (GetCrosshairScreenPosition), so both always agree.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aiming|Crosshair", meta = (ClampMin = "0", ClampMax = "1"))
	FVector2D CrosshairScreenPosition = FVector2D(0.5, 0.5);

	/** Horizontal field of view (degrees) used to aim through the crosshair when there is no camera manager (tests, AI). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aiming|Crosshair", meta = (ClampMin = "1", ClampMax = "170", Units = "deg"))
	float FallbackFieldOfView = 90.f;

	/** Width / height used to aim through the crosshair when there is no viewport (tests, dedicated server). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aiming|Crosshair", meta = (ClampMin = "0.1"))
	float FallbackAspectRatio = 1.7777778f;

	/** Object types the crosshair ray stops on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aiming")
	TArray<TEnumAsByte<ECollisionChannel>> TraceObjectTypes = { ECC_WorldStatic, ECC_WorldDynamic, ECC_Pawn, ECC_PhysicsBody };

	/** Socket spells leave from (hand / arm). Searched on the owner's components; falls back to the actor location. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aiming")
	FName OriginSocketName = TEXT("hand_r");

	/** Resolvers the player can switch between (e.g. Raw, SoftTarget). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aiming")
	TArray<TObjectPtr<UAimResolver>> Resolvers;

	/** Index in Resolvers used at start. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aiming", meta = (ClampMin = "0"))
	int32 DefaultResolverIndex = 0;
};
