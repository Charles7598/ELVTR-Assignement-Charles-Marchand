// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class DarkTouch : ModuleRules
{
	public DarkTouch(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"NavigationSystem",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate",
			"GameplayTags",
			"Casting",
			"Niagara",
			"Aiming",
			"CameraRig",
			"Health",
			"Engagement",
			"Army",
			"StatGrades",
			"Variants",
			"EffectWarmUp",
			"AssetRegistry",
			"Resources",
			"SlateCore",
			"UIKit",
			"CastingUI",
			"ClassicMovement",
			"CharacterAnimation",
			"IKRig",
			"ClothingSystemRuntimeInterface",
			"ClothingSystemRuntimeCommon"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });
		if (Target.bBuildEditor)
		{
			// Editor-only tests of the VFX Tweaker on the game's effects.
			PrivateDependencyModuleNames.Add("VfxTweaker");
			PrivateDependencyModuleNames.Add("DataTweaker");
		}

		PublicIncludePaths.AddRange(new string[] {
			"DarkTouch",
			"DarkTouch/Gameplay",
			"DarkTouch/UI",
			"DarkTouch/Variant_Platforming",
			"DarkTouch/Variant_Platforming/Animation",
			"DarkTouch/Variant_Combat",
			"DarkTouch/Variant_Combat/AI",
			"DarkTouch/Variant_Combat/Animation",
			"DarkTouch/Variant_Combat/Gameplay",
			"DarkTouch/Variant_Combat/Interfaces",
			"DarkTouch/Variant_Combat/UI",
			"DarkTouch/Variant_SideScrolling",
			"DarkTouch/Variant_SideScrolling/AI",
			"DarkTouch/Variant_SideScrolling/Gameplay",
			"DarkTouch/Variant_SideScrolling/Interfaces",
			"DarkTouch/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
