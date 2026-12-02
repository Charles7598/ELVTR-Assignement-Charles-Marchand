#include "ArmyComponent.h"
#include "GameFramework/Actor.h"

UArmyComponent::UArmyComponent()
{
	// The roster only reacts to calls: it never needs to tick.
	PrimaryComponentTick.bCanEverTick = false;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UArmyComponent::Prune()
{
	// A destroyed member no longer counts: drop the entries whose actor is gone or being destroyed.
	Members.RemoveAll([](const TWeakObjectPtr<AActor>& Entry)
	{
		return !IsValid(Entry.Get());
	});
}

bool UArmyComponent::AddMember(AActor* Member)
{
	if (!IsValid(Member))
	{
		return false;
	}

	// Free the places of destroyed members before checking the limit.
	Prune();

	// An actor is in the roster once.
	if (IsMember(Member))
	{
		return false;
	}

	// At most MaxMembers members: a full army refuses the next one.
	if (IsFull())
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

	// Keep the join order of the others: its place frees up.
	Members.RemoveAt(Index);
	OnMemberLeft.Broadcast(Member);
	return true;
}

void UArmyComponent::Clear()
{
	// Empty the roster first, then tell listeners, so a listener that queries the army sees it empty.
	const TArray<AActor*> Removed = GetMembers();
	Members.Reset();

	for (AActor* Member : Removed)
	{
		if (IsValid(Member))
		{
			OnMemberLeft.Broadcast(Member);
		}
	}
}

bool UArmyComponent::IsMember(const AActor* Actor) const
{
	if (!IsValid(Actor))
	{
		return false;
	}

	for (const TWeakObjectPtr<AActor>& Entry : Members)
	{
		if (Entry.Get() == Actor)
		{
			return true;
		}
	}
	return false;
}

TArray<AActor*> UArmyComponent::GetMembers() const
{
	// Members in the order they joined, destroyed ones left out.
	TArray<AActor*> Result;
	Result.Reserve(Members.Num());

	for (const TWeakObjectPtr<AActor>& Entry : Members)
	{
		AActor* Member = Entry.Get();
		if (IsValid(Member))
		{
			Result.Add(Member);
		}
	}
	return Result;
}

int32 UArmyComponent::GetNumMembers() const
{
	// A destroyed member no longer counts.
	int32 Count = 0;
	for (const TWeakObjectPtr<AActor>& Entry : Members)
	{
		if (IsValid(Entry.Get()))
		{
			++Count;
		}
	}
	return Count;
}

UArmyComponent* UArmyComponent::FindArmy(const AActor* Owner)
{
	if (!IsValid(Owner))
	{
		return nullptr;
	}
	return Owner->FindComponentByClass<UArmyComponent>();
}
