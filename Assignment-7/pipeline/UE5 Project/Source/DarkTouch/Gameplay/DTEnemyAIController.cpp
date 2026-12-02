#include "DTEnemyAIController.h"
#include "ArmyComponent.h"
#include "DTCombatLibrary.h"
#include "EngineUtils.h"
#include "DTEnemyCharacter.h"
#include "DTEnemyDefinition.h"
#include "DTPlayerCharacter.h"
#include "EngagementSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Navigation/PathFollowingComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTEnemyAI, Log, All);

ADTEnemyAIController::ADTEnemyAIController()
{
	PrimaryActorTick.bCanEverTick = true;
	bWantsPlayerState = false;
}

void ADTEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	if (const ADTEnemyCharacter* Enemy = Cast<ADTEnemyCharacter>(InPawn))
	{
		SetGenericTeamId(Enemy->GetGenericTeamId());
	}
	ResetAI();
	SetEngaged(true);
}

void ADTEnemyAIController::OnUnPossess()
{
	SetEngaged(false);
	Super::OnUnPossess();
}

void ADTEnemyAIController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SetEngaged(false);
	Super::EndPlay(EndPlayReason);
}

UEngagementSubsystem* ADTEnemyAIController::GetEngagement() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetSubsystem<UEngagementSubsystem>() : nullptr;
}

void ADTEnemyAIController::SetEngaged(bool bInWorld)
{
	UEngagementSubsystem* Engagement = GetEngagement();
	APawn* MyPawn = GetPawn();
	if (!Engagement || !MyPawn || bInWorld == bRegistered)
	{
		return;
	}
	if (bInWorld)
	{
		Engagement->RegisterAgent(MyPawn);
	}
	else
	{
		Engagement->UnregisterAgent(MyPawn); // Also frees its place.
	}
	bRegistered = bInWorld;
}

void ADTEnemyAIController::ResetAI()
{
	StopMovement();
	ClearFocus(EAIFocusPriority::Gameplay);
	if (UEngagementSubsystem* Engagement = GetEngagement())
	{
		Engagement->ReleaseSlot(GetPawn());
	}
	Target.Reset();
	TimeSinceAttack = 1000.f;
	TimeSinceRetarget = 0.f;
	bReturningToCommander = false;
	bMoveRequested = false;
	bUsingDirectMove = false;
	bMovingToSlot = false;
	State = EDTEnemyState::Idle;
}

void ADTEnemyAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TickBrain(DeltaSeconds);
}

void ADTEnemyAIController::SetState(EDTEnemyState NewState)
{
	if (State == NewState)
	{
		return;
	}
	UE_LOG(LogDTEnemyAI, Verbose, TEXT("%s: %s -> %s"), *GetNameSafe(GetPawn()), *UEnum::GetValueAsString(State), *UEnum::GetValueAsString(NewState));
	State = NewState;
}

namespace
{
	/** A unit that can be fought now: alive, shown, standing (not rising from the dead). */
	bool IsFightable(const AActor* Actor)
	{
		if (!Actor || Actor->IsHidden() || !UDTCombatLibrary::IsAlive(Actor))
		{
			return false;
		}
		const ADTEnemyCharacter* Unit = Cast<ADTEnemyCharacter>(Actor);
		return !Unit || !Unit->IsBeingRaised();
	}
}

AActor* ADTEnemyAIController::FindTarget() const
{
	const ADTEnemyCharacter* Enemy = Cast<ADTEnemyCharacter>(GetPawn());
	UWorld* World = GetWorld();
	if (!Enemy || !Enemy->Definition || !World)
	{
		return nullptr;
	}
	TArray<AActor*, TInlineAllocator<16>> Candidates;
	if (Enemy->IsSoldier())
	{
		// A soldier fights the enemy units around it (W2-AI-01).
		for (TActorIterator<ADTEnemyCharacter> It(World); It; ++It)
		{
			Candidates.Add(*It);
		}
	}
	else
	{
		// An enemy fights the player and the player's soldiers.
		for (TActorIterator<ADTPlayerCharacter> It(World); It; ++It)
		{
			ADTPlayerCharacter* Player = *It;
			Candidates.Add(Player);
			if (const UArmyComponent* Army = UArmyComponent::FindArmy(Player))
			{
				Candidates.Append(Army->GetMembers());
			}
		}
	}
	// The nearest within AggroRange of itself.
	AActor* Nearest = nullptr;
	float NearestDistance = Enemy->Definition->AggroRange;
	for (AActor* Candidate : Candidates)
	{
		if (!IsFightable(Candidate) || !UDTCombatLibrary::IsHostile(Enemy, Candidate))
		{
			continue;
		}
		const float Distance = FVector::Dist(Enemy->GetActorLocation(), Candidate->GetActorLocation());
		if (Distance <= NearestDistance)
		{
			NearestDistance = Distance;
			Nearest = Candidate;
		}
	}
	if (Nearest)
	{
		return Nearest;
	}
	// An enemy hit from afar notices its attacker, at any distance.
	AActor* Attacker = Enemy->GetLastAttacker();
	if (!Enemy->IsSoldier() && IsFightable(Attacker) && UDTCombatLibrary::IsHostile(Enemy, Attacker))
	{
		return Attacker;
	}
	return nullptr;
}

