# Request: 14_raise-body_repair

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

# Fix: Raise look and result: the body rises slowly, levitates 2 s in the summon aura, drops to the ground and stands up as a soldier of its commander at full health

Your code was built and run. It is not right yet:

```text
Tests of the game that fail (you cannot see their code):
FAIL DarkTouch.Army.RaiseTurnsACorpseIntoASoldier
  Expected 'Its mist is the light soldier mist' to be true.
```

Your current definitions:
```cpp
void ADTEnemyCharacter::BeginRaise(AActor* InCommander, float Duration, float InRiseHeight)
{
	if (!InCommander || !IsCorpse() || bBeingRaised)
	{
		UE_LOG(LogDTEnemy, Warning, TEXT("%s: BeginRaise refused (commander %s, corpse %d, already rising %d)."), *GetName(),
			*GetNameSafe(InCommander), IsCorpse() ? 1 : 0, bBeingRaised ? 1 : 0);
		return;
	}
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	FTimerManager& Timers = GetWorldTimerManager();
	Timers.ClearTimer(RaiseTimer);
	Timers.ClearTimer(CorpseAuraTimer); // A corpse aura still waiting for the body to lie still.
	SetAimedAsCorpse(false);

	// Canon: the soldier stands where its body lay (the body the player sees, which a death throw can carry away).
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	const float HalfHeight = Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 0.f;
	RaiseLandLocation = UDTCombatLibrary::FindGroundBelow(World, GetCorpseLocation(), this) + FVector(0.f, 0.f, HalfHeight);

	// A ragdoll body (no death animation) is put back on the capsule, moved under where it lay, so it can rise.
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (MeshComp && MeshComp->IsSimulatingPhysics())
	{
		SetActorLocation(RaiseLandLocation, false, nullptr, ETeleportType::TeleportPhysics);
		MeshComp->SetSimulatePhysics(false);
		MeshComp->SetCollisionProfileName(TEXT("CharacterMesh"));
		if (Capsule)
		{
			MeshComp->AttachToComponent(Capsule, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		}
		MeshComp->SetRelativeTransform(BodyMeshOffset);
	}

	Commander = InCommander;
	bBeingRaised = true;
	RaiseElapsed = 0.f;
	RaiseDuration = FMath::Max(0.f, Duration);
	RaiseHeight = FMath::Max(0.f, InRiseHeight);
	RaiseDropElapsed = -1.f;

	if (AController* MyController = GetController())
	{
		MyController->StopMovement();
	}

	// Canon look: while it levitates, its material changes and the summon aura (rank aura, stronger, summon palette)
	// fades in over the whole levitation, in its rank's mist.
	ShowRankAura(/*bSummon*/ true, RaiseDuration);

	Timers.SetTimer(RaiseTimer, this, &ADTEnemyCharacter::TickRaise, DTRaiseTickStep, true);
	UE_LOG(LogDTEnemy, Log, TEXT("%s: raise begins for %s (levitates %.2f s, rises %.0f cm)."), *GetName(),
		*GetNameSafe(InCommander), RaiseDuration, RaiseHeight);
}

void ADTEnemyCharacter::TickRaise()
{
	FTimerManager& Timers = GetWorldTimerManager();
	if (!bBeingRaised)
	{
		Timers.ClearTimer(RaiseTimer);
		return;
	}
	const float Step = Timers.GetTimerRate(RaiseTimer);
	USkeletalMeshComponent* MeshComp = GetMesh();
	UCharacterMovementComponent* Move = GetCharacterMovement();

	if (RaiseDropElapsed < 0.f)
	{
		// Levitation: the body, still in its corpse pose, rises slowly by RaiseHeight.
		const float OldRise = DTRaiseRiseAt(RaiseHeight, GetRaiseProgress());
		RaiseElapsed += Step;
		const float NewRise = DTRaiseRiseAt(RaiseHeight, GetRaiseProgress());
		if (MeshComp)
		{
			MeshComp->AddRelativeLocation(FVector(0.f, 0.f, NewRise - OldRise));
		}
		if (RaiseElapsed < RaiseDuration)
		{
			return;
		}

		// The drop: the body comes back on its capsule, standing (its Anim Blueprint again), RaiseHeight above the
		// place where it lay, and gravity brings it down.
		if (MeshComp)
		{
			MeshComp->AddRelativeLocation(FVector(0.f, 0.f, -NewRise));
			if (BodyAnimClass)
			{
				MeshComp->SetAnimationMode(EAnimationMode::AnimationBlueprint);
				MeshComp->SetAnimInstanceClass(BodyAnimClass);
			}
		}
		if (UCapsuleComponent* Capsule = GetCapsuleComponent())
		{
			Capsule->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); // Needed to land on the floor.
		}
		SetActorLocation(RaiseLandLocation + FVector(0.f, 0.f, RaiseHeight), false, nullptr, ETeleportType::TeleportPhysics);
		if (Move)
		{
			Move->Velocity = FVector::ZeroVector;
			Move->SetMovementMode(MOVE_Falling);
		}
		RaiseDropElapsed = 0.f;
		return;
	}

	// Falling: still dead (no hits) until it lands. Safety: never longer than the levitation or the free fall.
	RaiseDropElapsed += Step;
	const float Gravity = Move ? FMath::Abs(Move->GetGravityZ()) : 0.f;
	const float FreeFallTime = Gravity > KINDA_SMALL_NUMBER ? FMath::Sqrt(2.f * RaiseHeight / Gravity) : 0.f; // h = g t^2 / 2
	if (!Move || Move->IsMovingOnGround() || RaiseDropElapsed >= FMath::Max(RaiseDuration, FreeFallTime))
	{
		FinishRaise();
	}
}

void ADTEnemyCharacter::FinishRaise()
{
	GetWorldTimerManager().ClearTimer(RaiseTimer);
	if (!bBeingRaised)
	{
		return;
	}
	bBeingRaised = false;
	RaiseElapsed = RaiseDuration;
	RaiseDropElapsed = -1.f;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (!Move || !Move->IsMovingOnGround())
	{
		// Did not land in time (or cannot fall): put it where it lay, standing.
		SetActorLocation(RaiseLandLocation, false, nullptr, ETeleportType::TeleportPhysics);
	}
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}
	if (Move)
	{
		Move->Velocity = FVector::ZeroVector;
		Move->SetMovementMode(MOVE_Walking);
	}

	// Canon: a raised soldier gets base x grade x rank, and stands up at full health.
	ApplySoldierStats();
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

	// The summon aura is fully shown once it lands.
	if (bCorpseAuraShown && bSummonAura)
	{
		AuraFadeDuration = 0.f;
		TickCorpseAuraFade(); // Sets the fade to 1 and stops its timer.
	}
	else if (RankStyle)
	{
		ShowRankAura(/*bSummon*/ true, 0.f);
	}

	bAimedAsCorpse = false;
	if (CorpseInfo)
	{
		CorpseInfo->SetVisibility(false);
	}
	AttackTarget.Reset();
	LastAttacker.Reset();
	QuietTime = 0.f;

	// It fights on its commander's side now (the AI Director's controller takes it from here).
	if (ADTEnemyAIController* AI = Cast<ADTEnemyAIController>(GetController()))
	{
		AI->SetGenericTeamId(GetGenericTeamId());
		AI->ResetAI();
	}

	UE_LOG(LogDTEnemy, Log, TEXT("%s: raised, now a soldier of %s (%d HP)."), *GetName(), *GetNameSafe(Commander.Get()),
		Health ? Health->GetHealth() : 0);
	OnRaised.Broadcast(this);
}
```

