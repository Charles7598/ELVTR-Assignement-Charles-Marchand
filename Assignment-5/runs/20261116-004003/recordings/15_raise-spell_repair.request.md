# Request: 15_raise-spell_repair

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


## Message

# Fix: Raise: Spirit cost by rank and grades, revive for 60 %, refusals (army full, not enough Spirit, Spirit cap too low), then the corpse joins the army

Your code was built and run. It is not right yet:

```text
Tests of the game that fail (you cannot see their code):
FAIL DarkTouch.Army.RaiseTurnsACorpseIntoASoldier
  Expected 'Its mist is the light soldier mist' to be true.
```

Your current definitions:
```cpp
int32 UDTSpellEffect_Raise::GetRaiseCost(const AActor* Caster, const ADTEnemyCharacter* Corpse) const
{
	if (!Corpse)
	{
		return 0;
	}

	// Canon: by rank (Shadow 50, Asset 75, Ace 110, General 150), +GradeCostStep per S grade, -GradeCostStep per B grade.
	int64 RaiseCost = Cost.Get(Corpse->Rank);
	if (const UStatGradesComponent* Grades = Corpse->GetGrades())
	{
		const int32 NumS = Grades->CountGrade(EStatGrade::S);
		const int32 NumB = Grades->CountGrade(EStatGrade::B);
		RaiseCost += static_cast<int64>(GradeCostStep) * (NumS - NumB);
	}
	RaiseCost = FMath::Max<int64>(0, RaiseCost);

	// Canon: a fallen soldier of the player's army comes back for RevivePercent of its cost, rounded down.
	if (IsOwnFallenSoldier(Caster, Corpse))
	{
		RaiseCost = (RaiseCost * FMath::Clamp(RevivePercent, 0, 100)) / 100;
	}

	return static_cast<int32>(FMath::Min<int64>(RaiseCost, MAX_int32 - 1));
}

FText UDTSpellEffect_Raise::GetCostLine(const AActor* Caster, const ADTEnemyCharacter* Corpse) const
{
	if (!Corpse || CostLineText.IsEmpty())
	{
		return FText::GetEmpty();
	}
	FFormatNamedArguments Args;
	Args.Add(TEXT("Cost"), FText::AsNumber(GetRaiseCost(Caster, Corpse)));
	return FText::Format(CostLineText, Args);
}

int32 UDTSpellEffect_Raise::GetResourceCost(const AActor* Caster, const USpellDefinition* Spell) const
{
	// The price of the locked corpse; no corpse any more = cannot be paid, so the spell does not fire.
	const ADTEnemyCharacter* Corpse = GetLockedCorpse(Caster);
	return Corpse ? GetRaiseCost(Caster, Corpse) : MAX_int32;
}

bool UDTSpellEffect_Raise::CanTake(const AActor* Caster, const ADTEnemyCharacter* Corpse, FGameplayTag& OutReason, FText& OutMessage) const
{
	if (!Super::CanTake(Caster, Corpse, OutReason, OutMessage))
	{
		return false;
	}

	// Army place (a revived soldier still in the army keeps its own).
	const UArmyComponent* Army = UArmyComponent::FindArmy(Caster);
	if (NeedsFreeArmyPlace(Caster, Corpse, Army) && (!Army || Army->IsFull()))
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Max"), FText::AsNumber(Army ? Army->MaxMembers : 0));
		OutReason = DTGameplayTags::Fail_ArmyFull;
		OutMessage = FText::Format(ArmyFullText, Args);
		return false;
	}

	const int32 RaiseCost = GetRaiseCost(Caster, Corpse);
	const UResourcePoolComponent* Spirit = UResourcePoolComponent::FindPool(Caster, DTGameplayTags::Resource_Spirit);
	const int32 SpiritNow = Spirit ? Spirit->GetValue() : 0;
	const int32 SpiritMax = Spirit ? Spirit->GetMaxValue() : 0;
	const FText RankText = UEnum::GetDisplayValueAsText(Corpse->Rank);

	// The cap itself is too low for this corpse (designer, W2-GP-38: early Generals and Aces).
	if (RaiseCost > SpiritMax)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Rank"), RankText);
		Args.Add(TEXT("Cost"), FText::AsNumber(RaiseCost));
		Args.Add(TEXT("Max"), FText::AsNumber(SpiritMax));
		OutReason = DTGameplayTags::Fail_SpiritMaxTooLow;
		OutMessage = FText::Format(SpiritMaxTooLowText, Args);
		return false;
	}

	if (!Spirit || !Spirit->CanSpend(RaiseCost))
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Rank"), RankText);
		Args.Add(TEXT("Cost"), FText::AsNumber(RaiseCost));
		Args.Add(TEXT("Spirit"), FText::AsNumber(SpiritNow));
		OutReason = DTGameplayTags::Fail_NotEnoughSpirit;
		OutMessage = FText::Format(NotEnoughSpiritText, Args);
		return false;
	}

	return true;
}

void UDTSpellEffect_Raise::Execute(const FSpellExecutionContext& Context) const
{
	AActor* Caster = Context.Caster;
	ADTEnemyCharacter* Corpse = GetLockedCorpse(Caster);
	if (!Caster || !Corpse)
	{
		UE_LOG(LogDTCorpseSpell, Warning, TEXT("Raise fired with no corpse to raise (it was taken meanwhile)."));
		return;
	}

	// Check the army place first, but join only once the corpse is a soldier of the caster:
	// the army gives a new member its soldier look (mist) when it joins, so the corpse must already be raised.
	UArmyComponent* Army = UArmyComponent::FindArmy(Caster);
	const bool bNeedsPlace = NeedsFreeArmyPlace(Caster, Corpse, Army);
	if (bNeedsPlace && (!Army || Army->IsFull()))
	{
		UE_LOG(LogDTCorpseSpell, Warning, TEXT("Raise fired but %s could not join the army (no army or no free place)."),
			*GetNameSafe(Corpse));
		return;
	}

	const FVector Where = Corpse->GetCorpseLocation();

	// Canon look: rises by RiseHeight, levitates LevitateTime while the summon aura appears, then drops and fights.
	Corpse->BeginRaise(Caster, LevitateTime, RiseHeight);

	if (bNeedsPlace && Army && !Army->AddMember(Corpse))
	{
		UE_LOG(LogDTCorpseSpell, Error, TEXT("Raise: %s was raised but the army refused it after the place check."),
			*GetNameSafe(Corpse));
	}

	SpawnSystemAt(Caster, RiseSystem, Where, FRotator::ZeroRotator);
	PlayRandomSoundAt(Caster, RiseSounds, Where, CastVolume);
	PlayCastSoundOnFire(Context, Where);

	if (UDTPlayerCombatComponent* Combat = Caster->FindComponentByClass<UDTPlayerCombatComponent>())
	{
		Combat->SetSpellTarget(nullptr);
	}
}
```

