using UnrealBuildTool;

public class DropZoneUE5 : ModuleRules
{
	public DropZoneUE5(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"PhysicsCore",
			"GameplayTags",
			"UMG",
			"Slate",
			"SlateCore",
			"ALS",
			"ALSCamera",
			"ALSExtras",
			"ProceduralMeshComponent"
		});
	}
}
