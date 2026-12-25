// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class DEFECT : ModuleRules
{
	public DEFECT(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { "NavigationSystem" });
        if (Target.bBuildEditor) PrivateDependencyModuleNames.AddRange(new string[] { "UnrealEd", "AssetRegistry" });

		PublicIncludePaths.AddRange(new string[] {
			"DEFECT",
			"DEFECT/Variant_Horror",
			"DEFECT/Variant_Horror/UI",
			"DEFECT/Variant_Shooter",
			"DEFECT/Variant_Shooter/AI",
			"DEFECT/Variant_Shooter/UI",
			"DEFECT/Variant_Shooter/Weapons"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
