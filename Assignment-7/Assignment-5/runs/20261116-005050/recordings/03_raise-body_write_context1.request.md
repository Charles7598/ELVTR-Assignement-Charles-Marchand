# Request: 03_raise-body_write_context1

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

# Feature to write: Raise look and result: the body rises slowly, levitates 2 s in the summon aura, drops to the ground and stands up as a soldier of its commander at full health

## Functions to write (their bodies are missing; a body marked [agent-gap] is a gap)
- ADTEnemyCharacter::BeginRaise
- ADTEnemyCharacter::TickRaise
- ADTEnemyCharacter::FinishRaise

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
- Raise look (designer, 2026-11-08): the mob rises slowly in smoke swirling toward the sky, levitates for 2 s while its material gradually changes and the summon aura appears, then drops to the ground and is functional
- Swap: swap places with a soldier (designer, 2026-11-08: the camera travels to the swap target first; meanwhile smoke appears on the player and the targeted summon, hiding the swap for a clean transition); look v1 from the designer's concept (2026-11-13, images/swap-concept.webp): a thread from the arm to the soldier over a rune, both sink into dark smoke with cyan edges, the exchange in a flash halfway, a ring of sparks at each arrival point, a shadow afterimage where each one stood. Validated by the designer (2026-11-13, W2-GP-45): instant, range 30 m, cooldown 15 s, 0.4 s from the cast to the exchange
- Hunger (replaces Death Trap): instant, aimed; targets only the player's own soldiers; hitting one of your summons consumes it, healing the player by its remaining HP; castable while moving; 10 s cooldown; the eaten soldier becomes a corpse again, revivable for 60% of its raise cost (intended loop); Chosen cannot be eaten; heal capped by the eaten soldier's rank: max 30% of player max HP (Shadow), 40% (Asset), 50% (Ace), 60% (General)
- Corpse spells target the corpse under the crosshair within their range (the visible body, which a death throw can carry away from where the unit died); that corpse's aura glows brighter while aimed. A raised soldier stands where its body lay (first version, 2026-11-11, W2-GP-36)
- A raised soldier keeps its rank aura, stronger, with the cold summon palette washed over its body; the player's spells pass through and never hurt its own soldiers (first version, 2026-11-11)
- A raised soldier rises in the full corpse mist; once standing it keeps a light mist, the rank style's soldier mist (`SummonMistSystem`): ten times fewer and smaller tongues; its outline overlay stays (designer, 2026-11-11; written here on 2026-11-16 when the Assignment 5 agent found it only in the code)
- Raised soldiers: join the collection on a win; lost on a defeat
- Any fallen soldier can be revived for 60% of its raise cost, during combat too: casting Raise on a dead summon revives it (designer, 2026-10-29); a raised soldier not revived before leaving the current section is lost for the run
- Rank on corpses: faint aura, weaker than on summons but visible. Look (designer, 2026-11-11, concept): once the body lies still, a glowing rim hugging the corpse's silhouette and thin tongues of mist curling up from it, in the rank's colour (Shadow pale green kept away from the arm's cyan, Asset purple, Ace black with a silver edge, General deep red with a black outline); each tongue is born small and transparent, then grows and fades in, so none pops in (W2-GP-35); nothing on the living. For now each placed enemy has a fixed rank set on it in the level
- Rank on summons: an aura that dominates the summon palette
- Aiming at a corpse opens a world widget above it: name, rank, grade of each stat; gold outline for elites. First version (2026-11-11): name, rank in the rank's colour, Vitalité / Attaque / Vitesse grades (S gold, A plain, B dim) and the Raise price for the player; names drawn from DT_MobNames, grades from DA_StatGrades_Tier1 (tier 1 odds); a raised soldier gets base x grade x rank
- Summon aura: overlay on the skeletal mesh material + small smoke, dominates the base material
- Summon palette (cold): slate #5E6670, ashen blue-grey #3E4650, corpse pale #A9B0B0, emissive cyan #3FE0D0
- One material per type; a Raised parameter switches enemy palette to summon palette

## Contract header: UE5 Project/Source/DarkTouch/Gameplay/DTEnemyCharacter.h
```cpp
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

## The file to complete: UE5 Project/Source/DarkTouch/Gameplay/DTEnemyCharacter.cpp
```cpp
#include "DTEnemyCharacter.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "AIController.h"
#include "ArmyComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/WidgetComponent.h"
#include "DTCombatLibrary.h"
#include "StatGradesComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DTEnemyAIController.h"
#include "DTEnemyDefinition.h"
#include "DTProjectile.h"
#include "DTVisualMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "HealthComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "OverheadBarComponent.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTEnemy, Log, All);

ADTEnemyCharacter::ADTEnemyCharacter()
{
	PrimaryActorTick.bCanEverTick = false;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = ADTEnemyAIController::StaticClass();

	Health = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));
	OverheadBar = CreateDefaultSubobject<UOverheadBarComponent>(TEXT("OverheadBar"));
	OverheadBar->SetupAttachment(RootComponent);
	VisualMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("VisualMesh"));
	VisualMesh->SetupAttachment(GetMesh());
	VisualMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Grades = CreateDefaultSubobject<UStatGradesComponent>(TEXT("Grades"));
	CorpseInfo = CreateDefaultSubobject<UWidgetComponent>(TEXT("CorpseInfo"));
	CorpseInfo->SetupAttachment(RootComponent);
	CorpseInfo->SetWidgetSpace(EWidgetSpace::Screen);
	CorpseInfo->SetDrawAtDesiredSize(true);
	CorpseInfo->SetPivot(FVector2D(0.5f, 1.f));
	CorpseInfo->SetWidgetClass(UDTCorpseInfoWidget::StaticClass());
	CorpseInfo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CorpseInfo->SetVisibility(false);

	bUseControllerRotationYaw = false;
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		// Faces its focus (the target) while it runs and while it swings.
		Move->bOrientRotationToMovement = false;
		Move->bUseControllerDesiredRotation = true;
	}
}

void ADTEnemyCharacter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (MeshComp && BodyMesh)
	{
		MeshComp->SetSkeletalMeshAsset(BodyMesh);
		MeshComp->SetRelativeTransform(BodyMeshOffset);
		if (BodyAnimClass)
		{
			MeshComp->SetAnimInstanceClass(BodyAnimClass);
		}
	}
	ApplyVisualMesh();
}

void ADTEnemyCharacter::ApplyVisualMesh()
{
	if (VisualBodyMesh && !VisualRetargeter)
	{
		UE_LOG(LogDTEnemy, Error, TEXT("%s has a VisualBodyMesh but no VisualRetargeter: the body mesh is shown instead."), *GetName());
	}
	FDTVisualMesh::Apply(GetMesh(), VisualMesh, VisualBodyMesh, VisualRetargeter);
}

void ADTEnemyCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	ApplyDefinition();
}

void ADTEnemyCharacter::ApplyDefinition()
{
	if (!Definition)
	{
		UE_LOG(LogDTEnemy, Error, TEXT("%s has no Definition: assign its DA_Enemy_* asset in the Blueprint."), *GetName());
		return;
	}
	if (Health)
	{
		Health->Config = Definition->Health;
	}
	if (OverheadBar)
	{
		OverheadBar->Config = Definition->OverheadBar;
	}
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->MaxWalkSpeed = Definition->MoveSpeed;
		Move->RotationRate = FRotator(0.f, Definition->TurnRate, 0.f);
	}
}

void ADTEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();
	SpawnTransform = GetActorTransform();
	RollIdentity();
	// Again at BeginPlay (as the player): a Guard placed in the level is copied into the play world without
	// OnConstruction, and its visible mesh then gets a fresh retarget anim instance with no retargeter (stuck in A-pose).
	ApplyVisualMesh();
	// The weapons follow the mesh the player sees (the AccuRIG body when there is one).
	USkeletalMeshComponent* Shown = VisualMesh && VisualMesh->GetSkeletalMeshAsset() && VisualMesh->IsVisible() ? VisualMesh.Get() : GetMesh();
	FDTVisualMesh::AttachHeldItems(this, Shown, HeldItems, HeldItemComponents);
	if (Health)
	{
		Health->OnDamaged.AddUniqueDynamic(this, &ADTEnemyCharacter::HandleDamaged);
		Health->OnDeath.AddUniqueDynamic(this, &ADTEnemyCharacter::HandleDeath);
		Health->OnHealthChanged.AddUniqueDynamic(this, &ADTEnemyCharacter::HandleHealthChanged);
		if (OverheadBar)
		{
			OverheadBar->SetValues(static_cast<float>(Health->GetHealth()), static_cast<float>(Health->GetMaxHealth()), /*bInstant*/ true);
			OverheadBar->SetDead(Health->IsDead());
		}
	}
	RefreshRankSymbol();
	if (IdleBreakAnimations.Num() > 0)
	{
		NextIdleBreakDelay = PickIdleBreakDelay();
		GetWorldTimerManager().SetTimer(IdleBreakTimer, this, &ADTEnemyCharacter::TickIdleBreak, IdleBreakCheckInterval, true);
	}
}

