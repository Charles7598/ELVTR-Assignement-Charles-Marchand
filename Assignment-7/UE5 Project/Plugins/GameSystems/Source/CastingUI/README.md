# CastingUI (GameSystems plugin module)

Cast bar and action button for the `Casting` module, skinned by `UIKit`. Depends on Casting, UIKit, EnhancedInput;
never on a game module.

## Plug it into a project
1. Add `"CastingUI"` (and `"UIKit"`) to your module's dependencies.
2. Create the widgets (or thin WBP subclasses), then:
   - `UCastBarWidget::BindToCastingComponent(Casting)`
   - per button: `SetSpell(Spell)`, `SetInputAction(Action)`, `BindToCastingComponent(Casting)`,
     `BindToInputComponent(EnhancedInputComponent)` (press feedback), `SetKeyBinding(Key, bShift)` if your game
     has chords, else `RefreshKeyLabel()` reads the first key mapped to the action.
     `SetKeyBindingWithLabel(Key, bShift, KeycapText)` when the game knows what the keycap shows (keyboard
     layouts: AZERTY number-row 3 sends `Quote`, the keycap says "3"); the style's short names still win.
     Call it again when the controls are rebuilt (layout switch). `GetKeyLabelText()` returns the shown text.

## Rules shown (all numbers in data)
| Rule | Where |
| --- | --- |
| Bar states Casting / Succeeded / Interrupted (red, stun) / Cancelled (grey, move or jump) and their hold / fade times | `UCastBarWidget::Timings` (`FCastBarTimings`) |
| One shard burst per pushback hit, N = clamp(round(lost px / 40), 3, 12), pool of 24, recycles the oldest | `Timings.Shard*` |
| "-1.5 s" label shows the real amount lost (after the 0 s floor) | `Timings.PushDelta*` |
| Cast time "0.6 / 1.75" or remaining | `TimeFormat`, `bShowCastTime` |
| GCD / cooldown swipe clockwise from 12 o'clock, hand at the edge | `UAbilitySlotWidget` |
| Queued spell: gold ring pulsing 0.6 s; casting: cyan ring | `QueuedPulsePeriod`, `QueuedPulseMinOpacity`, style `Gold`/`Cyan` |
| Failed cast: red flash 0.15 s; press: scale 0.94 for 0.08 s | `FailFlashTime`, `FailFlashOpacity`, `PressScale`, `PressTime` |

The progress is always read from the casting component (`GetCastProgress`), never computed by the UI.
State logic lives in `FCastBarModel` and the numbers in `FCastingUIMath`, both testable without a world.

## Cosmetic hooks (BlueprintImplementableEvent, no rules)
`UCastBarWidget::OnBarStateChanged(State)`, `OnPushbackBurst(AmountLost)`;
`UAbilitySlotWidget::OnSlotPressed()`, `OnSlotFailed(Reason)`.

## Tests
`GameSystems.CastingUI.*`: PushbackShardCountScales, CastTimeText, SwipeFollowsRemaining, ShardFlight, BarStateTimings.
