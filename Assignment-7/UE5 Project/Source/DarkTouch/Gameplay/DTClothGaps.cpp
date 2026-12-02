#include "DTClothGaps.h"

#include "ClothingAsset.h"
#include "ClothingSystemRuntimeTypes.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "PointWeightMap.h"

bool DTClothGaps::Compute(const USkeletalMeshComponent& Mesh, TArray<float>& OutGaps, TArray<float>& OutMaxDistances)
{
	OutGaps.Reset();
	OutMaxDistances.Reset();
	const USkeletalMesh* Asset = Mesh.GetSkeletalMeshAsset();
	const UClothingAssetCommon* Cloth = Asset && Asset->GetMeshClothingAssets().Num() > 0 ? Cast<UClothingAssetCommon>(Asset->GetMeshClothingAssets()[0]) : nullptr;
	if (!Cloth || Cloth->LodData.Num() == 0)
	{
		return false;
	}
	const FClothPhysicalMeshData& SimMesh = Cloth->LodData[0].PhysicalMeshData;
	const FClothSimulData* Data = nullptr;
	for (const TPair<int32, FClothSimulData>& Pair : Mesh.GetCurrentClothingData_GameThread())
	{
		Data = &Pair.Value;
		break;
	}
	if (!Data || Data->Positions.Num() != SimMesh.Vertices.Num())
	{
		return false;
	}
	const TArray<FMatrix44f>& RefInv = Asset->GetRefBasesInvMatrix();
	const TArray<FTransform>& Bones = Mesh.GetComponentSpaceTransforms();
	const FTransform& ComponentToWorld = Mesh.GetComponentTransform();
	const FPointWeightMap* MaxDistances = SimMesh.FindWeightMap(EWeightMapTargetCommon::MaxDistance);
	const int32 Num = SimMesh.Vertices.Num();
	OutGaps.SetNumZeroed(Num);
	OutMaxDistances.SetNumZeroed(Num);
	for (int32 V = 0; V < Num; ++V)
	{
		// Linear skinning of the simulation mesh with this frame's bones.
		FVector Skinned = FVector::ZeroVector;
		const FClothVertBoneData& Influences = SimMesh.BoneData[V];
		for (int32 I = 0; I < Influences.NumInfluences; ++I)
		{
			const int32 Used = Influences.BoneIndices[I];
			const int32 Bone = Cloth->UsedBoneIndices.IsValidIndex(Used) ? Cloth->UsedBoneIndices[Used] : INDEX_NONE;
			if (Bones.IsValidIndex(Bone) && RefInv.IsValidIndex(Bone))
			{
				Skinned += Bones[Bone].TransformPosition(FVector(RefInv[Bone].TransformPosition(SimMesh.Vertices[V]))) * Influences.BoneWeights[I];
			}
		}
		// The simulation data transform is the reference bone in world space (ChaosClothingSimulation GetSimulationData).
		OutGaps[V] = static_cast<float>(FVector::Dist(Data->Transform.TransformPosition(FVector(Data->Positions[V])), ComponentToWorld.TransformPosition(Skinned)));
		OutMaxDistances[V] = MaxDistances && MaxDistances->Num() > V ? (*MaxDistances)[V] : 0.f;
	}
	return true;
}
