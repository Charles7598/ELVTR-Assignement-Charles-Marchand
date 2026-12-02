# Dark Touch UI: validated visual language

The style every new screen reuses. Its 4 mockups vary layout and information design, not this.
Source: the cast bar round (W1-UI-01, validated 2026-10-27). In UE5 these values live in one data
asset, `DA_DarkTouchUIStyle` (class `UUIKitStyle`); in the mockups, in
`mockups/cast-bar/_src/shared.css`. A reskin changes those two files only.

Validated screens and their build specs:
- Cast bar, Deathbolt button, crosshair (HP bar v1 below the action bar, enemy overhead HP bar v1):
  [`cast-bar-spec.md`](cast-bar-spec.md)

## Palette

| Token | Hex | Use |
| --- | --- | --- |
| `cyan` | #3FE0D0 | Player magic (the arm, canon): cast fill, cast ring |
| `cyan-hi` | #C8FFF8 | Highlights, spark, success flash, swipe hand |
| `cyan-deep` | #0E5D57 | Dark cyan backgrounds |
| Cast fill gradient | #5FF0E0 → #22B3A6 → #138078 | Cast bar fill, top to bottom |
| `gold` | #C9A24A | The mask and trims; queued-spell ring, titles |
| `gold-dim` | #6E5728 | Default frames |
| `push` | #F09A3E | Pushback: shards, frame flash, delta |
| `push-deep` | #C8641E | Shard edges (canon enemy burnt orange) |
| `stop` | #D9452F | Interrupted by a stun; fill gradient #E2634C → #D9452F → #8C2618 |
| `ash` | #6A6F73 | Cancelled; fill gradient #8A8F93 → #6A6F73 |
| HP fill (v1) | #B3243A → #7E1426 → #4F0C18 | Health only |
| `ink` | #0B0E11 | Darkest background |
| `panel` / `panel-2` | #12171B / #1A2126 | Panels |
| Bar background | #0A0E10 → #141A1E | Every bar's empty part |
| Slot background | #0D1215 | Ability slots |
| `line` | #2B343A | Neutral slot frames |
| `text` | #E8E2D2 | Ivory text |
| `muted` | #8E979C | Secondary text, Cancelled |

Rule: cyan = the player's own magic, gold = frames and "armed", warm (amber, red-orange) = something
hostile happened. Warm against cool also keeps states apart for colour-blind players.

## Fonts (all SIL Open Font License, Google Fonts; reuse allowed)

| Token | Font | Use |
| --- | --- | --- |
| `f-display` | Marcellus SC 400 | Spell names, titles |
| `f-bold` | Cinzel 600/800 | Big stylised headings (reserved) |
| `f-num` | Barlow Semi Condensed 500/600 | Numbers, timers, key labels |
| `f-body` | Alegreya Sans 400/500/700 | Body text, tooltips |

UMG font size = CSS px × 0.75 (Slate points at 96 DPI).

## Shapes and spacing

- Frames: 2 px, radius 3 px (bars) / 6 px (slots), 1 px black outer line, soft drop shadow
  (0, 4, 14 px, black 60 %). 9-slice brushes.
- Ability slot 64 x 64, icon inset 4 px; gap between slots 6 px; bar padding 8 px.
- Gap between stacked HUD blocks: 18 px. Screen margin: 40 px.
- Text over bars: 1 px black shadow + 6 px black glow for readability over effects.

## Icon style (v1 placeholder)

Simple glyph on a dark radial background (#1B5C58 → #0B2023 → #050B0D), glyph in the cyan gradient
with a soft cyan glow. Final icons: later art pass.

## Button / slot states

Normal · Pressed (scale 0.94, 0.08 s) · On GCD (clockwise dark swipe + light hand) · Casting
(cyan ring + glow) · Queued (gold ring, pulse 0.6 s) · Failed (red tint flash 0.15 s) · Empty (45 %).

## Scaling

DPI rule Shortest Side, 1080 = 1.0, linear (720 → 0.667, 2160 → 2.0). Reference 1920x1080.

## Reusable widgets (parameters listed in each build spec)

`UCastBarWidget`, `UAbilitySlotWidget`, `UCrosshairWidget`, `UResourceBarWidget`, `UOverheadBarComponent`
(world widget, screen space; `UOverheadBarConfig`), style `UUIKitStyle`. Parameters: the module READMEs
(`Plugins/GameSystems/Source/UIKit/README.md`, `.../CastingUI/README.md`).
