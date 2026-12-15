using UnrealBuildTool;
using System.Collections.Generic;
public class HookOrCrookTarget : TargetRules
{
    public HookOrCrookTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("HookOrCrook");
    }
}

