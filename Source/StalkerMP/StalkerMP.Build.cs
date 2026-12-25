// Copyright 1998-2018 Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class StalkerMP : ModuleRules
{
	public StalkerMP(ReadOnlyTargetRules Target) : base(Target)
	{
		bForceIncludeTestsFolder = true;
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "NetCore", "PhysicsCore", "CascadeRuntime", "Niagara", "UMG", "CommonUI", "InputCore", "EnhancedInput", "OnlineSubsystem", "OnlineSubsystemUtils" });

		PublicDependencyModuleNames.AddRange(new string[] { "GameplayAbilities", "GameplayTags", "GameplayTasks", "AIModule", "NavigationSystem", "StateTreeModule", "GameplayStateTreeModule" });

		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "AnimGraphRuntime" });
		
		DynamicallyLoadedModuleNames.AddRange(new string[] { "OnlineSubsystemSteam", "OnlineSubsystemNull" });

		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new string[] { "CQTest", "UnrealEd", "IrisCore" });
		}
    }
}
