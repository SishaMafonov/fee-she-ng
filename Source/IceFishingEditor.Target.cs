using UnrealBuildTool;

public class IceFishingEditorTarget : TargetRules
{
    public IceFishingEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V2;
        ExtraModuleNames.Add("IceFishing");
        ExtraModuleNames.Add("LakeEditor");
    }
}
