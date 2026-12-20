using UnrealBuildTool;

public class LakeEditor : ModuleRules
{
    public LakeEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
        PrivateDependencyModuleNames.AddRange(new[] { "UnrealEd", "RawMesh", "AssetRegistry", "PhysicsCore" });
    }
}
