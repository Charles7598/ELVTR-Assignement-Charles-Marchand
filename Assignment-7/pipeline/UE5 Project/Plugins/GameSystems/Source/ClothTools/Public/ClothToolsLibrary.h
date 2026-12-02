#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ClothToolsLibrary.generated.h"

class USkeletalMesh;
class UPhysicsAsset;

/**
 * Editor scripting for skeletal mesh cloth (callable from Python / Editor Utility).
 * Turns a mesh section into simulated cloth whose "max distance" mask comes from the section's vertex colours,
 * so the mask can be authored in a DCC (e.g. baked by a Blender script) instead of painted by hand.
 */
UCLASS()
class CLOTHTOOLS_API UClothToolsLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Creates clothing data from a section, fills its MaxDistance mask from the vertex colour red channel
	 * (0 = pinned to the skinned position, 255 = MaxDistanceAtFullRed cm) and binds it to that section.
	 * The physics asset's spheres and capsules become the cloth colliders.
	 * Returns false (with OutError) when the mesh, LOD or section is invalid or the cloth cannot be created.
	 */
	UFUNCTION(BlueprintCallable, Category = "Cloth Tools")
	static bool CreateClothFromSection(USkeletalMesh* Mesh, int32 LodIndex, int32 SectionIndex, const FString& ClothName,
		UPhysicsAsset* CollisionAsset, float MaxDistanceAtFullRed, FString& OutError);

	/** Max distance in cm encoded by a vertex colour channel value. */
	UFUNCTION(BlueprintPure, Category = "Cloth Tools")
	static float MaxDistanceFromChannel(uint8 Channel, float MaxDistanceAtFull);
};