Reply with the corrected definitions of these functions, in the same block format:
- UDTSpellEffect_Raise::GetRaiseCost
- UDTSpellEffect_Raise::GetCostLine
- UDTSpellEffect_Raise::GetResourceCost
- UDTSpellEffect_Raise::CanTake
- UDTSpellEffect_Raise::Execute

The whole file as it is now, for reference (UE5 Project/Source/DarkTouch/Gameplay/DTSpellEffect_Corpse.cpp):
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

/** A fallen soldier of Caster's own army (canon: revived for RevivePercent of its raise cost). */
static bool IsOwnFallenSoldier(const AActor* Caster, const ADTEnemyCharacter* Corpse)
{
	return Caster && Corpse && Corpse->IsSoldier() && Corpse->GetCommander() == Caster;
}

/** Does raising Corpse need a free army place? A revived soldier still in the army keeps its own place. */
static bool NeedsFreeArmyPlace(const AActor* Caster, const ADTEnemyCharacter* Corpse, const UArmyComponent* Army)
{
	if (IsOwnFallenSoldier(Caster, Corpse) && Army && Army->IsMember(Corpse))
	{
		return false;
	}
	return true;
}

int32 UDTSpellEffect_Raise::GetRaiseCost(const AActor* Caster, const ADTEnemyCharacter* Corpse) const
{
	if (!Corpse)
	{
		return 0;
	}

	// Canon: by rank (Shadow 50, Asset 75, Ace 110, General 150), +GradeCostStep per S grade, -GradeCostStep per B grade.
	int64 RaiseCost = Cost.Get(Corpse->Rank);
	if (const UStatGradesComponent* Grades = Corpse->GetGrades())
	{
		const int32 NumS = Grades->CountGrade(EStatGrade::S);
		const int32 NumB = Grades->CountGrade(EStatGrade::B);
		RaiseCost += static_cast<int64>(GradeCostStep) * (NumS - NumB);
	}
	RaiseCost = FMath::Max<int64>(0, RaiseCost);

	// Canon: a fallen soldier of the player's army comes back for RevivePercent of its cost, rounded down.
	if (IsOwnFallenSoldier(Caster, Corpse))
	{
		RaiseCost = (RaiseCost * FMath::Clamp(RevivePercent, 0, 100)) / 100;
	}

	return static_cast<int32>(FMath::Min<int64>(RaiseCost, MAX_int32 - 1));
}

FText UDTSpellEffect_Raise::GetCostLine(const AActor* Caster, const ADTEnemyCharacter* Corpse) const
{
	if (!Corpse || CostLineText.IsEmpty())
	{
		return FText::GetEmpty();
	}
	FFormatNamedArguments Args;
	Args.Add(TEXT("Cost"), FText::AsNumber(GetRaiseCost(Caster, Corpse)));
	return FText::Format(CostLineText, Args);
}

