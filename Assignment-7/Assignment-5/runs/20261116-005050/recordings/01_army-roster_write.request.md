# Request: 01_army-roster_write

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

# Feature to write: Army roster: 10 places, one place per soldier, a dismissed or destroyed soldier frees its place

## Functions to write (their bodies are missing; a body marked [agent-gap] is a gap)
- UArmyComponent::UArmyComponent
- UArmyComponent::Prune
- UArmyComponent::AddMember
- UArmyComponent::RemoveMember
- UArmyComponent::Clear
- UArmyComponent::IsMember
- UArmyComponent::GetMembers
- UArmyComponent::GetNumMembers
- UArmyComponent::FindArmy

## GDD, section 7. The army
### Slots

- Each soldier takes a slot. **All 10 army slots are open from the start.**
- **3 of the slots are golden:** a soldier placed in a golden slot gives the player its type's ability as a castable spell (section 8).
- **Dismissing** a soldier frees its slot.

### Behaviour and orders

- With no orders, soldiers **attack the first enemy they see**.
- Soldiers are dragged into **3 command groups** in the army tab.
- **Each group has a hotkey that selects it.** Selecting a group swaps the action bar to the **order bar**, where the player has placed **Attack**, **Protect** and **Move**, like a WoW Rogue's action bar changing in stealth. **Giving an order swaps back to the spells instantly**; pressing the group key again swaps back without giving an order.
- **Three orders:** **Attack**; **Protect** (attack the biggest threat to the player); **Move** (place soldiers, for example to position ranged ones).

### The collection and the run's army

- **Winning a run adds every soldier you raised and won with to your collection**, at the base.
- **A run starts with up to 3 Chosen**: soldiers brought from the collection, depending on player level. None at level 1, then 1, 2 and 3 as Chosen slots unlock (section 12). **The rest of the army is raised on the battlefield**, every run.

| Soldier | Rule | On a win | On a death |
| --- | --- | --- | --- |
| Chosen | 0 to 3 soldiers brought from the collection, by player level | Stay in the collection | Stay in the collection |
| Raised soldiers | Up to the 10-slot cap | Join the collection | Lost |
| Captured elites | Sent to the collection (section 10) | Join the collection | **Lost** |

### Fallen soldiers

- **Any fallen soldier can be revived for 60% of its raise cost**, so stronger soldiers cost more to bring back. Revives work **during combat**: casting **Raise on a dead summon** revives it.
- A raised soldier that falls and is **not revived before the player leaves the current section is lost** for the run. A Chosen that falls stays in the collection.
- Before moving on, the player must decide which fallen soldiers are worth the Spirit.
- Whether reviving is possible during combat or only once the section is clear: to define.
- **When a run ends, every soldier in the collection is ready again**, so the player can start a new run immediately.

## Canon (validated rules and numbers)
- Controls: fully rebindable, bar organised freely like WoW; QWERTY and AZERTY both supported: the game adapts automatically to the connected keyboard layout, number row included (movement ZQSD on AZERTY / WASD on QWERTY, Q and D strafe, the mouse turns the character, jump kept; Deathbolt on the key labelled 3 on either layout; AZERTY/QWERTY fix validated in play by the designer, 2026-10-27, W1-GP-27); spell defaults (to be fitted around the above):  A, E, R, F, 1-5 and Shift + the same (18 slots: 12 spells, 3 golden-slot abilities, 3 command-group keys). Default bar (designer, 2026-11-15): A Rot, E Splinters, R Swap, F Reap, 1 Power of Below, 2 Raw Nova, 3 Deathbolt, 4 Unholy Impale, 5 Grasp, Shift+A Raise, Shift+E Hunger, Shift+R Frenzy
- HUD layout (designer, 2026-10-27): player HP bar below the action bar; enemy HP bars above their heads (world widget); the week-1 HP bar and 12-slot action bar are provisional, the full HUD frame comes later
- Mouse and action bar (designer, 2026-11-08, for now): right click shows the cursor and the camera stops following the mouse; right click again hides it. With the cursor shown, spells are dragged between action bar slots (swap); the keys stay on the slots
- Variants are equipped in variant slots unlocked by player level (6 by level 15); one variant per spell at most
- 10 army slots max at endgame
- All 10 army slots are open from the start
- Dismissing a soldier frees its slot
- 3 golden army slots: a soldier there gives its type ability to the player as a spell
- Player level: max 15; levels 2-15 unlock 5 spells, 6 variant slots, 3 Chosen slots (first at level 2) (order on the Level Unlocks board); levels are gained at the end of a run; experience is kept even on a lost run

## Contract header: UE5 Project/Plugins/GameSystems/Source/Army/Public/ArmyComponent.h
```cpp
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

## The file to complete: UE5 Project/Plugins/GameSystems/Source/Army/Private/ArmyComponent.cpp
```cpp
#include "ArmyComponent.h"
#include "GameFramework/Actor.h"

UArmyComponent::UArmyComponent()
{
	// [agent-gap] body removed before the Assignment 5 run: the agent writes it from the GDD
}

void UArmyComponent::Prune()
{
	// [agent-gap] body removed before the Assignment 5 run: the agent writes it from the GDD
}

bool UArmyComponent::AddMember(AActor* Member)
{
	// [agent-gap] body removed before the Assignment 5 run: the agent writes it from the GDD
	return {};
}

bool UArmyComponent::RemoveMember(AActor* Member)
{
	// [agent-gap] body removed before the Assignment 5 run: the agent writes it from the GDD
	return {};
}

void UArmyComponent::Clear()
{
	// [agent-gap] body removed before the Assignment 5 run: the agent writes it from the GDD
}

bool UArmyComponent::IsMember(const AActor* Actor) const
{
	// [agent-gap] body removed before the Assignment 5 run: the agent writes it from the GDD
	return {};
}

TArray<AActor*> UArmyComponent::GetMembers() const
{
	// [agent-gap] body removed before the Assignment 5 run: the agent writes it from the GDD
	return {};
}

int32 UArmyComponent::GetNumMembers() const
{
	// [agent-gap] body removed before the Assignment 5 run: the agent writes it from the GDD
	return {};
}

UArmyComponent* UArmyComponent::FindArmy(const AActor* Owner)
{
	// [agent-gap] body removed before the Assignment 5 run: the agent writes it from the GDD
	return {};
}

```

## Context: UE5 Project/Plugins/GameSystems/Source/Army/README.md
```
# Army (GameSystems plugin module)

The roster of an army: who serves its owner (raised soldiers, pets...). Reusable: no game code inside; the game
decides what a member does, when it falls and what it costs.

## Plug it into a project
1. Add `"Army"` to your module's dependencies.
2. Add a `UArmyComponent` to the commander (the player) and set `MaxMembers` from your data.
3. `AddMember` when a unit joins, `RemoveMember` when it is dismissed or lost.

## Rules
| Rule | Where |
| --- | --- |
| At most `MaxMembers` members; a full army refuses the next one | `AddMember` |
| An actor is in the roster once | `AddMember` |
| A member keeps its place until removed, alive or fallen | `RemoveMember` |
| A destroyed member no longer counts | `GetMembers`, `GetNumMembers` |

## Events
`OnMemberJoined(Member)`, `OnMemberLeft(Member)`.

## Queries
`IsMember`, `GetMembers`, `GetNumMembers`, `IsFull`, `GetFreePlaces`, static `FindArmy(Owner)`.

## Tests
`GameSystems.Army.*`.

## Dependencies
Core, CoreUObject, Engine.

```