void ADTEnemyAIController::FollowCommander(AActor* InCommander, float FollowDistance)
{
	ADTEnemyCharacter* Soldier = Cast<ADTEnemyCharacter>(GetPawn());
	if (!Soldier || !InCommander)
	{
		return;
	}
	ClearFocus(EAIFocusPriority::Gameplay);
	const float Distance = FVector::Dist2D(Soldier->GetActorLocation(), InCommander->GetActorLocation());
	// Close enough: it waits there (a margin so it does not stop and start at every step of the player).
	if (Distance <= FollowDistance + 100.f && !bReturningToCommander)
	{
		if (bMoveRequested)
		{
			StopMovement();
			bMoveRequested = false;
		}
		SetState(EDTEnemyState::Idle);
		return;
	}
	SetState(EDTEnemyState::Follow);
	if (bMovingToSlot || !bMoveRequested || (!bUsingDirectMove && GetMoveStatus() == EPathFollowingStatus::Idle))
	{
		const EPathFollowingRequestResult::Type Result = MoveToActor(InCommander, FollowDistance, /*bStopOnOverlap*/ true,
			/*bUsePathfinding*/ true, /*bCanStrafe*/ false);
		bUsingDirectMove = (Result == EPathFollowingRequestResult::Failed);
		bMoveRequested = true;
		bMovingToSlot = false;
	}
	if (bUsingDirectMove)
	{
		const FVector ToCommander = InCommander->GetActorLocation() - Soldier->GetActorLocation();
		Soldier->AddMovementInput(FVector(ToCommander.X, ToCommander.Y, 0.f).GetSafeNormal(), 1.f);
	}
}

AActor* ADTEnemyAIController::FindThreatTo(const AActor* Commander) const
{
	const ADTEnemyCharacter* Soldier = Cast<ADTEnemyCharacter>(GetPawn());
	UWorld* World = GetWorld();
	if (!Soldier || !Commander || !World)
	{
		return nullptr;
	}
	AActor* Nearest = nullptr;
	float NearestDistance = TNumericLimits<float>::Max();
	for (TActorIterator<ADTEnemyCharacter> It(World); It; ++It)
	{
		ADTEnemyCharacter* Unit = *It;
		const ADTEnemyAIController* UnitAI = Unit ? Cast<ADTEnemyAIController>(Unit->GetController()) : nullptr;
		if (!UnitAI || UnitAI->GetTarget() != Commander || !IsFightable(Unit) || !UDTCombatLibrary::IsHostile(Soldier, Unit))
		{
			continue;
		}
		const float Distance = FVector::Dist(Commander->GetActorLocation(), Unit->GetActorLocation());
		if (Distance < NearestDistance)
		{
			NearestDistance = Distance;
			Nearest = Unit;
		}
	}
	return Nearest;
}

void ADTEnemyAIController::HoldAt(const FVector& Place)
{
	ADTEnemyCharacter* Soldier = Cast<ADTEnemyCharacter>(GetPawn());
	if (!Soldier || !Soldier->Definition)
	{
		return;
	}
	ClearFocus(EAIFocusPriority::Gameplay);
	const float Arrive = Soldier->Definition->SoldierHoldArriveRadius;
	if (FVector::Dist2D(Soldier->GetActorLocation(), Place) <= Arrive)
	{
		// On its spot: it waits there.
		if (bMoveRequested)
		{
			StopMovement();
			bMoveRequested = false;
			bMovingToSlot = false;
		}
		SetState(EDTEnemyState::Idle);
		return;
	}
	SetState(EDTEnemyState::Follow);
	MoveToSlot(Place, Arrive);
}

