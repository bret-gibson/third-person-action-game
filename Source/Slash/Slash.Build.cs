using UnrealBuildTool;

public class Slash : ModuleRules
{
	public Slash(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "GeometryCollectionEngine", "Niagara", "UMG",
			"AIModule", "NavigationSystem", "MotionWarping", "GameplayTags", "GameplayStateTreeModule"
		});

		PrivateDependencyModuleNames.AddRange(new[] { "Slate", "SlateCore" });
	}
}