using UnrealBuildTool;
public class ToiletTycoonEditorTarget : TargetRules
{
	public ToiletTycoonEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("ToiletTycoon");
	}
}
