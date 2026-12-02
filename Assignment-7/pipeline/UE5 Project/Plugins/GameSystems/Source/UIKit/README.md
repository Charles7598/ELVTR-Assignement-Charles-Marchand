# UIKit (GameSystems plugin module)

Reusable UMG widgets with a skin in one data asset. No gameplay dependency (UMG, Slate only).

## Plug it into a project
1. Add `"UIKit"` to your module's dependencies.
2. Make one `UUIKitStyle` data asset (palette, gradients, fonts, frame shapes, key label names). A reskin replaces
   this asset only. Null style = the class defaults (the Dark Touch validated values).
3. Make thin WBP subclasses of the widgets below. A WBP with an empty designer tree gets the C++ default layout;
   to change the layout, add widgets named like the C++ `BindWidgetOptional` properties.

## Widgets and their parameters
| Widget | Parameters (EditAnywhere) |
| --- | --- |
| `UUIKitUserWidget` (base) | `Style`; `SetStyle()` passes a style down |
| `UResourceBarWidget` | `FillName` (style `BarFills` key), `BarSize`, `FillPadding`, `ValueFontSize`, `TrailHoldTime` 0.35, `TrailDrainTime` 0.45, `HealFlashTime` 0.3, `bShowValueText`, badge: `BadgeSize` 16, `BadgeGap` 3, `BadgeOutlineColor`, `BadgeOutlineInset` 0.13. Call `SetValues(Current, Max, bInstant)`; `SetBarSize`, `SetShowValueText`, `GetFillFraction`; `SetBadge(Shape, Color)` puts a symbol left of the bar (`EUIKitBadgeShape`: None, Circle, Rhombus, RoundedSquare, Gem) |
| `UPipBarWidget` | `PipSize`, `PipGap`, `GainFlashTime` 0.25, `GainFlashScale` 1, `GainFlashColor`, `ReservedOpacity` 0.5, `ReservedPulseOpacity` 0.5, `ReservedPulsesPerSecond` 0, `bHighlightWhenFull`. Call `SetValues(Value, Max)`; `SetReservedCount(N)` shows the last N lit pips as about to be spent (they pulse between the two opacities) |
| `UCrosshairWidget` | `BoxSize` 32, `RingDiameter` 28, `RingThickness` 2, `DotSize` 4, `OutlineWidth` 1, `RingOpacity` 0.75, `DotOpacity` 1 |
| `UOverheadBarComponent` (world widget, screen space) | `Config` (`UOverheadBarConfig`: `WidgetClass`, `BarSize` 120 x 12, `HeightOffset` 125 cm, `MaxVisibleDistance` 3000 cm (0 = no limit), `bHideWhenDead` true, `bShowValueText` false). The owner calls `SetValues(Current, Max, bInstant)`, `SetDead(bool)` and `SetBadge(Shape, Color)` (the draw size grows by the badge, the bar itself stays centred); `IsBarShown()`, `GetFraction()`. A widget created after BeginPlay gets the kept state on its first tick. Rule: `ShouldShowBar(bDead, bHideWhenDead, Distance, MaxDistance)` |
| `UUIKitGradientBar` | `Gradient`, `Start`, `End` (segment 0..1), `Tint`, `DesiredSize` |
| `UUIKitRadialSwipe` | `Color`, `Percent` (remaining, clockwise from 12 o'clock), `Tint` |
| `UUIKitRadialGradient` | `Gradient` (centre to edge), `bEllipse`, `Tint` |
| `UUIKitGlyph` | `Triangles` (0..1 space), `Gradient`. `UUIKitLibrary::MakeBadgeTriangles(Shape, Inset)` builds badge shapes |

Shapes are drawn with Slate custom vertices (no texture, no material): crisp at any DPI, colours from data.

## Moving and scaling a HUD element
Wrap the element in a `UScaleBox` placed in a canvas panel, keep a `FUIKitElementLayout` (`Offset`, `Scale`) in a data
asset, and call `UUIKitLibrary::ApplyElementLayout(Holder, Layout)`. The scale box scales the layout, not the rendered
image: text stays sharp and the element stays on its anchor. Scale is never below `FUIKitElementLayout::MinScale` (0.1).

## Style (`UUIKitStyle`)
Palette (`Cyan`, `CyanHi`, `Gold`, `GoldDim`, `Push`, `PushDeep`, `Stop`, `Ash`, `Text`, `Muted`, ...),
gradients (`CastFill`, `InterruptedFill`, `CancelledFill`, `BarBackground`, `BarFills`, `IconBackground`, `Spark`,
`PlaceholderGlyph` + `PlaceholderGlyphTriangles`), fonts (`FontDisplay`, `FontBold`, `FontNumbers`, `FontBody`;
no font object = engine font), shapes (`FrameWidth`, `BarRadius`, `SlotRadius`, `IconRadius`), key labels
(`KeyLabelOverrides`, `ShiftPrefix`). `UUIKitLibrary::FormatKeyLabel(Key, bShift, Style)` -> "3", "S3", "Sh"; `FormatKeycapLabel(Key, KeycapText, bShift, Style)` when the game supplies the keycap text (AZERTY `Quote` + "3" -> "3").

## Tests
`GameSystems.UIKit.*`: element layout (move, scale, minimum scale), gradient stops, damage trail hold/drain, key label formatting, value text, style defaults, keycap label from the game, overhead bar visibility (dead, distance, revive), badge shapes (inside the box, inset rim, gem facets).
