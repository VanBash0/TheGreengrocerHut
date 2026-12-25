using System.IO;
using UnrealBuildTool;

public class StylizedPostFX : ModuleRules
{
	public StylizedPostFX(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        string RendererDir = GetModuleDirectory("Renderer");
        PrivateIncludePaths.Add(Path.Combine(RendererDir, "Private"));
        PrivateIncludePaths.Add(Path.Combine(RendererDir, "Internal"));


        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });

        PrivateDependencyModuleNames.AddRange(new[] { "RenderCore", "Renderer", "RHI", "Projects" });
	}
}
