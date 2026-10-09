// Copyright 1998-2017 Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class SarEnv : ModuleRules
{
    public SarEnv(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bEnableExceptions = true; // win64
        if (Target.Platform == UnrealTargetPlatform.Linux)
            bEnableExceptions = false;
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "Landscape" });
        // Editor-only pieces used by SarLandscapeLibrary (guarded by WITH_EDITOR in code)
        if (Target.bBuildEditor)
        {
            PrivateDependencyModuleNames.AddRange(new string[] { "ImageWrapper" });
        }
    }
}
