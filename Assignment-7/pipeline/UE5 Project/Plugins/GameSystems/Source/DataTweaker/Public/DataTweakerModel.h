#pragma once

#include "CoreMinimal.h"
#include "AssetRegistry/AssetData.h"

struct FDataTweakerGroup;

/** The Data Tweaker's logic, without UI: which assets a group lists and which linked assets are shown with one. */
struct DATATWEAKER_API FDataTweakerModel
{
	/** True when an asset (package path like "/Game/Data", asset name) belongs to the group's folder and prefix. */
	static bool MatchesGroup(const FDataTweakerGroup& Group, const FString& PackagePath, const FString& AssetName);

	/** The group's explicit assets (in order), then its folder's matching assets (sorted by name), without duplicates. */
	static TArray<FAssetData> FindGroupAssets(const FDataTweakerGroup& Group);

	/** The data assets this asset points to directly (hard object references, e.g. a spell's effect), so they are
	 *  edited together. Never the asset itself, each one once. */
	static TArray<UObject*> FindLinkedAssets(const UObject* Asset);

	/** Short name for the list: the group's prefix (or "DA_") removed, e.g. "DA_Spell_RawNova" -> "RawNova". */
	static FString MakeDisplayName(const FString& AssetName, const FString& NamePrefix);
};
