#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "VfxTweakerSettings.generated.h"

class UAnimSequence;
class USkeletalMesh;
class UWorld;

/** Project settings of the VFX Tweaker (Editor Preferences / Project Settings > Plugins > VFX Tweaker). */
UCLASS(Config = Editor, DefaultConfig, meta = (DisplayName = "VFX Tweaker"))
class VFXTWEAKER_API UVfxTweakerSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Folders scanned for Niagara systems (subfolders included). Every system found is listed in the tool. */
	UPROPERTY(Config, EditAnywhere, Category = "Effects", meta = (ContentDir))
	TArray<FDirectoryPath> EffectFolders;

	/** The scene opened to preview an effect (dark background, floor, light). Empty = preview in the current level. */
	UPROPERTY(Config, EditAnywhere, Category = "Preview", meta = (AllowedClasses = "/Script/Engine.World"))
	FSoftObjectPath LabMap;

	/** Character the effect is attached to (effects that sample a skeletal mesh need one). Empty = the effect plays alone. */
	UPROPERTY(Config, EditAnywhere, Category = "Preview")
	TSoftObjectPtr<USkeletalMesh> PreviewMesh;

	/** Optional looping animation on PreviewMesh (must be on its skeleton). Empty = reference pose. */
	UPROPERTY(Config, EditAnywhere, Category = "Preview")
	TSoftObjectPtr<UAnimSequence> PreviewAnimation;

	/** Where the preview stands in the lab. */
	UPROPERTY(Config, EditAnywhere, Category = "Preview")
	FVector PreviewLocation = FVector::ZeroVector;

	/** Camera placement relative to PreviewLocation when an effect is opened. */
	UPROPERTY(Config, EditAnywhere, Category = "Preview")
	FVector CameraOffset = FVector(-260.f, 160.f, 170.f);

	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }
};
