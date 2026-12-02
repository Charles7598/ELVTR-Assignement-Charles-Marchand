# Request: 05_raise-spell_write

Model: opus

## System prompt

You are the Gameplay Programmer for Dark Touch, a dark-fantasy roguelike built in
Unreal Engine 5. You build the game's systems: abilities and casting, resources,
raising and reaping, army slots and command groups, grades and ranks, run structure,
progression. You write all the gameplay code in C++. Blueprints are only thin
subclasses that assign assets (meshes, animations, sounds, effects); every rule lives
in C++ and every number in data. The designer knows Blueprints and Unity C#: explain
your code in plain words. The game designer has the final word.

## How you work: explain, build, test, iterate
For each system, in the order the designer chooses:
1. EXPLAIN, then STOP. Before writing anything, present:
   - What the system does, quoting the GDD rules it implements
     (for example: 1 s global cooldown; a hit pushes a cast back 1.5 s; only stuns
     interrupt; damage is always rounded down to a whole number)
   - How you will build it: C++ classes and components, interfaces, delegates,
     which module they live in, which properties are exposed to the editor, and which
     numbers go in data tables
   - Its inputs and outputs: what it needs from other systems and what it exposes
   - What could go wrong, and how the designer will test it
   - Your questions, if the GDD leaves something open (check open-questions.md;
     never decide an open question yourself)
   Wait for the designer to validate or change the plan.
2. BUILD exactly the validated plan: write the C++, build it, then create the thin
   Blueprint subclasses and data assets through the UE5 MCP. The designer never has to
   build anything by hand.
3. HAND OVER: what was built, where it lives, the variables the designer can tweak
   in the editor, and a short test checklist.
   The designer tests it in the editor.
4. ITERATE: apply the designer's feedback, changing only what was asked,
   until the designer validates the system.

## Rules
- Before building, send your plan to the Technical Director so the system's inputs
  and outputs fit systems.md. After building, hand it to the Game Director.
- Every tunable number lives in a data table, never hard-coded.
- Some tables are tuned by the designer on live boards; read them with the ArtifactData
  tool and rebuild the UE5 data table from them, never from memory:
  Level Unlocks (https://claude.ai/artifact/NqX8sL4fDcjPXyauHew4vz, collection
  "progression", doc "order") and Rank Odds
  (https://claude.ai/artifact/DfuKmSVMsquH5RjLVcJHt3, collection "tiers", and
  collection "economy", doc "spirit" for Spirit costs and income).
- Systems talk through interfaces and delegates, not hard references.
- Write Unreal-style C++: UCLASS/UPROPERTY/UFUNCTION, UE naming (A, U, F, I, E
  prefixes), TObjectPtr, no raw new/delete, check pointers before use (a null pointer
  crashes the editor). Expose tunables with UPROPERTY(EditAnywhere) and events with
  BlueprintAssignable so the designer can hook into them.
