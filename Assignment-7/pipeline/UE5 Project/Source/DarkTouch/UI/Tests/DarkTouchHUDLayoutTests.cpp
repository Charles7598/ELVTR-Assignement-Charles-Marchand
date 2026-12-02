#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySlotWidget.h"
#include "Blueprint/WidgetTree.h"
#include "CastBarWidget.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ScaleBox.h"
#include "DTHUDLayout.h"
#include "DarkTouchHUDWidget.h"
#include "ResourceBarWidget.h"

/** The designer moves and sizes the HUD from one asset (2026-11-08): shards, action bar, HP, texts. */
namespace DTHUDLayoutTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
	const TCHAR* HUDClassPath = TEXT("/Game/DarkTouch/UI/Widgets/WBP_HUD.WBP_HUD_C");

	FVector2D PositionOf(const UScaleBox* Holder)
	{
		const UCanvasPanelSlot* CanvasSlot = Holder ? Cast<UCanvasPanelSlot>(Holder->Slot) : nullptr;
		return CanvasSlot ? CanvasSlot->GetPosition() : FVector2D(-1.0, -1.0);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTHUDLayoutAppliesToElementsTest, "DarkTouch.HUD.LayoutMovesAndScalesEveryElement", DTHUDLayoutTests::Flags)
bool FDTHUDLayoutAppliesToElementsTest::RunTest(const FString& Parameters)
{
	UClass* HUDClass = LoadClass<UDarkTouchHUDWidget>(nullptr, DTHUDLayoutTests::HUDClassPath);
	if (!TestNotNull(TEXT("WBP_HUD"), HUDClass))
	{
		return false;
	}
	UDarkTouchHUDWidget* HUD = NewObject<UDarkTouchHUDWidget>(GetTransientPackage(), HUDClass);
	if (!TestNotNull(TEXT("HUD"), HUD) || !TestTrue(TEXT("HUD built"), HUD->Initialize() || HUD->WidgetTree != nullptr))
	{
		return false;
	}

	UDTHUDLayout* Layout = NewObject<UDTHUDLayout>(GetTransientPackage());
	Layout->Health = FUIKitElementLayout(FVector2D(10.0, -20.0), 1.25f);
	Layout->Souls = FUIKitElementLayout(FVector2D(30.0, -40.0), 1.5f);
	Layout->ActionBar = FUIKitElementLayout(FVector2D(50.0, -60.0), 0.75f);
	Layout->CastBar = FUIKitElementLayout(FVector2D(70.0, -80.0), 2.f);
	Layout->CrosshairScale = 3.f;
	Layout->HealthValueFontSize = 21.f;
	Layout->SpellNameFontSize = 22.f;
	Layout->CastTimeFontSize = 23.f;
	Layout->StatusFontSize = 24.f;
	Layout->PushDeltaFontSize = 25.f;
	HUD->HUDLayout = Layout;
	HUD->ApplyLayout();

	TestEqual(TEXT("HP moved"), DTHUDLayoutTests::PositionOf(HUD->HealthHolder), FVector2D(10.0, -20.0));
	TestEqual(TEXT("Souls moved"), DTHUDLayoutTests::PositionOf(HUD->SoulsHolder), FVector2D(30.0, -40.0));
	TestEqual(TEXT("Action bar moved"), DTHUDLayoutTests::PositionOf(HUD->ActionBarHolder), FVector2D(50.0, -60.0));
	TestEqual(TEXT("Cast bar moved"), DTHUDLayoutTests::PositionOf(HUD->CastBarHolder), FVector2D(70.0, -80.0));
	if (!TestNotNull(TEXT("HP holder"), HUD->HealthHolder.Get()) || !TestNotNull(TEXT("Souls holder"), HUD->SoulsHolder.Get())
		|| !TestNotNull(TEXT("Action bar holder"), HUD->ActionBarHolder.Get()) || !TestNotNull(TEXT("Cast bar holder"), HUD->CastBarHolder.Get())
		|| !TestNotNull(TEXT("Crosshair holder"), HUD->CrosshairHolder.Get()))
	{
		return false;
	}
	TestEqual(TEXT("HP scaled"), HUD->HealthHolder->GetUserSpecifiedScale(), 1.25f);
	TestEqual(TEXT("Souls scaled"), HUD->SoulsHolder->GetUserSpecifiedScale(), 1.5f);
	TestEqual(TEXT("Action bar scaled"), HUD->ActionBarHolder->GetUserSpecifiedScale(), 0.75f);
	TestEqual(TEXT("Cast bar scaled"), HUD->CastBarHolder->GetUserSpecifiedScale(), 2.f);
	TestEqual(TEXT("Crosshair scaled"), HUD->CrosshairHolder->GetUserSpecifiedScale(), 3.f);

	const UResourceBarWidget* HealthBar = HUD->WidgetTree->FindWidget<UResourceBarWidget>(TEXT("HealthBar"));
	UCastBarWidget* CastBar = HUD->WidgetTree->FindWidget<UCastBarWidget>(TEXT("CastBar"));
	if (!TestNotNull(TEXT("Health bar"), HealthBar) || !TestNotNull(TEXT("Cast bar"), CastBar))
	{
		return false;
	}
	TestEqual(TEXT("HP text size"), HealthBar->ValueFontSize, 21.f);
	TestEqual(TEXT("Spell name size"), CastBar->SpellNameFontSize, 22.f);
	TestEqual(TEXT("Cast time size"), CastBar->CastTimeFontSize, 23.f);
	TestEqual(TEXT("Status size"), CastBar->StatusFontSize, 24.f);
	TestEqual(TEXT("Pushback text size"), CastBar->PushDeltaFontSize, 25.f);

	TestFalse(TEXT("No cast bar preview by default"), CastBar->IsLayoutPreviewShown());
	Layout->bPreviewCastBar = true;
	HUD->ApplyLayout();
	TestTrue(TEXT("The preview keeps the idle cast bar on screen"), CastBar->IsLayoutPreviewShown());
	TestEqual(TEXT("Preview bar is visible"), CastBar->GetVisibility(), ESlateVisibility::HitTestInvisible);
	Layout->bPreviewCastBar = false;
	HUD->ApplyLayout();
	TestEqual(TEXT("Preview off: the idle bar hides again"), CastBar->GetVisibility(), ESlateVisibility::Collapsed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTHUDLayoutKeepsValidatedPlacesTest, "DarkTouch.HUD.LayoutAssetKeepsValidatedPlaces", DTHUDLayoutTests::Flags)
bool FDTHUDLayoutKeepsValidatedPlacesTest::RunTest(const FString& Parameters)
{
	const UDTHUDLayout* Layout = LoadObject<UDTHUDLayout>(nullptr, TEXT("/Game/DarkTouch/UI/DA_HUDLayout.DA_HUDLayout"));
	if (!TestNotNull(TEXT("DA_HUDLayout"), Layout))
	{
		return false;
	}
	TestTrue(TEXT("Every element is on screen vertically"),
		Layout->Health.Offset.Y <= 0.0 && Layout->Souls.Offset.Y <= 0.0 && Layout->ActionBar.Offset.Y <= 0.0 && Layout->CastBar.Offset.Y <= 0.0);
	TestFalse(TEXT("The cast bar preview is never saved on"), Layout->bPreviewCastBar);
	return true;
}

#endif
