using UnrealBuildTool;
using System.Collections.Generic;
public class WorldFamilyFightersTarget : TargetRules
{
	public WorldFamilyFightersTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("WorldFamilyFighters");
	}
}
