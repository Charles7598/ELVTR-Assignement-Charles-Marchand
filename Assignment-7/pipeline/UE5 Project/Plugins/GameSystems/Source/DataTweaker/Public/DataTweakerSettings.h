#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "DataTweakerSettings.generated.h"

/** One tab of the Data Tweaker: the data assets of a folder whose name starts with a prefix, plus explicit assets. */
USTRUCT()
struct DATATWEAKER_API FDataTweakerGroup
{
	GENERATED_BODY()

	/** Name shown in the group list, e.g. "Spells". */
	UPROPERTY(Config, EditAnywhere, Category = "Group")
	FString Name;

	/** Folder scanned (subfolders included). Empty = no folder scan, only the explicit Assets. */
	UPROPERTY(Config, EditAnywhere, Category = "Group", meta = (ContentDir))
	FDirectoryPath Folder;

	/** Only assets whose name starts with this are listed (e.g. "DA_Spell_"). Empty = every asset of the folder. */
	UPROPERTY(Config, EditAnywhere, Category = "Group")
	FString NamePrefix;

	/** Assets always listed, in this order, before the folder's (e.g. a config that has no common prefix). */
	UPROPERTY(Config, EditAnywhere, Category = "Group", meta = (AllowedClasses = "/Script/Engine.DataAsset"))
	TArray<FSoftObjectPath> Assets;
};

/** Project settings of the Data Tweaker (Project Settings > Plugins > Data Tweaker, saved in DefaultEditor.ini). */
UCLASS(Config = Editor, DefaultConfig, meta = (DisplayName = "Data Tweaker"))
class DATATWEAKER_API UDataTweakerSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** The groups listed in the tool. A new data asset matching a group appears after Refresh: no code to change. */
	UPROPERTY(Config, EditAnywhere, Category = "Groups")
	TArray<FDataTweakerGroup> Groups;

	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }
};