void ADTEnemyCharacter::SetRank(EDTRank NewRank)
{
	Rank = NewRank;
	RefreshRankSymbol();
}

void ADTEnemyCharacter::RefreshRankSymbol()
{
	if (!OverheadBar)
	{
		return;
	}
	if (!RankStyle)
	{
		UE_LOG(LogDTEnemy, Error, TEXT("%s has no RankStyle: its health bar shows no rank symbol. Assign DA_RankStyle in the Blueprint."), *GetName());
		OverheadBar->SetBadge(EUIKitBadgeShape::None, FLinearColor::White);
		return;
	}
	OverheadBar->SetBadge(RankStyle->GetBarSymbol(Rank), RankStyle->GetRankTextColor(Rank));
}

void ADTEnemyCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearAllTimersForObject(this);
	}
	Super::EndPlay(EndPlayReason);
}

bool ADTEnemyCharacter::IsDead() const
{
	return Health && Health->IsDead();
}

bool ADTEnemyCharacter::IsAimTargetable() const
{
	// The player's own soldiers are never a target of the aim assist.
	return !IsDead() && !IsHidden() && !IsSoldier() && !bBeingRaised;
}

FVector ADTEnemyCharacter::GetAimTargetPoint() const
{
	return GetActorLocation(); // Capsule centre (chest height).
}

FGenericTeamId ADTEnemyCharacter::GetGenericTeamId() const
{
	// A soldier fights on its commander's side.
	if (const IGenericTeamAgentInterface* CommanderTeam = Cast<const IGenericTeamAgentInterface>(Commander.Get()))
	{
		return CommanderTeam->GetGenericTeamId();
	}
	return FGenericTeamId(Definition ? Definition->TeamId : 1);
}

USkeletalMeshComponent* ADTEnemyCharacter::GetShownMesh() const
{
	return VisualMesh && VisualMesh->GetSkeletalMeshAsset() && VisualMesh->IsVisible() ? VisualMesh.Get() : GetMesh();
}

FVector ADTEnemyCharacter::GetCorpseLocation() const
{
	const USkeletalMeshComponent* Shown = GetShownMesh();
	static const FName Pelvis(TEXT("pelvis"));
	if (Shown && Shown->GetBoneIndex(Pelvis) != INDEX_NONE)
	{
		return Shown->GetBoneLocation(Pelvis);
	}
	return GetActorLocation();
}

void ADTEnemyCharacter::SetAimedAsCorpse(bool bAimed, const FText& CostLine)
{
	const bool bChanged = bAimedAsCorpse != bAimed;
	bAimedAsCorpse = bAimed;
	if (bChanged)
	{
		ApplyAuraGlow();
	}
	if (CorpseInfo)
	{
		if (bAimed)
		{
			// Canon: aiming at a corpse opens its widget above it.
			RefreshCorpseInfo(CostLine);
			const float Height = RankStyle ? RankStyle->CorpseInfoHeight : 90.f;
			CorpseInfo->SetWorldLocation(GetCorpseLocation() + FVector(0.f, 0.f, Height));
		}
		CorpseInfo->SetVisibility(bAimed);
	}
}

void ADTEnemyCharacter::RollIdentity()
{
	if (UnitName.IsEmpty() && Definition && Definition->Names)
	{
		const TArray<FName> Rows = Definition->Names->GetRowNames();
		if (Rows.Num() > 0)
		{
			if (const FDTMobNameRow* Row = Definition->Names->FindRow<FDTMobNameRow>(Rows[FMath::RandRange(0, Rows.Num() - 1)], TEXT("RollIdentity")))
			{
				UnitName = Row->Name;
			}
		}
	}
	if (Grades && !Grades->HasGrades() && Definition && Definition->Grades)
	{
		Grades->Config = Definition->Grades;
		Grades->Roll(FMath::Rand());
	}
}

void ADTEnemyCharacter::RefreshCorpseInfo(const FText& CostLine)
{
	FDTCorpseInfo Info;
	Info.Name = UnitName;
	Info.Rank = UEnum::GetDisplayValueAsText(Rank);
	Info.RankColor = RankStyle ? RankStyle->GetRankTextColor(Rank) : FLinearColor::White;
	Info.bElite = bElite;
	Info.CostLine = CostLine;
	if (const UStatGradesConfig* Config = Grades ? Grades->Config.Get() : nullptr)
	{
		for (const FGradedStat& Stat : Config->Stats)
		{
			FDTCorpseInfoGrade Line;
			Line.Label = Stat.DisplayName;
			Line.Grade = Grades->GetGrade(Stat.Id);
			Line.GradeText = Config->GetGradeText(Line.Grade);
			Info.Grades.Add(Line);
		}
	}
	CorpseInfoData = Info;
	if (UDTCorpseInfoWidget* Widget = CorpseInfo ? Cast<UDTCorpseInfoWidget>(CorpseInfo->GetWidget()) : nullptr)
	{
		Widget->SetInfo(Info);
	}
}

float ADTEnemyCharacter::GetAttackDamage() const
{
	return Definition ? Definition->AttackDamage * DamageMultiplier * BuffDamageScale : 0.f;
}

void ADTEnemyCharacter::SetCombatBuff(float DamageScale, float AttackRateScale)
{
	BuffDamageScale = FMath::Max(0.f, DamageScale);
	BuffAttackRate = FMath::Max(0.05f, AttackRateScale);
}

float ADTEnemyCharacter::GetAttackInterval() const
{
	return Definition ? Definition->AttackInterval / BuffAttackRate : 0.f;
}

void ADTEnemyCharacter::ApplySoldierStats()
{
	// Canon: effective stat = base x grade x (1 + (rank - 1) x 0.5). Alive as an enemy it had its type's stats.
	const float RankFactor = RankStyle ? RankStyle->GetRankStatFactor(Rank) : 1.f;
	auto Factor = [this, RankFactor](FName Stat) { return (Grades ? Grades->GetMultiplier(Stat) : 1.f) * RankFactor; };
	if (Health)
	{
		Health->SetMaxHealthMultiplier(Factor(DTUnitStats::Vitality));
	}
	DamageMultiplier = Factor(DTUnitStats::Attack);
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->MaxWalkSpeed = (Definition ? Definition->MoveSpeed : Move->MaxWalkSpeed) * Factor(DTUnitStats::Speed);
	}
}

void ADTEnemyCharacter::ResetUnitStats()
{
	if (Health)
	{
		Health->SetMaxHealthMultiplier(1.f);
	}
	DamageMultiplier = 1.f;
	SetCombatBuff(1.f, 1.f);
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		if (Definition)
		{
			Move->MaxWalkSpeed = Definition->MoveSpeed;
		}
	}
}

float ADTEnemyCharacter::GetAuraGlow() const
{
	if (!RankStyle)
	{
		return 0.f;
	}
	float Glow = RankStyle->GetLook(Rank).Glow;
	if (bSummonAura)
	{
		Glow *= RankStyle->SummonGlowScale;
	}
	if (bAimedAsCorpse && !bSummonAura)
	{
		Glow *= RankStyle->AimedGlowScale;
	}
	return Glow;
}

void ADTEnemyCharacter::ApplyAuraGlow()
{
	const float Glow = GetAuraGlow();
	if (CorpseRim)
	{
		CorpseRim->SetScalarParameterValue(TEXT("Glow"), Glow);
	}
	if (CorpseMist)
	{
		CorpseMist->SetVariableFloat(TEXT("Glow"), Glow);
	}
}

