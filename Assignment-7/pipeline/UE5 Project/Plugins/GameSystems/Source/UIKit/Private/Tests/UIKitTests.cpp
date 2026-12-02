#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ScaleBox.h"
#include "OverheadBarComponent.h"
#include "PipBarWidget.h"
#include "ResourceBarWidget.h"
#include "UObject/Package.h"
#include "UIKitLibrary.h"
#include "UIKitStyle.h"
#include "UIKitTypes.h"
#include "InputCoreTypes.h"

namespace UIKitTestUtils
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUIKitElementLayoutMovesAndScales, "GameSystems.UIKit.ElementLayoutMovesAndScales", UIKitTestUtils::Flags)
bool FUIKitElementLayoutMovesAndScales::RunTest(const FString& Parameters)
{
	UCanvasPanel* Canvas = NewObject<UCanvasPanel>(GetTransientPackage());
	UScaleBox* Holder = NewObject<UScaleBox>(GetTransientPackage());
	if (!TestNotNull(TEXT("Canvas"), Canvas) || !TestNotNull(TEXT("Holder"), Holder))
	{
		return false;
	}
	UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Holder);
	if (!TestNotNull(TEXT("Canvas slot"), CanvasSlot))
	{
		return false;
	}
	UUIKitLibrary::ApplyElementLayout(Holder, FUIKitElementLayout(FVector2D(40.0, -120.0), 1.5f));
	TestEqual(TEXT("Moved to the offset"), CanvasSlot->GetPosition(), FVector2D(40.0, -120.0));
	TestEqual(TEXT("Scale applied"), Holder->GetUserSpecifiedScale(), 1.5f);
	TestEqual(TEXT("The scale box uses the given scale"), Holder->GetStretch(), EStretch::UserSpecified);

	UUIKitLibrary::ApplyElementLayout(Holder, FUIKitElementLayout(FVector2D::ZeroVector, 0.f));
	TestEqual(TEXT("A scale of 0 cannot make the element vanish"), Holder->GetUserSpecifiedScale(), FUIKitElementLayout::MinScale);

	UUIKitLibrary::ApplyElementLayout(nullptr, FUIKitElementLayout()); // No holder: nothing happens, no crash.
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUIKitPipBarFlashAndReserve, "GameSystems.UIKit.PipBarFlashesGainsAndDimsReservedPips", UIKitTestUtils::Flags)
bool FUIKitPipBarFlashAndReserve::RunTest(const FString& Parameters)
{
	const float TestOpacity = 0.5f;
	const float TestScale = 1.7f;
	UPipBarWidget* Bar = NewObject<UPipBarWidget>(GetTransientPackage());
	if (!TestNotNull(TEXT("Bar"), Bar))
	{
		return false;
	}
	Bar->Initialize();
	Bar->ReservedOpacity = TestOpacity;
	Bar->GainFlashScale = TestScale;
	Bar->GainFlashTime = 1.f;
	Bar->SetValues(5, 6);
	TestEqual(TEXT("A pip that just lit starts big"), Bar->GetPipScale(4), TestScale, 0.001f);
	TestEqual(TEXT("An empty pip does not pulse"), Bar->GetPipScale(5), 1.f, 0.001f);

	Bar->SetReservedCount(3);
	TestEqual(TEXT("Below the reserved pips: full opacity"), Bar->GetPipOpacity(1), 1.f, 0.001f);
	TestEqual(TEXT("First reserved pip"), Bar->GetPipOpacity(2), TestOpacity, 0.001f);
	TestEqual(TEXT("Last lit pip is reserved"), Bar->GetPipOpacity(4), TestOpacity, 0.001f);
	TestEqual(TEXT("An empty pip is never reserved"), Bar->GetPipOpacity(5), 1.f, 0.001f);

	Bar->SetReservedCount(0);
	TestEqual(TEXT("Cleared"), Bar->GetPipOpacity(4), 1.f, 0.001f);

	const float Low = 0.2f;
	const float High = 0.8f;
	const float PulsesPerSecond = 2.f;
	TestEqual(TEXT("A reservation starts dim"), UPipBarWidget::ComputeReservedOpacity(0.f, Low, High, PulsesPerSecond), Low, 0.001f);
	TestEqual(TEXT("Brightest half way through a pulse"), UPipBarWidget::ComputeReservedOpacity(0.25f, Low, High, PulsesPerSecond), High, 0.001f);
	TestEqual(TEXT("Dim again after a full pulse"), UPipBarWidget::ComputeReservedOpacity(0.5f, Low, High, PulsesPerSecond), Low, 0.001f);
	TestEqual(TEXT("No pulse at 0 per second"), UPipBarWidget::ComputeReservedOpacity(0.25f, Low, High, 0.f), Low, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUIKitGradientEvaluatesStops, "GameSystems.UIKit.GradientEvaluatesStops", UIKitTestUtils::Flags)
bool FUIKitGradientEvaluatesStops::RunTest(const FString& Parameters)
{
	const FUIKitGradient Gradient({ FLinearColor::Black, FLinearColor::White, FLinearColor::Red }, { 0.f, 0.5f, 1.f });
	TestTrue(TEXT("Start = first colour"), Gradient.Evaluate(0.f).Equals(FLinearColor::Black));
	TestTrue(TEXT("Half way to the second stop"), Gradient.Evaluate(0.25f).Equals(FLinearColor(0.5f, 0.5f, 0.5f, 1.f)));
	TestTrue(TEXT("Second stop"), Gradient.Evaluate(0.5f).Equals(FLinearColor::White));
	TestTrue(TEXT("Past the end = last colour"), Gradient.Evaluate(2.f).Equals(FLinearColor::Red));

	const FUIKitGradient Even({ FLinearColor::Black, FLinearColor::White });
	TestEqual(TEXT("No stops = evenly spaced"), Even.GetStop(1), 1.f);
	TestTrue(TEXT("Empty gradient = transparent"), FUIKitGradient().Evaluate(0.5f).Equals(FLinearColor::Transparent));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUIKitDamageTrailHoldsThenDrains, "GameSystems.UIKit.DamageTrailHoldsThenDrains", UIKitTestUtils::Flags)
bool FUIKitDamageTrailHoldsThenDrains::RunTest(const FString& Parameters)
{
	// Spec: the lost part stays 0.35 s, then drains over 0.45 s.
	constexpr float Hold = 0.35f;
	constexpr float Drain = 0.45f;
	FUIKitDamageTrail Trail;
	Trail.Reset(1.f);
	Trail.Set(0.6f);
	TestEqual(TEXT("Fill drops at once"), Trail.Fill, 0.6f);
	TestEqual(TEXT("Trail keeps the lost part"), Trail.Trail, 1.f);

	Trail.Tick(0.3f, Hold, Drain);
	TestEqual(TEXT("Still holding at 0.3 s"), Trail.Trail, 1.f);

	Trail.Tick(0.05f + Drain * 0.5f, Hold, Drain);
	TestTrue(TEXT("Half drained"), FMath::IsNearlyEqual(Trail.Trail, 0.8f, 0.01f));

	Trail.Tick(1.f, Hold, Drain);
	TestEqual(TEXT("Fully drained"), Trail.Trail, 0.6f);

	// A heal moves the fill at once and never leaves a trail.
	Trail.Set(0.9f);
	TestEqual(TEXT("Heal fill"), Trail.Fill, 0.9f);
	TestEqual(TEXT("No trail after a heal"), Trail.Trail, 0.9f);

	// Two quick hits: the trail keeps everything lost and the hold restarts.
	Trail.Set(0.7f);
	Trail.Tick(0.3f, Hold, Drain);
	Trail.Set(0.5f);
	Trail.Tick(0.3f, Hold, Drain);
	TestEqual(TEXT("Second hit restarts the hold"), Trail.Trail, 0.9f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUIKitKeyLabelFormatting, "GameSystems.UIKit.KeyLabelFormatting", UIKitTestUtils::Flags)
bool FUIKitKeyLabelFormatting::RunTest(const FString& Parameters)
{
	const UUIKitStyle* Style = GetDefault<UUIKitStyle>();
	TestEqual(TEXT("Number row 3 -> \"3\""), UUIKitLibrary::FormatKeyLabel(EKeys::Three, false, Style).ToString(), FString(TEXT("3")));
	TestEqual(TEXT("Shift + 3 -> \"S3\""), UUIKitLibrary::FormatKeyLabel(EKeys::Three, true, Style).ToString(), FString(TEXT("S3")));
	TestEqual(TEXT("Override: Left Shift -> \"Sh\""), UUIKitLibrary::FormatKeyLabel(EKeys::LeftShift, false, Style).ToString(), FString(TEXT("Sh")));
	TestEqual(TEXT("Override: Middle mouse -> \"M3\""), UUIKitLibrary::FormatKeyLabel(EKeys::MiddleMouseButton, false, Style).ToString(), FString(TEXT("M3")));
	TestTrue(TEXT("Invalid key -> empty"), UUIKitLibrary::FormatKeyLabel(EKeys::Invalid, false, Style).IsEmpty());
	TestEqual(TEXT("Null style uses the defaults"), UUIKitLibrary::FormatKeyLabel(EKeys::Three, true, nullptr).ToString(), FString(TEXT("S3")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUIKitResourceValueText, "GameSystems.UIKit.ResourceValueText", UIKitTestUtils::Flags)
bool FUIKitResourceValueText::RunTest(const FString& Parameters)
{
	// HP values are whole numbers (canon).
	TestEqual(TEXT("Full"), UResourceBarWidget::FormatValueText(1000.f, 1000.f).ToString(), FString(TEXT("1000 / 1000")));
	TestEqual(TEXT("Rounded"), UResourceBarWidget::FormatValueText(989.6f, 1000.f).ToString(), FString(TEXT("990 / 1000")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUIKitStyleDefaultsMatchSpec, "GameSystems.UIKit.StyleDefaultsMatchSpec", UIKitTestUtils::Flags)
bool FUIKitStyleDefaultsMatchSpec::RunTest(const FString& Parameters)
{
	// ui_spec.md palette: a few load-bearing colours, stored as sRGB hex.
	const UUIKitStyle* Style = GetDefault<UUIKitStyle>();
	TestEqual(TEXT("cyan #3FE0D0"), Style->Cyan.ToFColor(true), FColor::FromHex(TEXT("3FE0D0")));
	TestEqual(TEXT("gold #C9A24A"), Style->Gold.ToFColor(true), FColor::FromHex(TEXT("C9A24A")));
	TestEqual(TEXT("push #F09A3E"), Style->Push.ToFColor(true), FColor::FromHex(TEXT("F09A3E")));
	TestEqual(TEXT("stop #D9452F"), Style->Stop.ToFColor(true), FColor::FromHex(TEXT("D9452F")));
	TestTrue(TEXT("Health fill exists"), Style->BarFills.Contains(TEXT("Health")));
	TestEqual(TEXT("Placeholder glyph is whole triangles"), Style->PlaceholderGlyphTriangles.Num() % 3, 0);
	TestEqual(TEXT("Frame 2 px"), Style->FrameWidth, 2.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUIKitKeycapLabelFromGame, "GameSystems.UIKit.KeycapLabelFromGame", UIKitTestUtils::Flags)
bool FUIKitKeycapLabelFromGame::RunTest(const FString& Parameters)
{
	// AZERTY: the number-row 3 sends Quote; the game says the keycap shows "3".
	const UUIKitStyle* Style = GetDefault<UUIKitStyle>();
	const FText Three = FText::FromString(TEXT("3"));
	TestEqual(TEXT("Quote with keycap \"3\" -> \"3\""), UUIKitLibrary::FormatKeycapLabel(EKeys::Quote, Three, false, Style).ToString(), FString(TEXT("3")));
	TestEqual(TEXT("Shift chord -> \"S3\""), UUIKitLibrary::FormatKeycapLabel(EKeys::Quote, Three, true, Style).ToString(), FString(TEXT("S3")));
	TestEqual(TEXT("No keycap text -> the key's own name"), UUIKitLibrary::FormatKeycapLabel(EKeys::Three, FText::GetEmpty(), false, Style).ToString(), FString(TEXT("3")));
	TestEqual(TEXT("Style short name still wins"), UUIKitLibrary::FormatKeycapLabel(EKeys::LeftShift, FText::FromString(TEXT("Left Shift")), false, Style).ToString(), FString(TEXT("Sh")));
	TestTrue(TEXT("Invalid key -> empty"), UUIKitLibrary::FormatKeycapLabel(EKeys::Invalid, Three, false, Style).IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUIKitOverheadBarVisibilityRule, "GameSystems.UIKit.OverheadBarVisibilityRule", UIKitTestUtils::Flags)
bool FUIKitOverheadBarVisibilityRule::RunTest(const FString& Parameters)
{
	constexpr float MaxDistance = 3000.f;
	TestTrue(TEXT("Alive, close: shown"), UOverheadBarComponent::ShouldShowBar(false, true, 500.f, MaxDistance));
	TestTrue(TEXT("Shown at exactly the max distance"), UOverheadBarComponent::ShouldShowBar(false, true, MaxDistance, MaxDistance));
	TestFalse(TEXT("Hidden just beyond the max distance"), UOverheadBarComponent::ShouldShowBar(false, true, MaxDistance + 1.f, MaxDistance));
	TestTrue(TEXT("Max distance 0 = no limit"), UOverheadBarComponent::ShouldShowBar(false, true, 1000000.f, 0.f));
	TestTrue(TEXT("No viewer known: shown"), UOverheadBarComponent::ShouldShowBar(false, true, -1.f, MaxDistance));
	TestFalse(TEXT("Dead: hidden"), UOverheadBarComponent::ShouldShowBar(true, true, 500.f, MaxDistance));
	TestTrue(TEXT("Dead but bHideWhenDead off: shown"), UOverheadBarComponent::ShouldShowBar(true, false, 500.f, MaxDistance));

	// The component keeps the state for its owner: values, death, revive.
	UOverheadBarComponent* Bar = NewObject<UOverheadBarComponent>(GetTransientPackage());
	Bar->SetValues(200.f, 400.f, true);
	TestEqual(TEXT("Fraction 200 / 400"), Bar->GetFraction(), 0.5f);
	TestTrue(TEXT("Shown while alive"), Bar->IsBarShown());
	Bar->SetDead(true);
	TestFalse(TEXT("Hidden when dead"), Bar->IsBarShown());
	Bar->SetValues(400.f, 400.f, true);
	Bar->SetDead(false);
	TestTrue(TEXT("Shown again on revive"), Bar->IsBarShown());
	TestEqual(TEXT("Full on revive"), Bar->GetFraction(), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUIKitBadgeShapes, "GameSystems.UIKit.BadgeShapesFitTheirBox", UIKitTestUtils::Flags)
bool FUIKitBadgeShapes::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("None: nothing drawn"), UUIKitLibrary::MakeBadgeTriangles(EUIKitBadgeShape::None).Num(), 0);
	constexpr float Inset = 0.13f;
	for (const EUIKitBadgeShape Shape : { EUIKitBadgeShape::Circle, EUIKitBadgeShape::Rhombus, EUIKitBadgeShape::RoundedSquare, EUIKitBadgeShape::Gem })
	{
		const FString Name = UEnum::GetValueAsString(Shape);
		const TArray<FVector2D> Full = UUIKitLibrary::MakeBadgeTriangles(Shape);
		const TArray<FVector2D> Inner = UUIKitLibrary::MakeBadgeTriangles(Shape, Inset);
		TestTrue(Name + TEXT(": whole triangles"), Full.Num() > 0 && Full.Num() % 3 == 0 && Inner.Num() % 3 == 0);
		const FBox2D FullBox(Full);
		const FBox2D InnerBox(Inner);
		TestTrue(Name + TEXT(": inside the 0..1 box"), FullBox.Min.X >= -KINDA_SMALL_NUMBER && FullBox.Min.Y >= -KINDA_SMALL_NUMBER && FullBox.Max.X <= 1.f + KINDA_SMALL_NUMBER && FullBox.Max.Y <= 1.f + KINDA_SMALL_NUMBER);
		// Inset scales the shape toward the box centre by 1 - 2 x Inset, so the rim is that share of each half-size.
		const float Expected = 2.f * Inset * 0.99f;
		TestTrue(Name + TEXT(": the inset shape leaves a rim"), InnerBox.Min.X >= FullBox.Min.X + (0.5f - FullBox.Min.X) * Expected
			&& InnerBox.Max.Y <= FullBox.Max.Y - (FullBox.Max.Y - 0.5f) * Expected);
	}
	TestEqual(TEXT("Gem: five facets"), UUIKitLibrary::MakeBadgeTriangles(EUIKitBadgeShape::Gem, Inset).Num(), 15);

	// The overhead bar keeps the badge for its widget.
	UOverheadBarComponent* Bar = NewObject<UOverheadBarComponent>(GetTransientPackage());
	TestEqual(TEXT("No badge by default"), Bar->GetBadgeShape(), EUIKitBadgeShape::None);
	Bar->SetBadge(EUIKitBadgeShape::Rhombus, FLinearColor::Red);
	TestEqual(TEXT("Badge kept"), Bar->GetBadgeShape(), EUIKitBadgeShape::Rhombus);
	TestEqual(TEXT("Badge colour kept"), Bar->GetBadgeColor(), FLinearColor::Red);
	return true;
}

#endif
