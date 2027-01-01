using UnrealBuildTool;

public class DropZoneUE5EditorTarget : TargetRules
{
	public DropZoneUE5EditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("DropZoneUE5");
	}
}
