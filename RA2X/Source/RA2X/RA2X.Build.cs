// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class RA2X : ModuleRules
{
	public RA2X(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"NavigationSystem",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"Niagara",
			"UMG",
			"Slate",
			"SlateCore",
			"Json"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"RA2X",
			"RA2X/UI",
			"RA2X/Combat",
			"RA2X/Variant_Strategy",
			"RA2X/Variant_Strategy/UI",
			"RA2X/Variant_TwinStick",
			"RA2X/Variant_TwinStick/AI",
			"RA2X/Variant_TwinStick/Gameplay",
			"RA2X/Variant_TwinStick/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
