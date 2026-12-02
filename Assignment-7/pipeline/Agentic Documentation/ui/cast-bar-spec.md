# Cast bar, Deathbolt button, crosshair, HP bar: build spec (week 1)

Status: **validated design, not built yet.** Written 2026-10-27 by the UI Designer.
Source decisions: `review/decisions.md` W1-UI-01, W1-UI-06, W1-GP-02, 03, 04, 05, 07, 08, and
`canon.md` (Combat rules). Visual language shared by every screen: [`ui_spec.md`](ui_spec.md).
Reference mockup (the validated combination, playable): [`mockups/cast-bar/b-valide.html`](mockups/cast-bar/b-valide.html).

**Validated combination:** layout and frame of **B · Le Cadre**, the **pushback shards of D · Le Sceau**,
**no GCD line** under the bar. One shard burst per hit, no cap, progress floors at 0 s. The GCD
starts at cast start. Moving or jumping: discreet grey **Cancelled**. Stun: red **Interrupted**
(the stun only cancels the cast). WoW-style spell queue: a queued hint on the action button.
Fixed crosshair at screen centre. Deathbolt on key 3, label read from the current binding.

What this spec does **not** decide (marked *v1* below): the full action bar (18 slots, layout of
the other spells), Spirit, Souls, the army panel. The HP bar here is a first version so week 1 is
playable; it gets its own 4-mockup round with Spirit and Souls (the HUD frame screen).

---

## 1. Screen layout at 1920x1080 (reference resolution)

All positions are in **reference pixels at 1920x1080**. UMG applies the DPI scale (section 9).

| Widget | Anchor (min = max) | Alignment | Position | Size | Notes |
| --- | --- | --- | --- | --- | --- |
| Crosshair | from `DA_AimingConfig.CrosshairScreenPosition` (now (0.36, 0.35)) | (0.5, 0.5) | (0, 0) | 32 x 32 | Above the character's head (W1-UI-16); the aim ray goes through it. Placed by the AimingComponent event, never by hand |
| Cast bar | (0.5, 1) | (0.5, 1) | (0, -236) | 600 x 44 | Bottom edge at y 844, centred: x 660 to 1260 |
| Pushback delta label | child of cast bar | (0, 0) | (+10 px right of the bar, y 6) | auto | "−1.5 s", see 3.3 |
| Action bar (*v1*) | (0.5, 1) | (0.5, 1) | (0, -134) | 854 x 84 | Bottom edge at y 946; 18 px gap above it to the cast bar |
| HP bar (*v1*) | (0.5, 1) | (0.5, 1) | (0, -82) | 330 x 34 | Below the action bar (W1-UI-16): top at y 964, 18 px gap, bottom edge at y 998 |
| Deathbolt button | slot 3 of the action bar | | x 683, y 872 (absolute) | 64 x 64 | Third slot, matches key 3 |

Everything sits inside a `USafeZone` (TV / odd-ratio safety); on ultrawide, the centre anchors keep
the cast bar, action bar and HP bar centred; the crosshair keeps its screen fraction.

Action bar v1: 12 slots of 64 x 64, gap 6, inner padding 8, frame 2 px. Only slot 3 holds a spell
(Deathbolt); the others are empty slots at 45 % opacity. The real bar (18 slots, free WoW-style
organisation) is a later screen and will replace this row without touching the slot widget.

---

## 2. Widget hierarchy (UMG)

Names in `PascalCase` are `BindWidget` names the C++ class requires (`meta = (BindWidget)`);
names marked *(optional)* use `BindWidgetOptional`. The WBP only lays these out and assigns
brushes, fonts and textures.

### 2.1 `WBP_HUD` (parent `UDarkTouchHUDWidget`, game module)
```
CanvasPanel (root, full screen)
└ SafeZone
  └ CanvasPanel
    ├ WBP_Crosshair      Crosshair      (UCrosshairWidget)
    ├ WBP_CastBar        CastBar        (UCastBarWidget)
    ├ HorizontalBox      ActionBar      (frame Border + 12 x WBP_AbilitySlot)   v1
    │   └ WBP_AbilitySlot  Slot_03 = Deathbolt  (UAbilitySlotWidget)
    └ WBP_ResourceBar    HealthBar      (UResourceBarWidget), below the action bar   v1
```
Created by the player controller for the local player (`CreateWidget` + `AddToViewport(0)`), class
set on the controller Blueprint (`HUDWidgetClass`, EditAnywhere). On possess, the HUD passes the
pawn's casting and health components to its children (`BindToPawn(APawn*)`); children never search
the world themselves.

