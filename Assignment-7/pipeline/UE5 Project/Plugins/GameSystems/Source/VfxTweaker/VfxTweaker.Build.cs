using UnrealBuildTool;

public class VfxTweaker : ModuleRules
{
	public VfxTweaker(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "DeveloperSettings", "Niagara" });
		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"AssetRegistry",
			"Json",
			"InputCore",
			"LevelEditor",
			"NiagaraEditor",
			"Slate",
			"SlateCore",
			"ToolMenus",
			"UnrealEd",
			"AppFramework"
		});
	}
}
