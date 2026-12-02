#include "ArmyComponent.h"
#include "GameFramework/Actor.h"

/** A member counts while its actor exists and is not being destroyed. */
static bool IsLiveArmyMember(const TWeakObjectPtr<AActor>& Entry)
{
	const AActor* Actor = Entry.Get();
	return Actor != nullptr && IsValid(Actor) && !Actor->IsActorBeingDestroyed();
}

UArmyComponent::UArmyComponent()
{
	// The roster only reacts to calls; it never needs to tick.
	PrimaryComponentTick.bCanEverTick = false;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UArmyComponent::Prune()
{
	// RemoveAll keeps the join order of the members that remain.
	Members.RemoveAll([](const TWeakObjectPtr<AActor>& Entry)
	{
		return !IsLiveArmyMember(Entry);
	});
	for (auto It = GroupBits.CreateIterator(); It; ++It)
	{
		if (!IsLiveArmyMember(It.Key()))
		{
			It.RemoveCurrent();
		}
	}
	for (auto It = Orders.CreateIterator(); It; ++It)
	{
		if (!IsLiveArmyMember(It.Key()))
		{
			It.RemoveCurrent();
		}
	}
}

bool UArmyComponent::AddMember(AActor* Member)
{
	if (Member == nullptr || !IsValid(Member) || Member->IsActorBeingDestroyed())
	{
		return false;
	}

	// Destroyed members free their place before the size check.
	Prune();

	if (IsMember(Member))
	{
		return false;
	}

	if (Members.Num() >= MaxMembers)
	{
		return false;
	}

	Members.Add(Member);
	OnMemberJoined.Broadcast(Member);
	return true;
}

bool UArmyComponent::RemoveMember(AActor* Member)
{
	if (Member == nullptr)
	{
		return false;
	}

	Prune();

	const int32 Index = Members.IndexOfByPredicate([Member](const TWeakObjectPtr<AActor>& Entry)
	{
		return Entry.Get() == Member;
	});

	if (Index == INDEX_NONE)
	{
		return false;
	}

	// RemoveAt (not RemoveAtSwap) keeps the join order of the others.
	Members.RemoveAt(Index);
	// A member that leaves the army leaves its groups.
	GroupBits.Remove(Member);
	Orders.Remove(Member);
	OnMemberLeft.Broadcast(Member);
	return true;
}

void UArmyComponent::Clear()
{
	// Empty the roster first so listeners see the final state, then announce each departure.
	const TArray<AActor*> Removed = GetMembers();
	Members.Reset();
	GroupBits.Reset();
	Orders.Reset();

	for (AActor* Member : Removed)
	{
		if (Member != nullptr)
		{
			OnMemberLeft.Broadcast(Member);
		}
	}
}

bool UArmyComponent::IsMember(const AActor* Actor) const
{
	if (Actor == nullptr)
	{
		return false;
	}

	return Members.ContainsByPredicate([Actor](const TWeakObjectPtr<AActor>& Entry)
	{
		return IsLiveArmyMember(Entry) && Entry.Get() == Actor;
	});
}

TArray<AActor*> UArmyComponent::GetMembers() const
{
	TArray<AActor*> Result;
	Result.Reserve(Members.Num());

	for (const TWeakObjectPtr<AActor>& Entry : Members)
	{
		if (IsLiveArmyMember(Entry))
		{
			Result.Add(Entry.Get());
		}
	}

	return Result;
}

int32 UArmyComponent::GetNumMembers() const
{
	int32 Count = 0;

	for (const TWeakObjectPtr<AActor>& Entry : Members)
	{
		if (IsLiveArmyMember(Entry))
		{
			++Count;
		}
	}

	return Count;
}

UArmyComponent* UArmyComponent::FindArmy(const AActor* Owner)
{
	if (Owner == nullptr || !IsValid(Owner))
	{
		return nullptr;
	}

	return Owner->FindComponentByClass<UArmyComponent>();
}

// --- Command groups ---

bool UArmyComponent::SetInGroup(AActor* Member, int32 Group, bool bIn)
{
	if (!IsValidGroup(Group) || !IsMember(Member))
	{
		return false;
	}
	const uint32 Bit = 1u << Group;
	uint32& Bits = GroupBits.FindOrAdd(Member);
	const uint32 Before = Bits;
	Bits = bIn ? (Bits | Bit) : (Bits & ~Bit);
	if (Bits == Before)
	{
		return false;
	}
	OnGroupChanged.Broadcast(Member, Group);
	return true;
}

bool UArmyComponent::ClearGroupsOf(AActor* Member)
{
	bool bChanged = false;
	for (const int32 Group : GetGroupsOf(Member))
	{
		bChanged |= SetInGroup(Member, Group, false);
	}
	return bChanged;
}

bool UArmyComponent::IsInGroup(const AActor* Member, int32 Group) const
{
	if (!IsValidGroup(Group) || !IsMember(Member))
	{
		return false;
	}
	const uint32* Bits = GroupBits.Find(TWeakObjectPtr<AActor>(const_cast<AActor*>(Member)));
	return Bits && (*Bits & (1u << Group)) != 0;
}

TArray<int32> UArmyComponent::GetGroupsOf(const AActor* Member) const
{
	TArray<int32> Result;
	for (int32 Group = 0; IsValidGroup(Group); ++Group)
	{
		if (IsInGroup(Member, Group))
		{
			Result.Add(Group);
		}
	}
	return Result;
}

TArray<AActor*> UArmyComponent::GetGroupMembers(int32 Group) const
{
	TArray<AActor*> Result;
	for (AActor* Member : GetMembers())
	{
		if (IsInGroup(Member, Group))
		{
			Result.Add(Member);
		}
	}
	return Result;
}

int32 UArmyComponent::SelectGroup(int32 Group)
{
	const int32 NewSelection = (IsValidGroup(Group) && Group != SelectedGroup) ? Group : INDEX_NONE;
	if (NewSelection != SelectedGroup)
	{
		SelectedGroup = NewSelection;
		OnGroupSelected.Broadcast(SelectedGroup);
	}
	return SelectedGroup;
}

int32 UArmyComponent::IssueGroupOrder(int32 Group, EArmyOrder Order, AActor* Target, FVector Location)
{
	if (!IsValidGroup(Group))
	{
		return 0;
	}
	FArmyMemberOrder NewOrder;
	NewOrder.Order = Order;
	NewOrder.Target = Target;
	NewOrder.Location = Location;
	const TArray<AActor*> GroupMembers = GetGroupMembers(Group);
	for (AActor* Member : GroupMembers)
	{
		if (Order == EArmyOrder::None)
		{
			Orders.Remove(Member);
		}
		else
		{
			Orders.Add(Member, NewOrder);
		}
	}
	OnGroupOrder.Broadcast(Group, Order, GroupMembers.Num());
	return GroupMembers.Num();
}

FArmyMemberOrder UArmyComponent::GetOrderOf(const AActor* Member) const
{
	const FArmyMemberOrder* Found = Member ? Orders.Find(TWeakObjectPtr<AActor>(const_cast<AActor*>(Member))) : nullptr;
	return Found ? *Found : FArmyMemberOrder();
}

bool UArmyComponent::ClearOrderOf(AActor* Member)
{
	return Member && Orders.Remove(Member) > 0;
}
