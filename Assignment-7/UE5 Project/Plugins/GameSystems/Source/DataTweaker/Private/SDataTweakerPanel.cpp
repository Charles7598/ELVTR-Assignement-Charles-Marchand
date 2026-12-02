#include "SDataTweakerPanel.h"
#include "DataTweakerModel.h"
#include "DataTweakerSettings.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "IDetailsView.h"
#include "Modules/ModuleManager.h"
#include "PackageTools.h"
#include "PropertyEditorModule.h"
#include "Styling/AppStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "DataTweaker"

namespace DataTweakerPanel
{
	bool IsPackageDirty(const FAssetData& Asset)
	{
		const UPackage* Package = FindObject<UPackage>(nullptr, *Asset.PackageName.ToString());
		return Package && Package->IsDirty();
	}
}

void SDataTweakerPanel::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(6.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 6.f, 0.f)
			[
				SNew(STextBlock).Text(LOCTEXT("Group", "Group"))
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SAssignNew(GroupCombo, SComboBox<TSharedPtr<FString>>)
				.OptionsSource(&GroupNames)
				.OnGenerateWidget_Lambda([](TSharedPtr<FString> Name) { return SNew(STextBlock).Text(FText::FromString(Name.IsValid() ? *Name : FString())); })
				.OnSelectionChanged_Lambda([this](TSharedPtr<FString> Name, ESelectInfo::Type)
				{
					SelectedGroup = Name;
					RefreshAssets();
				})
				[
					SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(SelectedGroup.IsValid() ? *SelectedGroup : FString(TEXT("-"))); })
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(6.f, 0.f)
			[
				SNew(SButton)
				.Text(LOCTEXT("Refresh", "Refresh"))
				.ToolTipText(LOCTEXT("RefreshTip", "Reads the groups from the settings again and lists new assets."))
				.OnClicked_Lambda([this]() { RefreshGroups(); return FReply::Handled(); })
			]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNullWidget::NullWidget
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(6.f, 0.f)
			[
				SNew(SButton)
				.Text_Lambda([this]() { return FText::Format(LOCTEXT("SaveN", "Save ({0})"), CountUnsaved()); })
				.ToolTipText(LOCTEXT("SaveTip", "Writes the edited assets of this page to disk."))
				.IsEnabled_Lambda([this]() { return CountUnsaved() > 0; })
				.OnClicked_Lambda([this]() { Save(); return FReply::Handled(); })
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton)
				.Text(LOCTEXT("Revert", "Revert"))
				.ToolTipText(LOCTEXT("RevertTip", "Drops the unsaved edits of this page (reloads the assets from disk). Not during Play."))
				.IsEnabled_Lambda([this]() { return CountUnsaved() > 0 && !(GEditor && GEditor->PlayWorld); })
				.OnClicked_Lambda([this]() { Revert(); return FReply::Handled(); })
			]
		]
		+ SVerticalBox::Slot().FillHeight(1.f).Padding(6.f, 0.f)
		[
			SNew(SSplitter)
			+ SSplitter::Slot().Value(0.22f)
			[
				SAssignNew(AssetList, SListView<TSharedPtr<FAssetData>>)
				.ListItemsSource(&Assets)
				.SelectionMode(ESelectionMode::Single)
				.OnGenerateRow(this, &SDataTweakerPanel::MakeAssetRow)
				.OnSelectionChanged_Lambda([this](TSharedPtr<FAssetData> Asset, ESelectInfo::Type) { ShowAsset(Asset); })
			]
			+ SSplitter::Slot().Value(0.78f)
			[
				SNew(SScrollBox)
				+ SScrollBox::Slot()
				[
					SAssignNew(DetailsBox, SVerticalBox)
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(6.f)
		[
			SNew(STextBlock).Text(this, &SDataTweakerPanel::GetStatus).AutoWrapText(true)
		]
	];
	RefreshGroups();
}

bool SDataTweakerPanel::SelectGroupByName(const FString& GroupName)
{
	for (const TSharedPtr<FString>& Name : GroupNames)
	{
		if (Name.IsValid() && Name->Equals(GroupName, ESearchCase::IgnoreCase))
		{
			GroupCombo->SetSelectedItem(Name);
			return true;
		}
	}
	return false;
}

void SDataTweakerPanel::RefreshGroups()
{
	const FString Previous = SelectedGroup.IsValid() ? *SelectedGroup : FString();
	GroupNames.Reset();
	for (const FDataTweakerGroup& Group : GetDefault<UDataTweakerSettings>()->Groups)
	{
		GroupNames.Add(MakeShared<FString>(Group.Name));
	}
	if (GroupCombo.IsValid())
	{
		GroupCombo->RefreshOptions();
	}
	if (GroupNames.Num() == 0)
	{
		SelectedGroup.Reset();
		RefreshAssets();
		return;
	}
	if (!SelectGroupByName(Previous))
	{
		GroupCombo->SetSelectedItem(GroupNames[0]);
	}
	RefreshAssets(); // Also when the same group stays selected (no selection change event).
}

void SDataTweakerPanel::RefreshAssets()
{
	const FSoftObjectPath Previous = SelectedAsset.IsValid() ? SelectedAsset->GetSoftObjectPath() : FSoftObjectPath();
	Assets.Reset();
	for (const FDataTweakerGroup& Group : GetDefault<UDataTweakerSettings>()->Groups)
	{
		if (SelectedGroup.IsValid() && Group.Name == *SelectedGroup)
		{
			for (const FAssetData& Data : FDataTweakerModel::FindGroupAssets(Group))
			{
				Assets.Add(MakeShared<FAssetData>(Data));
			}
			break;
		}
	}
	AssetList->RequestListRefresh();

	TSharedPtr<FAssetData> ToSelect = Assets.Num() > 0 ? Assets[0] : nullptr;
	for (const TSharedPtr<FAssetData>& Asset : Assets)
	{
		if (Asset->GetSoftObjectPath() == Previous)
		{
			ToSelect = Asset;
		}
	}
	if (ToSelect.IsValid())
	{
		AssetList->SetSelection(ToSelect);
	}
	ShowAsset(ToSelect); // SetSelection does not fire when the item was already selected.
}

TSharedRef<ITableRow> SDataTweakerPanel::MakeAssetRow(TSharedPtr<FAssetData> Asset, const TSharedRef<STableViewBase>& Owner)
{
	const FString Prefix = GetPrefix();
	return SNew(STableRow<TSharedPtr<FAssetData>>, Owner)
	.Padding(FMargin(4.f, 2.f))
	[
		SNew(STextBlock)
		.ToolTipText(FText::FromString(Asset->GetObjectPathString()))
		.Text_Lambda([Asset, Prefix]()
		{
			const FString Name = FDataTweakerModel::MakeDisplayName(Asset->AssetName.ToString(), Prefix);
			return FText::FromString(DataTweakerPanel::IsPackageDirty(*Asset) ? Name + TEXT(" *") : Name);
		})
	];
}

void SDataTweakerPanel::ShowAsset(TSharedPtr<FAssetData> Asset)
{
	SelectedAsset = Asset;
	DetailsBox->ClearChildren();
	DetailsViews.Reset();
	ShownObjects.Reset();
	UObject* Object = Asset.IsValid() ? Asset->GetAsset() : nullptr;
	if (!Object)
	{
		return;
	}
	AddDetails(Object, /*bLinked*/ false);
	for (UObject* Linked : FDataTweakerModel::FindLinkedAssets(Object))
	{
		AddDetails(Linked, /*bLinked*/ true);
	}
}

void SDataTweakerPanel::AddDetails(UObject* Object, bool bLinked)
{
	FPropertyEditorModule& PropertyEditor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
	FDetailsViewArgs Args;
	Args.bHideSelectionTip = true;
	Args.bAllowSearch = true;
	Args.bShowOptions = false;
	Args.bShowPropertyMatrixButton = false;
	Args.NameAreaSettings = FDetailsViewArgs::HideNameArea;
	TSharedRef<IDetailsView> View = PropertyEditor.CreateDetailView(Args);
	View->SetObject(Object);
	DetailsViews.Add(View);
	ShownObjects.Add(Object);

	const FText Title = bLinked
		? FText::Format(LOCTEXT("LinkedTitle", "{0}  (linked: {1})"), FText::FromString(Object->GetName()), FText::FromString(Object->GetClass()->GetName()))
		: FText::FromString(Object->GetName());
	DetailsBox->AddSlot().AutoHeight().Padding(0.f, bLinked ? 12.f : 0.f, 0.f, 4.f)
	[
		SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush(TEXT("ToolPanel.GroupBorder")))
		.Padding(6.f)
		[
			SNew(STextBlock).Text(Title).Font(FAppStyle::GetFontStyle(TEXT("HeadingExtraSmall")))
		]
	];
	DetailsBox->AddSlot().AutoHeight()
	[
		View
	];
}

