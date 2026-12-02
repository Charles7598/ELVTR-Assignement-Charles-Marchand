#include "Modules/ModuleManager.h"
#include "HAL/IConsoleManager.h"
#include "SVfxTweakerPanel.h"
#include "Framework/Docking/TabManager.h"
#include "Styling/AppStyle.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"

#define LOCTEXT_NAMESPACE "VfxTweaker"

/** Registers the VFX Tweaker tab (Tools > VFX Tweaker). */
class FVfxTweakerModule : public IModuleInterface
{
public:
	static inline const FName TabName = TEXT("VfxTweaker");

	virtual void StartupModule() override
	{
		FGlobalTabmanager::Get()->RegisterNomadTabSpawner(TabName, FOnSpawnTab::CreateLambda([this](const FSpawnTabArgs&)
		{
			TSharedRef<SVfxTweakerPanel> Panel = SNew(SVfxTweakerPanel);
			OpenPanel = Panel;
			return SNew(SDockTab).TabRole(ETabRole::NomadTab)[ Panel ];
		}))
		.SetDisplayName(LOCTEXT("TabTitle", "VFX Tweaker"))
		.SetTooltipText(LOCTEXT("TabTip", "Pick an effect, watch it loop in the lab level and tweak its numbers live."))
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "ClassIcon.NiagaraSystem"));

		UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FVfxTweakerModule::RegisterMenu));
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
	/** "VfxTweaker.Open [EffectName]": opens the tab, and selects the effect when a name is given. */
	FAutoConsoleCommand OpenCommand = FAutoConsoleCommand(TEXT("VfxTweaker.Open"),
		TEXT("Opens the VFX Tweaker; with an effect name (e.g. NS_Hero_ArmAura), selects it."),
		FConsoleCommandWithArgsDelegate::CreateRaw(this, &FVfxTweakerModule::OpenFromConsole));

	TWeakPtr<SVfxTweakerPanel> OpenPanel;

	void OpenFromConsole(const TArray<FString>& Args)
	{
		FGlobalTabmanager::Get()->TryInvokeTab(TabName);
		TSharedPtr<SVfxTweakerPanel> Panel = OpenPanel.Pin();
		if (Panel.IsValid() && Args.Num() > 0 && !Panel->SelectByName(Args[0]))
		{
			UE_LOG(LogTemp, Warning, TEXT("VfxTweaker.Open: no effect named %s in the effect folders."), *Args[0]);
		}
	}

	void RegisterMenu()
	{
		FToolMenuOwnerScoped Owner(this);
		if (UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools"))
		{
			FToolMenuSection& Section = Menu->FindOrAddSection("VfxTweaker", LOCTEXT("Section", "Effects"));
			Section.AddMenuEntry("OpenVfxTweaker", LOCTEXT("MenuEntry", "VFX Tweaker"),
				LOCTEXT("MenuTip", "Pick an effect, watch it loop in the lab level and tweak its numbers live."),
				FSlateIcon(FAppStyle::GetAppStyleSetName(), "ClassIcon.NiagaraSystem"),
				FUIAction(FExecuteAction::CreateLambda([]() { FGlobalTabmanager::Get()->TryInvokeTab(TabName); })));
		}
	}
};

IMPLEMENT_MODULE(FVfxTweakerModule, VfxTweaker)

#undef LOCTEXT_NAMESPACE
