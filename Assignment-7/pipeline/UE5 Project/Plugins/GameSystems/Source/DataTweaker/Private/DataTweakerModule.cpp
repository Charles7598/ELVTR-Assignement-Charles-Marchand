#include "Modules/ModuleManager.h"
#include "HAL/IConsoleManager.h"
#include "SDataTweakerPanel.h"
#include "Framework/Docking/TabManager.h"
#include "Styling/AppStyle.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"

#define LOCTEXT_NAMESPACE "DataTweaker"

/** Registers the Data Tweaker tab (Tools > Data Tweaker). */
class FDataTweakerModule : public IModuleInterface
{
public:
	static inline const FName TabName = TEXT("DataTweaker");

	virtual void StartupModule() override
	{
		FGlobalTabmanager::Get()->RegisterNomadTabSpawner(TabName, FOnSpawnTab::CreateLambda([this](const FSpawnTabArgs&)
		{
			TSharedRef<SDataTweakerPanel> Panel = SNew(SDataTweakerPanel);
			OpenPanel = Panel;
			return SNew(SDockTab).TabRole(ETabRole::NomadTab)[ Panel ];
		}))
		.SetDisplayName(LOCTEXT("TabTitle", "Data Tweaker"))
		.SetTooltipText(LOCTEXT("TabTip", "Tweak the game's numbers (spells, combat, enemies) in one place, also during Play."))
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "ClassIcon.DataAsset"));

		UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FDataTweakerModule::RegisterMenu));
	}

	virtual void ShutdownModule() override
	{
		UToolMenus::UnRegisterStartupCallback(this);
		UToolMenus::UnregisterOwner(this);
		if (FSlateApplication::IsInitialized())
		{
			FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(TabName);
		}
	}

private:
	/** "DataTweaker.Open [Group]": opens the tab, and shows the group when a name is given. */
	FAutoConsoleCommand OpenCommand = FAutoConsoleCommand(TEXT("DataTweaker.Open"),
		TEXT("Opens the Data Tweaker; with a group name (e.g. Spells), shows that group."),
		FConsoleCommandWithArgsDelegate::CreateRaw(this, &FDataTweakerModule::OpenFromConsole));

	TWeakPtr<SDataTweakerPanel> OpenPanel;

	void OpenFromConsole(const TArray<FString>& Args)
	{
		FGlobalTabmanager::Get()->TryInvokeTab(TabName);
		TSharedPtr<SDataTweakerPanel> Panel = OpenPanel.Pin();
		if (Panel.IsValid() && Args.Num() > 0 && !Panel->SelectGroupByName(Args[0]))
		{
			UE_LOG(LogTemp, Warning, TEXT("DataTweaker.Open: no group named %s (Project Settings > Plugins > Data Tweaker)."), *Args[0]);
		}
	}

	void RegisterMenu()
	{
		FToolMenuOwnerScoped Owner(this);
		if (UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools"))
		{
			FToolMenuSection& Section = Menu->FindOrAddSection("DataTweaker", LOCTEXT("Section", "Game data"));
			Section.AddMenuEntry("OpenDataTweaker", LOCTEXT("MenuEntry", "Data Tweaker"),
				LOCTEXT("MenuTip", "Tweak the game's numbers (spells, combat, enemies) in one place, also during Play."),
				FSlateIcon(FAppStyle::GetAppStyleSetName(), "ClassIcon.DataAsset"),
				FUIAction(FExecuteAction::CreateLambda([]() { FGlobalTabmanager::Get()->TryInvokeTab(TabName); })));
		}
	}
};

IMPLEMENT_MODULE(FDataTweakerModule, DataTweaker)

#undef LOCTEXT_NAMESPACE
