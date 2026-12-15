using UnrealBuildTool;
public class TowerDefenseTarget : TargetRules
{
    public TowerDefenseTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V6;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
        ExtraModuleNames.Add("TowerDefense");
    }
}
