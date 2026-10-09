// Copyright 1998-2017 Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class SarEnvEditorTarget : TargetRules
{
	public SarEnvEditorTarget(TargetInfo Target) : base(Target)
	{
	    DefaultBuildSettings = BuildSettingsVersion.V7;
        Type = TargetType.Editor;
		ExtraModuleNames.AddRange(new string[] { "SarEnv" });
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        //bUseUnityBuild = false;
        //bUsePCHFiles = false;
    }
}
