using UnrealBuildTool;

public class CastingUI : ModuleRules
{
	public CastingUI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "UMG", "Slate", "SlateCore", "GameplayTags", "EnhancedInput", "Casting", "UIKit" });
	}
}
