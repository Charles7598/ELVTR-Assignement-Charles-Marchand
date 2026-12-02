#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"
#include "AssetRegistry/AssetData.h"

class IDetailsView;
class SVerticalBox;
template <typename OptionType> class SComboBox;

/**
 * Data Tweaker panel: pick a group (Spells, Combat...), pick an asset, and edit every value of it and of the data
 * assets it points to (a spell and its effect) side by side. Edits apply to the loaded asset at once, also during
 * Play; Save writes the edited assets, Revert reloads them from disk.
 */
class SDataTweakerPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SDataTweakerPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Shows the group with this name (case-insensitive). Returns false if there is none. */
	bool SelectGroupByName(const FString& GroupName);

private:
	void RefreshGroups();
	void RefreshAssets();
	void ShowAsset(TSharedPtr<FAssetData> Asset);
	TSharedRef<ITableRow> MakeAssetRow(TSharedPtr<FAssetData> Asset, const TSharedRef<STableViewBase>& Owner);
	void AddDetails(UObject* Object, bool bLinked);

	TArray<UPackage*> GetShownPackages() const;
	int32 CountUnsaved() const;
	void Save();
	void Revert();
	FText GetStatus() const;
	FString GetPrefix() const;

	TArray<TSharedPtr<FString>> GroupNames;
	TSharedPtr<FString> SelectedGroup;
	TSharedPtr<SComboBox<TSharedPtr<FString>>> GroupCombo;

	TArray<TSharedPtr<FAssetData>> Assets;
	TSharedPtr<FAssetData> SelectedAsset;
	TSharedPtr<SListView<TSharedPtr<FAssetData>>> AssetList;

	TSharedPtr<SVerticalBox> DetailsBox;
	TArray<TSharedPtr<IDetailsView>> DetailsViews;
	TArray<TWeakObjectPtr<UObject>> ShownObjects;
};
