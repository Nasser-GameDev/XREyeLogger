// Copyright 2026 Naser Alhouti and Shadan Altouq. Licensed under the Apache License, Version 2.0.

using UnrealBuildTool;

public class XREyeLogger : ModuleRules
{
    public XREyeLogger(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        // Used in XREyeLogger's public headers (FVector, UActorComponent, UUserWidget),
        // so any plugin that builds on XREyeLogger gets these too.
        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
                "CoreUObject",
                "Engine",
                "UMG"
            }
            );

        // Used only inside XREyeLogger's .cpp files.
        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "Slate",
                "SlateCore",
                "HeadMountedDisplay",
                "AndroidXREyeTracking",
                "AndroidXRTrackingSubsystem",
                "OpenXRHMD"
            }
            );
    }
}