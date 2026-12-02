#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ArmyComponent.generated.h"

/** An order given to a command group (what a member does with it is the game's). */
UENUM(BlueprintType)
enum class EArmyOrder : uint8
{
	/** No order: the member does what it does by default. */
	None,
	/** Attack one target (Target). */
	Attack,
	/** Protect the army's owner. */
	Protect,
	/** Go to a place (Location). */
	Move
};

/** The order a member follows now. */
USTRUCT(BlueprintType)
struct ARMY_API FArmyMemberOrder
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Army|Orders")
	EArmyOrder Order = EArmyOrder::None;

	/** Attack: who. */
	UPROPERTY(BlueprintReadOnly, Category = "Army|Orders")
	TWeakObjectPtr<AActor> Target;

	/** Move: where. */
	UPROPERTY(BlueprintReadOnly, Category = "Army|Orders")
	FVector Location = FVector::ZeroVector;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FArmyMemberSignature, AActor*, Member);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FArmyGroupChangedSignature, AActor*, Member, int32, Group);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FArmyGroupSelectedSignature, int32, Group);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FArmyGroupOrderSignature, int32, Group, EArmyOrder, Order, int32, NumMembers);

/**
 * The roster of an army: who serves its owner (the player's raised soldiers, a summoner's pets...).
 * Reusable: it only keeps the list, its size limit and its events; what a member does is the game's.
 *
 * Rules:
 * - At most MaxMembers members. A member keeps its place until it is removed, alive or fallen (the game decides
 *   what a fallen member is).
 * - An actor is in the roster once. Adding a member already there does nothing.
 * - A destroyed member no longer counts: its place frees up.
 * - Command groups (0 .. NumGroups-1): a member can be in several groups, or in none; no size limit. A member that
 *   leaves the army leaves its groups. One group at a time can be selected (selecting it again unselects it).
 * - Orders: an order given to a group goes to each of its members (a member in two groups follows the last order
 *   it got) and replaces its previous order. A member that leaves the army forgets its order.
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

	// --- Command groups ---

	/** How many command groups (at most 32). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Army|Groups", meta = (ClampMin = "0", ClampMax = "32"))
	int32 NumGroups = 3;

	/** A member joined (bIn) or left a group: OnGroupChanged(Member, Group); IsInGroup tells which. */
	UPROPERTY(BlueprintAssignable, Category = "Army|Events")
	FArmyGroupChangedSignature OnGroupChanged;

	/** A group was selected, or INDEX_NONE when the selection was cleared. */
	UPROPERTY(BlueprintAssignable, Category = "Army|Events")
	FArmyGroupSelectedSignature OnGroupSelected;

	/** Puts a member in a group (bIn) or takes it out. False if nothing changed (not a member, bad group, already so). */
	UFUNCTION(BlueprintCallable, Category = "Army|Groups")
	bool SetInGroup(AActor* Member, int32 Group, bool bIn);

	/** Takes a member out of every group. False if it was in none. */
	UFUNCTION(BlueprintCallable, Category = "Army|Groups")
	bool ClearGroupsOf(AActor* Member);

	UFUNCTION(BlueprintPure, Category = "Army|Groups")
	bool IsInGroup(const AActor* Member, int32 Group) const;

	/** The groups a member is in, ascending. */
	UFUNCTION(BlueprintPure, Category = "Army|Groups")
	TArray<int32> GetGroupsOf(const AActor* Member) const;

	/** The members of a group, in join order. */
	UFUNCTION(BlueprintPure, Category = "Army|Groups")
	TArray<AActor*> GetGroupMembers(int32 Group) const;

	/** Selects a group; the selected group again (or INDEX_NONE) clears the selection. Returns the selection. */
	UFUNCTION(BlueprintCallable, Category = "Army|Groups")
	int32 SelectGroup(int32 Group);

	/** The selected group, or INDEX_NONE. */
	UFUNCTION(BlueprintPure, Category = "Army|Groups")
	int32 GetSelectedGroup() const { return SelectedGroup; }

	/** An order was given to a group: OnGroupOrder(Group, Order, NumMembers). */
	UPROPERTY(BlueprintAssignable, Category = "Army|Events")
	FArmyGroupOrderSignature OnGroupOrder;

	/** Gives Order to every member of Group (Target for Attack, Location for Move). Returns how many got it. */
	UFUNCTION(BlueprintCallable, Category = "Army|Orders")
	int32 IssueGroupOrder(int32 Group, EArmyOrder Order, AActor* Target, FVector Location);

	/** The order Member follows (Order None when it has none). */
	UFUNCTION(BlueprintPure, Category = "Army|Orders")
	FArmyMemberOrder GetOrderOf(const AActor* Member) const;

	/** Member drops its order (done, or its target is gone). Returns true when it had one. */
	UFUNCTION(BlueprintCallable, Category = "Army|Orders")
	bool ClearOrderOf(AActor* Member);

private:
	/** Forgets destroyed members. */
	void Prune();

	bool IsValidGroup(int32 Group) const { return Group >= 0 && Group < FMath::Min(NumGroups, 32); }

	TArray<TWeakObjectPtr<AActor>> Members;

	/** Group bits of each member (bit g = in group g). */
	TMap<TWeakObjectPtr<AActor>, uint32> GroupBits;

	/** The order of each member that has one. */
	TMap<TWeakObjectPtr<AActor>, FArmyMemberOrder> Orders;

	int32 SelectedGroup = INDEX_NONE;
};