bool ADTEnemyCharacter::IsInAttackRange(const AActor* Target, float ExtraTolerance) const
{
	if (!Target || !Definition)
	{
		return false;
	}
	return GetEdgeGap(Target) <= Definition->AttackRange + ExtraTolerance;
}

float ADTEnemyCharacter::GetEdgeGap(const AActor* Target) const
{
	if (!Target)
	{
		return BIG_NUMBER;
	}
	float MyRadius = 0.f;
	if (const UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		MyRadius = Capsule->GetScaledCapsuleRadius();
	}
	float TargetRadius = 0.f;
	if (const ACharacter* TargetCharacter = Cast<ACharacter>(Target))
	{
		if (const UCapsuleComponent* Capsule = TargetCharacter->GetCapsuleComponent())
		{
			TargetRadius = Capsule->GetScaledCapsuleRadius();
		}
	}
	return FVector::Dist2D(GetActorLocation(), Target->GetActorLocation()) - MyRadius - TargetRadius;
}

bool ADTEnemyCharacter::IsInChargeWindow(float EdgeGap, float TravelDistance, float Reach)
{
	// Rule (designer, 2026-11-12): the clip carries it TravelDistance forward; launched when the gap left is between
	// that distance and that distance plus its reach, it ends in reach of the target.
	return TravelDistance > 0.f && EdgeGap >= TravelDistance && EdgeGap <= TravelDistance + FMath::Max(0.f, Reach);
}

float ADTEnemyCharacter::SampleTravelProfile(const TArray<FVector2D>& Profile, float Time)
{
	if (Profile.Num() == 0)
	{
		return 0.f;
	}
	if (Time <= Profile[0].X)
	{
		return static_cast<float>(Profile[0].Y);
	}
	for (int32 Index = 1; Index < Profile.Num(); ++Index)
	{
		const FVector2D& A = Profile[Index - 1];
		const FVector2D& B = Profile[Index];
		if (Time <= B.X)
		{
			const double Span = B.X - A.X;
			return static_cast<float>(Span > 0.0 ? FMath::Lerp(A.Y, B.Y, (Time - A.X) / Span) : B.Y);
		}
	}
	return static_cast<float>(Profile.Last().Y);
}

void ADTEnemyCharacter::TickChargeMove()
{
	const float Step = GetWorldTimerManager().GetTimerRate(ChargeMoveTimer);
	UCharacterMovementComponent* Move = GetCharacterMovement();
	const float Length = ChargeAttack.Animation ? ChargeAttack.Animation->GetPlayLength() : 0.f;
	if (!bChargeAttacking || IsDead() || !Move || ChargeElapsed >= Length)
	{
		StopChargeMove();
		return;
	}
	ChargeElapsed += Step;
	const float Goal = SampleTravelProfile(ChargeAttack.TravelProfile, ChargeElapsed);
	const float Delta = Goal - ChargeTravelled;
	if (Delta > 0.f)
	{
		// Swept: it stops against the target or a wall instead of passing through.
		FHitResult Hit;
		Move->SafeMoveUpdatedComponent(ChargeDirection * Delta, GetActorRotation(), /*bSweep*/ true, Hit);
	}
	ChargeTravelled = Goal;
}

void ADTEnemyCharacter::StopChargeMove()
{
	GetWorldTimerManager().ClearTimer(ChargeMoveTimer);
}

bool ADTEnemyCharacter::CanChargeAttack(const AActor* Target) const
{
	return Definition && Target && ChargeAttack.Animation && !bAttacking && !IsDead() && !bRooted && !bBeingRaised
		&& IsInChargeWindow(GetEdgeGap(Target), ChargeAttack.TravelDistance, Definition->AttackRange);
}

void ADTEnemyCharacter::StartChargeAttack(AActor* Target)
{
	if (!CanChargeAttack(Target))
	{
		return;
	}
	UE_LOG(LogDTEnemy, Log, TEXT("%s charge attack at %s from %.0f cm (clip covers %.0f cm)."), *GetName(), *GetNameSafe(Target),
		GetEdgeGap(Target), ChargeAttack.TravelDistance);
	StopIdleBreak();
	bAttacking = true;
	bChargeAttacking = true;
	AttackTarget = Target;
	// Played at its own speed: the distance it covers was measured at play rate 1. The clip plays in place and the
	// enemy is moved along its travel profile, straight at where the target stands now.
	PlaySlotAnimation(ChargeAttack.Animation, 1.f);
	ChargeDirection = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	if (ChargeDirection.IsNearlyZero())
	{
		ChargeDirection = GetActorForwardVector().GetSafeNormal2D();
	}
	ChargeElapsed = 0.f;
	ChargeTravelled = 0.f;
	GetWorldTimerManager().SetTimer(ChargeMoveTimer, this, &ADTEnemyCharacter::TickChargeMove, 1.f / 60.f, true);
	if (USoundBase* Sound = ADTProjectile::PickRandomSound(AttackSounds))
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation(), SoundVolume);
	}
	OnAttackStarted.Broadcast(Target);
	const float Length = ChargeAttack.Animation->GetPlayLength();
	GetWorldTimerManager().SetTimer(AttackHitTimer, this, &ADTEnemyCharacter::LandAttack, FMath::Clamp(ChargeAttack.HitTime, 0.01f, Length), false);
	GetWorldTimerManager().SetTimer(AttackEndTimer, this, &ADTEnemyCharacter::EndAttack, FMath::Max(0.02f, Length), false);
}

bool ADTEnemyCharacter::IsQuietForIdleBreak() const
{
	if (IsDead() || bAttacking || bBeingRaised || bRooted || GetVelocity().Size2D() > 10.f)
	{
		return false;
	}
	const ADTEnemyAIController* AI = Cast<ADTEnemyAIController>(GetController());
	return !AI || !AI->GetTarget();
}

float ADTEnemyCharacter::PickIdleBreakDelay() const
{
	const float Low = Definition ? FMath::Max(0.f, Definition->IdleBreakIntervalMin) : 10.f;
	const float High = Definition ? FMath::Max(Low, Definition->IdleBreakIntervalMax) : 20.f;
	return FMath::FRandRange(Low, High);
}

void ADTEnemyCharacter::TickIdleBreak()
{
	if (IdleBreakAnimations.Num() == 0)
	{
		return;
	}
	if (NextIdleBreakDelay < 0.f)
	{
		NextIdleBreakDelay = PickIdleBreakDelay(); // Clips given after BeginPlay.
	}
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (!IsQuietForIdleBreak())
	{
		// Rule (designer, 2026-11-12): anything happening (a target, moving, a swing, a hit) restarts the count.
		StopIdleBreak();
		QuietTime = 0.f;
		return;
	}
	if (bPlayingIdleBreak)
	{
		if (Now >= IdleBreakEndTime)
		{
			bPlayingIdleBreak = false;
			QuietTime = 0.f;
			NextIdleBreakDelay = PickIdleBreakDelay();
		}
		return;
	}
	QuietTime += IdleBreakCheckInterval;
	if (QuietTime >= NextIdleBreakDelay)
	{
		UAnimSequenceBase* Clip = IdleBreakAnimations[FMath::RandRange(0, IdleBreakAnimations.Num() - 1)];
		if (Clip)
		{
			PlaySlotAnimation(Clip, 1.f);
			bPlayingIdleBreak = true;
			IdleBreakEndTime = Now + Clip->GetPlayLength();
			++IdleBreakCount;
			UE_LOG(LogDTEnemy, Log, TEXT("%s idle break %s after %.1f s of quiet."), *GetName(), *Clip->GetName(), QuietTime);
		}
		QuietTime = 0.f;
	}
}

void ADTEnemyCharacter::StopIdleBreak()
{
	if (bPlayingIdleBreak)
	{
		bPlayingIdleBreak = false;
		StopSlotAnimation();
	}
}

void ADTEnemyCharacter::PlaySlotAnimation(UAnimSequenceBase* Animation, float PlayRate)
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	UAnimInstance* Anim = MeshComp ? MeshComp->GetAnimInstance() : nullptr;
	if (Animation && Anim)
	{
		Anim->PlaySlotAnimationAsDynamicMontage(Animation, AnimSlot, AnimBlendTime, AnimBlendTime, PlayRate);
	}
}

