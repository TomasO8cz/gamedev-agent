using UnrealBuildTool;

// Single runtime game module. Folder-level layering rules (which folder may include which)
// are documented in Documentation/PROJECT_ARCHITECTURE.md and checked by Tools/check_source.py.
public class BlackFrequency : ModuleRules
{
	public BlackFrequency(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"DeveloperSettings" // UBFRadioSettings (Project Settings page)
		});

		// Added by later milestones, not before they are needed:
		//   "AIModule", "NavigationSystem", "GameplayTasks"  -> EnemyAI (Prompt 3)
		//   "UMG", "Slate", "SlateCore", "CommonUI"          -> final UI (Prompt 5)
	}
}