Reply with the corrected definitions of these functions, in the same block format:
- ADTEnemyCharacter::BeginRaise
- ADTEnemyCharacter::TickRaise
- ADTEnemyCharacter::FinishRaise

The whole file as it is now, for reference (UE5 Project/Source/DarkTouch/Gameplay/DTEnemyCharacter.cpp):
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

/** Sample rate of the raise timer (frames per second of the levitation and the drop). Not a gameplay number:
 *  only how often the body's height is updated. */
static constexpr float DTRaiseTickStep = 1.f / 60.f;

/** Height the body has risen at Progress (0..1) of the levitation: slow at the start, settling at the top. */
static float DTRaiseRiseAt(float RiseHeight, float Progress)
{
	return RiseHeight * FMath::SmoothStep(0.f, 1.f, FMath::Clamp(Progress, 0.f, 1.f));
}

void ADTEnemyCharacter::BeginRaise(AActor* InCommander, float Duration, float InRiseHeight)
{
	if (!InCommander || !IsCorpse() || bBeingRaised)
	{
		UE_LOG(LogDTEnemy, Warning, TEXT("%s: BeginRaise refused (commander %s, corpse %d, already rising %d)."), *GetName(),
			*GetNameSafe(InCommander), IsCorpse() ? 1 : 0, bBeingRaised ? 1 : 0);
		return;
	}
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	FTimerManager& Timers = GetWorldTimerManager();
	Timers.ClearTimer(RaiseTimer);
	Timers.ClearTimer(CorpseAuraTimer); // A corpse aura still waiting for the body to lie still.
	SetAimedAsCorpse(false);

	// Canon: the soldier stands where its body lay (the body the player sees, which a death throw can carry away).
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	const float HalfHeight = Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 0.f;
	RaiseLandLocation = UDTCombatLibrary::FindGroundBelow(World, GetCorpseLocation(), this) + FVector(0.f, 0.f, HalfHeight);

	// A ragdoll body (no death animation) is put back on the capsule, moved under where it lay, so it can rise.
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (MeshComp && MeshComp->IsSimulatingPhysics())
	{
		SetActorLocation(RaiseLandLocation, false, nullptr, ETeleportType::TeleportPhysics);
		MeshComp->SetSimulatePhysics(false);
		MeshComp->SetCollisionProfileName(TEXT("CharacterMesh"));
		if (Capsule)
		{
			MeshComp->AttachToComponent(Capsule, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		}
		MeshComp->SetRelativeTransform(BodyMeshOffset);
	}

	Commander = InCommander;
	bBeingRaised = true;
	RaiseElapsed = 0.f;
	RaiseDuration = FMath::Max(0.f, Duration);
	RaiseHeight = FMath::Max(0.f, InRiseHeight);
	RaiseDropElapsed = -1.f;

	if (AController* MyController = GetController())
	{
		MyController->StopMovement();
	}

	// Canon look: while it levitates, its material changes and the summon aura (rank aura, stronger, summon palette)
	// fades in over the whole levitation, in its rank's mist.
	ShowRankAura(/*bSummon*/ true, RaiseDuration);

	Timers.SetTimer(RaiseTimer, this, &ADTEnemyCharacter::TickRaise, DTRaiseTickStep, true);
	UE_LOG(LogDTEnemy, Log, TEXT("%s: raise begins for %s (levitates %.2f s, rises %.0f cm)."), *GetName(),
		*GetNameSafe(InCommander), RaiseDuration, RaiseHeight);
}

void ADTEnemyCharacter::TickRaise()
{
	FTimerManager& Timers = GetWorldTimerManager();
	if (!bBeingRaised)
	{
		Timers.ClearTimer(RaiseTimer);
		return;
	}
	const float Step = Timers.GetTimerRate(RaiseTimer);
	USkeletalMeshComponent* MeshComp = GetMesh();
	UCharacterMovementComponent* Move = GetCharacterMovement();

	if (RaiseDropElapsed < 0.f)
	{
		// Levitation: the body, still in its corpse pose, rises slowly by RaiseHeight.
		const float OldRise = DTRaiseRiseAt(RaiseHeight, GetRaiseProgress());
		RaiseElapsed += Step;
		const float NewRise = DTRaiseRiseAt(RaiseHeight, GetRaiseProgress());
		if (MeshComp)
		{
			MeshComp->AddRelativeLocation(FVector(0.f, 0.f, NewRise - OldRise));
		}
		if (RaiseElapsed < RaiseDuration)
		{
			return;
		}

		// The drop: the body comes back on its capsule, standing (its Anim Blueprint again), RaiseHeight above the
		// place where it lay, and gravity brings it down.
		if (MeshComp)
		{
			MeshComp->AddRelativeLocation(FVector(0.f, 0.f, -NewRise));
			if (BodyAnimClass)
			{
				MeshComp->SetAnimationMode(EAnimationMode::AnimationBlueprint);
				MeshComp->SetAnimInstanceClass(BodyAnimClass);
			}
		}
		if (UCapsuleComponent* Capsule = GetCapsuleComponent())
		{
			Capsule->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); // Needed to land on the floor.
		}
		SetActorLocation(RaiseLandLocation + FVector(0.f, 0.f, RaiseHeight), false, nullptr, ETeleportType::TeleportPhysics);
		if (Move)
		{
			Move->Velocity = FVector::ZeroVector;
			Move->SetMovementMode(MOVE_Falling);
		}
		RaiseDropElapsed = 0.f;
		return;
	}

	// Falling: still dead (no hits) until it lands. Safety: never longer than the levitation or the free fall.
	RaiseDropElapsed += Step;
	const float Gravity = Move ? FMath::Abs(Move->GetGravityZ()) : 0.f;
	const float FreeFallTime = Gravity > KINDA_SMALL_NUMBER ? FMath::Sqrt(2.f * RaiseHeight / Gravity) : 0.f; // h = g t^2 / 2
	if (!Move || Move->IsMovingOnGround() || RaiseDropElapsed >= FMath::Max(RaiseDuration, FreeFallTime))
	{
		FinishRaise();
	}
}

