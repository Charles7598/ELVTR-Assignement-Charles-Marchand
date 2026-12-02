#include "DTSpellZone.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"

ADTSpellZone::ADTSpellZone()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

ADTSpellZone* ADTSpellZone::Start(AActor* Caster, const FVector& Center, float Duration, float Interval, bool bPulseAtStart, FPulse OnPulse, FPulse OnEnd)
{
	UWorld* World = Caster ? Caster->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.Owner = Caster;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADTSpellZone* Zone = World->SpawnActor<ADTSpellZone>(ADTSpellZone::StaticClass(), Center, FRotator::ZeroRotator, Params);
	if (!Zone)
	{
		return nullptr;
	}
	Zone->Caster = Caster;
	Zone->Duration = FMath::Max(0.f, Duration);
	Zone->Interval = Interval;
	Zone->UntilPulse = Interval;
	Zone->OnPulse = MoveTemp(OnPulse);
	Zone->OnEnd = MoveTemp(OnEnd);
	if (bPulseAtStart && Zone->OnPulse)
	{
		Zone->OnPulse(*Zone);
	}
	return Zone;
}

bool ADTSpellZone::HasTouched(const AActor* Actor) const
{
	return Touched.ContainsByPredicate([Actor](const TWeakObjectPtr<AActor>& Entry) { return Entry.Get() == Actor; });
}

void ADTSpellZone::MarkTouched(AActor* Actor)
{
	if (Actor && !HasTouched(Actor))
	{
		Touched.Add(Actor);
	}
}

void ADTSpellZone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AdvanceTime(DeltaSeconds);
}

void ADTSpellZone::AdvanceTime(float DeltaSeconds)
{
	if (bEnded)
	{
		return;
	}
	const float Step = FMath::Min(DeltaSeconds, FMath::Max(0.f, Duration - Elapsed));
	Elapsed += Step;
	if (Interval > 0.f && OnPulse)
	{
		UntilPulse -= Step;
		while (UntilPulse <= 1.e-3f && !bEnded)   // a pulse due right at the end still happens
		{
			UntilPulse += Interval;
			OnPulse(*this);
		}
	}
	if (Elapsed >= Duration - 1.e-3f)
	{
		bEnded = true;
		if (OnEnd)
		{
			OnEnd(*this);
		}
		Destroy();
	}
}
