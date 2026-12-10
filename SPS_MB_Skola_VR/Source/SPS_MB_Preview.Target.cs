using UnrealBuildTool;
public class SPS_MB_PreviewTarget : TargetRules
{
    public SPS_MB_PreviewTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("SPSExplorer");
    }
}
