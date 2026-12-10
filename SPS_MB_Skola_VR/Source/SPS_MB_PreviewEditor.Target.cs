using UnrealBuildTool;
public class SPS_MB_PreviewEditorTarget : TargetRules
{
    public SPS_MB_PreviewEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("SPSExplorer");
    }
}
