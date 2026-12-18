using UnrealBuildTool;

public class UECEditorTarget : TargetRules
{
    public UECEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.AddRange(new[] { "UEC", "UECEditor" });
    }
}
