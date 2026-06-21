using UnrealBuildTool;

public class CodexEnemyAIHelper : ModuleRules
{
	public CodexEnemyAIHelper(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"AIModule",
			"AIGraph",
			"AssetRegistry",
			"AssetTools",
			"BehaviorTreeEditor",
			"BlueprintGraph",
			"BlueprintEditorLibrary",
			"Kismet",
			"KismetCompiler",
			"NavigationSystem",
			"UnrealEd"
		});
	}
}
