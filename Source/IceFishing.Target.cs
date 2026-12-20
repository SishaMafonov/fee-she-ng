using UnrealBuildTool;

public class IceFishingTarget : TargetRules
{
    public IceFishingTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V2;
        ExtraModuleNames.Add("IceFishing");
    }
}
