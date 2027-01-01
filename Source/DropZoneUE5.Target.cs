using UnrealBuildTool;

public class DropZoneUE5Target : TargetRules
{
	public DropZoneUE5Target(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("DropZoneUE5");
	}
}
