using UnrealBuildTool;

public class BlackFrequencyTarget : TargetRules
{
	public BlackFrequencyTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("BlackFrequency");
	}
}
