// Copyright 1998-2018 Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class StalkerMPTarget : TargetRules
{
	public StalkerMPTarget(TargetInfo Target) : base(Target)
    {
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;

        Type = TargetType.Game;
		ExtraModuleNames.Add("StalkerMP");

        if (Configuration == UnrealTargetConfiguration.Shipping)
        {
            DisablePlugins.AddRange(new[] { "ModelContextProtocol", "AllToolsets", "AIAssistant" });
        }
    }
}