### 2.2 `WBP_CastBar` (parent `UCastBarWidget`)
```
SizeBox 600 x 44                                   (root, clipping OFF so shards can fly out)
└ Overlay
  ├ HorizontalBox
  │ ├ SizeBox 44 x 44 ─ Overlay
  │ │   ├ Image  IconBackground     brush: dark radial (#1B5C58 → #0B2023 → #050B0D)
  │ │   ├ Image  SpellIcon          padding 2, from the spell data
  │ │   └ Image  IconFrame          9-slice frame 2 px, tint Frame colour
  │ ├ Spacer 6
  │ └ SizeBox 550 x 44 ─ Overlay  "BarRoot" (clip to bounds ON for fill, spark and flash)
  │     ├ Image  BarBackground      vertical gradient #0A0E10 → #141A1E
  │     ├ Image  Fill               M_UI_BarFill (MID), padding 2
  │     ├ Image  Spark              14 x 56, positioned by C++ at the fill head
  │     ├ Image  SuccessFlash       full bar, #C8FFF8, opacity driven by C++
  │     ├ Image  BarFrame           9-slice frame 2 px, tint Frame colour
  │     ├ HorizontalBox  TextRow    padding 14 left and right
  │     │   ├ TextBlock SpellName   left
  │     │   ├ Spacer (fill)
  │     │   └ TextBlock CastTime    right-aligned
  │     └ TextBlock StatusText      centred, "Interrupted" / "Cancelled", hidden while casting
  ├ CanvasPanel  ShardLayer         same rect as BarRoot, NOT clipped; shard pool lives here
  └ TextBlock  PushDelta            translated to the right of the bar (+10 px, y 6)
```
`ShardLayer` starts empty: C++ creates the shard pool at `NativeConstruct` (section 5).
The shard brush is a WBP default (`ShardBrush`, EditAnywhere) so the WBP still holds no logic.

### 2.3 `WBP_AbilitySlot` (parent `UAbilitySlotWidget`)
```
SizeBox 64 x 64
└ Overlay
  ├ Image  SlotBackground   #0D1215
  ├ Image  Icon             padding 4, the spell icon (Deathbolt: placeholder bolt icon)
  ├ Image  CooldownSwipe    padding 4, M_UI_RadialSwipe (MID), clockwise
  ├ Image  SwipeHand        2 x 46, pivot (0.5, 1), centred, rotated by C++   (optional)
  ├ Image  QueuedRing       2 px ring, #C9A24A, hidden unless queued
  ├ Image  CastRing         2 px ring + inner glow, #3FE0D0, hidden unless this spell is casting
  ├ Image  SlotFrame        2 px ring, #2B343A
  └ TextBlock KeyLabel      top-right, padding (0, 3, 6, 0)
```

### 2.4 `WBP_Crosshair` (parent `UCrosshairWidget`)
```
SizeBox 32 x 32 ─ Overlay
  ├ Image Ring    28 x 28, 2 px stroke, centred
  └ Image Dot     4 x 4, centred
```

### 2.5 `WBP_ResourceBar` (parent `UResourceBarWidget`), used for HP (v1)
```
SizeBox 330 x 34 ─ Overlay
  ├ Image BarBackground   #0A0E10 → #141A1E
  ├ Image Trail           M_UI_BarFill (MID), the damage trail / heal preview
  ├ Image Fill            M_UI_BarFill (MID)
  ├ Image BarFrame        9-slice 2 px, #6E5728
  └ TextBlock ValueText   centred, "1000 / 1000"
```

---

## 3. Cast bar states and timings

The bar is **driven by events** from the casting component (state changes) and **polled every tick
while visible** for the progress (`GetCastProgress`). It never computes the cast itself: the
component is the only source of truth, so pushback, floors and the queue can never desync.

