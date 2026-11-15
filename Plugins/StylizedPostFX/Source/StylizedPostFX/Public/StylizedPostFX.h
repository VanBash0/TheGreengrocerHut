#pragma once

#include "Modules/ModuleManager.h"

class FStylizedViewExtension;

class FStylizedPostFXModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	void OnPostEngineInit();

	TSharedPtr<FStylizedViewExtension, ESPMode::ThreadSafe> ViewExtension;
	FDelegateHandle PostEngineInitHandle;
};