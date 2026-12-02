#include "ClothToolsLibrary.h"

#include "ClothingAsset.h"
#include "ClothingAssetFactoryInterface.h"
#include "ClothingSystemEditorInterfaceModule.h"
#include "Engine/SkeletalMesh.h"
#include "Modules/ModuleManager.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PointWeightMap.h"
#include "Rendering/SkeletalMeshLODModel.h"
#include "Rendering/SkeletalMeshModel.h"
#include "UObject/Package.h"
#include "SkeletalMeshClothingSystemUtilities.h"

DEFINE_LOG_CATEGORY_STATIC(LogClothTools, Log, All);

namespace ClothToolsPrivate
{
	/** Positions are matched on a 0.01 cm grid (the physical mesh is built from the same section vertices). */
	FIntVector Quantize(const FVector3f& P)
	{
		return FIntVector(FMath::RoundToInt(P.X * 100.f), FMath::RoundToInt(P.Y * 100.f), FMath::RoundToInt(P.Z * 100.f));
	}
}

float UClothToolsLibrary::MaxDistanceFromChannel(uint8 Channel, float MaxDistanceAtFull)
{
	return (static_cast<float>(Channel) / 255.f) * FMath::Max(0.f, MaxDistanceAtFull);
}

bool UClothToolsLibrary::CreateClothFromSection(USkeletalMesh* Mesh, int32 LodIndex, int32 SectionIndex, const FString& ClothName,
	UPhysicsAsset* CollisionAsset, float MaxDistanceAtFullRed, FString& OutError)
{
	using namespace ClothToolsPrivate;

	if (!Mesh || !Mesh->GetImportedModel())
	{
		OutError = TEXT("No skeletal mesh.");
		return false;
	}
	FSkeletalMeshModel* Model = Mesh->GetImportedModel();
	if (!Model->LODModels.IsValidIndex(LodIndex) || !Model->LODModels[LodIndex].Sections.IsValidIndex(SectionIndex))
	{
		OutError = FString::Printf(TEXT("Invalid LOD %d / section %d."), LodIndex, SectionIndex);
		return false;
	}
	if (Model->LODModels[LodIndex].Sections[SectionIndex].HasClothingData())
	{
		// A mesh re-import keeps the old cloth bound to the section (with the old mask): replace it.
		UClothingAssetBase* Old = Mesh->GetSectionClothingAsset(LodIndex, SectionIndex);
		if (!Old)
		{
			OutError = FString::Printf(TEXT("Section %d has clothing data but no clothing asset."), SectionIndex);
			UE_LOG(LogClothTools, Error, TEXT("%s"), *OutError);
			return false;
		}
		Mesh->Modify();
		Old->UnbindFromSkeletalMesh(Mesh, LodIndex, SectionIndex);
		Mesh->GetMeshClothingAssets().Remove(Old);
		Old->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional);
		UE_LOG(LogClothTools, Log, TEXT("Replaced the cloth already bound to %s section %d."), *Mesh->GetName(), SectionIndex);
	}

	// Vertex colour of every section vertex, by position (the red channel holds the max distance mask).
	TMap<FIntVector, uint8> RedByPosition;
	for (const FSoftSkinVertex& V : Model->LODModels[LodIndex].Sections[SectionIndex].SoftVertices)
	{
		uint8& Red = RedByPosition.FindOrAdd(Quantize(V.Position));
		Red = FMath::Max(Red, V.Color.R);
	}

	FClothingSystemEditorInterfaceModule& ClothingEditor =
		FModuleManager::LoadModuleChecked<FClothingSystemEditorInterfaceModule>(TEXT("ClothingSystemEditorInterface"));
	UClothingAssetFactoryBase* Factory = ClothingEditor.GetClothingAssetFactory();
	if (!Factory)
	{
		OutError = TEXT("No clothing asset factory.");
		return false;
	}

	FSkeletalMeshClothBuildParams Params;
	Params.AssetName = ClothName;
	Params.LodIndex = LodIndex;
	Params.SourceSection = SectionIndex;
	Params.bRemoveFromMesh = false;
	Params.PhysicsAsset = CollisionAsset;

	Mesh->Modify();
	UClothingAssetCommon* Cloth = Cast<UClothingAssetCommon>(Factory->CreateFromSkeletalMesh(Mesh, Params));
	if (!Cloth || !Cloth->LodData.IsValidIndex(0))
	{
		OutError = TEXT("The clothing factory could not build cloth from this section.");
		UE_LOG(LogClothTools, Error, TEXT("%s"), *OutError);
		return false;
	}
	Mesh->AddClothingAsset(Cloth);

	FClothLODDataCommon& ClothLod = Cloth->LodData[0];
	const TArray<FVector3f>& Points = ClothLod.PhysicalMeshData.Vertices;
	FPointWeightMap Mask;
	Mask.Initialize(Points.Num());
	Mask.Name = TEXT("MaxDistanceFromVertexColor");
	Mask.CurrentTarget = static_cast<uint8>(EWeightMapTargetCommon::MaxDistance);
	Mask.bEnabled = true;
	int32 Unmatched = 0;
	for (int32 i = 0; i < Points.Num(); ++i)
	{
		if (const uint8* Red = RedByPosition.Find(Quantize(Points[i])))
		{
			Mask.Values[i] = MaxDistanceFromChannel(*Red, MaxDistanceAtFullRed);
		}
		else
		{
			++Unmatched;   // stays 0 = pinned: an unmatched point can never fly off
		}
	}
	const float LargestDistance = Mask.Values.Num() > 0 ? FMath::Max(Mask.Values) : 0.f;
	ClothLod.PointWeightMaps.Add(MoveTemp(Mask));
	Cloth->ApplyParameterMasks();

	FString BindError;
	if (!FSkeletalMeshClothingSystemUtilities::AssignClothingToSection(Mesh, Cloth, LodIndex, SectionIndex, 0, &BindError))
	{
		OutError = FString::Printf(TEXT("Cloth created but not bound to the section: %s"), *BindError);
		UE_LOG(LogClothTools, Error, TEXT("%s"), *OutError);
		return false;
	}

	Mesh->PostEditChange();
	Mesh->MarkPackageDirty();
	UE_LOG(LogClothTools, Log, TEXT("Cloth '%s' on %s section %d: %d points, %d unmatched (pinned), largest max distance %.1f cm."),
		*ClothName, *Mesh->GetName(), SectionIndex, Points.Num(), Unmatched, LargestDistance);
	return true;
}
