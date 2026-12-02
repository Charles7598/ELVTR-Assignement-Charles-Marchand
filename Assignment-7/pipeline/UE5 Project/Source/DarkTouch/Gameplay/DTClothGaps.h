#pragma once

#include "CoreMinimal.h"

class USkeletalMeshComponent;

/**
 * How far each simulated cloth particle of a skeletal mesh component is from where plain skinning (no cloth) puts it,
 * and how far its max distance mask allows it to go. Debug and tests only (DTClothProbe, DarkTouch.Player.HeroCloak*).
 */
namespace DTClothGaps
{
	/** First cloth asset of the mesh, LOD 0. Needs the cloth task finished (bWaitForParallelClothTask). Returns false
	 *  when the mesh has no cloth or no simulation data yet. Distances in cm, one entry per simulation particle. */
	DARKTOUCH_API bool Compute(const USkeletalMeshComponent& Mesh, TArray<float>& OutGaps, TArray<float>& OutMaxDistances);
}
