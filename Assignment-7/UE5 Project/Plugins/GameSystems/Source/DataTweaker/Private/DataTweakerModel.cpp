#include "DataTweakerModel.h"
#include "DataTweakerSettings.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Engine/DataAsset.h"
#include "UObject/UnrealType.h"

bool FDataTweakerModel::MatchesGroup(const FDataTweakerGroup& Group, const FString& PackagePath, const FString& AssetName)
{
	FString Folder = Group.Folder.Path;
	Folder.RemoveFromEnd(TEXT("/"));
	if (Folder.IsEmpty())
	{
		return false; // Without a folder, a group lists only its explicit assets.
	}
	const bool bInFolder = PackagePath.Equals(Folder, ESearchCase::IgnoreCase) || PackagePath.StartsWith(Folder + TEXT("/"), ESearchCase::IgnoreCase);
	return bInFolder && (Group.NamePrefix.IsEmpty() || AssetName.StartsWith(Group.NamePrefix, ESearchCase::IgnoreCase));
}

TArray<FAssetData> FDataTweakerModel::FindGroupAssets(const FDataTweakerGroup& Group)
{
	TArray<FAssetData> Result;
	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();

	for (const FSoftObjectPath& Path : Group.Assets)
	{
		const FAssetData Data = Registry.GetAssetByObjectPath(Path);
		if (Data.IsValid() && !Data.IsRedirector())
		{
			Result.AddUnique(Data);
		}
	}

	FString Folder = Group.Folder.Path;
	Folder.RemoveFromEnd(TEXT("/"));
	if (!Folder.IsEmpty())
	{
		TArray<FAssetData> InFolder;
		Registry.GetAssetsByPath(FName(*Folder), InFolder, /*bRecursive*/ true);
		InFolder.RemoveAll([&Group](const FAssetData& Data)
		{
			return Data.IsRedirector() || !MatchesGroup(Group, Data.PackagePath.ToString(), Data.AssetName.ToString());
		});
		InFolder.Sort([](const FAssetData& A, const FAssetData& B) { return A.AssetName.LexicalLess(B.AssetName); });
		for (const FAssetData& Data : InFolder)
		{
			Result.AddUnique(Data);
		}
	}
	return Result;
}

TArray<UObject*> FDataTweakerModel::FindLinkedAssets(const UObject* Asset)
{
	TArray<UObject*> Linked;
	if (!Asset)
	{
		return Linked;
	}
	for (TFieldIterator<FObjectProperty> It(Asset->GetClass()); It; ++It)
	{
		UObject* Target = It->GetObjectPropertyValue_InContainer(Asset);
		if (Target && Target != Asset && Target->IsA<UDataAsset>() && Target->IsAsset())
		{
			Linked.AddUnique(Target);
		}
	}
	return Linked;
}

FString FDataTweakerModel::MakeDisplayName(const FString& AssetName, const FString& NamePrefix)
{
	FString Name = AssetName;
	if (!NamePrefix.IsEmpty() && Name.StartsWith(NamePrefix, ESearchCase::IgnoreCase) && Name.Len() > NamePrefix.Len())
	{
		return Name.RightChop(NamePrefix.Len());
	}
	Name.RemoveFromStart(TEXT("DA_"), ESearchCase::IgnoreCase);
	return Name;
}
