# Casting (GameSystems plugin module)

Casts spells for an actor: cast times, global cooldown (GCD), per-spell cooldowns, pushback on hit,
cancel (movement / jump), interrupt (stun), and a WoW-style spell queue. Reusable: no game code inside.

## Plug it into a project
1. Enable the `GameSystems` plugin; add `"Casting"` (and `"GameplayTags"`) to your module's dependencies.
2. Add a `UCastingComponent` to the caster and give it a `UCastingConfig` asset.
3. Make one `USpellDefinition` asset per spell. For what the spell does, subclass `USpellEffect`
   (a data asset) in your game module, override `Execute`, and put the effect asset in the spell.
4. From your input / AI code call:
   - `TryCast(Spell, OutFailReason)` to cast,
   - `NotifyHit()` on each hit taken (pushback),
   - `SetMovementInputActive(bool)` while the caster has movement input, `NotifyJumped()` on jump,
   - `InterruptCast(Tag)` for stuns, `SetCastingBlocked(bool)` while stunned or dead.
   - `ResetCooldowns()` (debug, tests): every spell ready, charges full, no GCD.
5. Optional: `UActionBarLayout` maps action slots to spells. `UActionBarComponent` holds a character's bar during play (starts from a layout, `SwapSlots` moves spells, the asset is never changed).

## Rules (all numbers in data)
| Rule | Where |
| --- | --- |
| GCD duration (default), started at the beginning of the cast | `UCastingConfig::GlobalCooldown` |
| Per-spell GCD duration (e.g. a 0.5 s GCD) | `USpellDefinition::bOverrideGlobalCooldown` + `GlobalCooldownOverride` |
| Each hit pushes the cast back; no cap; progress stops at 0 | `UCastingConfig::PushbackPerHit` |
| Spell queue window (before the end of the GCD or the cast) | `UCastingConfig::SpellQueueWindow` |
| Cast time, cooldown, GCD flags, castable while moving | `USpellDefinition` |
| Off-GCD spells (generic option): `bTriggersGlobalCooldown=false`, `bCastableDuringGlobalCooldown=true`, `bCastableDuringOtherCast=true` (instant only) | `USpellDefinition` |
| A spell with a cost needs the owner's `ICastCostPayer` (checked at start and at fire, paid at fire); `bVariableCost`: the payer prices it on each cast (e.g. by its target), even with `ResourceCost` 0 | `USpellDefinition::ResourceCost`, `bVariableCost` |

Moving or jumping cancels a cast that is not `bCastableWhileMoving` (Cancelled, distinct from Interrupted).
Instant spells (cast time 0) are always castable while moving; the flag only matters for cast-time spells.
Cancel, interrupt and block empty the spell queue.

- **Casting boosts** (`SetBoost(Source, FCastingBoost)`, `ClearBoost(Source)`): a temporary change of the rules, e.g. an
  offensive cooldown. `CastTimeScale` multiplies cast times, `MaxGlobalCooldown` caps the GCD (a spell with a shorter one
  keeps its own), `InstantResourceTag` makes every spell that costs that resource instant (so castable while moving),
  `RechargeOverrides` replaces a spell's cooldown / charge recharge (a running one is brought in). Several boosts can be on;
  read the result with `GetEffectiveCastTime`, `IsInstantNow`, `CanCastWhileMovingNow`, `GetEffectiveCooldown`,
  `GetEffectiveGlobalCooldown`.

## Events (BlueprintAssignable)
`OnCastStarted(Spell, CastTime)`, `OnCastPushedBack(Spell, AmountLost, OldElapsed, NewElapsed)`,
`OnSpellFiring(Spell)` (just before the effect runs: turn the caster toward the aim here),
`OnCastSucceeded(Spell)` (after the effect), `OnCastCancelled(Spell, Reason)`, `OnCastInterrupted(Spell, Reason)`,
`OnCastFailed(Spell, Reason)`, `OnGCDStarted(Duration)`, `OnCooldownStarted(Spell, Duration)`,
`OnQueuedSpellChanged(QueuedSpell or null)`.

## Queries (BlueprintPure)
`IsCasting`, `GetCurrentSpell`, `GetCastProgress` (0..1), `GetCastElapsed`, `GetCastRemaining`,
`GetCastDuration`, `GetGCDRemaining`, `GetGCDDuration`, `GetCooldownRemaining(Spell)`, `GetQueuedSpell`,
`IsCastingBlocked`, `GetLastCastEndReason`, `GetLastCastEndSpell`, `GetFiredSpellCount`.

## Gameplay Tags (`CastingTags.h`)
End reasons: `Casting.End.Succeeded`, `Casting.End.Cancelled.Movement`, `Casting.End.Cancelled.Jump`,
`Casting.End.Cancelled.Manual`, `Casting.End.Interrupted`, `Casting.End.Interrupted.Stun`.
Fail reasons: `Casting.Fail.Invalid`, `Casting.Fail.Blocked`, `Casting.Fail.Cooldown`,
`Casting.Fail.GlobalCooldown`, `Casting.Fail.AlreadyCasting`, `Casting.Fail.Moving`.

## Tests
`GameSystems.Casting.*` (automation). The component's clock is advanced by `AdvanceTime`, so tests need no world.

## Dependencies
Core, CoreUObject, Engine, GameplayTags.
