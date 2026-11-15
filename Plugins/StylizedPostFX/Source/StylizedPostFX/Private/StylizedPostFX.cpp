#include "StylizedPostFX.h"
#include "StylizedViewExtension.h"

#include "Interfaces/IPluginManager.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Paths.h"
#include "SceneViewExtension.h"
#include "ShaderCore.h"

void FStylizedPostFXModule::StartupModule()
{
	const FString ShaderDir = FPaths::Combine(IPluginManager::Get().FindPlugin(TEXT("StylizedPostFX"))->GetBaseDir(), TEXT("Shaders"));
	AddShaderSourceDirectoryMapping(TEXT("/StylizedPostFX"), ShaderDir);

	PostEngineInitHandle = FCoreDelegates::OnPostEngineInit.AddRaw(this, &FStylizedPostFXModule::OnPostEngineInit);
}

void FStylizedPostFXModule::OnPostEngineInit()
{
	ViewExtension = FSceneViewExtensions::NewExtension<FStylizedViewExtension>();
}

void FStylizedPostFXModule::ShutdownModule()
{
	FCoreDelegates::OnPostEngineInit.Remove(PostEngineInitHandle);
	ViewExtension.Reset();
}

IMPLEMENT_MODULE(FStylizedPostFXModule, StylizedPostFX)