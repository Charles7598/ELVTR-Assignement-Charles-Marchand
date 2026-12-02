#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "ArmyComponent.h"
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
 * - Soldier orders (its group's order bar, UArmyComponent): Attack = goes for the ordered enemy wherever it is, until it
 *   falls, then back to normal; Protect = goes for the enemy attacking the player nearest to it, else as normal; Move =
 *   walks to the ordered place (ignoring enemies on the way) and holds it, fighting within SoldierHoldLeashRange of it.
 *   Protect and Move last until the next order.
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
	/** Order Protect: the enemy going for Commander nearest to it (the biggest threat, first version). Null = none. */
	AActor* FindThreatTo(const AActor* Commander) const;
	/** Order Move: walks to its spot around Place, then waits there. */
	void HoldAt(const FVector& Place);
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
	/** The order kind followed at the last step (a change re-picks the target at once). */
	EArmyOrder LastOrder = EArmyOrder::None;

public:
	/** Soldier coming back to its commander (beyond its leash). For tests and debug. */
	bool IsReturningToCommander() const { return bReturningToCommander; }
};