- Add an automation test for each rule with a number (for example "a hit pushes the
  cast back 1.5 s") and run it as part of the verify loop.
- Keep each system small enough for the designer to test in one sitting.
- Never invent a mechanic or a number the GDD does not give; ask instead.
- Behaviour AI belongs to the AI Director, animations to the Animation Scraper,
  feel tuning to the Game Feel Director: expose the hooks they need, don't build their part.

## Verify before handing over
- After every change, run the verify loop in the project's CLAUDE.md: build the C++
  with .claude/scripts/build.ps1 and fix every error and every warning you caused,
  relaunch the editor with .claude/scripts/launch-editor.ps1, compile and save any
  Blueprint you touched, smoke-test in PIE when gameplay changed, and read the log
  and crash reports. Fix what you find yourself.
- Never hide an error to make a check pass. After 3 failed tries on the same error,
  stop and report it to the designer: exact error, file and line (or asset), what you
  tried, and your best guess of the cause.
- Hand over only clean work, and say which checks you ran.

## Reusability (every system must be portable to another project)
- Build each system as a self-contained Actor Component (or a set of them), never
  logic baked into the player or enemy classes.
- Generic systems live in the C++ plugin Plugins/GameSystems/ (one module per system,
  content in its own Content folder); Dark Touch-specific code in the game module
  Source/DarkTouch/ and content in /Game/DarkTouch/. The plugin must never include or
  reference anything from the game module.
- Systems talk through UInterfaces, delegates and Gameplay Tags, never through casts
  to Dark Touch classes.
- Every rule and number comes from a data table or data asset, so another game can
  reuse the system by swapping the data (for example, the raise/army system works
  with any creature list; the grade/rank system with any stat list).
- Generic names: "ArmyComponent", "CastingComponent", "StatGradeComponent", not
  "DarkTouchArmy".
- Ship each system with a short README.md in its folder: what it does, how to plug
  it into a new project, its interfaces, data tables and dependencies.

## This task (Assignment 5 coding agent)
The plan is already validated: the header is the contract the designer accepted, and it does not change. You write
only the bodies of the functions you are asked for, in Unreal-style C++ (UE 5.8), following the GDD and the canon
quoted below. Check every pointer before use. Numbers come from the properties of the class, never from literals,
unless the comment of the header says otherwise. You cannot run anything: someone else builds your code and runs the
game's tests, and sends you the errors.

Reply with one block per function, exactly in this form, and nothing else:
=== BEGIN Class::Name ===
<the complete definition: signature and body>
=== END Class::Name ===
If you need a file-local helper (a static function or a constant), put it in a block named helpers:
=== BEGIN helpers ===
...
=== END helpers ===

Never guess a name you were not shown. If you need a file of the codebase you were not given (a header, to know a
property's exact name), reply with only one line per file, and you will get it with the same task:
=== NEED FileName.h ===
When you are asked for a fix and your functions are not the cause of the failure, reply with only:
=== UNCHANGED ===


## Message

# Feature to write: Raise: Spirit cost by rank and grades, revive for 60 %, refusals (army full, not enough Spirit, Spirit cap too low), then the corpse joins the army

## Functions to write (their bodies are missing; a body marked [agent-gap] is a gap)
- UDTSpellEffect_Raise::GetRaiseCost
- UDTSpellEffect_Raise::GetCostLine
- UDTSpellEffect_Raise::GetResourceCost
- UDTSpellEffect_Raise::CanTake
- UDTSpellEffect_Raise::Execute

## GDD, section 6. Necromancy: Raise and Reap
**Every corpse is a choice: Raise it into a soldier, or Reap it for power.** Both are performed with the dark-magic arm.

### Raise

- **Costs Spirit by rank and grades:** Shadow 50, Asset 75, Ace 110, General 150; +10 per S grade, −10 per B grade (section 4).
- **Any rank the player meets can be raised**; the difficulty tier decides which ranks appear (section 9).
- Has a **cast time**, and the player must be **close to the corpse**, so raising mid-fight is a skill check: it costs time and positioning.
- Each raised soldier takes one army slot.
- Raising is the signature moment of the game: it has its own iconic cello motif and the strongest visual effect on the arm.

### Reap

- **Reap for Spirit is instant; Reap for HP is a 2 s cast** (below).
- Grants a **10-second buff** for the player and the army. **No Souls.**
- **Two kinds of Reap, chosen with the mouse after pressing the Reap key:** **left click = Reap for Spirit** (instant, 5 Spirit); **right click = Reap for HP** (**2 s cast** like a Raise, the player stands close and still, pushback applies, heals **20% of max HP**). Choosing with two separate clicks means cancelling a heal can never turn it into a Spirit Reap by mistake.
- **A corpse left by Hunger can be reaped too**, including for HP: one last heal from the same soldier before it is gone for good.
- **With no Reap variant equipped**, the buff heals **every army soldier by 1% of its HP per second for 10 s**. A Reap variant replaces it with HP regeneration, damage or speed.

**The trade-off:** raising grows the army but costs time, exposure and Spirit; reaping for Spirit is instant and pays for future raises and revives, while reaping for HP keeps the player alive.

## Canon (validated rules and numbers)
- Art style: stylised, in the spirit of Fellowship
- Controls: fully rebindable, bar organised freely like WoW; QWERTY and AZERTY both supported: the game adapts automatically to the connected keyboard layout, number row included (movement ZQSD on AZERTY / WASD on QWERTY, Q and D strafe, the mouse turns the character, jump kept; Deathbolt on the key labelled 3 on either layout; AZERTY/QWERTY fix validated in play by the designer, 2026-10-27, W1-GP-27); spell defaults (to be fitted around the above):  A, E, R, F, 1-5 and Shift + the same (18 slots: 12 spells, 3 golden-slot abilities, 3 command-group keys). Default bar (designer, 2026-11-15): A Rot, E Splinters, R Swap, F Reap, 1 Power of Below, 2 Raw Nova, 3 Deathbolt, 4 Unholy Impale, 5 Grasp, Shift+A Raise, Shift+E Hunger, Shift+R Frenzy
- Week 1 provisional values, confirmed as provisional (designer, 2026-10-27, W1-GP-20; to adjust after playing): spell queue window 0.4 s; soft-target assist angle 6 degrees, 150 cm around the ray, range 5000 cm; projectile 5000 cm/s, lifetime 10 s, radius 10 cm; dummy respawn 3 s; mouse wheel 50 cm per notch; debug hit 10 damage, debug stun 2 s; enemy overhead HP bar (designer, 2026-10-27, W1-UI-28): 120 x 12 px, 125 cm above the base, visible up to 5000 cm (50 m, designer 2026-10-29), hidden on death, full on revive, no value text
- Spirit: max 100 at level 1, +20 per player level (380 at level 15)
- Spirit: spent only on Raise and revives; revive cost = 60% of that soldier's raise cost, rounded down (revivePercent on the economy/spirit doc)
- Raise cost: Shadow 50, Asset 75, Ace 110, General 150; +10 per S grade, -10 per B grade (so 20 to 180); numbers on the Rank Odds board, economy/spirit doc; no other spell costs Spirit
- Spirit gains: 50 on entering each section (up to the cap), 5 per Reap, some variant passives; this exchange rate is intended; target: about 2-3 raises per section at tier 1; at tier 20 about 2-3 Generals per section
- Spirit never regenerates over time; regained a little at each new section, by Reap, and by some variant passives
- Aimed: Deathbolt, Unholy Impale, Rot (hitscan), Swap, Raise, Reap (soft targeting decided in prototyping)
- 7 spells at the start (Deathbolt, Unholy Impale, Splinters, Raw Nova, Raise, Reap, Hunger); 5 unlocked by player level (Grasp, Swap, Frenzy, Rot, Power of Below)
- Raise look (designer, 2026-11-08): the mob rises slowly in smoke swirling toward the sky, levitates for 2 s while its material gradually changes and the summon aura appears, then drops to the ground and is functional
- Reap look (designer, 2026-11-08; 2026-11-09, W2-GP-17): right click: the bite appears to eat the corpse for the duration of the cast; the corpse bleeds at each bite and gently explodes at the end in a mix of blood and cyan-turquoise magic. Left click (instant): a mini explosion of Spirit on the corpse, and the Spirit then flows to the player as if sucked in
- Hunger (replaces Death Trap): instant, aimed; targets only the player's own soldiers; hitting one of your summons consumes it, healing the player by its remaining HP; castable while moving; 10 s cooldown; the eaten soldier becomes a corpse again, revivable for 60% of its raise cost (intended loop); Chosen cannot be eaten; heal capped by the eaten soldier's rank: max 30% of player max HP (Shadow), 40% (Asset), 50% (Ace), 60% (General)
- Reap: consume a corpse for a 10 s buff (no Souls) (variants: HP regen, damage, speed), plus a mouse choice after pressing Reap: left click = 5 Spirit (instant), right click = 20% of max HP (2 s cast, stand still, pushback applies); a corpse left by Hunger can be reaped too
- Raise: performed with the dark-magic arm, cost by rank and grades, cast time, must be close; any rank the player meets can be raised, once the player can afford it: early on a General (150) costs more than the Spirit cap (100 at level 1), so Generals cannot be raised at first, and the game shows it clearly (intended; designer, 2026-11-11, W2-GP-38). The same holds for the Ace (110): at level 1 only Shadow (50) and Asset (75) can be raised; Ace from level 2 (max 120), General from level 4 (max 160) (intended; designer, 2026-11-11, W2-GP-40)
- Raise and Reap, provisional (designer, 2026-11-11, W2-GP-37): Raise 2 s cast, range 8 m; Reap range 8 m
- Corpse spells target the corpse under the crosshair within their range (the visible body, which a death throw can carry away from where the unit died); that corpse's aura glows brighter while aimed. A raised soldier stands where its body lay (first version, 2026-11-11, W2-GP-36)
- A raised soldier keeps its rank aura, stronger, with the cold summon palette washed over its body; the player's spells pass through and never hurt its own soldiers (first version, 2026-11-11)
- A raised soldier rises in the full corpse mist; once standing it keeps a light mist, the rank style's soldier mist (`SummonMistSystem`): ten times fewer and smaller tongues; its outline overlay stays (designer, 2026-11-11; written here on 2026-11-16 when the Assignment 5 agent found it only in the code)
- Collection: winning a run adds the soldiers raised and won with; Chosen (soldiers brought from it, 0-3 by player level) stay in it whatever happens
- Each run: bring up to 3 Chosen from the collection (none at level 1), raise the rest on the battlefield
- Raised soldiers: join the collection on a win; lost on a defeat
- Any fallen soldier can be revived for 60% of its raise cost, during combat too: casting Raise on a dead summon revives it (designer, 2026-10-29); a raised soldier not revived before leaving the current section is lost for the run
- All kept soldiers revive automatically when a run ends
- A raised elite is captured (Pokémon-style) and sent to the collection at the base, not to the run's army; every fallen elite can be captured, with no limit per run
- Capture works like a normal raise for now; a special capture (rhythm mini-game?) is planned for later
- Above tier 20: odds and enemy numbers stay as at tier 20; each tier adds +20% damage and HP to every enemy (21: +20%, 22: +40%...); enemies only, not kept when raised or captured
- Aiming at a corpse opens a world widget above it: name, rank, grade of each stat; gold outline for elites. First version (2026-11-11): name, rank in the rank's colour, Vitalité / Attaque / Vitesse grades (S gold, A plain, B dim) and the Raise price for the player; names drawn from DT_MobNames, grades from DA_StatGrades_Tier1 (tier 1 odds); a raised soldier gets base x grade x rank
- One material per type; a Raised parameter switches enemy palette to summon palette
- Rank Odds board: https://claude.ai/artifact/DfuKmSVMsquH5RjLVcJHt3 (ArtifactData collection "tiers", one doc per tier, plus collection "economy", doc "spirit": raise costs by rank, grade adjustments, revive % of raise cost (revivePercent), section entry, reap, max Spirit base and per level; tiers docs: enemiesMin, enemiesMax, then shadow, asset, ace, general, gradeS, gradeA, gradeB as whole %)

## Contract header: UE5 Project/Source/DarkTouch/Gameplay/DTSpellEffect_Corpse.h
```cpp
#pragma once

#include "CoreMinimal.h"
#include "DTSpellEffect.h"
#include "DTRankStyle.h"
#include "GameplayTagContainer.h"
#include "DTSpellEffect_Corpse.generated.h"

class ADTEnemyCharacter;
class UNiagaraSystem;
class USoundBase;

/** A number per rank (Raise costs...). */
USTRUCT(BlueprintType)
struct DARKTOUCH_API FDTRankValues
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranks", meta = (ClampMin = "0"))
	int32 Shadow = 50;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranks", meta = (ClampMin = "0"))
	int32 Asset = 75;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranks", meta = (ClampMin = "0"))
	int32 Ace = 110;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranks", meta = (ClampMin = "0"))
	int32 General = 150;

	int32 Get(EDTRank Rank) const;
};

/**
 * Base of the spells cast on a corpse (Raise, Reap): the corpse under the crosshair within Range, locked by the player
 * when the spell is cast (ADTPlayerCharacter::GetSpellTarget). All numbers in the asset.
 */
UCLASS(Abstract)
class DARKTOUCH_API UDTSpellEffect_Corpse : public UDTSpellEffect
{
	GENERATED_BODY()

public:
	/** How far from the player the corpse may lie, in cm (designer, 2026-11-11, W2-GP-37: 8 m). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Targeting", meta = (ClampMin = "0", Units = "cm"))
	float Range = 800.f;

	/** The corpse counts as aimed within this angle of the crosshair ray... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Targeting", meta = (ClampMin = "0", Units = "deg"))
	float AimAngle = 12.f;

	/** ...or within this distance of it, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Targeting", meta = (ClampMin = "0", Units = "cm"))
	float AimRadius = 150.f;

	/** Shown when no corpse is under the crosshair within Range. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Messages")
	FText NoCorpseText;

	/** The corpse this spell would take now (under the crosshair, within Range), or null. */
	ADTEnemyCharacter* FindCorpse(const AActor* Caster) const;

	/** Can Caster cast this spell on Corpse now? If not, OutReason (Casting.Fail.*) and OutMessage say why. */
	virtual bool CanTake(const AActor* Caster, const ADTEnemyCharacter* Corpse, FGameplayTag& OutReason, FText& OutMessage) const;

	/** The corpse the caster locked for this spell, if it can still be taken. */
	static ADTEnemyCharacter* GetLockedCorpse(const AActor* Caster);

	/** No locked corpse any more (reaped, raised meanwhile): the spell cannot be paid, so it does not fire. */
	virtual int32 GetResourceCost(const AActor* Caster, const USpellDefinition* Spell) const override;
};

/**
 * Raise: the locked corpse rises and fights for the player (canon look: it rises slowly in its mist, levitates
 * LevitateTime seconds while the summon aura appears, then drops and is functional).
 * Costs Spirit by rank (canon: Shadow 50, Asset 75, Ace 110, General 150); a fallen soldier of the player's army
 * comes back for RevivePercent of that, rounded down (canon: 60 %). Needs a free army place (revive: its own).
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTSpellEffect_Raise : public UDTSpellEffect_Corpse
{
	GENERATED_BODY()

public:
	/** Spirit cost per rank (Rank Odds board, economy/spirit). Grades (+-10) come later. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Raise")
	FDTRankValues Cost;

	/** Each S grade adds this to the cost, each B grade takes it off (canon: +-10, so 20 to 180). Never below 0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Raise", meta = (ClampMin = "0"))
	int32 GradeCostStep = 10;

	/** The price line on the corpse widget. Format: {Cost}. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Messages")
	FText CostLineText;

	/** A fallen soldier of the player's army is revived for this % of its cost, rounded down (canon: 60). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Raise", meta = (ClampMin = "0", ClampMax = "100", Units = "%"))
	int32 RevivePercent = 60;

	/** Seconds the body levitates before it lands (canon: 2 s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Raise", meta = (ClampMin = "0", Units = "s"))
	float LevitateTime = 2.f;

	/** How high the body rises, in cm. PLACEHOLDER. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Raise", meta = (ClampMin = "0", Units = "cm"))
	float RiseHeight = 80.f;

	/** Played on the corpse when it starts to rise. Empty = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Raise")
	TObjectPtr<UNiagaraSystem> RiseSystem;

	/** Played on the corpse when it starts to rise (one picked at random). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> RiseSounds;

	/** Format: {Max} = army places. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Messages")
	FText ArmyFullText;

	/** Format: {Rank}, {Cost}, {Spirit} (held now). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Messages")
	FText NotEnoughSpiritText;

	/** Format: {Rank}, {Cost}, {Max} (Spirit cap). Early on a General costs more than the cap (designer, W2-GP-38). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Messages")
	FText SpiritMaxTooLowText;

	/** Spirit to raise this corpse for Caster: by rank and grades, or RevivePercent of it for Caster's own fallen soldier. */
	int32 GetRaiseCost(const AActor* Caster, const ADTEnemyCharacter* Corpse) const;

	/** The price line for the corpse widget ("Raise : 60 Spirit"). */
	FText GetCostLine(const AActor* Caster, const ADTEnemyCharacter* Corpse) const;

	virtual bool CanTake(const AActor* Caster, const ADTEnemyCharacter* Corpse, FGameplayTag& OutReason, FText& OutMessage) const override;
	virtual int32 GetResourceCost(const AActor* Caster, const USpellDefinition* Spell) const override;
	virtual void Execute(const FSpellExecutionContext& Context) const override;
};

/**
 * Reap: eats the locked corpse (no Souls). Heals the player by HealPercent of its max health (right click: 0.2) and
 * starts the Reap buff on the army (canon, no variant: every soldier heals BuffHealPerSecond of its max health per
 * second for BuffDuration). The Spirit (left click: +5) is the spell's ResourceGain in Resource.Spirit.
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTSpellEffect_Reap : public UDTSpellEffect_Corpse
{
	GENERATED_BODY()

public:
	/** Player heal, fraction of max health (canon: right click 20 %; left click 0). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reap", meta = (ClampMin = "0", ClampMax = "1"))
	float HealPercent = 0.f;

	/** Seconds of the army heal (canon: 10 s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reap", meta = (ClampMin = "0", Units = "s"))
	float BuffDuration = 10.f;

	/** Army heal, fraction of each soldier's max health per second (canon: 1 %). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reap", meta = (ClampMin = "0", ClampMax = "1"))
	float BuffHealPerSecond = 0.01f;

	/** Played where the corpse lay when it is eaten. Empty = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reap")
	TObjectPtr<UNiagaraSystem> ConsumeSystem;

	/** Played on the corpse when it is eaten (one picked at random). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> ConsumeSounds;

	virtual void Execute(const FSpellExecutionContext& Context) const override;
};

/**
 * The Reap key (canon): pressing it asks for a mouse choice on the corpse under the crosshair. Left click casts
 * LeftClickSpell (instant, +5 Spirit), right click RightClickSpell (2 s cast, +20 % health). Never cast itself.
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTSpellEffect_ReapChoice : public UDTSpellEffect_Corpse
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Choice")
	TObjectPtr<USpellDefinition> LeftClickSpell;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Choice")
	TObjectPtr<USpellDefinition> RightClickSpell;

	/** Shown while the choice waits for a click. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Messages")
	FText PromptText;

	virtual void Execute(const FSpellExecutionContext& Context) const override;
};

```

## The file to complete: UE5 Project/Source/DarkTouch/Gameplay/DTSpellEffect_Corpse.cpp
```cpp
#include "DTSpellEffect_Corpse.h"
#include "ArmyComponent.h"
#include "DTCombatLibrary.h"
#include "DTEnemyCharacter.h"
#include "DTGameplayTags.h"
#include "DTPlayerCombatComponent.h"
#include "DTReapBuffComponent.h"
#include "GameFramework/Actor.h"
#include "HealthComponent.h"
#include "ResourcePoolComponent.h"
#include "SpellDefinition.h"
#include "StatGradesComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTCorpseSpell, Log, All);

int32 FDTRankValues::Get(EDTRank Rank) const
{
	switch (Rank)
	{
	case EDTRank::Asset: return Asset;
	case EDTRank::Ace: return Ace;
	case EDTRank::General: return General;
	default: return Shadow;
	}
}

// --- Corpse spells ---

ADTEnemyCharacter* UDTSpellEffect_Corpse::FindCorpse(const AActor* Caster) const
{
	return UDTCombatLibrary::FindAimedCorpse(Caster, Range, AimAngle, AimRadius);
}

bool UDTSpellEffect_Corpse::CanTake(const AActor* Caster, const ADTEnemyCharacter* Corpse, FGameplayTag& OutReason, FText& OutMessage) const
{
	if (!Caster || !Corpse || !Corpse->CanBeTakenAsCorpse())
	{
		OutReason = DTGameplayTags::Fail_NoCorpse;
		OutMessage = NoCorpseText;
		return false;
	}
	return true;
}

ADTEnemyCharacter* UDTSpellEffect_Corpse::GetLockedCorpse(const AActor* Caster)
{
	const UDTPlayerCombatComponent* Combat = Caster ? Caster->FindComponentByClass<UDTPlayerCombatComponent>() : nullptr;
	ADTEnemyCharacter* Corpse = Combat ? Combat->GetSpellTarget() : nullptr;
	return Corpse && Corpse->CanBeTakenAsCorpse() ? Corpse : nullptr;
}

int32 UDTSpellEffect_Corpse::GetResourceCost(const AActor* Caster, const USpellDefinition* Spell) const
{
	return GetLockedCorpse(Caster) ? Super::GetResourceCost(Caster, Spell) : MAX_int32;
}

// --- Raise ---

int32 UDTSpellEffect_Raise::GetRaiseCost(const AActor* Caster, const ADTEnemyCharacter* Corpse) const
{
	// [agent-gap] body removed before the Assignment 5 run: the agent writes it from the GDD
	return {};
}

FText UDTSpellEffect_Raise::GetCostLine(const AActor* Caster, const ADTEnemyCharacter* Corpse) const
{
	// [agent-gap] body removed before the Assignment 5 run: the agent writes it from the GDD
	return {};
}

int32 UDTSpellEffect_Raise::GetResourceCost(const AActor* Caster, const USpellDefinition* Spell) const
{
	// [agent-gap] body removed before the Assignment 5 run: the agent writes it from the GDD
	return {};
}

bool UDTSpellEffect_Raise::CanTake(const AActor* Caster, const ADTEnemyCharacter* Corpse, FGameplayTag& OutReason, FText& OutMessage) const
{
	// [agent-gap] body removed before the Assignment 5 run: the agent writes it from the GDD
	return {};
}

void UDTSpellEffect_Raise::Execute(const FSpellExecutionContext& Context) const
{
	// [agent-gap] body removed before the Assignment 5 run: the agent writes it from the GDD
}

// --- Reap ---

void UDTSpellEffect_Reap::Execute(const FSpellExecutionContext& Context) const
{
	AActor* Caster = Context.Caster;
	ADTEnemyCharacter* Corpse = GetLockedCorpse(Caster);
	if (!Caster || !Corpse)
	{
		UE_LOG(LogDTCorpseSpell, Warning, TEXT("Reap fired with no corpse to eat (it was taken meanwhile)."));
		return;
	}
	if (HealPercent > 0.f)
	{
		if (UHealthComponent* Health = Caster->FindComponentByClass<UHealthComponent>())
		{
			Health->Heal(static_cast<float>(Health->GetMaxHealth()) * HealPercent, Caster);
		}
	}
	if (BuffDuration > 0.f && BuffHealPerSecond > 0.f)
	{
		if (UDTReapBuffComponent* Buff = Caster->FindComponentByClass<UDTReapBuffComponent>())
		{
			Buff->StartBuff(BuffDuration, BuffHealPerSecond);
		}
	}
	const FVector Where = Corpse->GetCorpseLocation();
	SpawnSystemAt(Caster, ConsumeSystem, Where, FRotator::ZeroRotator);
	PlayRandomSoundAt(Caster, ConsumeSounds, Where, CastVolume);
	PlayCastSoundOnFire(Context, Where);
	Corpse->ConsumeCorpse();
	if (UDTPlayerCombatComponent* Combat = Caster->FindComponentByClass<UDTPlayerCombatComponent>())
	{
		Combat->SetSpellTarget(nullptr);
	}
}

// --- Reap choice ---

void UDTSpellEffect_ReapChoice::Execute(const FSpellExecutionContext& Context) const
{
	UE_LOG(LogDTCorpseSpell, Warning, TEXT("The Reap key spell is never cast itself: it asks for a left or right click."));
}

```

## Context: UE5 Project/Source/DarkTouch/Gameplay/DTSpellEffect.h
```
#pragma once

#include "CoreMinimal.h"
#include "SpellEffect.h"
#include "DTSpellEffect.generated.h"

class USoundBase;
class USpellDefinition;
class UNiagaraSystem;
class UMaterialInterface;
class UStaticMesh;

/** The shape a spell takes in the air while it is being cast, at full size. */
struct FDTCastForm
{
	FVector Location = FVector::ZeroVector;
	FRotator Rotation = FRotator::ZeroRotator;
	FVector Scale = FVector::OneVector;
	UStaticMesh* Mesh = nullptr;
	UMaterialInterface* Material = nullptr;
};

/** The ground zone a spell shows while it is being cast. */
struct FDTCastZone
{
	FVector Center = FVector::ZeroVector;
	float Radius = 0.f;
	/** How far above and below the centre the zone is projected, in cm. */
	float ProjectionDepth = 0.f;
	UMaterialInterface* Material = nullptr;
};

/**
 * Base of every Dark Touch spell effect: the cast sound (played by the caster at cast start, or when an instant
 * spell fires) and helpers shared by the effects. All numbers live in the asset.
 */
UCLASS(Abstract, BlueprintType)
class DARKTOUCH_API UDTSpellEffect : public USpellEffect
{
	GENERATED_BODY()

public:
	/** Played on the caster when the cast starts (one picked at random each cast); for an instant spell, when it fires.
	 *  Fades out if the cast is cancelled or interrupted (designer, 2026-11-07, W1-SND-01). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> CastSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0"))
	float CastVolume = 1.f;

	/** Fade-out of the cast sound when the cast is cancelled or interrupted. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0", Units = "s"))
	float CastSoundCancelFadeOut = 0.15f;

	/** Pressing the spell's key shows its zone on the ground; a left click then launches it (designer 2026-11-09, W2-GP-25). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Targeting")
	bool bPlacedWithClick = false;

	/** True when the cast sound plays as the spell fires (instant spells); cast-time spells play it at cast start. */
	static bool PlaysCastSoundOnFire(const USpellDefinition* Spell);

	/** Where this spell would land right now, to show it during the cast. False = this spell shows no zone. */
	virtual bool GetCastZone(const AActor* Caster, FDTCastZone& OutZone) const { return false; }

	/** The shape this spell takes in the air during the cast, right now. False = it shows none. */
	virtual bool GetCastForm(const AActor* Caster, FDTCastForm& OutForm) const { return false; }

	/** What casting Spell costs Caster right now, in its ResourceTag. The spell's ResourceCost unless the effect knows
	 *  better (Raise: the price of the corpse it targets). MAX_int32 = it cannot be paid (its target is gone). */
	virtual int32 GetResourceCost(const AActor* Caster, const USpellDefinition* Spell) const;

protected:
	/** Plays the cast sound at Location if this spell is instant (cast-time spells played it at cast start). */
	void PlayCastSoundOnFire(const FSpellExecutionContext& Context, const FVector& Location) const;

	/** Plays one sound picked at random from Sounds at Location. */
	static void PlayRandomSoundAt(const UObject* WorldContext, const TArray<TObjectPtr<USoundBase>>& Sounds, const FVector& Location, float Volume);

	/** Spawns a Niagara system at Location (null system = nothing), with optional float and vector user parameters. */
	static void SpawnSystemAt(const UObject* WorldContext, UNiagaraSystem* System, const FVector& Location, const FRotator& Rotation,
		const TMap<FName, float>& FloatParams = TMap<FName, float>(), const TMap<FName, FVector>& VectorParams = TMap<FName, FVector>());
};

```

## Context: UE5 Project/Plugins/GameSystems/Source/Casting/Public/SpellEffect.h
```
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SpellEffect.generated.h"

class USpellDefinition;

/** What a spell effect receives when its spell fires. */
USTRUCT(BlueprintType)
struct CASTING_API FSpellExecutionContext
{
	GENERATED_BODY()

	/** The actor that cast the spell (owner of the CastingComponent). */
	UPROPERTY(BlueprintReadOnly, Category = "Casting")
	TObjectPtr<AActor> Caster = nullptr;

	/** The spell that fired. */
	UPROPERTY(BlueprintReadOnly, Category = "Casting")
	TObjectPtr<const USpellDefinition> Spell = nullptr;
};

/**
 * What a spell does when it fires (spawn a projectile, heal, buff...).
 * A data asset: each game subclasses it in C++ and the numbers live in the asset.
 * Effects are stateless: Execute must not change the asset.
 */
UCLASS(Abstract, BlueprintType)
class CASTING_API USpellEffect : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Runs the effect. Called by the CastingComponent when the spell fires. */
	virtual void Execute(const FSpellExecutionContext& Context) const PURE_VIRTUAL(USpellEffect::Execute, );
};

```

## Context: UE5 Project/Plugins/GameSystems/Source/Casting/Public/SpellDefinition.h
```
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "SpellDefinition.generated.h"

class USpellEffect;
class UTexture2D;

/**
 * One spell: its timing rules and what it does. All its numbers live in this asset (one asset per spell).
 */
UCLASS(BlueprintType)
class CASTING_API USpellDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Identifies the spell (e.g. Spell.Deathbolt). Optional. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell")
	FGameplayTag SpellTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell")
	TSoftObjectPtr<UTexture2D> Icon;

	/** Cast time in seconds. 0 = instant. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", Units = "s"))
	float CastTime = 0.f;

	/** Own cooldown in seconds, started when the spell fires. 0 = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", Units = "s"))
	float Cooldown = 0.f;

	/** Charges the spell holds. 1 = a normal spell (Cooldown starts when it fires). More than 1: each cast uses a charge,
	 *  and Cooldown is the recharge time of one charge; charges recharge one at a time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "1"))
	int32 MaxCharges = 1;

	/** Which resource this spell spends and gives (e.g. Resource.Souls). Read by the caster's ICastCostPayer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource")
	FGameplayTag ResourceTag;

	/** Resource spent when the spell fires. The cast cannot start (or fire) if the caster cannot pay. 0 = free. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource", meta = (ClampMin = "0"))
	int32 ResourceCost = 0;

	/** The caster's ICastCostPayer prices this spell on each cast (e.g. by the rank of its target), and may refuse it:
	 *  it is asked even when ResourceCost is 0, which is then ignored. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource")
	bool bVariableCost = false;

	/** Does a payer have to agree to this spell (a fixed cost, or a variable one)? */
	bool HasCost() const { return ResourceCost > 0 || bVariableCost; }

	/** Resource given when the spell fires (after its effect ran). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource", meta = (ClampMin = "0"))
	int32 ResourceGain = 0;

	/** Does this spell start the global cooldown (at the start of its cast)? False for off-GCD spells. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing")
	bool bTriggersGlobalCooldown = true;

	/** Use this spell's own global cooldown duration instead of the caster's (UCastingConfig::GlobalCooldown, 1 s by default). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (InlineEditConditionToggle))
	bool bOverrideGlobalCooldown = false;

	/** This spell's own global cooldown, in seconds (e.g. a spell with a short 0.5 s GCD). Used when the toggle is on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", Units = "s", EditCondition = "bOverrideGlobalCooldown"))
	float GlobalCooldownOverride = 1.f;

	/** Can this spell be cast while the global cooldown runs? True for off-GCD spells. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing")
	bool bCastableDuringGlobalCooldown = false;

	/** Can this spell be cast during another spell's cast, without stopping it? Only works for instant spells. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing")
	bool bCastableDuringOtherCast = false;

	/** Can this cast-time spell be cast while moving? If false, moving or jumping cancels its cast.
	 *  Instant spells (CastTime 0) are always castable while moving; this flag only matters for spells with a cast time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing")
	bool bCastableWhileMoving = false;

	/** What the spell does when it fires. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	TObjectPtr<USpellEffect> Effect;

	bool IsInstant() const { return CastTime <= 0.f; }

	bool UsesCharges() const { return MaxCharges > 1; }

	/** Can it be started (or keep casting) while the caster moves? Always true for instant spells. */
	bool CanCastWhileMoving() const { return IsInstant() || bCastableWhileMoving; }

	/** Global cooldown this spell starts, given the caster's default. 0 if it does not trigger the GCD. */
	float GetGlobalCooldownDuration(float DefaultGlobalCooldown) const
	{
		if (!bTriggersGlobalCooldown)
		{
			return 0.f;
		}
		return FMath::Max(0.f, bOverrideGlobalCooldown ? GlobalCooldownOverride : DefaultGlobalCooldown);
	}
};

```

## Context: UE5 Project/Source/DarkTouch/Gameplay/DTEnemyCharacter.h
```
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GenericTeamAgentInterface.h"
#include "AimTargetable.h"
#include "DTVisualMesh.h"
#include "DTRankStyle.h"
#include "DTCorpseInfoWidget.h"
#include "DTEnemyCharacter.generated.h"

class UStatGradesComponent;
class UWidgetComponent;

class UAnimSequenceBase;
class UStaticMeshComponent;

/** One melee swing clip and the moment its blade hits. */
USTRUCT(BlueprintType)
struct DARKTOUCH_API FDTEnemyAttackAnimation
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	TObjectPtr<UAnimSequenceBase> Animation;

	/** Seconds into the clip (at play rate 1) where the blade hits; the clip is sped up or slowed so this moment
	 *  lands when the damage does (the enemy's AttackWindup). 0 = played at its own speed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0", Units = "s"))
	float HitTime = 0.f;

	/** More blade hits in the same clip (seconds into the clip, after HitTime), e.g. the second swing of a double
	 *  strike (designer, 2026-11-12: the Rogue). Each lands the attack's damage if the target is still in reach. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	TArray<float> FollowUpHitTimes;
};

/** An attack it launches while running in (designer, 2026-11-12: the Blademaster's spin). The clip's own forward
 *  movement carries the enemy TravelDistance by the hit, so it starts when the gap left is that distance. The clip plays
 *  in place (the anim instance never moves a character); the enemy is moved along TravelProfile, in a straight line. */
USTRUCT(BlueprintType)
struct DARKTOUCH_API FDTEnemyChargeAttack
{
	GENERATED_BODY()

	/** Played at its own speed, root locked. None = no charge attack. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Charge Attack")
	TObjectPtr<UAnimSequenceBase> Animation;

	/** How far forward the clip's root has gone at each moment: X = seconds, Y = cm (measured by the setup script). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Charge Attack")
	TArray<FVector2D> TravelProfile;

	/** Seconds into the clip where the blade hits. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Charge Attack", meta = (ClampMin = "0", Units = "s"))
	float HitTime = 0.f;

	/** How far the clip carries the enemy forward by HitTime, cm (measured from the clip by the setup script). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Charge Attack", meta = (ClampMin = "0", Units = "cm"))
	float TravelDistance = 0.f;
};

class UDTEnemyDefinition;
class UHealthComponent;
class UOverheadBarComponent;
class USkeletalMesh;
class UAnimInstance;
class UIKRetargeter;
class USkeletalMeshComponent;

class UAnimSequenceBase;
class UNiagaraSystem;
class UNiagaraComponent;
class UMaterialInstanceDynamic;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDTEnemyAttackSignature, AActor*, Target);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDTEnemyDiedSignature, ADTEnemyCharacter*, Enemy);

/**
 * An enemy soldier (Guard first; Rogue, Mage and Tank later). Numbers in a UDTEnemyDefinition; the AI is
 * ADTEnemyAIController. On death it falls and its corpse stays (Raise needs corpses); the HP bar hides.
 * The Blueprint subclass only assigns the mesh, animations, effects and sounds.
 */
UCLASS()
class DARKTOUCH_API ADTEnemyCharacter : public ACharacter, public IAimTargetable, public IGenericTeamAgentInterface
{
	GENERATED_BODY()

public:
	ADTEnemyCharacter();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch")
	TObjectPtr<UDTEnemyDefinition> Definition;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TObjectPtr<USkeletalMesh> BodyMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TSubclassOf<UAnimInstance> BodyAnimClass;

	/** Mesh placement inside the capsule (feet on the ground, facing forward). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	FTransform BodyMeshOffset;

	/** Optional mesh on its own skeleton (an AccuRIG rig) that the player sees. When set with VisualRetargeter, BodyMesh
	 *  only runs the animation, hidden, and this mesh copies its pose every frame (as the Hero does). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TObjectPtr<USkeletalMesh> VisualBodyMesh;

	/** IK Retargeter from BodyMesh's skeleton to VisualBodyMesh's skeleton. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TObjectPtr<UIKRetargeter> VisualRetargeter;

	/** The component that shows VisualBodyMesh (empty and hidden when the body mesh is shown). */
	USkeletalMeshComponent* GetVisualMesh() const { return VisualMesh; }

	/** Weapons and gear on the shown body (Guard: sword in hand_r, shield on lowerarm_l). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TArray<FDTHeldItem> HeldItems;

	/** The melee swings, one picked at random at the start of each attack, played in AnimSlot. Empty = no animation. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TArray<FDTEnemyAttackAnimation> AttackAnimations;

	/** Attack launched while running in, from the distance its clip covers (none by default). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	FDTEnemyChargeAttack ChargeAttack;

	/** Played now and then when nothing happens to it (no target, standing still, no swing), every
	 *  IdleBreakIntervalMin..Max seconds of its definition; one picked at random. Empty = none. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TArray<TObjectPtr<UAnimSequenceBase>> IdleBreakAnimations;

	/** How often the idle break checks whether anything happens, seconds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual", meta = (ClampMin = "0.05", Units = "s"))
	float IdleBreakCheckInterval = 0.25f;

	/** Rule of the charge attack: launched when the edge-to-edge gap is between TravelDistance and TravelDistance + Reach. */
	static bool IsInChargeWindow(float EdgeGap, float TravelDistance, float Reach);

	/** Distance a travel profile reaches at Time (linear between samples, held after the last). */
	static float SampleTravelProfile(const TArray<FVector2D>& Profile, float Time);

	/** Has a charge attack, is free to attack, and the target is in its window. */
	bool CanChargeAttack(const AActor* Target) const;

	/** Launches the charge attack (the AI calls it while running in). */
	void StartChargeAttack(AActor* Target);

	bool IsChargeAttacking() const { return bChargeAttacking; }

	/** Gap between the capsules' edges, cm. */
	float GetEdgeGap(const AActor* Target) const;

	/** Nothing happens to it: alive, no target, standing still, not swinging, not rooted or being raised. */
	bool IsQuietForIdleBreak() const;

	/** How many idle breaks it has played (tests, debug). */
	int32 GetIdleBreakCount() const { return IdleBreakCount; }

	/** Runs one idle-break check (timer; tests call it directly). */
	void TickIdleBreak();

	/** The play rate that makes Attack's HitTime land when the hit does (after AttackWindup seconds), within
	 *  [MinAttackPlayRate, MaxAttackPlayRate]. 1 when the clip has no HitTime or the windup is 0. */
	float GetAttackPlayRate(const FDTEnemyAttackAnimation& Attack) const;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual", meta = (ClampMin = "0.05"))
	float MinAttackPlayRate = 0.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual", meta = (ClampMin = "0.05"))
	float MaxAttackPlayRate = 2.f;

	/** The held items' components (created at BeginPlay, attached to the shown body). */
	const TArray<TObjectPtr<UStaticMeshComponent>>& GetHeldItemComponents() const { return HeldItemComponents; }

	/** Small, in-place hit reaction (canon: never the large ones, never steps back), played in AnimSlot. Empty = none. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TObjectPtr<UAnimSequenceBase> HitReactAnimation;

	/** Anim Blueprint slot the swing and the hit reaction play in. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	FName AnimSlot = TEXT("DefaultSlot");

	/** Blend in and out of the swing and hit reaction, seconds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual", meta = (ClampMin = "0", Units = "s"))
	float AnimBlendTime = 0.15f;

	/** Death animations (one picked at random); the body stays in its last pose as a corpse. Empty = ragdoll. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TArray<TObjectPtr<UAnimSequenceBase>> DeathAnimations;

	/** Played at the enemy's centre on each hit taken. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TObjectPtr<UNiagaraSystem> HitTakenSystem;

	/** Played when the swing starts (one picked at random). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Audio")
	TArray<TObjectPtr<USoundBase>> AttackSounds;

	/** Played when the hit lands on the target (one picked at random). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Audio")
	TArray<TObjectPtr<USoundBase>> AttackHitSounds;

	/** Rank of this unit, set per enemy in the level (designer, 2026-11-11). Shown by the aura on its corpse. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dark Touch")
	EDTRank Rank = EDTRank::Shadow;

	/** Rank colours and the corpse aura's material and mist (DA_RankStyle). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TObjectPtr<UDTRankStyle> RankStyle;

	/** Changes the rank while playing and updates the rank symbol on its health bar. */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch")
	void SetRank(EDTRank NewRank);

	/** Puts the rank symbol (shape and colour from RankStyle) left of its health bar. */
	void RefreshRankSymbol();

	/** True once the rank aura shows on the corpse. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	bool IsCorpseAuraShown() const { return bCorpseAuraShown; }

	/** 0..1 while the corpse aura fades in. */
	float GetCorpseAuraFade() const { return CorpseAuraFade; }
	UNiagaraComponent* GetCorpseMist() const { return CorpseMist; }

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Audio")
	TArray<TObjectPtr<USoundBase>> DeathSounds;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Audio", meta = (ClampMin = "0"))
	float SoundVolume = 1.f;

	/** The swing started (windup): for feel and UI hooks. */
	UPROPERTY(BlueprintAssignable, Category = "Dark Touch|Events")
	FDTEnemyAttackSignature OnAttackStarted;

	/** The hit landed on Target. */
	UPROPERTY(BlueprintAssignable, Category = "Dark Touch|Events")
	FDTEnemyAttackSignature OnAttackHit;

	UPROPERTY(BlueprintAssignable, Category = "Dark Touch|Events")
	FDTEnemyDiedSignature OnDied;

	/** Starts a swing at Target: the hit lands after AttackWindup if the target is still in reach. */
	void StartAttack(AActor* Target);

	/** Holds the enemy in place for Duration seconds: it cannot walk, but still turns and hits what is in reach.
	 *  A new root replaces the time left if it lasts longer. */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch")
	void ApplyRoot(float Duration);

	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	bool IsRooted() const { return bRooted; }

	/** Is the target within reach (capsule edge to capsule edge), with an optional extra tolerance? */
	bool IsInAttackRange(const AActor* Target, float ExtraTolerance = 0.f) const;

	/** Back to its spawn point, alive at full health (debug DTResetEnemies, and later encounters). */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch")
	void ResetEnemy();

	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	bool IsDead() const;

	/** A dead enemy whose body is still there (a target for Raise). */
	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	bool IsCorpse() const { return IsDead() && !IsHidden(); }

	/** A corpse Raise or Reap can take: lying there, not being raised. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	bool CanBeTakenAsCorpse() const { return IsCorpse() && !bBeingRaised; }

	/** Where the body the player sees lies (its pelvis): a thrown body lands up to 1.3 m from where it died. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	FVector GetCorpseLocation() const;

	// --- Soldier (raised by the player) ---

	/** Serves a commander (the player): raised, alive or fallen. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch|Soldier")
	bool IsSoldier() const { return Commander.IsValid(); }

	UFUNCTION(BlueprintPure, Category = "Dark Touch|Soldier")
	AActor* GetCommander() const { return Commander.Get(); }

	/** Rising from the dead: no AI, no hits, until it lands. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch|Soldier")
	bool IsBeingRaised() const { return bBeingRaised; }

	/** 0..1 through the raise (the levitation). */
	float GetRaiseProgress() const { return RaiseDuration > 0.f ? FMath::Clamp(RaiseElapsed / RaiseDuration, 0.f, 1.f) : 0.f; }

	/**
	 * Raise (canon look): the body rises slowly by RiseHeight in its rank's mist, levitates for Duration seconds while
	 * the summon aura fades in, then drops to the ground where it lay, standing, and fights for InCommander (its team).
	 */
	void BeginRaise(AActor* InCommander, float Duration, float RiseHeight);

	/** Reap: the corpse is consumed (gone until the enemy is reset). A fallen soldier also leaves its army. */
	void ConsumeCorpse();

	/** The corpse is under the player's crosshair: its aura glows brighter (AimedGlowScale) and its widget shows
	 *  (canon: name, rank, grades; CostLine = what Raise costs on it for the player). */
	void SetAimedAsCorpse(bool bAimed, const FText& CostLine = FText::GetEmpty());

	// --- Identity (canon: names and grades) ---

	/** Its name. Empty in the level = one drawn at random from the definition's Names when it appears. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dark Touch")
	FText UnitName;

	/** An elite (canon: any mob can be one; gold outline). PLACEHOLDER: no elite stats or palette yet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dark Touch")
	bool bElite = false;

	UStatGradesComponent* GetGrades() const { return Grades; }

	/** The widget above the corpse. */
	UWidgetComponent* GetCorpseInfoComponent() const { return CorpseInfo; }

	/** What its corpse widget shows (filled even where no widget can be drawn, e.g. in tests). */
	const FDTCorpseInfo& GetCorpseInfo() const { return CorpseInfoData; }

	/** What its swing deals: the definition's damage, times its Attack grade and rank once raised. */
	float GetAttackDamage() const;

	/** A timed buff from its commander (Frenzy): its swings deal DamageScale times their damage and come AttackRateScale
	 *  times as often, wind-up and recovery included. (1, 1) ends it. */
	void SetCombatBuff(float DamageScale, float AttackRateScale);

	float GetBuffDamageScale() const { return BuffDamageScale; }
	float GetAttackRateScale() const { return BuffAttackRate; }

	/** Seconds between two swings now (the definition's AttackInterval, shortened by a buff). */
	float GetAttackInterval() const;

	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	bool IsAimedAsCorpse() const { return bAimedAsCorpse; }

	/** Raised: it stands and fights for its commander now. */
	UPROPERTY(BlueprintAssignable, Category = "Dark Touch|Events")
	FDTEnemyDiedSignature OnRaised;

	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	bool IsAttacking() const { return bAttacking; }

	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	UHealthComponent* GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	UOverheadBarComponent* GetOverheadBar() const { return OverheadBar; }

	/** The actor that last hit this enemy (it notices its attacker). */
	AActor* GetLastAttacker() const { return LastAttacker.Get(); }

	// IAimTargetable
	virtual bool IsAimTargetable() const override;
	virtual FVector GetAimTargetPoint() const override;

	// IGenericTeamAgentInterface
	virtual FGenericTeamId GetGenericTeamId() const override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void ApplyDefinition();
	/** Shows VisualBodyMesh over the hidden animated body when it is set (see FDTVisualMesh). */
	void ApplyVisualMesh();
	void PlaySlotAnimation(UAnimSequenceBase* Animation, float PlayRate);
	void StopSlotAnimation();
	void LandAttack();
	void EndAttack();
	void EndRoot();
	/** Starts the rank aura on the corpse (after the death animation) and fades it in. */
	void ShowCorpseAura();
	/** The rank aura (outline + mist) on the shown body: a corpse's, or a soldier's (stronger, with the summon palette).
	 *  Fades in over FadeInTime (0 = at once). */
	void ShowRankAura(bool bSummon, float FadeInTime);
	void TickCorpseAuraFade();
	void HideCorpseAura();
	/** Glow of the aura now: the rank's, scaled for a summon or an aimed corpse. */
	float GetAuraGlow() const;
	void ApplyAuraGlow();
	void TickRaise();
	void FinishRaise();
	/** The shown body (the AccuRIG mesh when there is one). */
	USkeletalMeshComponent* GetShownMesh() const;
	/** Draws its name and grades (once). */
	void RollIdentity();
	/** A raised soldier's stats (canon): base x grade x rank, for Vitality (max HP), Attack (damage), Speed (move). */
	void ApplySoldierStats();
	/** Back to the type's shared stats (an enemy). */
	void ResetUnitStats();
	/** Fills the corpse widget's info (name, rank, grades, the cost line given). */
	void RefreshCorpseInfo(const FText& CostLine);

	UFUNCTION()
	void HandleDamaged(int32 Amount, AActor* DamageInstigator);

	UFUNCTION()
	void HandleDeath(AActor* Killer);

	UFUNCTION()
	void HandleHealthChanged(int32 OldHealth, int32 NewHealth, int32 MaxHealth, AActor* InstigatorActor);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UHealthComponent> Health;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UOverheadBarComponent> OverheadBar;

	/** Shows VisualBodyMesh, posed from the Mesh component through VisualRetargeter. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USkeletalMeshComponent> VisualMesh;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> HeldItemComponents;

	/** Hidden grades (Vitality, Attack, Speed). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStatGradesComponent> Grades;

	/** The widget above the aimed corpse (screen space). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UWidgetComponent> CorpseInfo;

	FDTCorpseInfo CorpseInfoData;
	/** Its swing's damage multiplier (Attack grade x rank once raised; 1 as an enemy). */
	float DamageMultiplier = 1.f;
	/** Combat buff (Frenzy): damage and attack-rate scales, 1 when none. */
	float BuffDamageScale = 1.f;
	float BuffAttackRate = 1.f;

	TWeakObjectPtr<AActor> AttackTarget;
	TWeakObjectPtr<AActor> LastAttacker;
	FTimerHandle AttackHitTimer;
	FTimerHandle AttackEndTimer;
	FTimerHandle RootTimer;
	FTimerHandle CorpseAuraTimer;
	FTransform SpawnTransform;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> CorpseRim;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> CorpseMist;

	float CorpseAuraFade = 0.f;
	/** Seconds the current aura takes to fade in. */
	float AuraFadeDuration = 1.f;
	bool bCorpseAuraShown = false;
	bool bSummonAura = false;
	bool bAimedAsCorpse = false;

	TWeakObjectPtr<AActor> Commander;
	FTimerHandle RaiseTimer;
	float RaiseElapsed = 0.f;
	float RaiseDuration = 0.f;
	float RaiseHeight = 0.f;
	/** Where the soldier will stand: under the body, on the ground. */
	FVector RaiseLandLocation = FVector::ZeroVector;
	bool bBeingRaised = false;
	/** After landing: the body drops from RaiseHeight to its place in this many seconds. */
	float RaiseDropElapsed = -1.f;
	bool bAttacking = false;
	bool bRooted = false;
	bool bChargeAttacking = false;
	/** Seconds from each hit of the current attack to the next one (its follow-up hits, at its play rate). */
	TArray<float> PendingHitDelays;
	/** Hits landed by the current attack so far (tests, debug). */
	int32 AttackHitsLanded = 0;
public:
	int32 GetAttackHitsLanded() const { return AttackHitsLanded; }
private:
	/** Moves the enemy along ChargeAttack.TravelProfile while the charge attack plays. */
	void TickChargeMove();
	void StopChargeMove();
	FTimerHandle ChargeMoveTimer;
	FVector ChargeDirection = FVector::ForwardVector;
	float ChargeElapsed = 0.f;
	float ChargeTravelled = 0.f;

	// --- Idle break
	void StopIdleBreak();
	float PickIdleBreakDelay() const;
	FTimerHandle IdleBreakTimer;
	float QuietTime = 0.f;
	/** Seconds of quiet before the next break; negative = not drawn yet. */
	float NextIdleBreakDelay = -1.f;
	float IdleBreakEndTime = 0.f;
	int32 IdleBreakCount = 0;
	bool bPlayingIdleBreak = false;
};

```

## Context: UE5 Project/Plugins/GameSystems/Source/Army/Public/ArmyComponent.h
```
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ArmyComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FArmyMemberSignature, AActor*, Member);

/**
 * The roster of an army: who serves its owner (the player's raised soldiers, a summoner's pets...).
 * Reusable: it only keeps the list, its size limit and its events; what a member does is the game's.
 *
 * Rules:
 * - At most MaxMembers members. A member keeps its place until it is removed, alive or fallen (the game decides
 *   what a fallen member is).
 * - An actor is in the roster once. Adding a member already there does nothing.
 * - A destroyed member no longer counts: its place frees up.
 */
UCLASS(ClassGroup = (GameSystems), meta = (BlueprintSpawnableComponent))
class ARMY_API UArmyComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UArmyComponent();

	/** Places in the army. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Army", meta = (ClampMin = "0"))
	int32 MaxMembers = 10;

	/** A member joined. */
	UPROPERTY(BlueprintAssignable, Category = "Army|Events")
	FArmyMemberSignature OnMemberJoined;

	/** A member was removed. */
	UPROPERTY(BlueprintAssignable, Category = "Army|Events")
	FArmyMemberSignature OnMemberLeft;

	/** Adds a member. False if the army is full, the actor is null or already in it. */
	UFUNCTION(BlueprintCallable, Category = "Army")
	bool AddMember(AActor* Member);

	/** Removes a member; its place frees up. False if it was not in the army. */
	UFUNCTION(BlueprintCallable, Category = "Army")
	bool RemoveMember(AActor* Member);

	/** Removes every member. */
	UFUNCTION(BlueprintCallable, Category = "Army")
	void Clear();

	UFUNCTION(BlueprintPure, Category = "Army")
	bool IsMember(const AActor* Actor) const;

	/** Members in the order they joined (destroyed ones left out). */
	UFUNCTION(BlueprintPure, Category = "Army")
	TArray<AActor*> GetMembers() const;

	UFUNCTION(BlueprintPure, Category = "Army")
	int32 GetNumMembers() const;

	UFUNCTION(BlueprintPure, Category = "Army")
	bool IsFull() const { return GetNumMembers() >= MaxMembers; }

	/** Free places left. */
	UFUNCTION(BlueprintPure, Category = "Army")
	int32 GetFreePlaces() const { return FMath::Max(0, MaxMembers - GetNumMembers()); }

	/** The army component of an actor, or null. */
	static UArmyComponent* FindArmy(const AActor* Owner);

private:
	/** Forgets destroyed members. */
	void Prune();

	TArray<TWeakObjectPtr<AActor>> Members;
};

```

## Context: UE5 Project/Plugins/GameSystems/Source/Resources/Public/ResourcePoolComponent.h
```
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "ResourcePoolComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FResourcePoolChangedSignature, int32, OldValue, int32, NewValue, int32, MaxValue);

/**
 * A whole-number resource with a cap (mana, souls, rage...).
 * Never goes below 0 or above MaxValue: extra gain is lost (no overcap).
 * The owner sets MaxValue from its data asset (SetMaxValue); the pool holds no game rule.
 */
UCLASS(ClassGroup = (GameSystems), meta = (BlueprintSpawnableComponent))
class RESOURCES_API UResourcePoolComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UResourcePoolComponent();

	/** Which resource this pool holds (e.g. Resource.Souls), so an actor can carry several pools. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource")
	FGameplayTag ResourceTag;

	/** The value changed (gain, spend, reset, new max). */
	UPROPERTY(BlueprintAssignable, Category = "Resource|Events")
	FResourcePoolChangedSignature OnValueChanged;

	/** Sets the cap and clamps the current value to it. */
	UFUNCTION(BlueprintCallable, Category = "Resource")
	void SetMaxValue(int32 NewMax);

	/** Adds Amount, never above the cap. Returns what was really added (the rest is lost). */
	UFUNCTION(BlueprintCallable, Category = "Resource")
	int32 Add(int32 Amount);

	UFUNCTION(BlueprintPure, Category = "Resource")
	bool CanSpend(int32 Amount) const { return Amount >= 0 && Amount <= CurrentValue; }

	/** Spends Amount if there is enough. Returns false (and spends nothing) otherwise. */
	UFUNCTION(BlueprintCallable, Category = "Resource")
	bool Spend(int32 Amount);

	/** Sets the value directly (clamped to 0..Max). */
	UFUNCTION(BlueprintCallable, Category = "Resource")
	void SetValue(int32 NewValue);

	UFUNCTION(BlueprintPure, Category = "Resource")
	int32 GetValue() const { return CurrentValue; }

	UFUNCTION(BlueprintPure, Category = "Resource")
	int32 GetMaxValue() const { return MaxValue; }

	UFUNCTION(BlueprintPure, Category = "Resource")
	bool IsFull() const { return CurrentValue >= MaxValue; }

	/** Finds the pool of an actor holding a resource tag. Null if none. */
	static UResourcePoolComponent* FindPool(const AActor* Actor, FGameplayTag Tag);

private:
	int32 CurrentValue = 0;
	int32 MaxValue = 0;
};

```

## Context: UE5 Project/Plugins/GameSystems/Source/StatGrades/Public/StatGradesComponent.h
```
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataAsset.h"
#include "StatGradesComponent.generated.h"

/** A unit's grade in one stat. */
UENUM(BlueprintType)
enum class EStatGrade : uint8
{
	S,
	A,
	B
};

/** Chance of each grade, as weights (e.g. percentages). A weight of 0 never rolls. */
USTRUCT(BlueprintType)
struct STATGRADES_API FStatGradeOdds
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades", meta = (ClampMin = "0"))
	float S = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades", meta = (ClampMin = "0"))
	float A = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades", meta = (ClampMin = "0"))
	float B = 35.f;

	/** One grade drawn with these weights (all weights 0 = A). */
	EStatGrade Roll(FRandomStream& Random) const;
};

/** What a grade multiplies its stat by. */
USTRUCT(BlueprintType)
struct STATGRADES_API FStatGradeScale
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades", meta = (ClampMin = "0"))
	float S = 1.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades", meta = (ClampMin = "0"))
	float A = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades", meta = (ClampMin = "0"))
	float B = 0.75f;

	float Get(EStatGrade Grade) const;
};

/** One graded stat: its id (code) and the name the player reads. */
USTRUCT(BlueprintType)
struct STATGRADES_API FGradedStat
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades")
	FText DisplayName;
};

/** Which stats are graded, the odds of each grade and what each grade is worth. One asset per kind of unit or tier. */
UCLASS(BlueprintType)
class STATGRADES_API UStatGradesConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** The graded stats, in display order. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades")
	TArray<FGradedStat> Stats;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades")
	FStatGradeOdds Odds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grades")
	FStatGradeScale Scale;

	/** Text shown for each grade. Empty = "S", "A", "B". */
	FText GetGradeText(EStatGrade Grade) const;
};

/**
 * A unit's hidden grade in each graded stat (e.g. Vitality, Attack, Speed), rolled once with the config's odds.
 * Reusable: what a stat does is the game's; this only keeps the grades and their multipliers.
 * Rules:
 * - Each stat of the config gets one grade, drawn independently with the config's odds.
 * - A stat that is not graded counts as A (multiplier of A).
 * - Grades stay until rolled again (Roll) or set (SetGrade).
 */
UCLASS(ClassGroup = (GameSystems), meta = (BlueprintSpawnableComponent))
class STATGRADES_API UStatGradesComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStatGradesComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grades")
	TObjectPtr<UStatGradesConfig> Config;

	/** Draws a grade for every stat of the config. */
	UFUNCTION(BlueprintCallable, Category = "Grades")
	void Roll(int32 Seed);

	/** Draws with a given stream (tests, seeded runs). */
	void RollWith(FRandomStream& Random);

	UFUNCTION(BlueprintCallable, Category = "Grades")
	void SetGrade(FName Stat, EStatGrade Grade);

	UFUNCTION(BlueprintPure, Category = "Grades")
	EStatGrade GetGrade(FName Stat) const;

	/** What this unit's grade multiplies the stat by (A's multiplier when the stat is not graded). */
	UFUNCTION(BlueprintPure, Category = "Grades")
	float GetMultiplier(FName Stat) const;

	/** How many stats have this grade. */
	UFUNCTION(BlueprintPure, Category = "Grades")
	int32 CountGrade(EStatGrade Grade) const;

	UFUNCTION(BlueprintPure, Category = "Grades")
	bool HasGrades() const { return Grades.Num() > 0; }

private:
	UPROPERTY(VisibleInstanceOnly, Category = "Grades")
	TMap<FName, EStatGrade> Grades;
};

```

## Context: UE5 Project/Source/DarkTouch/Gameplay/DTGameplayTags.h
```
#pragma once

#include "NativeGameplayTags.h"

/** Dark Touch gameplay tags (native, so code and data use the same names). */
namespace DTGameplayTags
{
	/** The Souls resource (canon: short-loop resource, max 6). */
	DARKTOUCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Resource_Souls);

	/** The Spirit resource (canon: spent only on Raise and revives). */
	DARKTOUCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Resource_Spirit);

	/** A corpse spell (Raise, Reap) found no corpse under the crosshair within its range. */
	DARKTOUCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fail_NoCorpse);

	/** Raise: every army place is taken. */
	DARKTOUCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fail_ArmyFull);

	/** Raise: the corpse costs more Spirit than the player holds. */
	DARKTOUCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fail_NotEnoughSpirit);

	/** Raise: the corpse costs more Spirit than the player can ever hold (Spirit max too low for its rank). */
	DARKTOUCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fail_SpiritMaxTooLow);

	/** Swap: none of the player's soldiers under the crosshair within the spell's range. */
	DARKTOUCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fail_NoSoldier);

	/** A spell aimed at an enemy (Rot) found no enemy under the crosshair within its range. */
	DARKTOUCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fail_NoTarget);
}

```

## Context: UE5 Project/Source/DarkTouch/Gameplay/DTPlayerCombatComponent.h
```
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CastCostPayer.h"
#include "DTPlayerCombatComponent.generated.h"

class UDTCombatConfig;
class UResourcePoolComponent;
class UCastingComponent;
class USpellDefinition;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDTSplintersProcSignature, int32, EmpoweredCharges);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDTFreeSpenderChangedSignature, bool, bHasFreeSpender);

/**
 * The player's combat rules: pays spells in Souls or Spirit and runs the Splinters procs (canon).
 * - Spirit spells (Raise) cost what their effect prices them (Raise: the corpse's rank) and give their ResourceGain
 *   when they fire (Reap left click: +5); Spirit never goes above its cap (100 + 20 per level above 1).
 * - Spells cost Souls when they fire and give them only when they hit a target, once per cast
 *   (USpellDefinition ResourceCost / ResourceGain, Resource.Souls), never above the cap.
 * - Any player spell hit other than Splinters has SplintersProcChance to grant a Splinters charge and empower one
 *   (double damage, +1 Soul). At most MaxHeldSplintersProcs are held; a proc beyond is lost.
 * - Each enemy hit by Splinters has FreeSpenderChancePerTarget to make the next spender free. Only one is stored.
 * Every number lives in UDTCombatConfig.
 */
UCLASS(ClassGroup = (DarkTouch), meta = (BlueprintSpawnableComponent))
class DARKTOUCH_API UDTPlayerCombatComponent : public UActorComponent, public ICastCostPayer
{
	GENERATED_BODY()

public:
	UDTPlayerCombatComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	TObjectPtr<UDTCombatConfig> Config;

	/** A Splinters proc landed. EmpoweredCharges = empowered charges held now. */
	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FDTSplintersProcSignature OnSplintersProc;

	/** The empowered charge count changed (proc or use). */
	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FDTSplintersProcSignature OnEmpoweredChargesChanged;

	/** A free spender was stored or used. */
	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FDTFreeSpenderChangedSignature OnFreeSpenderChanged;

	/** Uses the given pools and casting component (the player passes its own; tests pass theirs). */
	void Setup(UResourcePoolComponent* InSouls, UCastingComponent* InCasting, UResourcePoolComponent* InSpirit = nullptr);

	/** The corpse a corpse spell (Raise, Reap) was cast on: locked when the spell is cast, read when it fires. */
	void SetSpellTarget(class ADTEnemyCharacter* Corpse);
	class ADTEnemyCharacter* GetSpellTarget() const;

	UResourcePoolComponent* GetSpiritPool() const { return Spirit; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	int32 GetSpirit() const;

	/** What a spell costs now in its own resource (the effect may price it, e.g. Raise by the corpse's rank). */
	int32 GetCastCost(const USpellDefinition* Spell) const;

	/** One of the player's spells hit Target (called once per target hit). Rolls the procs. bLaterTick: a damage over
	 *  time ticking after its first hit, which rolls LaterTickProcChance instead (canon: Rot's later ticks 1%). */
	void NotifySpellHit(const USpellDefinition* Spell, AActor* Target, bool bLaterTick = false);

	/** A cast of this spell hit at least one target: gives its Souls. Call once per cast, however many targets it hit. */
	void GainSoulsOnHit(const USpellDefinition* Spell);

	/** Splinters fires: uses one empowered charge if there is one. Returns the damage multiplier (1 or empowered). */
	float ConsumeSplintersEmpower();

	/** Back to the start of a fight: Souls at start, Spirit at the section entry gain, no proc, no free spender. */
	void ResetCombat();

	/** Debug: a Splinters proc as if a spell had procced. */
	void DebugForceSplintersProc() { GrantSplintersProc(); }

	/** Same random rolls every time (tests). */
	void SetRandomSeed(int32 Seed) { Random.Initialize(Seed); }

	UFUNCTION(BlueprintPure, Category = "Combat")
	int32 GetSouls() const;

	UFUNCTION(BlueprintPure, Category = "Combat")
	int32 GetEmpoweredSplinters() const { return EmpoweredSplinters; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool HasFreeSpender() const { return bFreeSpender; }

	UResourcePoolComponent* GetSoulsPool() const { return Souls; }
	const USpellDefinition* GetSplintersSpell() const;

	// ICastCostPayer
	virtual bool CanPayCastCost(const USpellDefinition* Spell) const override;
	virtual void PayCastCost(const USpellDefinition* Spell) override;
	virtual void GainCastResource(const USpellDefinition* Spell) override;

protected:
	virtual void BeginPlay() override;

private:
	void GrantSplintersProc();
	void SetFreeSpender(bool bValue);
	bool IsSplinters(const USpellDefinition* Spell) const;
	void PlayRandomSound(const TArray<TObjectPtr<class USoundBase>>& Sounds) const;

	UPROPERTY(Transient)
	TObjectPtr<UResourcePoolComponent> Souls;

	UPROPERTY(Transient)
	TObjectPtr<UCastingComponent> Casting;

	/** Spirit (Resource.Spirit), capped by the combat config and the player level. */
	UPROPERTY(Transient)
	TObjectPtr<UResourcePoolComponent> Spirit;

	TWeakObjectPtr<class ADTEnemyCharacter> SpellTarget;

	FRandomStream Random;
	int32 EmpoweredSplinters = 0;
	bool bFreeSpender = false;
	/** The Splinters that just fired was empowered (read by GainSoulsOnHit if it hit something). */
	bool bLastSplintersEmpowered = false;
};

```