TArray<UPackage*> SDataTweakerPanel::GetShownPackages() const
{
	TArray<UPackage*> Packages;
	for (const TWeakObjectPtr<UObject>& Object : ShownObjects)
	{
		if (Object.IsValid())
		{
			Packages.AddUnique(Object->GetPackage());
		}
	}
	return Packages;
}

int32 SDataTweakerPanel::CountUnsaved() const
{
	int32 Count = 0;
	for (const UPackage* Package : GetShownPackages())
	{
		Count += Package && Package->IsDirty() ? 1 : 0;
	}
	return Count;
}

void SDataTweakerPanel::Save()
{
	TArray<UPackage*> Dirty = GetShownPackages().FilterByPredicate([](const UPackage* Package) { return Package && Package->IsDirty(); });
	if (Dirty.Num() > 0)
	{
		UEditorLoadingAndSavingUtils::SavePackages(Dirty, /*bOnlyDirty*/ true);
	}
}

void SDataTweakerPanel::Revert()
{
	if (GEditor && GEditor->PlayWorld)
	{
		return; // Reloading assets used by the running game is not safe.
	}
	TArray<UPackage*> Dirty = GetShownPackages().FilterByPredicate([](const UPackage* Package) { return Package && Package->IsDirty(); });
	if (Dirty.Num() == 0)
	{
		return;
	}
	// The views point at the objects being replaced: drop them first, rebuild after.
	DetailsBox->ClearChildren();
	DetailsViews.Reset();
	ShownObjects.Reset();
	UPackageTools::ReloadPackages(Dirty);
	ShowAsset(SelectedAsset);
}

FText SDataTweakerPanel::GetStatus() const
{
	const bool bPlaying = GEditor && GEditor->PlayWorld;
	const int32 Unsaved = CountUnsaved();
	FText Play = bPlaying
		? LOCTEXT("Playing", "Play is running: edits apply at once (values read when the game starts, like a maximum, apply on the next Play).")
		: LOCTEXT("NotPlaying", "Edits apply at once, also during Play. Save to keep them.");
	return Unsaved > 0
		? FText::Format(LOCTEXT("StatusUnsaved", "{0}  Unsaved assets on this page: {1}."), Play, Unsaved)
		: Play;
}

FString SDataTweakerPanel::GetPrefix() const
{
	for (const FDataTweakerGroup& Group : GetDefault<UDataTweakerSettings>()->Groups)
	{
		if (SelectedGroup.IsValid() && Group.Name == *SelectedGroup)
		{
			return Group.NamePrefix;
		}
	}
	return FString();
}

#undef LOCTEXT_NAMESPACE
