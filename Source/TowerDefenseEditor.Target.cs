using UnrealBuildTool;
public class TowerDefenseEditorTarget : TargetRules
{
    public TowerDefenseEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V6;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
        ExtraModuleNames.Add("TowerDefense");
    }
}
