using UnrealBuildTool;

public class StylizedPostFXSettings : ModuleRules
{
	public StylizedPostFXSettings(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });

		// Нужен ради StylizedPostFXRenderData.h
		PrivateDependencyModuleNames.AddRange(new[] { "StylizedPostFX" });
	}
}
