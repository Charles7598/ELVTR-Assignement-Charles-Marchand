UArmyComponent::UArmyComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UArmyComponent::Prune()
{
	Members.RemoveAll([](const TWeakObjectPtr<AActor>& Member) { return !Member.IsValid(); });
}

bool UArmyComponent::AddMember(AActor* Member)
{
	Prune();
	if (!Member || IsMember(Member) || Members.Num() >= MaxMembers)
	{
		return false;
	}
	Members.Add(Member);
	OnMemberJoined.Broadcast(Member);
	return true;
}

bool UArmyComponent::RemoveMember(AActor* Member)
{
	Prune();
	if (!Member || Members.Remove(Member) == 0)
	{
		return false;
	}
	OnMemberLeft.Broadcast(Member);
	return true;
}

void UArmyComponent::Clear()
{
	for (AActor* Member : GetMembers())
	{
		RemoveMember(Member);
	}
	Members.Reset();
}

bool UArmyComponent::IsMember(const AActor* Actor) const
{
	return Actor && Members.ContainsByPredicate([Actor](const TWeakObjectPtr<AActor>& Member) { return Member.Get() == Actor; });
}

TArray<AActor*> UArmyComponent::GetMembers() const
{
	TArray<AActor*> Result;
	Result.Reserve(Members.Num());
	for (const TWeakObjectPtr<AActor>& Member : Members)
	{
		if (AActor* Actor = Member.Get())
		{
			Result.Add(Actor);
		}
	}
	return Result;
}

int32 UArmyComponent::GetNumMembers() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<AActor>& Member : Members)
	{
		Count += Member.IsValid() ? 1 : 0;
	}
	return Count;
}

UArmyComponent* UArmyComponent::FindArmy(const AActor* Owner)
{
	return Owner ? Owner->FindComponentByClass<UArmyComponent>() : nullptr;
}