| State | Enter on | Fill | Frame tint | Text | Duration, then |
| --- | --- | --- | --- | --- | --- |
| **Hidden** | start; end of a fade | | | | opacity 0, `HitTestInvisible` |
| **Casting** | `OnCastStarted` | cyan gradient, width = progress, spark at the head | gold-dim #6E5728 | `SpellName` left, `CastTime` right | until an end event |
| **Pushback** (overlay on Casting) | `OnCastPushedBack` | jumps back instantly; lost part bursts into shards | amber #F09A3E for 0.45 s | delta "−1.5 s" | 0.7 s per burst |
| **Succeeded** | `OnCastSucceeded` | 100 %, flash | gold-dim | name + "1.75 / 1.75" | hold 0.12 s, fade 0.30 s |
| **Interrupted** | `OnCastInterrupted` (stun) | frozen, red gradient | red #D9452F | "Interrupted" centred | hold 1.0 s, fade 0.35 s |
| **Cancelled** | `OnCastCancelled` (move, jump) | frozen, grey gradient | gold-dim (unchanged, discreet) | "Cancelled" centred, muted | hold 1.0 s, fade 0.35 s |

Any `OnCastStarted` (including a queued spell firing) resets the bar to Casting at once, whatever
the current state or fade. Exception: a running success flash keeps playing its 0.25 s over the
new bar, so a queued chain reads as "done → next" without a blank frame.

### 3.1 Casting
- Appears with a 0.06 s fade-in (no slide, the eye must not chase it).
- Fill: `M_UI_BarFill` with `Progress` = `GetCastProgress()` (0 to 1), vertical gradient
  #5FF0E0 (top) → #22B3A6 (55 %) → #138078 (bottom). Linear, no smoothing: the bar shows the truth.
- Spark: 14 x 56 px (6 px above and below the bar), radial white → #C8FFF8 at 80 % → transparent,
  centred on the fill head (`x = Progress * 546`). Hidden in every other state.
- `SpellName`: spell display name. `CastTime`: `elapsed / total`, elapsed with 1 decimal, total with
  2 decimals ("0.6 / 1.75"). Elapsed goes down after a pushback; that is intended.
- Right-align `CastTime` so its right edge never moves (Slate has no tabular figures).

