using UnrealBuildTool;
public class SPSExplorer : ModuleRules
{
    public SPSExplorer(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","InputCore","HeadMountedDisplay","XRBase"});
    }
}
