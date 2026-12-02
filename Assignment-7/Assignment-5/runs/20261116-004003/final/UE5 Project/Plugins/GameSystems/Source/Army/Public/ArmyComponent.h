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
