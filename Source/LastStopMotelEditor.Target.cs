using UnrealBuildTool;
public class LastStopMotelEditorTarget : TargetRules
{
    public LastStopMotelEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("LastStopMotel");
    }
}