float ADTEnemyAIController::GetEngageRadius(const AActor* InTarget) const
{
	const ADTEnemyCharacter* Enemy = Cast<ADTEnemyCharacter>(GetPawn());
	if (!Enemy || !Enemy->Definition)
	{
		return 0.f;
	}
	float Radius = Enemy->Definition->AttackRange * 0.5f;
	if (const UCapsuleComponent* Capsule = Enemy->GetCapsuleComponent())
	{
		Radius += Capsule->GetScaledCapsuleRadius();
	}
	if (const ACharacter* TargetCharacter = Cast<ACharacter>(InTarget))
	{
		if (const UCapsuleComponent* Capsule = TargetCharacter->GetCapsuleComponent())
		{
			Radius += Capsule->GetScaledCapsuleRadius();
		}
	}
	return Radius;
}

void ADTEnemyAIController::ChaseTarget(AActor* InTarget)
{
	ADTEnemyCharacter* Enemy = Cast<ADTEnemyCharacter>(GetPawn());
	if (!Enemy || !InTarget || !Enemy->Definition)
	{
		return;
	}
	if (bMovingToSlot)
	{
		bMoveRequested = false;
		bMovingToSlot = false;
	}
	if (!bMoveRequested)
	{
		// Stop a little inside the reach so the swing connects.
		const float Acceptance = FMath::Max(10.f, Enemy->Definition->AttackRange * 0.5f);
		const EPathFollowingRequestResult::Type Result = MoveToActor(InTarget, Acceptance, /*bStopOnOverlap*/ true, /*bUsePathfinding*/ true, /*bCanStrafe*/ false);
		bUsingDirectMove = (Result == EPathFollowingRequestResult::Failed);
		bMoveRequested = true;
		if (bUsingDirectMove)
		{
			UE_LOG(LogDTEnemyAI, Verbose, TEXT("%s: no navigation path, walking straight at the target."), *GetNameSafe(Enemy));
		}
	}
	if (bUsingDirectMove)
	{
		const FVector ToTarget = InTarget->GetActorLocation() - Enemy->GetActorLocation();
		Enemy->AddMovementInput(FVector(ToTarget.X, ToTarget.Y, 0.f).GetSafeNormal(), 1.f);
	}
}

void ADTEnemyAIController::MoveToSlot(const FVector& Goal, float Tolerance)
{
	ADTEnemyCharacter* Enemy = Cast<ADTEnemyCharacter>(GetPawn());
	if (!Enemy)
	{
		return;
	}
	// The place follows the target: re-path once it has moved by half the arrival tolerance.
	const bool bGoalMoved = FVector::Dist2D(Goal, LastSlotGoal) > Tolerance * 0.5f;
	if (!bMovingToSlot || !bMoveRequested || bGoalMoved || (!bUsingDirectMove && GetMoveStatus() == EPathFollowingStatus::Idle))
	{
		const EPathFollowingRequestResult::Type Result = MoveToLocation(Goal, Tolerance * 0.5f, /*bStopOnOverlap*/ false,
			/*bUsePathfinding*/ true, /*bProjectDestinationToNavigation*/ true, /*bCanStrafe*/ true);
		bUsingDirectMove = (Result == EPathFollowingRequestResult::Failed);
		bMoveRequested = true;
		bMovingToSlot = true;
		LastSlotGoal = Goal;
	}
	if (bUsingDirectMove)
	{
		const FVector ToGoal = Goal - Enemy->GetActorLocation();
		Enemy->AddMovementInput(FVector(ToGoal.X, ToGoal.Y, 0.f).GetSafeNormal(), 1.f);
	}
}

