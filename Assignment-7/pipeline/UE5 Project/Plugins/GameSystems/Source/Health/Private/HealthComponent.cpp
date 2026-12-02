#include "HealthComponent.h"
#include "HealthConfig.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Controller.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogHealthSystem, Log, All);

UHealthComponent::UHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!Config)
	{
		UE_LOG(LogHealthSystem, Warning, TEXT("%s: HealthComponent has no Config asset."), *GetNameSafe(GetOwner()));
	}
	ResetToMax();

	if (AActor* Owner = GetOwner())
	{
		Owner->OnTakeAnyDamage.AddUniqueDynamic(this, &UHealthComponent::HandleAnyDamage);
	}
}

void UHealthComponent::HandleAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	AActor* InstigatorActor = DamageCauser;
	if (InstigatedBy && InstigatedBy->GetPawn())
	{
		InstigatorActor = InstigatedBy->GetPawn();
	}
	ApplyDamage(Damage, InstigatorActor);
}

int32 UHealthComponent::RoundDamage(float RawAmount)
{
	return RawAmount > 0.f ? FMath::FloorToInt32(RawAmount) : 0;
}

int32 UHealthComponent::GetMaxHealth() const
{
	const int32 Base = Config ? FMath::Max(1, Config->MaxHealth) : 1;
	return FMath::Max(1, FMath::FloorToInt32(static_cast<float>(Base) * MaxHealthMultiplier + KINDA_SMALL_NUMBER));
}

void UHealthComponent::SetMaxHealthMultiplier(float Multiplier)
{
	const float Fraction = GetHealthPercent();
	const int32 OldHealth = CurrentHealth;
	MaxHealthMultiplier = FMath::Max(0.f, Multiplier);
	if (!bDead)
	{
		CurrentHealth = FMath::Clamp(FMath::FloorToInt32(Fraction * static_cast<float>(GetMaxHealth()) + KINDA_SMALL_NUMBER), 1, GetMaxHealth());
	}
	OnHealthChanged.Broadcast(OldHealth, CurrentHealth, GetMaxHealth(), nullptr);
}

float UHealthComponent::GetHealthPercent() const
{
	return static_cast<float>(CurrentHealth) / static_cast<float>(GetMaxHealth());
}

int32 UHealthComponent::ApplyDamage(float RawAmount, AActor* InInstigator)
{
	if (bDead || RawAmount < 0.f)
	{
		return 0;
	}

	// Modifiers (a mark, a curse) scale the hit; shields take what they can of it before health.
	int32 Incoming = RoundDamage(RawAmount * GetDamageTakenMultiplier(InInstigator));
	RemoveExpired();
	for (FShield& Shield : Shields)
	{
		const int32 Absorbed = FMath::Min(Shield.Amount, Incoming);
		Shield.Amount -= Absorbed;
		Incoming -= Absorbed;
	}
	Shields.RemoveAll([](const FShield& Shield) { return Shield.Amount <= 0; });

	const int32 Applied = FMath::Min(Incoming, CurrentHealth);
	CurrentHealth -= Applied;

	OnDamaged.Broadcast(Applied, InInstigator);
	if (Applied > 0)
	{
		OnHealthChanged.Broadcast(CurrentHealth + Applied, CurrentHealth, GetMaxHealth(), InInstigator);
	}

	if (CurrentHealth <= 0)
	{
		bDead = true;
		OnDeath.Broadcast(InInstigator);
	}
	return Applied;
}

int32 UHealthComponent::Heal(float RawAmount, AActor* InInstigator)
{
	if (bDead || RawAmount <= 0.f)
	{
		return 0;
	}
	const int32 Healed = FMath::Min(RoundDamage(RawAmount), GetMaxHealth() - CurrentHealth);
	if (Healed > 0)
	{
		CurrentHealth += Healed;
		OnHealthChanged.Broadcast(CurrentHealth - Healed, CurrentHealth, GetMaxHealth(), InInstigator);
	}
	return Healed;
}

void UHealthComponent::ResetToMax()
{
	const int32 Old = CurrentHealth;
	CurrentHealth = GetMaxHealth();
	bDead = false;
	if (Old != CurrentHealth)
	{
		OnHealthChanged.Broadcast(Old, CurrentHealth, GetMaxHealth(), nullptr);
	}
}

void UHealthComponent::Revive()
{
	const bool bWasDead = bDead;
	ResetToMax();
	if (bWasDead)
	{
		OnRevived.Broadcast();
	}
}

// --- Damage taken modifiers and shields ---

double UHealthComponent::GetNow() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

void UHealthComponent::RemoveExpired() const
{
	const double Now = GetNow();
	DamageModifiers.RemoveAll([Now](const FDamageModifier& Modifier) { return Modifier.EndTime > 0.0 && Now >= Modifier.EndTime; });
	Shields.RemoveAll([Now](const FShield& Shield) { return Shield.EndTime > 0.0 && Now >= Shield.EndTime; });
}

void UHealthComponent::SetDamageTakenModifier(FName Source, float Multiplier, float Duration, FInstigatorFilter AppliesTo)
{
	RemoveDamageTakenModifier(Source);
	FDamageModifier& Modifier = DamageModifiers.AddDefaulted_GetRef();
	Modifier.Source = Source;
	Modifier.Multiplier = FMath::Max(0.f, Multiplier);
	Modifier.EndTime = Duration > 0.f ? FMath::Max(GetNow(), UE_SMALL_NUMBER) + Duration : 0.0;
	Modifier.AppliesTo = MoveTemp(AppliesTo);
}

void UHealthComponent::RemoveDamageTakenModifier(FName Source)
{
	DamageModifiers.RemoveAll([Source](const FDamageModifier& Modifier) { return Modifier.Source == Source; });
}

float UHealthComponent::GetDamageTakenMultiplier(const AActor* Instigator) const
{
	RemoveExpired();
	float Multiplier = 1.f;
	for (const FDamageModifier& Modifier : DamageModifiers)
	{
		if (!Modifier.AppliesTo || Modifier.AppliesTo(Instigator))
		{
			Multiplier *= Modifier.Multiplier;
		}
	}
	return Multiplier;
}

void UHealthComponent::SetShield(FName Source, int32 Amount, float Duration)
{
	Shields.RemoveAll([Source](const FShield& Shield) { return Shield.Source == Source; });
	if (Amount > 0)
	{
		FShield& Shield = Shields.AddDefaulted_GetRef();
		Shield.Source = Source;
		Shield.Amount = Amount;
		Shield.EndTime = Duration > 0.f ? FMath::Max(GetNow(), UE_SMALL_NUMBER) + Duration : 0.0;
	}
}

int32 UHealthComponent::GetShield() const
{
	RemoveExpired();
	int32 Total = 0;
	for (const FShield& Shield : Shields)
	{
		Total += Shield.Amount;
	}
	return Total;
}
