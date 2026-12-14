// Copyright 1998-2018 Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class StalkerMPEditorTarget : TargetRules
{
	public StalkerMPEditorTarget(TargetInfo Target) : base(Target)
    {
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;

        Type = TargetType.Editor;
		ExtraModuleNames.Add("StalkerMP");
    }
}
