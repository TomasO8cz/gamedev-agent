using UnrealBuildTool;

public class BlackFrequencyEditorTarget : TargetRules
{
	public BlackFrequencyEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("BlackFrequency");
	}
}
