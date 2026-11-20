#pragma once

#include "Modules/ModuleManager.h"

class SDockTab;
class SWindow;
class FSpawnTabArgs;

class FEightBitMetaSoundEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	/** Opens (or focuses) the floating 8-bit synthesizer workbench window. */
	void OpenWorkbenchWindow();

private:
	TSharedRef<SDockTab> SpawnWorkbenchTab(const FSpawnTabArgs& Args);
	void RegisterMenus();

	TSharedPtr<FExtender> MenuExtender;
	TWeakPtr<SWindow> WorkbenchWindow;
};
