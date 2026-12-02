#include "DTReapBuffComponent.h"
#include "ArmyComponent.h"
#include "HealthComponent.h"

UDTReapBuffComponent::UDTReapBuffComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UDTReapBuffComponent::StartBuff(float Duration, float HealPerSecond)
{
	TimeLeft = FMath::Max(0.f, Duration);
	HealRate = FMath::Max(0.f, HealPerSecond);
	PendingHeal.Reset();
	OnBuffStarted.Broadcast(TimeLeft);
}

void UDTReapBuffComponent::StopBuff()
{
	TimeLeft = 0.f;
	PendingHeal.Reset();
}

void UDTReapBuffComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	AdvanceTime(DeltaTime);
}

void UDTReapBuffComponent::AdvanceTime(float DeltaSeconds)
{
	if (TimeLeft <= 0.f || DeltaSeconds <= 0.f)
	{
		return;
	}
	// The last frame only counts up to the end of the buff.
	const float Step = FMath::Min(DeltaSeconds, TimeLeft);
	TimeLeft -= Step;
	const UArmyComponent* Army = UArmyComponent::FindArmy(GetOwner());
	if (!Army)
	{
		return;
	}
	for (AActor* Soldier : Army->GetMembers())
	{
		UHealthComponent* Health = Soldier ? Soldier->FindComponentByClass<UHealthComponent>() : nullptr;
		if (!Health || Health->IsDead())
		{
			continue; // A fallen soldier is not healed.
		}
		float& Owed = PendingHeal.FindOrAdd(Soldier);
		Owed += static_cast<float>(Health->GetMaxHealth()) * HealRate * Step;
		const float Whole = FMath::FloorToFloat(Owed + KINDA_SMALL_NUMBER);
		if (Whole >= 1.f)
		{
			Health->Heal(Whole, GetOwner());
			Owed -= Whole;
		}
	}
	if (TimeLeft <= 0.f)
	{
		PendingHeal.Reset();
	}
}