int32 UDTSpellEffect_Raise::GetResourceCost(const AActor* Caster, const USpellDefinition* Spell) const
{
	// The price of the locked corpse; no corpse any more = cannot be paid, so the spell does not fire.
	const ADTEnemyCharacter* Corpse = GetLockedCorpse(Caster);
	return Corpse ? GetRaiseCost(Caster, Corpse) : MAX_int32;
}

bool UDTSpellEffect_Raise::CanTake(const AActor* Caster, const ADTEnemyCharacter* Corpse, FGameplayTag& OutReason, FText& OutMessage) const
{
	if (!Super::CanTake(Caster, Corpse, OutReason, OutMessage))
	{
		return false;
	}

	// Army place (a revived soldier still in the army keeps its own).
	const UArmyComponent* Army = UArmyComponent::FindArmy(Caster);
	if (NeedsFreeArmyPlace(Caster, Corpse, Army) && (!Army || Army->IsFull()))
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Max"), FText::AsNumber(Army ? Army->MaxMembers : 0));
		OutReason = DTGameplayTags::Fail_ArmyFull;
		OutMessage = FText::Format(ArmyFullText, Args);
		return false;
	}

	const int32 RaiseCost = GetRaiseCost(Caster, Corpse);
	const UResourcePoolComponent* Spirit = UResourcePoolComponent::FindPool(Caster, DTGameplayTags::Resource_Spirit);
	const int32 SpiritNow = Spirit ? Spirit->GetValue() : 0;
	const int32 SpiritMax = Spirit ? Spirit->GetMaxValue() : 0;
	const FText RankText = UEnum::GetDisplayValueAsText(Corpse->Rank);

	// The cap itself is too low for this corpse (designer, W2-GP-38: early Generals and Aces).
	if (RaiseCost > SpiritMax)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Rank"), RankText);
		Args.Add(TEXT("Cost"), FText::AsNumber(RaiseCost));
		Args.Add(TEXT("Max"), FText::AsNumber(SpiritMax));
		OutReason = DTGameplayTags::Fail_SpiritMaxTooLow;
		OutMessage = FText::Format(SpiritMaxTooLowText, Args);
		return false;
	}

	if (!Spirit || !Spirit->CanSpend(RaiseCost))
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Rank"), RankText);
		Args.Add(TEXT("Cost"), FText::AsNumber(RaiseCost));
		Args.Add(TEXT("Spirit"), FText::AsNumber(SpiritNow));
		OutReason = DTGameplayTags::Fail_NotEnoughSpirit;
		OutMessage = FText::Format(NotEnoughSpiritText, Args);
		return false;
	}

	return true;
}

void UDTSpellEffect_Raise::Execute(const FSpellExecutionContext& Context) const
{
	AActor* Caster = Context.Caster;
	ADTEnemyCharacter* Corpse = GetLockedCorpse(Caster);
	if (!Caster || !Corpse)
	{
		UE_LOG(LogDTCorpseSpell, Warning, TEXT("Raise fired with no corpse to raise (it was taken meanwhile)."));
		return;
	}

	// Check the army place first, but join only once the corpse is a soldier of the caster:
	// the army gives a new member its soldier look (mist) when it joins, so the corpse must already be raised.
	UArmyComponent* Army = UArmyComponent::FindArmy(Caster);
	const bool bNeedsPlace = NeedsFreeArmyPlace(Caster, Corpse, Army);
	if (bNeedsPlace && (!Army || Army->IsFull()))
	{
		UE_LOG(LogDTCorpseSpell, Warning, TEXT("Raise fired but %s could not join the army (no army or no free place)."),
			*GetNameSafe(Corpse));
		return;
	}

	const FVector Where = Corpse->GetCorpseLocation();

	// Canon look: rises by RiseHeight, levitates LevitateTime while the summon aura appears, then drops and fights.
	Corpse->BeginRaise(Caster, LevitateTime, RiseHeight);

	if (bNeedsPlace && Army && !Army->AddMember(Corpse))
	{
		UE_LOG(LogDTCorpseSpell, Error, TEXT("Raise: %s was raised but the army refused it after the place check."),
			*GetNameSafe(Corpse));
	}

	SpawnSystemAt(Caster, RiseSystem, Where, FRotator::ZeroRotator);
	PlayRandomSoundAt(Caster, RiseSounds, Where, CastVolume);
	PlayCastSoundOnFire(Context, Where);

	if (UDTPlayerCombatComponent* Combat = Caster->FindComponentByClass<UDTPlayerCombatComponent>())
	{
		Combat->SetSpellTarget(nullptr);
	}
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