void ADTEnemyCharacter::StopSlotAnimation()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (UAnimInstance* Anim = MeshComp ? MeshComp->GetAnimInstance() : nullptr)
	{
		Anim->StopSlotAnimation(AnimBlendTime, AnimSlot);
	}
}

float ADTEnemyCharacter::GetAttackPlayRate(const FDTEnemyAttackAnimation& Attack) const
{
	const float Windup = Definition ? Definition->AttackWindup / BuffAttackRate : 0.f;
	if (Attack.HitTime <= 0.f || Windup <= 0.f)
	{
		return 1.f;
	}
	// Rule: the blade meets the target when the damage lands, whatever the clip's own timing.
	const float Low = FMath::Max(0.05f, FMath::Min(MinAttackPlayRate, MaxAttackPlayRate));
	return FMath::Clamp(Attack.HitTime / Windup, Low, FMath::Max(Low, MaxAttackPlayRate));
}

void ADTEnemyCharacter::StartAttack(AActor* Target)
{
	if (!Definition || !Target || bAttacking || IsDead())
	{
		return;
	}
	StopIdleBreak();
	bAttacking = true;
	AttackTarget = Target;
	AttackHitsLanded = 0;
	PendingHitDelays.Reset();
	if (AttackAnimations.Num() > 0)
	{
		const FDTEnemyAttackAnimation& Attack = AttackAnimations[FMath::RandRange(0, AttackAnimations.Num() - 1)];
		const float Rate = GetAttackPlayRate(Attack);
		PlaySlotAnimation(Attack.Animation, Rate);
		// Follow-up hits (a double strike): each comes its own clip time after the previous one, at the play rate.
		float Previous = Attack.HitTime;
		for (const float Time : Attack.FollowUpHitTimes)
		{
			if (Time > Previous)
			{
				PendingHitDelays.Add((Time - Previous) / FMath::Max(0.05f, Rate));
				Previous = Time;
			}
		}
	}
	if (USoundBase* Sound = ADTProjectile::PickRandomSound(AttackSounds))
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation(), SoundVolume);
	}
	OnAttackStarted.Broadcast(Target);
	// Rule: the hit lands after the windup, so the player can read it and step out of reach.
	GetWorldTimerManager().SetTimer(AttackHitTimer, this, &ADTEnemyCharacter::LandAttack, FMath::Max(0.01f, Definition->AttackWindup / BuffAttackRate), false);
}

void ADTEnemyCharacter::LandAttack()
{
	AActor* Target = AttackTarget.Get();
	if (Definition && Target && !IsDead() && IsInAttackRange(Target, Definition->AttackRangeTolerance))
	{
		const UHealthComponent* TargetHealth = Target->FindComponentByClass<UHealthComponent>();
		if (TargetHealth && !TargetHealth->IsDead())
		{
			UGameplayStatics::ApplyDamage(Target, GetAttackDamage(), GetController(), this, UDamageType::StaticClass());
			if (USoundBase* Sound = ADTProjectile::PickRandomSound(AttackHitSounds))
			{
				UGameplayStatics::PlaySoundAtLocation(this, Sound, Target->GetActorLocation(), SoundVolume);
			}
			OnAttackHit.Broadcast(Target);
			++AttackHitsLanded;
		}
	}
	if (PendingHitDelays.Num() > 0 && !IsDead())
	{
		// The next swing of the same attack: still attacking, the recovery comes after the last one.
		const float Delay = PendingHitDelays[0];
		PendingHitDelays.RemoveAt(0);
		GetWorldTimerManager().SetTimer(AttackHitTimer, this, &ADTEnemyCharacter::LandAttack, FMath::Max(0.01f, Delay), false);
		return;
	}
	if (bChargeAttacking)
	{
		return; // The charge attack ends with its clip (StartChargeAttack set the end), not after the recovery.
	}
	const float Recovery = Definition ? Definition->AttackRecovery / BuffAttackRate : 0.f;
	if (Recovery > 0.f)
	{
		GetWorldTimerManager().SetTimer(AttackEndTimer, this, &ADTEnemyCharacter::EndAttack, Recovery, false);
	}
	else
	{
		EndAttack();
	}
}

void ADTEnemyCharacter::EndAttack()
{
	bAttacking = false;
	bChargeAttacking = false;
	StopChargeMove();
	AttackTarget.Reset();
}

void ADTEnemyCharacter::ApplyRoot(float Duration)
{
	if (Duration <= 0.f || IsDead())
	{
		return;
	}
	FTimerManager& Timers = GetWorldTimerManager();
	if (bRooted && Timers.GetTimerRemaining(RootTimer) >= Duration)
	{
		return;
	}
	bRooted = true;
	if (AController* MyController = GetController())
	{
		MyController->StopMovement();
	}
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->StopMovementImmediately();
	}
	Timers.SetTimer(RootTimer, this, &ADTEnemyCharacter::EndRoot, Duration, false);
}

void ADTEnemyCharacter::EndRoot()
{
	bRooted = false;
}

void ADTEnemyCharacter::HandleDamaged(int32 Amount, AActor* DamageInstigator)
{
	if (DamageInstigator && DamageInstigator != this)
	{
		LastAttacker = DamageInstigator;
	}
	if (IsDead())
	{
		return;
	}
	if (HitTakenSystem)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, HitTakenSystem, GetActorLocation());
	}
	// In place, upper body only; never interrupts the swing (the attack montage keeps priority).
	if (HitReactAnimation && !bAttacking)
	{
		PlaySlotAnimation(HitReactAnimation, 1.f);
	}
}

void ADTEnemyCharacter::HandleHealthChanged(int32 OldHealth, int32 NewHealth, int32 MaxHealth, AActor* InstigatorActor)
{
	if (OverheadBar)
	{
		OverheadBar->SetValues(static_cast<float>(NewHealth), static_cast<float>(MaxHealth));
	}
}

void ADTEnemyCharacter::HandleDeath(AActor* Killer)
{
	// A fallen soldier loses its summon aura; its corpse shows the rank aura again (it keeps its army place).
	HideCorpseAura();
	GetWorldTimerManager().ClearTimer(AttackHitTimer);
	GetWorldTimerManager().ClearTimer(AttackEndTimer);
	GetWorldTimerManager().ClearTimer(RootTimer);
	bAttacking = false;
	GetWorldTimerManager().ClearTimer(ChargeMoveTimer);
	PendingHitDelays.Reset();
	bChargeAttacking = false;
	bPlayingIdleBreak = false;
	QuietTime = 0.f;
	bRooted = false;
	AttackTarget.Reset();
	if (OverheadBar)
	{
		OverheadBar->SetDead(true);
	}
	if (AController* MyController = GetController())
	{
		MyController->StopMovement();
	}
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->StopMovementImmediately();
		Move->DisableMovement();
	}
	// The corpse stays (Raise needs it) but no longer blocks anyone or any spell.
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (MeshComp)
	{
		StopSlotAnimation();
		float FallTime = 2.f; // Ragdoll: about the time it takes to settle.
		if (DeathAnimations.Num() > 0)
		{
			UAnimSequenceBase* Anim = DeathAnimations[FMath::RandRange(0, DeathAnimations.Num() - 1)];
			if (Anim)
			{
				MeshComp->PlayAnimation(Anim, /*bLooping*/ false);
				FallTime = Anim->GetPlayLength();
			}
		}
		// The rank aura lights up once the body lies still.
		if (RankStyle)
		{
			GetWorldTimerManager().SetTimer(CorpseAuraTimer, this, &ADTEnemyCharacter::ShowCorpseAura, FallTime + RankStyle->AuraDelay, false);
		}
		else
		{
			MeshComp->SetCollisionProfileName(TEXT("Ragdoll"));
			MeshComp->SetSimulatePhysics(true);
		}
	}
	if (USoundBase* Sound = ADTProjectile::PickRandomSound(DeathSounds))
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation(), SoundVolume);
	}
	UE_LOG(LogDTEnemy, Log, TEXT("%s died (killed by %s), corpse stays."), *GetName(), *GetNameSafe(Killer));
	OnDied.Broadcast(this);
}

void ADTEnemyCharacter::ShowCorpseAura()
{
	if (!RankStyle || !IsDead() || bBeingRaised)
	{
		return;
	}
	ShowRankAura(/*bSummon*/ false, RankStyle->AuraFadeInTime);
}

