// Copyright 2026 Nicolas Pauchet. All rights reserved.

using UnrealBuildTool;

public class SharedMenuWidgets : ModuleRules
{
	public SharedMenuWidgets(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		
		PublicIncludePaths.AddRange(
			new string[] {
				// ... add public include paths required here ...
			}
			);
				
		
		PrivateIncludePaths.AddRange(
			new string[] {
				// ... add other private include paths required here ...
			}
			);
			
		
		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"DeveloperSettings",
				"Engine",
				"InputCore",
				"SlateCore",
				"UMG"
			}
			);


		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"ImageCore",
				"Slate"
			}
			);
		
		
		DynamicallyLoadedModuleNames.AddRange(
			new string[]
			{
				// ... add any modules that your module loads dynamically here ...
			}
			);
	}
}
