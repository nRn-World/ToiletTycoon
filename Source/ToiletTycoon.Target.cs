using UnrealBuildTool;
public class ToiletTycoonTarget : TargetRules
{
	public ToiletTycoonTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("ToiletTycoon");
	}
}
