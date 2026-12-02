using UnrealBuildTool;

public class CharacterAnimation : ModuleRules
{
	public CharacterAnimation(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "IKRig" });
		// Optional reader of the classic turn-around state (same plugin). Works with any CharacterMovementComponent.
		PrivateDependencyModuleNames.AddRange(new string[] { "ClassicMovement" });
	}
}
