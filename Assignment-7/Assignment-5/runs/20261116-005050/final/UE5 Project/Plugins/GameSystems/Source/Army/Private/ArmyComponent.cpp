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
	OnMemberLeft.Broadcast(Member);
	return true;
}

void UArmyComponent::Clear()
{
	// Empty the roster first so listeners see the final state, then announce each departure.
	const TArray<AActor*> Removed = GetMembers();
	Members.Reset();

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
