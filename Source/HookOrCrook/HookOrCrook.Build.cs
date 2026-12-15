using UnrealBuildTool;
public class HookOrCrook : ModuleRules
{
    public HookOrCrook(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "Slate", "SlateCore", "UMG", "Niagara", "MeshDescription", "StaticMeshDescription" });
    }
}

