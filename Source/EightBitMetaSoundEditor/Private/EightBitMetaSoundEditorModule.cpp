#include "EightBitMetaSoundEditorModule.h"

#include "SEightBitSynthWorkbench.h"

#include "Framework/Docking/TabManager.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "LevelEditor.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/SWindow.h"

#define LOCTEXT_NAMESPACE "EightBitMetaSoundEditor"

static const FName WorkbenchTabName(TEXT("EightBitSynthWorkbench"));

void FEightBitMetaSoundEditorModule::StartupModule()
{
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(
		WorkbenchTabName,
		FOnSpawnTab::CreateRaw(this, &FEightBitMetaSoundEditorModule::SpawnWorkbenchTab))
		.SetDisplayName(LOCTEXT("WorkbenchTabTitle", "8-Bit Synthesizer"))
		.SetTooltipText(LOCTEXT("WorkbenchTabTooltip", "Procedural 8-bit sound effect generator (MetaSound)"))
		.SetMenuType(ETabSpawnerMenuType::Hidden);

	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FEightBitMetaSoundEditorModule::RegisterMenus));

	IConsoleManager::Get().RegisterConsoleCommand(
		TEXT("EightBitMetaSound.Workbench"),
		TEXT("Open the 8-Bit Synthesizer workbench window."),
		FConsoleCommandDelegate::CreateRaw(this, &FEightBitMetaSoundEditorModule::OpenWorkbenchWindow));
}

void FEightBitMetaSoundEditorModule::OpenWorkbenchWindow()
{
	if (WorkbenchWindow.IsValid())
	{
		WorkbenchWindow.Pin()->BringToFront(true);
		return;
	}

	TSharedRef<SWindow> Window = SNew(SWindow)
		.Title(LOCTEXT("WorkbenchWindowTitle", "8-Bit Synthesizer"))
		.ClientSize(FVector2D(1760.0f, 980.0f))
		.SizingRule(ESizingRule::UserSized)
		.SupportsMaximize(true)
		.SupportsMinimize(true);

	Window->SetContent(SNew(SEightBitSynthWorkbench).ParentTab(nullptr));
	FSlateApplication::Get().AddWindow(Window);

	WorkbenchWindow = Window;
	UE_LOG(LogTemp, Warning, TEXT("[EightBitMetaSound] Workbench window opened."));
}

void FEightBitMetaSoundEditorModule::ShutdownModule()
{
	FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(WorkbenchTabName);
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);
}

TSharedRef<SDockTab> FEightBitMetaSoundEditorModule::SpawnWorkbenchTab(const FSpawnTabArgs& Args)
{
	UE_LOG(LogTemp, Warning, TEXT("[EightBitMetaSound] Spawning workbench tab."));

	TSharedRef<SDockTab> Tab = SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		.Label(LOCTEXT("WorkbenchTabLabel", "8-Bit Synthesizer"));

	Tab->SetContent(
		SNew(SEightBitSynthWorkbench)
		.ParentTab(Tab));

	return Tab;
}

void FEightBitMetaSoundEditorModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	UToolMenu* WindowMenu = UToolMenus::Get()->ExtendMenu(TEXT("LevelEditor.MainMenu.Window"));
	if (WindowMenu)
	{
		FToolMenuSection& Section = WindowMenu->FindOrAddSection(TEXT("EightBitMetaSound"));
		Section.AddMenuEntry(
			TEXT("OpenEightBitWorkbench"),
			LOCTEXT("OpenWorkbench", "8-Bit Synthesizer"),
			LOCTEXT("OpenWorkbenchTooltip", "Open the procedural 8-bit sound effect generator"),
			FSlateIcon(),
			FUIAction(FExecuteAction::CreateLambda([]()
			{
				FGlobalTabmanager::Get()->TryInvokeTab(WorkbenchTabName);
			})));
	}
}

IMPLEMENT_MODULE(FEightBitMetaSoundEditorModule, EightBitMetaSoundEditor)

#undef LOCTEXT_NAMESPACE
