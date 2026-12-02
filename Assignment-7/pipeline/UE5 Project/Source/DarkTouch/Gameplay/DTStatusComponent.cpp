#include "DTStatusComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

UDTStatusComponent::UDTStatusComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

UDTStatusComponent* UDTStatusComponent::Get(AActor* Actor, bool bCreate)
{
	if (!Actor)
	{
		return nullptr;
	}
	UDTStatusComponent* Status = Actor->FindComponentByClass<UDTStatusComponent>();
	if (!Status && bCreate)
	{
		Status = NewObject<UDTStatusComponent>(Actor);
		if (Status)
		{
			Status->RegisterComponent();
		}
	}
	return Status;
}

void UDTStatusComponent::SetStatus(EDTStatus Kind, FName Source, float Value, float Duration)
{
	RemoveStatus(Kind, Source);
	FStatus& Status = Statuses.AddDefaulted_GetRef();
	Status.Kind = Kind;
	Status.Source = Source;
	Status.Value = FMath::Max(0.f, Value);
	Status.bTimed = Duration > 0.f;
	Status.TimeLeft = Duration;
	SetComponentTickEnabled(true);
	ApplySpeed();
}

void UDTStatusComponent::RemoveStatus(EDTStatus Kind, FName Source)
{
	if (Statuses.RemoveAll([Kind, Source](const FStatus& Status) { return Status.Kind == Kind && Status.Source == Source; }) > 0)
	{
		ApplySpeed();
	}
}

float UDTStatusComponent::GetValue(EDTStatus Kind) const
{
	const bool bAdd = Kind == EDTStatus::Lifesteal;
	float Value = bAdd ? 0.f : 1.f;
	for (const FStatus& Status : Statuses)
	{
		if (Status.Kind == Kind)
		{
			Value = bAdd ? Value + Status.Value : Value * Status.Value;
		}
	}
	return Value;
}

float UDTStatusComponent::GetValueOf(const AActor* Actor, EDTStatus Kind)
{
	const UDTStatusComponent* Status = Actor ? Actor->FindComponentByClass<UDTStatusComponent>() : nullptr;
	return Status ? Status->GetValue(Kind) : (Kind == EDTStatus::Lifesteal ? 0.f : 1.f);
}

void UDTStatusComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	AdvanceTime(DeltaTime);
}

void UDTStatusComponent::AdvanceTime(float DeltaSeconds)
{
	bool bExpired = false;
	for (FStatus& Status : Statuses)
	{
		if (Status.bTimed)
		{
			Status.TimeLeft -= DeltaSeconds;
			bExpired |= Status.TimeLeft <= 0.f;
		}
	}
	if (bExpired)
	{
		Statuses.RemoveAll([](const FStatus& Status) { return Status.bTimed && Status.TimeLeft <= 0.f; });
	}
	// Re-applied each frame: the owner may have changed its own speed meanwhile (a raise, a buff).
	ApplySpeed();
	if (Statuses.Num() == 0)
	{
		SetComponentTickEnabled(false);
	}
}

void UDTStatusComponent::ApplySpeed()
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Move = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Move)
	{
		return;
	}
	if (BaseSpeed < 0.f || !FMath::IsNearlyEqual(Move->MaxWalkSpeed, AppliedSpeed))
	{
		BaseSpeed = Move->MaxWalkSpeed; // First use, or the owner set a new speed of its own.
	}
	AppliedSpeed = BaseSpeed * GetValue(EDTStatus::MoveSpeed);
	Move->MaxWalkSpeed = AppliedSpeed;
}

void UDTStatusComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Statuses.Reset();
	ApplySpeed();
	Super::EndPlay(EndPlayReason);
}
