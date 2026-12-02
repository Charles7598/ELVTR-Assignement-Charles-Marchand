using UnrealBuildTool;

public class EffectWarmUp : ModuleRules
{
	public EffectWarmUp(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Niagara", "RHI" });
	}
}
