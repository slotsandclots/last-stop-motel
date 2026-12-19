using UnrealBuildTool;
public class LastStopMotelTarget : TargetRules
{
    public LastStopMotelTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("LastStopMotel");
    }
}