void ADTEnemyCharacter::ShowRankAura(bool bSummon, float FadeInTime)
{
	if (!RankStyle)
	{
		return;
	}
	HideCorpseAura();
	bSummonAura = bSummon;
	const FDTRankAuraLook& Look = RankStyle->GetLook(Rank);
	const float Glow = GetAuraGlow();
	// On the mesh the player sees (the AccuRIG body when there is one).
	USkeletalMeshComponent* Shown = GetShownMesh();
	if (!Shown)
	{
		return;
	}
	if (RankStyle->CorpseRimMaterial)
	{
		CorpseRim = UMaterialInstanceDynamic::Create(RankStyle->CorpseRimMaterial, this);
		CorpseRim->SetVectorParameterValue(TEXT("AuraColor"), Look.AuraColor);
		CorpseRim->SetVectorParameterValue(TEXT("EdgeColor"), Look.EdgeColor);
		CorpseRim->SetScalarParameterValue(TEXT("Glow"), Glow);
		CorpseRim->SetScalarParameterValue(TEXT("Fade"), 0.f);
		// A soldier: the cold summon palette washes over the whole body (a corpse keeps its own colours).
		CorpseRim->SetVectorParameterValue(TEXT("TintColor"), RankStyle->SummonTint);
		CorpseRim->SetScalarParameterValue(TEXT("TintOpacity"), bSummon ? RankStyle->SummonTintOpacity : 0.f);
		Shown->SetOverlayMaterial(CorpseRim);
	}
	else
	{
		UE_LOG(LogDTEnemy, Error, TEXT("%s: RankStyle has no CorpseRimMaterial, the corpse aura has no outline."), *GetName());
	}
	if (RankStyle->CorpseMistSystem)
	{
		// Our own component (not SpawnSystemAttached, which spawns nothing where the engine cannot render): it lives with
		// the corpse, its skeletal mesh sampling reads its attach parent.
		CorpseMist = NewObject<UNiagaraComponent>(this, NAME_None, RF_Transient);
		if (CorpseMist)
		{
			CorpseMist->SetAsset(RankStyle->CorpseMistSystem);
			CorpseMist->SetupAttachment(Shown);
			CorpseMist->SetAutoActivate(false);
			CorpseMist->RegisterComponent();
			CorpseMist->SetVariableLinearColor(TEXT("AuraColor"), Look.AuraColor);
			CorpseMist->SetVariableLinearColor(TEXT("EdgeColor"), Look.EdgeColor);
			CorpseMist->SetVariableFloat(TEXT("Glow"), Glow);
			CorpseMist->SetVariableFloat(TEXT("Fade"), 0.f);
			CorpseMist->Activate(/*bReset*/ true);
		}
	}
	else
	{
		UE_LOG(LogDTEnemy, Error, TEXT("%s: RankStyle has no CorpseMistSystem, the corpse aura has no mist."), *GetName());
	}
	bCorpseAuraShown = true;
	CorpseAuraFade = 0.f;
	AuraFadeDuration = FadeInTime;
	GetWorldTimerManager().SetTimer(CorpseAuraTimer, this, &ADTEnemyCharacter::TickCorpseAuraFade, 1.f / 30.f, true);
}

void ADTEnemyCharacter::TickCorpseAuraFade()
{
	const float FadeInTime = AuraFadeDuration;
	CorpseAuraFade = FadeInTime > KINDA_SMALL_NUMBER ? FMath::Min(1.f, CorpseAuraFade + (1.f / 30.f) / FadeInTime) : 1.f;
	if (CorpseRim)
	{
		CorpseRim->SetScalarParameterValue(TEXT("Fade"), CorpseAuraFade);
	}
	if (CorpseMist)
	{
		CorpseMist->SetVariableFloat(TEXT("Fade"), CorpseAuraFade);
	}
	if (CorpseAuraFade >= 1.f)
	{
		GetWorldTimerManager().ClearTimer(CorpseAuraTimer);
	}
}

void ADTEnemyCharacter::HideCorpseAura()
{
	GetWorldTimerManager().ClearTimer(CorpseAuraTimer);
	for (USkeletalMeshComponent* Comp : { GetMesh(), VisualMesh.Get() })
	{
		if (Comp && CorpseRim && Comp->GetOverlayMaterial() == CorpseRim)
		{
			Comp->SetOverlayMaterial(nullptr);
		}
	}
	CorpseRim = nullptr;
	if (CorpseMist)
	{
		CorpseMist->DestroyComponent();
		CorpseMist = nullptr;
	}
	bCorpseAuraShown = false;
	bSummonAura = false;
	CorpseAuraFade = 0.f;
}

void ADTEnemyCharacter::BeginRaise(AActor* InCommander, float Duration, float InRiseHeight)
{
	// [agent-gap] body removed before the Assignment 5 run: the agent writes it from the GDD
}

void ADTEnemyCharacter::TickRaise()
{
	// [agent-gap] body removed before the Assignment 5 run: the agent writes it from the GDD
}

void ADTEnemyCharacter::FinishRaise()
{
	// [agent-gap] body removed before the Assignment 5 run: the agent writes it from the GDD
}

void ADTEnemyCharacter::ConsumeCorpse()
{
	if (!IsDead())
	{
		return;
	}
	GetWorldTimerManager().ClearTimer(RaiseTimer);
	HideCorpseAura();
	SetAimedAsCorpse(false);
	bBeingRaised = false;
	// A fallen soldier eaten by Reap is gone for good: its army place frees up.
	if (UArmyComponent* Army = UArmyComponent::FindArmy(Commander.Get()))
	{
		Army->RemoveMember(this);
	}
	Commander.Reset();
	SetActorHiddenInGame(true);
	UE_LOG(LogDTEnemy, Log, TEXT("%s: corpse consumed."), *GetName());
}

void ADTEnemyCharacter::ResetEnemy()
{
	HideCorpseAura();
	GetWorldTimerManager().ClearTimer(RaiseTimer);
	bBeingRaised = false;
	bAimedAsCorpse = false;
	RaiseDropElapsed = -1.f;
	// Back to its own side (debug reset): it leaves the player's army.
	if (UArmyComponent* Army = UArmyComponent::FindArmy(Commander.Get()))
	{
		Army->RemoveMember(this);
	}
	Commander.Reset();
	ResetUnitStats();
	if (CorpseInfo)
	{
		CorpseInfo->SetVisibility(false);
	}
	SetActorHiddenInGame(false);
	GetWorldTimerManager().ClearTimer(AttackHitTimer);
	GetWorldTimerManager().ClearTimer(AttackEndTimer);
	GetWorldTimerManager().ClearTimer(RootTimer);
	bAttacking = false;
	GetWorldTimerManager().ClearTimer(ChargeMoveTimer);
	PendingHitDelays.Reset();
	bChargeAttacking = false;
	bPlayingIdleBreak = false;
	QuietTime = 0.f;
	bRooted = false;
	AttackTarget.Reset();
	LastAttacker.Reset();
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetSimulatePhysics(false);
		MeshComp->SetCollisionProfileName(TEXT("CharacterMesh"));
		MeshComp->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		MeshComp->SetRelativeTransform(BodyMeshOffset);
		if (BodyAnimClass)
		{
			MeshComp->SetAnimationMode(EAnimationMode::AnimationBlueprint);
			MeshComp->SetAnimInstanceClass(BodyAnimClass);
		}
	}
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}
	SetActorTransform(SpawnTransform, false, nullptr, ETeleportType::TeleportPhysics);
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->SetMovementMode(MOVE_Walking);
	}
	if (Health)
	{
		if (Health->IsDead())
		{
			Health->Revive();
		}
		else
		{
			Health->ResetToMax();
		}
	}
	if (OverheadBar && Health)
	{
		OverheadBar->SetValues(static_cast<float>(Health->GetHealth()), static_cast<float>(Health->GetMaxHealth()), /*bInstant*/ true);
		OverheadBar->SetDead(false);
	}
	if (ADTEnemyAIController* AI = Cast<ADTEnemyAIController>(GetController()))
	{
		AI->SetGenericTeamId(GetGenericTeamId());
		AI->ResetAI();
	}
}

```

## Context: UE5 Project/Source/DarkTouch/Gameplay/DTCombatLibrary.h
```
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DTCombatLibrary.generated.h"

class USpellDefinition;

