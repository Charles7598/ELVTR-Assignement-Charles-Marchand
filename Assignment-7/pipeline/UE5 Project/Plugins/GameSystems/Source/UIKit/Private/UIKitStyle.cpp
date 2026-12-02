#include "UIKitStyle.h"
#include "InputCoreTypes.h"

namespace UIKitStyleDefaults
{
	FLinearColor Hex(const TCHAR* InHex, float Alpha = 1.f)
	{
		FLinearColor Color(FColor::FromHex(InHex));
		Color.A = Alpha;
		return Color;
	}
}

UUIKitStyle::UUIKitStyle()
{
	using UIKitStyleDefaults::Hex;

	// Validated Dark Touch palette (ui_spec.md, W1-UI-01).
	Cyan = Hex(TEXT("3FE0D0"));
	CyanHi = Hex(TEXT("C8FFF8"));
	CyanDeep = Hex(TEXT("0E5D57"));
	Gold = Hex(TEXT("C9A24A"));
	GoldDim = Hex(TEXT("6E5728"));
	Push = Hex(TEXT("F09A3E"));
	PushDeep = Hex(TEXT("C8641E"));
	Stop = Hex(TEXT("D9452F"));
	Ash = Hex(TEXT("6A6F73"));
	Ink = Hex(TEXT("0B0E11"));
	Panel = Hex(TEXT("12171B"));
	Panel2 = Hex(TEXT("1A2126"));
	SlotBackground = Hex(TEXT("0D1215"));
	Line = Hex(TEXT("2B343A"));
	Text = Hex(TEXT("E8E2D2"));
	Muted = Hex(TEXT("8E979C"));
	OutlineDark = Hex(TEXT("000000"), 0.6f);
	SwipeDark = FLinearColor(FColor(4, 8, 10)).CopyWithNewOpacity(0.72f);
	Trail = Hex(TEXT("E8E2D2"), 0.8f);

	CastFill = FUIKitGradient({ Hex(TEXT("5FF0E0")), Hex(TEXT("22B3A6")), Hex(TEXT("138078")) }, { 0.f, 0.55f, 1.f });
	InterruptedFill = FUIKitGradient({ Hex(TEXT("E2634C")), Hex(TEXT("D9452F")), Hex(TEXT("8C2618")) }, { 0.f, 0.55f, 1.f });
	CancelledFill = FUIKitGradient({ Hex(TEXT("8A8F93")), Hex(TEXT("6A6F73")) });
	BarBackground = FUIKitGradient({ Hex(TEXT("0A0E10")), Hex(TEXT("141A1E")) });
	BarFills.Add(TEXT("Health"), FUIKitGradient({ Hex(TEXT("B3243A")), Hex(TEXT("7E1426")), Hex(TEXT("4F0C18")) }));
	BarFills.Add(TEXT("Spirit"), FUIKitGradient({ Hex(TEXT("5FF0E0")), Hex(TEXT("1E8F87")), Hex(TEXT("0D4744")) }));
	IconBackground = FUIKitGradient({ Hex(TEXT("1B5C58")), Hex(TEXT("0B2023")), Hex(TEXT("050B0D")) }, { 0.f, 0.6f, 1.f });
	Spark = FUIKitGradient({ Hex(TEXT("FFFFFF")), Hex(TEXT("C8FFF8"), 0.8f), Hex(TEXT("C8FFF8"), 0.f) }, { 0.f, 0.4f, 1.f });
	PlaceholderGlyph = FUIKitGradient({ Hex(TEXT("C8FFF8")), Hex(TEXT("3FE0D0")), Hex(TEXT("0F7F76")) });

	// A lightning bolt, as 5 triangles.
	const FVector2D Bolt[] = {
		{ 0.60, 0.06 }, { 0.74, 0.06 }, { 0.56, 0.40 },
		{ 0.60, 0.06 }, { 0.56, 0.40 }, { 0.30, 0.52 },
		{ 0.56, 0.40 }, { 0.46, 0.52 }, { 0.30, 0.52 },
		{ 0.56, 0.40 }, { 0.70, 0.40 }, { 0.46, 0.52 },
		{ 0.70, 0.40 }, { 0.36, 0.94 }, { 0.46, 0.52 } };
	PlaceholderGlyphTriangles.Append(Bolt, UE_ARRAY_COUNT(Bolt));

	KeyLabelOverrides.Add(EKeys::LeftShift, NSLOCTEXT("UIKit", "KeyShift", "Sh"));
	KeyLabelOverrides.Add(EKeys::RightShift, NSLOCTEXT("UIKit", "KeyShift", "Sh"));
	KeyLabelOverrides.Add(EKeys::MiddleMouseButton, NSLOCTEXT("UIKit", "KeyMouse3", "M3"));
	KeyLabelOverrides.Add(EKeys::ThumbMouseButton, NSLOCTEXT("UIKit", "KeyMouse4", "M4"));
	KeyLabelOverrides.Add(EKeys::ThumbMouseButton2, NSLOCTEXT("UIKit", "KeyMouse5", "M5"));
	KeyLabelOverrides.Add(EKeys::SpaceBar, NSLOCTEXT("UIKit", "KeySpace", "Spc"));
	ShiftPrefix = NSLOCTEXT("UIKit", "ShiftPrefix", "S");
}

const FUIKitGradient& UUIKitStyle::GetBarFill(FName FillName) const
{
	if (const FUIKitGradient* Found = BarFills.Find(FillName))
	{
		return *Found;
	}
	static const FUIKitGradient Empty;
	for (const TPair<FName, FUIKitGradient>& Pair : BarFills)
	{
		return Pair.Value;
	}
	return Empty;
}