void ADTEnemyAIController::TickBrain(float DeltaSeconds)
{
	ADTEnemyCharacter* Enemy = Cast<ADTEnemyCharacter>(GetPawn());
	if (!Enemy || !Enemy->Definition)
	{
		return;
	}
	TimeSinceAttack += DeltaSeconds;
	UEngagementSubsystem* Engagement = GetEngagement();
	const FEngagementSpacingConfig& Spacing = Enemy->Definition->Spacing;

	if (Enemy->IsDead())
	{
		if (State != EDTEnemyState::Dead)
		{
			StopMovement();
			ClearFocus(EAIFocusPriority::Gameplay);
			Target.Reset();
			SetEngaged(false); // The corpse holds no place and pushes no one.
			SetState(EDTEnemyState::Dead);
		}
		return;
	}
	if (Enemy->IsBeingRaised())
	{
		return; // Still dead for the AI until it lands (BeginRaise keeps it dead).
	}
	// Alive again (reset or raised): back among the units that hold places and push.
	SetEngaged(true);
	if (State == EDTEnemyState::Dead)
	{
		SetState(EDTEnemyState::Idle);
	}

	// Soldier leash (W2-AI-01): beyond SoldierLeashRange from its commander it drops the fight and comes back.
	AActor* Commander = Enemy->GetCommander();
	const bool bSoldier = Enemy->IsSoldier() && Commander;

	// Its group's order (the order bar). Attack ends when the ordered enemy is gone.
	UArmyComponent* CommanderArmy = bSoldier ? UArmyComponent::FindArmy(Commander) : nullptr;
	FArmyMemberOrder Order = CommanderArmy ? CommanderArmy->GetOrderOf(Enemy) : FArmyMemberOrder();
	if (Order.Order == EArmyOrder::Attack && !IsFightable(Order.Target.Get()))
	{
		CommanderArmy->ClearOrderOf(Enemy);
		Order = FArmyMemberOrder();
	}
	const bool bAttackOrder = Order.Order == EArmyOrder::Attack;
	const bool bHolding = Order.Order == EArmyOrder::Move;
	// Move: its own spot around the ordered place, so the group spreads out (sunflower by its place in the army).
	FVector HoldSpot = Order.Location;
	if (bHolding && CommanderArmy)
	{
		const int32 Index = FMath::Max(0, CommanderArmy->GetMembers().IndexOfByKey(Enemy));
		const float Angle = Index * 2.39996323f; // the golden angle, in radians
		const float Radius = Enemy->Definition->SoldierHoldSpacing * FMath::Sqrt(static_cast<float>(Index));
		HoldSpot += FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 0.f);
	}

	if (bSoldier && !bAttackOrder)
	{
		// Leash: from its commander, or from its spot when it holds a place (it walks there ignoring enemies).
		const FVector Anchor = bHolding ? HoldSpot : Commander->GetActorLocation();
		const float LeashRange = bHolding ? Enemy->Definition->SoldierHoldLeashRange : Enemy->Definition->SoldierLeashRange;
		const float BackWithin = bHolding ? Enemy->Definition->SoldierHoldArriveRadius : Enemy->Definition->SoldierFollowDistance * 1.5f;
		const float FromAnchor = FVector::Dist2D(Enemy->GetActorLocation(), Anchor);
		if (FromAnchor > LeashRange)
		{
			bReturningToCommander = true;
		}
		else if (bReturningToCommander && FromAnchor <= BackWithin)
		{
			bReturningToCommander = false;
		}
	}
	else
	{
		bReturningToCommander = false; // Attack: it goes wherever the ordered enemy is.
	}

	// The target: kept while it can be fought, re-picked every RetargetInterval (the nearest may have changed).
	// Attack order: always the ordered enemy.
	TimeSinceRetarget += DeltaSeconds;
	AActor* Current = Target.Get();
	// A new order is followed at once (even mid-swing: the swing already started goes on).
	const bool bNewOrder = Order.Order != LastOrder;
	LastOrder = Order.Order;
	const bool bLost = !IsFightable(Current) || bReturningToCommander || (bAttackOrder && Current != Order.Target.Get());
	if (bLost || bNewOrder || (TimeSinceRetarget >= Enemy->Definition->RetargetInterval && !Enemy->IsAttacking()))
	{
		TimeSinceRetarget = 0.f;
		if (bAttackOrder)
		{
			Current = Order.Target.Get();
		}
		else if (bReturningToCommander)
		{
			Current = nullptr;
		}
		else
		{
			AActor* Threat = Order.Order == EArmyOrder::Protect ? FindThreatTo(Commander) : nullptr;
			Current = Threat ? Threat : FindTarget();
		}
		if (Current != Target.Get())
		{
			StopMovement();
			bMoveRequested = false;
			if (Engagement)
			{
				Engagement->ReleaseSlot(Enemy);
			}
		}
		Target = Current;
	}
	if (!Current)
	{
		if (Engagement)
		{
			Engagement->ReleaseSlot(Enemy);
		}
		if (bSoldier && bHolding)
		{
			HoldAt(HoldSpot);
			return;
		}
		if (bSoldier)
		{
			FollowCommander(Commander, Enemy->Definition->SoldierFollowDistance);
			return;
		}
		if (State != EDTEnemyState::Idle)
		{
			StopMovement();
			ClearFocus(EAIFocusPriority::Gameplay);
			bMoveRequested = false;
			SetState(EDTEnemyState::Idle);
		}
		return;
	}
	if (State == EDTEnemyState::Follow)
	{
		StopMovement(); // From following the player to the fight.
		bMoveRequested = false;
	}

	SetFocus(Current, EAIFocusPriority::Gameplay);

	// The swing plants the enemy: it neither moves nor starts another one until it recovers.
	if (Enemy->IsAttacking())
	{
		return;
	}

	// Charge attack (designer, 2026-11-12): running in, at the distance its clip covers, it launches it; the clip's
	// root motion carries it the rest of the way and the blade lands in reach.
	if (!Enemy->IsRooted() && Enemy->CanChargeAttack(Current))
	{
		StopMovement();
		bMoveRequested = false;
		SetState(EDTEnemyState::Attack);
		TimeSinceAttack = 0.f;
		Enemy->StartChargeAttack(Current);
		return;
	}

	// Its place around the target (none when every place is taken: it walks straight in).
	FVector SlotLocation = FVector::ZeroVector;
	bool bHasSlot = false;
	if (Engagement)
	{
		Engagement->ClaimSlot(Enemy, Current, GetEngageRadius(Current), Spacing);
		bHasSlot = Engagement->GetSlotLocation(Enemy, SlotLocation);
	}
	const bool bInRange = Enemy->IsInAttackRange(Current);
	// Two units fighting each other hold their ground once in reach (designer, 2026-11-16: each walked to its place
	// around the other, which moved too, so the whole fight slid sideways, a step after every swing). Units attacking a
	// target that fights someone else still take their places around it; that target now stands still.
	const ADTEnemyAIController* TargetAI = nullptr;
	if (const APawn* TargetPawn = Cast<APawn>(Current))
	{
		TargetAI = Cast<ADTEnemyAIController>(TargetPawn->GetController());
	}
	const bool bDuel = TargetAI && TargetAI->GetTarget() == Enemy;
	const bool bAtSlot = !bHasSlot || (bDuel && bInRange) || FVector::Dist2D(Enemy->GetActorLocation(), SlotLocation) <= Spacing.SlotArriveTolerance;

	// Rule: one swing every AttackInterval while in reach, wherever it stands; between swings it walks to its place.
	if (bInRange && TimeSinceAttack >= Enemy->GetAttackInterval())
	{
		StopMovement();
		bMoveRequested = false;
		SetState(EDTEnemyState::Attack);
		TimeSinceAttack = 0.f;
		Enemy->StartAttack(Current);
		return;
	}

	// Push away from allies standing too close (only a few: a crowd may overlap).
	if (Engagement && !Enemy->IsRooted())
	{
		const FVector Push = Engagement->GetSeparation(Enemy, Spacing);
		if (!Push.IsNearlyZero())
		{
			Enemy->AddMovementInput(Push.GetSafeNormal(), static_cast<float>(Push.Size()));
		}
	}

	if (bInRange && bAtSlot)
	{
		if (State != EDTEnemyState::Attack)
		{
			StopMovement();
			bMoveRequested = false;
			SetState(EDTEnemyState::Attack);
		}
		return;
	}

	// Rooted: it waits where it stands, still facing its target, and moves again when the root ends.
	if (Enemy->IsRooted())
	{
		if (bMoveRequested)
		{
			StopMovement();
			bMoveRequested = false;
		}
		SetState(bInRange ? EDTEnemyState::Attack : EDTEnemyState::Idle);
		return;
	}

	SetState(bInRange ? EDTEnemyState::Attack : EDTEnemyState::Chase);
	if (bHasSlot)
	{
		MoveToSlot(SlotLocation, Spacing.SlotArriveTolerance);
		return;
	}
	// Re-path when the previous move finished but the target moved on.
	if (bMoveRequested && !bUsingDirectMove && GetMoveStatus() == EPathFollowingStatus::Idle)
	{
		bMoveRequested = false;
	}
	ChaseTarget(Current);
}