/** Shared combat helpers: spell damage (with procs), who is an enemy, targets in an area. */
UCLASS()
class DARKTOUCH_API UDTCombatLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * A spell of Caster hits Target for Damage: applies the damage (rounded down by the target's health) and tells
	 * the caster's combat component, which rolls the procs. Does nothing on a dead or invalid target.
	 * Returns true if the hit landed.
	 */
	static bool DealSpellDamage(AActor* Caster, AActor* Target, float Damage, const USpellDefinition* Spell, AActor* DamageCauser, bool bLaterTick = false);

	/** The skeletal mesh the player sees on an actor: visible, with the most bones (the body, not a held item). */
	static class USkeletalMeshComponent* FindVisibleBody(const AActor* Actor);

	/** Is Other an enemy of Viewer? Same team (IGenericTeamAgentInterface on the actor or its controller) = not hostile;
	 *  an actor without a team (training dummy) is hostile to everyone. Never hostile to itself. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch|Combat")
	static bool IsHostile(const AActor* Viewer, const AActor* Other);

	/** Has a health component and is not dead. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch|Combat")
	static bool IsAlive(const AActor* Actor);

	/** Living enemies of Caster whose collision touches the sphere (pawns only), each once. */
	static void GatherEnemiesInRadius(const AActor* Caster, const FVector& Center, float Radius, TArray<AActor*>& OutEnemies);

	/**
	 * The Splinters cone, seen from above: starts as a flat base of width BaseWidth at Origin, its sides open by
	 * HalfAngleDeg each, its far edge is rounded at Length from Origin. TargetRadius widens it by the target's size.
	 * Height is ignored up to MaxHeight.
	 */
	static bool IsInCone(const FVector& Origin, const FVector& Direction, float Length, float HalfAngleDeg, float BaseWidth, float MaxHeight, const FVector& TargetLocation, float TargetRadius);

	/** Where the ground is under (or near) a point: a downward trace, or the point itself if nothing is found. */
	static FVector FindGroundBelow(const UWorld* World, const FVector& Point, const AActor* Ignore);

	/**
	 * The corpse a corpse spell (Raise, Reap) would take: among the corpses within Range of the caster (to the body
	 * the player sees), the one closest to the crosshair ray, if it lies within AimAngleDeg of the ray or within
	 * AimRadius cm of it. Null when there is none. Uses the caster's UAimingComponent ray (its eyes without one).
	 */
	static class ADTEnemyCharacter* FindAimedCorpse(const AActor* Caster, float Range, float AimAngleDeg, float AimRadius);

	/** Same search among the living pawns hostile to the caster (Rot), to their centre. Null when there is none. */
	static AActor* FindAimedEnemy(const AActor* Caster, float Range, float AimAngleDeg, float AimRadius);

	/** Same search among the caster's own soldiers that stand and fight (Swap). Null when there is none. */
	static class ADTEnemyCharacter* FindAimedSoldier(const AActor* Caster, float Range, float AimAngleDeg, float AimRadius);

	/** Is Unit one of Commander's soldiers, alive and standing (not rising, not fallen)? */
	static bool IsStandingSoldierOf(const class ADTEnemyCharacter* Unit, const AActor* Commander);
};

```

## Context: UE5 Project/Plugins/GameSystems/Source/Health/Public/HealthComponent.h
```
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HealthComponent.generated.h"

class UHealthConfig;
class UDamageType;
class AController;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FHealthChangedSignature, int32, OldHealth, int32, NewHealth, int32, MaxHealth, AActor*, Instigator);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDamagedSignature, int32, Amount, AActor*, Instigator);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDeathSignature, AActor*, Killer);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FRevivedSignature);

/**
 * Whole-number health. Damage is always rounded down to a whole number before it is applied.
 * Listens to the owner's engine damage (UGameplayStatics::ApplyDamage), so any damage source works
 * without knowing this component. Max health comes from a UHealthConfig asset.
 */
UCLASS(ClassGroup = (GameSystems), meta = (BlueprintSpawnableComponent))
class HEALTH_API UHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHealthComponent();

	/** Max health. Required. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	TObjectPtr<UHealthConfig> Config;

	/** Health changed (damage, heal, revive). */
	UPROPERTY(BlueprintAssignable, Category = "Health|Events")
	FHealthChangedSignature OnHealthChanged;

	/** A hit landed (even one rounded down to 0 damage). Amount = whole damage applied. */
	UPROPERTY(BlueprintAssignable, Category = "Health|Events")
	FDamagedSignature OnDamaged;

	/** Health reached 0. */
	UPROPERTY(BlueprintAssignable, Category = "Health|Events")
	FDeathSignature OnDeath;

	/** Back to full health after a death. */
	UPROPERTY(BlueprintAssignable, Category = "Health|Events")
	FRevivedSignature OnRevived;

	/** Applies damage. The amount is rounded down to a whole number. Returns the whole damage really applied. */
	UFUNCTION(BlueprintCallable, Category = "Health")
	int32 ApplyDamage(float RawAmount, AActor* InInstigator);

	/** Heals by a whole amount (rounded down), never above max. Does nothing when dead. Returns the amount healed. */
	UFUNCTION(BlueprintCallable, Category = "Health")
	int32 Heal(float RawAmount, AActor* InInstigator);

	/** Sets health to max (from the config). Used at start and on revive. */
	UFUNCTION(BlueprintCallable, Category = "Health")
	void ResetToMax();

	/** Brings a dead owner back at full health. */
	UFUNCTION(BlueprintCallable, Category = "Health")
	void Revive();

	UFUNCTION(BlueprintPure, Category = "Health")
	int32 GetHealth() const { return CurrentHealth; }

	/** Max health = the config's MaxHealth x Multiplier, rounded down (at least 1); e.g. a unit's grade and rank.
	 *  Health keeps its fraction of the max. */
	UFUNCTION(BlueprintCallable, Category = "Health")
	void SetMaxHealthMultiplier(float Multiplier);

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetMaxHealthMultiplier() const { return MaxHealthMultiplier; }

	UFUNCTION(BlueprintPure, Category = "Health")
	int32 GetMaxHealth() const;

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetHealthPercent() const;

	UFUNCTION(BlueprintPure, Category = "Health")
	bool IsDead() const { return bDead; }

	/** The rounding rule, shared with tests: damage and HP loss are rounded down to a whole number. */
	static int32 RoundDamage(float RawAmount);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser);

	int32 CurrentHealth = 0;
	float MaxHealthMultiplier = 1.f;
	bool bDead = false;
};

```

## Context: UE5 Project/Plugins/GameSystems/Source/UIKit/Public/OverheadBarComponent.h
```
#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "Engine/DataAsset.h"
#include "UIKitTypes.h"
#include "OverheadBarComponent.generated.h"

class UResourceBarWidget;

/** Numbers of an overhead bar (enemy HP above the head). One asset per kind of bar. */
UCLASS(BlueprintType)
class UIKIT_API UOverheadBarConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** The bar widget (a thin WBP of UResourceBarWidget). None = the C++ default layout. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overhead Bar")
	TSubclassOf<UResourceBarWidget> WidgetClass;

	/** Size of the bar on screen, reference pixels at 1080p (the bar keeps this size at any distance). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overhead Bar")
	FVector2D BarSize = FVector2D(120.0, 12.0);

	/** Height of the bar's bottom edge above the owner's root (capsule centre for a character), cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overhead Bar", meta = (Units = "cm"))
	float HeightOffset = 125.f;

	/** The bar hides beyond this distance from the camera, cm. 0 = no limit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overhead Bar", meta = (ClampMin = "0", Units = "cm"))
	float MaxVisibleDistance = 3000.f;

	/** Hide the bar while the owner is dead. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overhead Bar")
	bool bHideWhenDead = true;

	/** Show "current / max" on the bar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overhead Bar")
	bool bShowValueText = false;
};

/**
 * A resource bar drawn above an actor (enemy HP), in screen space so it keeps its pixel size and stays readable.
 * Generic: it never reads gameplay. The owner calls SetValues on a change and SetDead on death / revive.
 * Hides when dead (config) and beyond MaxVisibleDistance from the local player's camera.
 */