### 3.2 Pushback shards (from D), one burst per hit, no cap
On each `OnCastPushedBack(AmountLost, OldElapsed, NewElapsed)`:
1. The fill jumps to the new progress the same frame.
2. **0 to 0.08 s:** the lost segment (`NewElapsed/CastTime` to `OldElapsed/CastTime`) shows as a
   solid amber block (#F09A3E).
3. **0.08 to 0.70 s:** the block breaks into **N shards**, N = clamp(round(lost px / 40), 3, 12).
   Each shard: parallelogram 18 x 40 px (30 % skew), colour #F09A3E with a #C8641E edge, spread
   evenly over the lost segment. For shard i of N, `u = (i + 0.5) / N − 0.5`:
   - move: x `u * 56 px` ± 6 px random, y `−(90 + random 0..30) px`, ease-out cubic;
   - rotate `u * 160°` ± 15° random; scale 1 → 0.6;
   - opacity 1 until 15 % of the flight, then linear to 0.
4. Frame tint amber for the first 0.45 s of the most recent hit, then back to gold-dim.
5. `PushDelta` shows the **actual** lost time ("−1.5 s", or "−0.8 s" when the floor at 0 s cut it),
   #F09A3E, rises 16 px and fades out over 0.7 s. A new hit restarts the label with its own amount.
6. Bursts are independent: 3 hits in a cast = 3 bursts, overlapping if close. If the pool is full,
   the oldest live shards are recycled.
7. A hit when progress is already 0 s: `AmountLost` = 0 → no shards, no delta, frame still
   flashes amber 0.45 s (the player was hit, nothing was lost).

### 3.3 Interrupted (stun)
- Fill freezes at its progress and recolours: #E2634C → #D9452F (55 %) → #8C2618.
- Frame tint #D9452F. `SpellName`, `CastTime`, spark hidden; `StatusText` = "Interrupted",
  centred, ivory #E8E2D2.
- Hold 1.0 s, fade 0.35 s, then Hidden.

### 3.4 Cancelled (move or jump)
- Fill freezes and recolours: #8A8F93 → #6A6F73.
- Frame **stays gold-dim** (the discreet difference with Interrupted is colour and frame:
  red frame = something happened to me, grey = I chose to move).
- `StatusText` = "Cancelled", centred, muted #8E979C.
- Hold 1.0 s, fade 0.35 s, then Hidden.

### 3.5 Succeeded
- Fill to 100 %, `CastTime` = "1.75 / 1.75".
- `SuccessFlash` #C8FFF8 at 85 % opacity, linear to 0 over 0.25 s.
- Bar holds 0.12 s, then fades out over 0.30 s.

### 3.6 Failed (a cast that could not start)
- No cast bar. The pressed slot flashes its icon to a red tint (#D9452F at 40 %) for 0.15 s.
- No text message in v1 (open question for the Gameplay Programmer: which fail reasons exist; see 7).

---

## 4. Deathbolt action button (`UAbilitySlotWidget`)

| Element | Spec |
| --- | --- |
| Icon | 56 x 56 (64 minus padding 4), rounded 4 px. v1 placeholder: cyan bolt (#C8FFF8 → #3FE0D0 → #0F7F76) on the dark radial background, as in the mockup. Final icon = later art pass, 1 candidate |
| GCD swipe | `M_UI_RadialSwipe`, **clockwise from 12 o'clock**: the dark part (rgba(4, 8, 10, 0.72)) covers the remaining fraction and shrinks clockwise. `Percent` = `GetGCDRemaining() / GetGCDDuration()`. Starts at cast start (canon) |
| Swipe hand | 2 x 46 line, gradient transparent → #C8FFF8, rotated to the swipe edge (`(1 − Percent) * 360°`), visible only while `Percent > 0` |
| Cast highlight | `CastRing` visible while **this** spell is casting: 2 px #3FE0D0 + inner glow (12 px, #3FE0D0 at 60 %) |
| Queued hint | `QueuedRing` visible while **this** spell is the queued spell: 2 px #C9A24A ring, pulsing opacity 0.55 ↔ 1.0 with a 0.6 s period, icon brightness +10 %. Gold = "armed, fires next"; cyan = "firing now". Clears the frame the queued spell starts (the cast ring takes over). When the same spell is casting and queued (Deathbolt into Deathbolt), the gold ring draws over the cyan one |
| Key label | Top-right, Barlow Semi Condensed 600, 15 px (UMG size 11), ivory #E8E2D2, 1 px black shadow. Text = the key currently bound to the slot's Input Action (section 6.3) |
| Pressed | Icon scale 0.94 for 0.08 s (Game Feel Director will refine) |
| Empty slot | Background only, 45 % opacity, no key label |

The GCD (1 s) ends before the Deathbolt cast (1.75 s): the swipe finishes while the cast bar keeps
going. That is the expected read; no GCD line under the bar (designer decision).

---

## 5. Shards: UMG, not Niagara (approach)

- **Decision: pure UMG** for v1 and probably final. A pool of 24 `UImage` shards (two full bursts)
  created in `NativeConstruct` inside `ShardLayer`, all `HitTestInvisible`, collapsed when idle.
- Animated in C++ in `NativeTick` with per-shard state (start time, start x, target offset,
  rotation, scale), not with UMG Animations, because each burst has a different position and width.
- Shard look: one small texture `T_UI_Shard` (white parallelogram with a soft edge), tinted by the
  style colour, or a material `M_UI_Shard` (parallelogram mask, emissive amber) if the Game Feel
  Director wants a glow. Either is assigned in the WBP (`ShardBrush`).
- Why not Niagara: Niagara does not render inside UMG without a third-party plugin, would add a
  render pass for a 2D effect, and would not scale with the UI DPI. Screen-space UMG stays crisp and
  costs 24 quads at most.
- If a world-space echo is ever wanted (amber sparks on the arm when hit), that is a separate
  Niagara system on the character, owned by the Game Feel Director.

---

## 6. C++ vs WBP

### 6.1 C++ (all logic)
Proposed modules (the Technical Director confirms):
- `Plugins/GameSystems/Source/UIKit/`: generic widgets with no gameplay dependency:
  `UUIKitStyle` (data asset, section 8), `UResourceBarWidget`, `UCrosshairWidget`,
  the bar material conventions. Depends on UMG only.
- `Plugins/GameSystems/Source/CastingUI/`: `UCastBarWidget`, `UAbilitySlotWidget`. Depends on
  `Casting` and `UIKit`, and on `EnhancedInput` for the key label. Never on the game module.
- `Source/DarkTouch/UI/`: `UDarkTouchHUDWidget` (assembles the HUD, binds to the pawn).

| Class | Responsibilities |
| --- | --- |
| `UCastBarWidget` | `BindToCastingComponent(UCastingComponent*)`, binds/unbinds delegates (unbind in `NativeDestruct` and on rebind). State machine `ECastBarState { Hidden, Casting, Succeeded, Interrupted, Cancelled }`. `NativeTick` (only while not Hidden): fill progress, time text, spark position, shard pool, fades, frame tint. `BlueprintImplementableEvent`s for cosmetic hooks only: `OnBarStateChanged(ECastBarState)`, `OnPushbackBurst(float AmountLost)` (Game Feel Director plugs sounds or UMG anims; no rules) |
| `UAbilitySlotWidget` | Params: `AbilityId` (or the spell data asset), `InputAction` (`TObjectPtr<UInputAction>`). Binds to the casting component: GCD, cast started/ended (cast ring), queued spell changed (queued ring), failed (red flash). Swipe percent in `NativeTick` only while GCD or cooldown > 0. Key label refresh on construct and on binding change |
| `UCrosshairWidget` | Colour, size, opacity from style. No state in v1 |
| `UResourceBarWidget` | Generic current/max bar: `SetValues(Current, Max)`, damage trail and heal preview. HP binding in the HUD widget |
| `UDarkTouchHUDWidget` | `BindToPawn(APawn*)`: finds `UCastingComponent` and the health component on the pawn, passes them to children. Rebinds on possess |

### 6.2 WBP (layout and assets only)
`WBP_HUD`, `WBP_CastBar`, `WBP_AbilitySlot`, `WBP_Crosshair`, `WBP_ResourceBar` under
`/Game/DarkTouch/UI/Widgets/`. They hold the hierarchy above, brushes, textures, fonts (from the
style asset), and nothing in the Event Graph except optional cosmetic UMG animations triggered by
the BlueprintImplementableEvents. Materials `M_UI_BarFill`, `M_UI_RadialSwipe`, `M_UI_Shard` under
`/Game/DarkTouch/UI/Materials/`, textures under `/Game/DarkTouch/UI/Textures/`, fonts under
`/Game/DarkTouch/UI/Fonts/`.

### 6.3 Key label from the current binding
- The slot owns a `UInputAction*`. The label comes from the Enhanced Input local player subsystem:
  the first key mapped to that action for the current player (`QueryKeysMappedToAction`, or the
  player-mappable key profile in `UEnhancedInputUserSettings` once rebinding exists).
- Text: `FKey::GetDisplayName(false)`, shortened by a small table in the style asset
  (`KeyLabelOverrides`: e.g. `LeftShift` → "Sh", `MiddleMouseButton` → "M3"). Modifier chords
  (Shift + key, canon) display as "S3".
- Refreshed on `NativeConstruct` and whenever the binding changes (user settings applied delegate).
- AZERTY / QWERTY: the label shows what the player's keycap shows. Deathbolt on the number-row key 3
  displays "3" on both layouts. How physical keys are mapped is the Gameplay Programmer's call (7).
- Built (round 2): on a French AZERTY keyboard the number-row 3 sends `Quote`, so the engine name would be `"`.
  The HUD asks the game for the keycap text (`ADTPlayerCharacter::GetKeycapLabel(Key)` -> "3") and passes it to
  the slot (`UAbilitySlotWidget::SetKeyBindingWithLabel(Key, bShift, KeycapText)`, generic: the slot never knows
  layouts). The style's `KeyLabelOverrides` still win ("Sh", "M3"). Labels refresh on the character's
  `OnControlsRebuilt` (keyboard layout switched while playing).

---

## 7. Data needed from the casting component (request to the Gameplay Programmer)

Names are proposals; the Gameplay Programmer owns the final API and I will adapt. All delegates
`BlueprintAssignable` dynamic multicast.

**Spell display data** (from the ability data asset, not the component): `DisplayName` (FText),
`Icon` (`TSoftObjectPtr<UTexture2D>`), `CastTime` (float, after modifiers). The bar needs them at
cast start, so either the delegate passes the data asset or a struct.

| Delegate | Payload | UI use |
| --- | --- | --- |
| `OnCastStarted` | spell (data asset or id + display struct), `CastDuration` | Casting state, name, icon, total time; cast ring on its slot |
| `OnCastPushedBack` | `AmountLost` (actual, after the 0 s floor), `OldElapsed`, `NewElapsed` (or `NewRemaining`) | shard burst, delta label |
| `OnCastSucceeded` | spell | success flash |
| `OnCastCancelled` | spell, `ECastCancelReason { Moved, Jumped, Manual, ... }` | grey Cancelled |
| `OnCastInterrupted` | spell, source (stun) | red Interrupted |
| `OnCastFailed` | spell, `ECastFailReason { OnGCD, OnCooldown, Moving, Stunned, NoTarget, ... }` | red flash on the slot |
| `OnGCDStarted` | `Duration`, start time | swipe start (duration can be 0.75 s under Power of Below) |
| `OnQueuedSpellChanged` | new queued spell or none | gold queued ring |

| Getter (`BlueprintPure`, const) | UI use |
| --- | --- |
| `IsCasting()`, `GetCurrentSpell()` | resync on bind (HUD created mid-cast) |
| `GetCastProgress()` 0..1 | fill, spark |
| `GetCastElapsed()`, `GetCastRemaining()`, `GetCastDuration()` | time text |
| `GetGCDRemaining()`, `GetGCDDuration()` | swipe |
| `GetQueuedSpell()` | resync of the queued ring |
| `GetCooldownRemaining(spell)` | swipe for spells with a cooldown (Hunger 10 s, later) |

Health component (v1 HP bar): `OnHealthChanged(Old, New, Max)`, `GetHealth()`, `GetMaxHealth()`.

---

## 8. Values exposed to the designer

Everything below is `UPROPERTY(EditAnywhere)` and editable in the class defaults of the WBP
(or in the style asset for colours and fonts). Defaults = the validated values above.

**On `UCastBarWidget` (WBP_CastBar class defaults):**
`FadeInTime` 0.06 · `SuccessFlashTime` 0.25 · `SuccessHoldTime` 0.12 · `SuccessFadeTime` 0.30 ·
`InterruptedHoldTime` 1.0 · `CancelledHoldTime` 1.0 · `EndFadeTime` 0.35 ·
`PushFlashTime` 0.08 · `PushBurstTime` 0.62 · `PushFrameTintTime` 0.45 · `ShardPixelsPerShard` 40 ·
`ShardMin` 3 · `ShardMax` 12 · `ShardPoolSize` 24 · `ShardRise` 90 (+ `ShardRiseRandom` 30) ·
`ShardSpread` 56 · `ShardSpin` 160° · `ShardEndScale` 0.6 · `ShakeAmplitude` **0** (D's shake, off by
default: the designer kept the shards only; set it to ~9 px to try it) · `bShowCastTime` true ·
`TimeFormat` ("elapsed / total" or "remaining") · `StatusInterruptedText`, `StatusCancelledText`
(FText, localisable).

**On `UAbilitySlotWidget`:** `QueuedPulsePeriod` 0.6 · `QueuedPulseMinOpacity` 0.55 ·
`PressScale` 0.94 · `PressTime` 0.08 · `FailFlashTime` 0.15 · `bShowSwipeHand` true · `bShowKeyLabel` true.

**On `UCrosshairWidget`:** `RingDiameter` 28 · `RingThickness` 2 · `DotSize` 4 · `Opacity` 0.75 (ring), 1 (dot).

**On `UResourceBarWidget`:** `TrailHoldTime` 0.35 · `TrailDrainTime` 0.45 · `HealFlashTime` 0.3 · `bShowValueText` true.

**On `UDarkTouchHUDWidget` (WBP_HUD class defaults):** `HealthBarOffset` (0, -82) · `CastBarOffset` (0, -236) ·
`ActionBarOffset` (0, -134).

**On `DA_OverheadBar_Enemy` (`UOverheadBarConfig`, section 12):** `BarSize` 120 x 12 · `HeightOffset` 125 cm ·
`MaxVisibleDistance` 3000 cm · `bHideWhenDead` true · `bShowValueText` false · `WidgetClass` WBP_OverheadBar.

**On `UUIKitStyle` (`DA_DarkTouchUIStyle`):** every colour of [`ui_spec.md`](ui_spec.md), the four
fonts, the frame brushes, `KeyLabelOverrides`. A reskin replaces this one asset.

**Project settings:** DPI curve (section 9) and, later, a player "UI scale" option multiplying it.

---

## 9. Scaling

- Project Settings → User Interface → **DPI Scaling Rule: Shortest Side**, curve linear through
  (720, 0.667), (1080, 1.0), (1440, 1.333), (2160, 2.0). All sizes in this spec are at scale 1.0.
- Smallest text (key label 15 px) is 10 px at 720p: still readable; nothing below 720p is supported.
- **Font size conversion:** Slate font sizes are points at 96 DPI, so **UMG size = CSS px × 0.75**
  (22 px → 16.5, 20 → 15, 24 → 18, 15 → 11). Sizes in this spec are CSS px from the mockup.
- Frames are 9-slice brushes (margin 0.25) so they stay 2 px at any size.

## 10. Crosshair

- Placed at `DA_AimingConfig.CrosshairScreenPosition` (screen fraction, now (0.36, 0.35): above the
  character's head, W1-UI-16). The AimingComponent owns that position and the aim ray goes from the camera
  through it; the HUD only listens (`OnCrosshairScreenPositionChanged`). Never hidden during a cast.
- Ring 28 px, 2 px stroke, ivory #E8E2D2 at 75 %; dot 4 px, ivory at 100 %; both with a 1 px black
  outline at 60 % so it reads over cyan and amber effects and bright ground.
- No hit marker, no target-assist state in v1 (the raw / soft-target switch has no UI decided; I
  will propose one with the soft-target prototype, not before).

## 11. HP bar (v1, not yet through a mockup round)

- 330 x 34, bottom-centre anchored at (0, -82): below the action bar with the 18 px block gap (W1-UI-16). Fill vertical gradient #B3243A → #7E1426 → #4F0C18 (a crimson, kept apart
  from the interrupt red-orange #D9452F). Frame #6E5728 2 px.
- `ValueText` "1000 / 1000", Barlow Semi Condensed 600, 18 px (UMG 13.5), centred, ivory, black
  shadow. HP values are whole numbers (canon).
- Damage: the fill drops at once; the lost part stays as an ivory trail (#E8E2D2 at 80 %), holds
  0.35 s, drains over 0.45 s. Heal (Hunger, Reap): the gain flashes #C8FFF8 for 0.3 s.
- No regeneration (canon), so no regen tick display.
- Replaced by the HUD frame round (HP, Spirit, Souls) when that screen comes up.

## 12. Enemy HP bar above the head (v1, W1-UI-16)

- A world widget: `UOverheadBarComponent` (UIKit, a `UWidgetComponent` in **screen space**), so the bar keeps
  its pixel size at any distance and stays readable in a busy fight. Bottom-centre of the bar on the anchor point.
- Widget `WBP_OverheadBar` (thin WBP of `UResourceBarWidget`, style `DA_DarkTouchUIStyle`): 120 x 12, same
  crimson HP fill, background, 2 px gold-dim frame and damage trail (0.35 s hold, 0.45 s drain) as the player
  bar; no value text.
- Numbers in `DA_OverheadBar_Enemy`: height 125 cm above the actor's root (capsule centre: about 35 cm above
  the head of a mannequin-sized body), hidden beyond 3000 cm from the camera, hidden while dead.
- Training dummy: the bar follows `OnHealthChanged`, hides on `OnDeath`, comes back full on `OnRevived`
  (instant, no trail).
- The provisional "Target ... HP" text line now shows only with `DA_PlayerConfig.bShowDebugHUD`.
- Not decided yet (open-questions.md, enemy health bars): how the rank colour shows, whether the name shows,
  and when bars are visible without Alt. v1 shows every bar within range. Elite gold outline and rank come with
  the enemy round.