void ADTEnemyCharacter::FinishRaise()
{
	GetWorldTimerManager().ClearTimer(RaiseTimer);
	if (!bBeingRaised)
	{
		return;
	}
	bBeingRaised = false;
	RaiseElapsed = RaiseDuration;
	RaiseDropElapsed = -1.f;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (!Move || !Move->IsMovingOnGround())
	{
		// Did not land in time (or cannot fall): put it where it lay, standing.
		SetActorLocation(RaiseLandLocation, false, nullptr, ETeleportType::TeleportPhysics);
	}
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}
	if (Move)
	{
		Move->Velocity = FVector::ZeroVector;
		Move->SetMovementMode(MOVE_Walking);
	}

	// Canon: a raised soldier gets base x grade x rank, and stands up at full health.
	ApplySoldierStats();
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

	// The summon aura is fully shown once it lands.
	if (bCorpseAuraShown && bSummonAura)
	{
		AuraFadeDuration = 0.f;
		TickCorpseAuraFade(); // Sets the fade to 1 and stops its timer.
	}
	else if (RankStyle)
	{
		ShowRankAura(/*bSummon*/ true, 0.f);
	}

	bAimedAsCorpse = false;
	if (CorpseInfo)
	{
		CorpseInfo->SetVisibility(false);
	}
	AttackTarget.Reset();
	LastAttacker.Reset();
	QuietTime = 0.f;

	// It fights on its commander's side now (the AI Director's controller takes it from here).
	if (ADTEnemyAIController* AI = Cast<ADTEnemyAIController>(GetController()))
	{
		AI->SetGenericTeamId(GetGenericTeamId());
		AI->ResetAI();
	}

	UE_LOG(LogDTEnemy, Log, TEXT("%s: raised, now a soldier of %s (%d HP)."), *GetName(), *GetNameSafe(Commander.Get()),
		Health ? Health->GetHealth() : 0);
	OnRaised.Broadcast(this);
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