UCLASS(ClassGroup = (UI), meta = (BlueprintSpawnableComponent))
class UIKIT_API UOverheadBarComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	UOverheadBarComponent();

	/** Size, height, visibility distance and widget class. Set before BeginPlay (the owner may set it from its own data). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Overhead Bar")
	TObjectPtr<UOverheadBarConfig> Config;

	/** New values. bInstant: no damage trail (first bind, revive). */
	UFUNCTION(BlueprintCallable, Category = "Overhead Bar")
	void SetValues(float Current, float Max, bool bInstant = false);

	/** The owner died (true) or came back (false). */
	UFUNCTION(BlueprintCallable, Category = "Overhead Bar")
	void SetDead(bool bInDead);

	/** A symbol left of the bar (a unit's rank), in Color. None hides it. Kept until the widget exists. */
	UFUNCTION(BlueprintCallable, Category = "Overhead Bar")
	void SetBadge(EUIKitBadgeShape Shape, FLinearColor Color);

	UFUNCTION(BlueprintPure, Category = "Overhead Bar")
	EUIKitBadgeShape GetBadgeShape() const { return BadgeShape; }

	UFUNCTION(BlueprintPure, Category = "Overhead Bar")
	FLinearColor GetBadgeColor() const { return BadgeColor; }

	UFUNCTION(BlueprintPure, Category = "Overhead Bar")
	bool IsBarShown() const { return bShown; }

	UFUNCTION(BlueprintPure, Category = "Overhead Bar")
	bool IsOwnerDead() const { return bDead; }

	/** Current / Max, 0..1. */
	UFUNCTION(BlueprintPure, Category = "Overhead Bar")
	float GetFraction() const { return MaxValue > 0.f ? FMath::Clamp(CurrentValue / MaxValue, 0.f, 1.f) : 0.f; }

	/** The bar widget, once created (null before BeginPlay or without a local player). */
	UResourceBarWidget* GetBarWidget() const;

	/**
	 * The visibility rule. DistanceToViewer < 0 = no viewer known (shown). MaxVisibleDistance 0 = no distance limit.
	 * Shown at exactly MaxVisibleDistance.
	 */
	static bool ShouldShowBar(bool bIsDead, bool bHideWhenDead, float DistanceToViewer, float MaxVisibleDistance);

	/** Applies the config: widget class, size, height. Called on BeginPlay. */
	void ApplyConfig();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/** Distance from the local player's camera, cm; -1 when there is none. */
	float GetViewerDistance() const;

	void UpdateShown();
	void PushValues(bool bInstant);

	/** Gives a widget everything kept here: size, value text, values (no trail), badge. */
	void ApplyStateToWidget(UResourceBarWidget* Bar);

	/** Draw size = bar + badge; pivot keeps the bar itself centred over the owner. */
	void UpdateDrawLayout(const UResourceBarWidget* Bar);

	/** The widget that last got the full state (a new one gets it on the next tick). */
	TWeakObjectPtr<UResourceBarWidget> PushedWidget;

	float CurrentValue = 1.f;
	float MaxValue = 1.f;
	bool bDead = false;
	bool bShown = true;
	EUIKitBadgeShape BadgeShape = EUIKitBadgeShape::None;
	FLinearColor BadgeColor = FLinearColor::White;
};

```


## File you asked for: UE5 Project/Source/DarkTouch/Gameplay/DTRankStyle.h
```cpp
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "UIKitTypes.h"
#include "DTRankStyle.generated.h"

class UMaterialInterface;
class UNiagaraSystem;

/** Rank of a unit (canon: Shadow = 1, Asset = 2, Ace = 3, General = 4). */
UENUM(BlueprintType)
enum class EDTRank : uint8
{
	Shadow,
	Asset,
	Ace,
	General
};

/** How one rank's aura looks on a corpse (art direction: rank colours). */
USTRUCT(BlueprintType)
struct DARKTOUCH_API FDTRankAuraLook
{
	GENERATED_BODY()

	/** Colour of the glow along the corpse's outline and of its mist. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aura")
	FLinearColor AuraColor = FLinearColor::White;

	/** Thin edge at the very rim (Ace: silver around black; General: black around red). Same as AuraColor = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aura")
	FLinearColor EdgeColor = FLinearColor::White;

	/** Light given off by the glow (0 = a dark aura that only tints, as Ace's black). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aura", meta = (ClampMin = "0"))
	float Glow = 2.f;
};

/**
 * Corpse rank aura (designer, 2026-11-11, concept): a faint glow hugging the corpse's outline plus thin tongues of mist
 * curling up from it, in the rank's colour, weaker than a summon's aura. One asset (DA_RankStyle).
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTRankStyle : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranks")
	FDTRankAuraLook Shadow;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranks")
	FDTRankAuraLook Asset;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranks")
	FDTRankAuraLook Ace;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranks")
	FDTRankAuraLook General;

	/** Overlay material drawn over the corpse (parameters AuraColor, EdgeColor, Glow, Fade). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corpse Aura")
	TObjectPtr<UMaterialInterface> CorpseRimMaterial;

	/** Mist rising from the corpse (user parameters AuraColor, EdgeColor, Glow). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corpse Aura")
	TObjectPtr<UNiagaraSystem> CorpseMistSystem;

	/** Seconds after the death animation ends before the aura starts (the body settles first). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corpse Aura", meta = (ClampMin = "0", Units = "s"))
	float AuraDelay = 0.2f;

	/** Seconds for the aura to fade in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corpse Aura", meta = (ClampMin = "0", Units = "s"))
	float AuraFadeInTime = 1.f;

	/** The corpse under the crosshair (Raise, Reap) glows this much brighter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corpse Aura", meta = (ClampMin = "1"))
	float AimedGlowScale = 2.5f;

	/** Mist of a raised soldier once it has landed (designer, 2026-11-11: ten times fewer and smaller tongues than on
	 *  a corpse; the outline stays). It rises in the full corpse mist. Empty = the corpse mist. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Summon Aura")
	TObjectPtr<UNiagaraSystem> SummonMistSystem;

	/** A raised soldier keeps its rank aura, stronger (canon: the aura dominates the summon palette). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Summon Aura", meta = (ClampMin = "0"))
	float SummonGlowScale = 1.5f;

	/** Cold summon palette washed over the whole body (art direction: slate #5E6670). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Summon Aura")
	FLinearColor SummonTint = FLinearColor(0.11f, 0.13f, 0.16f);

	/** How much of the body the summon palette covers (0 = none, 1 = the body is fully the tint). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Summon Aura", meta = (ClampMin = "0", ClampMax = "1"))
	float SummonTintOpacity = 0.45f;

	/** Each rank above Shadow adds this to every stat of a soldier (canon: x(1 + (rank - 1) x 0.5): Shadow 1x, Asset
	 *  1.5x, Ace 2x, General 2.5x). Alive, all units of a type share the same stats. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranks", meta = (ClampMin = "0"))
	float StatBonusPerRank = 0.5f;

	/** Rank symbol left of a living mob's health bar, in the rank's colour (canon, shapes provisional). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Bar Symbol")
	EUIKitBadgeShape ShadowSymbol = EUIKitBadgeShape::Circle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Bar Symbol")
	EUIKitBadgeShape AssetSymbol = EUIKitBadgeShape::Rhombus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Bar Symbol")
	EUIKitBadgeShape AceSymbol = EUIKitBadgeShape::RoundedSquare;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Bar Symbol")
	EUIKitBadgeShape GeneralSymbol = EUIKitBadgeShape::Gem;

	EUIKitBadgeShape GetBarSymbol(EDTRank Rank) const;

	/** Corpse widget: height above the body, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corpse Widget", meta = (Units = "cm"))
	float CorpseInfoHeight = 90.f;

	const FDTRankAuraLook& GetLook(EDTRank Rank) const;

	/** The multiplier a rank gives every soldier stat. */
	float GetRankStatFactor(EDTRank Rank) const { return 1.f + static_cast<float>(static_cast<uint8>(Rank)) * StatBonusPerRank; }

	/** A colour that reads on screen for the rank's name (the aura, or its edge when the aura is dark, as Ace's). */
	FLinearColor GetRankTextColor(EDTRank Rank) const;
};

```

## File you asked for: UE5 Project/Plugins/GameSystems/Source/Army/Public/ArmyComponent.h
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

## File you asked for: UE5 Project/Source/DarkTouch/Gameplay/DTEnemyDefinition.h
```cpp
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "EngagementSubsystem.h"
#include "Engine/DataTable.h"
#include "DTEnemyDefinition.generated.h"

class UHealthConfig;
class UOverheadBarConfig;
class UStatGradesConfig;

/** One name of the mob name list (canon: 200 European first names, Agentic Documentation/data/mob-names.csv). */
USTRUCT(BlueprintType)
struct DARKTOUCH_API FDTMobNameRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Name")
	FText Name;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Name")
	FString Origin;
};

/** The graded stats (canon: Vitality = max HP, Attack = damage, Speed = movement speed for melee). */
namespace DTUnitStats
{
	inline const FName Vitality(TEXT("Vitality"));
	inline const FName Attack(TEXT("Attack"));
	inline const FName Speed(TEXT("Speed"));
}

/**
 * The numbers of one enemy type (Guard, Rogue, Mage, Tank). One asset per type (DA_Enemy_Guard...).
 * Visual assets (mesh, animations, effects) are assigned on the enemy's Blueprint.
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTEnemyDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy")
	FText DisplayName;

	/** Max health (designer 2026-11-07, W2-GP-01: Guard 500, provisional). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy")
	TObjectPtr<UHealthConfig> Health;

	/** Damage of one melee hit (Guard: 40, provisional). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0"))
	float AttackDamage = 40.f;

	/** Seconds between the starts of two attacks (Guard: 2, provisional). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0.1", Units = "s"))
	float AttackInterval = 2.f;

	/** Reach of the attack in cm, from the edge of the enemy's capsule to the edge of the target's (Guard: 2 m). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0", Units = "cm"))
	float AttackRange = 200.f;

	/** Seconds from the start of the swing to the hit (the windup the player can read). PLACEHOLDER (not in canon). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0", Units = "s"))
	float AttackWindup = 0.6f;

	/** Seconds the enemy stays planted after the hit before it moves again. PLACEHOLDER (not in canon). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0", Units = "s"))
	float AttackRecovery = 0.4f;

	/** The hit still lands if the target stepped this far beyond AttackRange during the windup, in cm. PLACEHOLDER. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0", Units = "cm"))
	float AttackRangeTolerance = 50.f;

	/** Distance at which the enemy notices the player, in cm (Guard: 20 m). Being hit also makes it notice. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perception", meta = (ClampMin = "0", Units = "cm"))
	float AggroRange = 2000.f;

	/** Run speed in cm/s (Guard: the player's walk speed, 640). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0", Units = "cm/s"))
	float MoveSpeed = 640.f;

	/** Turn speed toward the target, degrees per second. PLACEHOLDER. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0", Units = "deg/s"))
	float TurnRate = 540.f;

	/** How this enemy spreads around its target and pushes away from close allies (designer, 2026-11-11, W2-GP-33). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	FEngagementSpacingConfig Spacing;

	/** HP bar above the head (DA_OverheadBar_Enemy). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TObjectPtr<UOverheadBarConfig> OverheadBar;

	/** Names a unit of this type can get, one at random when it appears (DT_MobNames). Empty = no name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity", meta = (RequiredAssetDataTags = "RowStructure=/Script/DarkTouch.DTMobNameRow"))
	TObjectPtr<UDataTable> Names;

	/** Hidden grades rolled when it appears (canon: one per stat, S 1.25x, A 1x, B 0.75x; tier odds from the Rank
	 *  Odds board). They show on its corpse, price its Raise and make the soldier it becomes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	TObjectPtr<UStatGradesConfig> Grades;

	/** Raised as a soldier, it follows the player at about this distance, in cm (designer, 2026-11-11, W2-AI-01: ~4 m). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soldier", meta = (ClampMin = "0", Units = "cm"))
	float SoldierFollowDistance = 400.f;

	/** Raised as a soldier, it drops its fight and comes back when it is farther than this from the player, in cm
	 *  (W2-AI-01: 30 m). It attacks the nearest enemy within AggroRange of itself (20 m). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soldier", meta = (ClampMin = "0", Units = "cm"))
	float SoldierLeashRange = 3000.f;

	/** Seconds between two looks for a nearer target (enemies: the nearest of the player and the soldiers). PLACEHOLDER. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perception", meta = (ClampMin = "0.05", Units = "s"))
	float RetargetInterval = 0.5f;

	/** A unit with idle-break clips plays one after this many seconds of nothing happening (no target, standing
	 *  still), picked at random between Min and Max each time (designer, 2026-11-12: 10 to 20 s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Idle Break", meta = (ClampMin = "0", Units = "s"))
	float IdleBreakIntervalMin = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Idle Break", meta = (ClampMin = "0", Units = "s"))
	float IdleBreakIntervalMax = 20.f;

	/** Team of the enemy (the player is team 0). Same team = allies. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy")
	uint8 TeamId = 1;
};

```

## File you asked for: UE5 Project/Source/DarkTouch/Gameplay/DTEnemyAIController.h
```cpp
#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "DTEnemyAIController.generated.h"

class ADTEnemyCharacter;

/** What the enemy is doing. */
UENUM(BlueprintType)
enum class EDTEnemyState : uint8
{
	/** Waits where it stands until it notices the player. */
	Idle,
	/** Runs to the target. */
	Chase,
	/** In reach: faces the target and swings every AttackInterval. */
	Attack,
	Dead,
	/** A soldier with no enemy near: it walks after its commander (the player). */
	Follow
};

/**
 * Stage-1 brain of a Guard, as an enemy or as the player's soldier. Numbers come from its UDTEnemyDefinition.
 * - Enemy: goes for the nearest of the player and the player's soldiers within AggroRange (re-checked every
 *   RetargetInterval; designer, 2026-11-11, W2-AI-01); being hit makes it notice its attacker at any distance.
 * - Soldier (raised): attacks the nearest enemy within AggroRange of itself; with none, follows the player at
 *   SoldierFollowDistance; farther than SoldierLeashRange from the player, it drops the fight and comes back.
 * Both run to the target, swing when in reach every AttackInterval, and spread around it (Engagement).
 * Chases with the navigation mesh; without one it walks straight at the target.
 */
UCLASS()
class DARKTOUCH_API ADTEnemyAIController : public AAIController
{
	GENERATED_BODY()

public:
	ADTEnemyAIController();

	UFUNCTION(BlueprintPure, Category = "Dark Touch|AI")
	EDTEnemyState GetState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "Dark Touch|AI")
	AActor* GetTarget() const { return Target.Get(); }

	/** Forgets the target and the attack timer (enemy reset). */
	void ResetAI();

	/** Runs one decision step (called every tick; tests call it directly). */
	void TickBrain(float DeltaSeconds);

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void SetState(EDTEnemyState NewState);
	AActor* FindTarget() const;
	/** Soldier: walks after its commander, stops within FollowDistance. */
	void FollowCommander(AActor* InCommander, float FollowDistance);
	void ChaseTarget(AActor* InTarget);
	/** Walks to Goal (its place around the target): path, else straight. Re-paths when the place moved. */
	void MoveToSlot(const FVector& Goal, float Tolerance);
	/** Ring where it fights from: the reach of its swing, as ChaseTarget stops (capsule edges + half the reach). */
	float GetEngageRadius(const AActor* InTarget) const;
	class UEngagementSubsystem* GetEngagement() const;
	/** Leaves its place and the push (death) or comes back (spawn, revive). */
	void SetEngaged(bool bInWorld);

	TWeakObjectPtr<AActor> Target;
	EDTEnemyState State = EDTEnemyState::Idle;
	/** Seconds since the last swing started. Starts "ready" so the first swing comes at once. */
	float TimeSinceAttack = 1000.f;
	bool bMoveRequested = false;
	bool bUsingDirectMove = false;
	/** The current move goes to a place (else to the target itself). */
	bool bMovingToSlot = false;
	FVector LastSlotGoal = FVector::ZeroVector;
	bool bRegistered = false;
	/** Seconds since the target was last re-picked (the nearest may have changed). */
	float TimeSinceRetarget = 0.f;
	/** Soldier too far from its commander: it comes back, ignoring enemies, until it is close again. */
	bool bReturningToCommander = false;

public:
	/** Soldier coming back to its commander (beyond its leash). For tests and debug. */
	bool IsReturningToCommander() const { return bReturningToCommander; }
};

```

