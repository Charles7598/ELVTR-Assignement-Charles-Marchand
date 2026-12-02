#include "EngagementSubsystem.h"
#include "GameFramework/Actor.h"

int32 UEngagementSubsystem::ComputeSlotCount(float RingRadius, const FEngagementSpacingConfig& Config)
{
	const int32 MaxSlots = FMath::Max(1, Config.MaxSlots);
	if (RingRadius <= KINDA_SMALL_NUMBER || Config.MinSlotSpacing <= KINDA_SMALL_NUMBER)
	{
		return 1;
	}
	const int32 Fit = FMath::FloorToInt32(2.f * UE_PI * RingRadius / Config.MinSlotSpacing);
	return FMath::Clamp(Fit, 1, MaxSlots);
}

FVector UEngagementSubsystem::ComputeSlotLocation(const FVector& Center, float Radius, int32 Index, int32 Count)
{
	const float Angle = 2.f * UE_PI * static_cast<float>(Index) / static_cast<float>(FMath::Max(1, Count));
	return Center + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * Radius;
}

int32 UEngagementSubsystem::PickNearestFreeSlot(const FVector& From, const FVector& Center, float Radius, const TArray<bool>& Taken)
{
	int32 Best = INDEX_NONE;
	double BestDist = TNumericLimits<double>::Max();
	for (int32 Index = 0; Index < Taken.Num(); ++Index)
	{
		if (Taken[Index])
		{
			continue;
		}
		const double Dist = FVector::DistSquared2D(From, ComputeSlotLocation(Center, Radius, Index, Taken.Num()));
		if (Dist < BestDist)
		{
			BestDist = Dist;
			Best = Index;
		}
	}
	return Best;
}

FVector UEngagementSubsystem::ComputeSeparation(const FVector& Self, const TArray<FVector>& Others, const FEngagementSpacingConfig& Config)
{
	if (Config.SeparationRadius <= KINDA_SMALL_NUMBER || Config.SeparationStrength <= 0.f)
	{
		return FVector::ZeroVector;
	}
	FVector Push = FVector::ZeroVector;
	int32 Neighbours = 0;
	for (const FVector& Other : Others)
	{
		FVector Away = Self - Other;
		Away.Z = 0.f;
		const float Dist = static_cast<float>(Away.Size());
		if (Dist >= Config.SeparationRadius)
		{
			continue;
		}
		++Neighbours;
		// Same spot: push along a fixed direction so the two still part.
		const FVector Dir = Dist > KINDA_SMALL_NUMBER ? Away / Dist : FVector(1.f, 0.f, 0.f);
		Push += Dir * (1.f - Dist / Config.SeparationRadius);
	}
	if (Neighbours == 0 || Neighbours > Config.MaxNeighboursForPush)
	{
		return FVector::ZeroVector;
	}
	return Push.GetClampedToMaxSize(1.f) * Config.SeparationStrength;
}

void UEngagementSubsystem::PruneStale()
{
	for (int32 RingIndex = Rings.Num() - 1; RingIndex >= 0; --RingIndex)
	{
		FTargetRing& Ring = Rings[RingIndex];
		bool bAny = false;
		for (TWeakObjectPtr<AActor>& Slot : Ring.Slots)
		{
			if (!Slot.IsValid())
			{
				Slot.Reset();
			}
			bAny |= Slot.IsValid();
		}
		if (!Ring.Target.IsValid() || !bAny)
		{
			Rings.RemoveAtSwap(RingIndex);
		}
	}
	Agents.RemoveAll([](const TWeakObjectPtr<AActor>& Agent) { return !Agent.IsValid(); });
}

UEngagementSubsystem::FTargetRing* UEngagementSubsystem::FindRing(const AActor* Target)
{
	return Rings.FindByPredicate([Target](const FTargetRing& Ring) { return Ring.Target.Get() == Target; });
}

const UEngagementSubsystem::FTargetRing* UEngagementSubsystem::FindRingOf(const AActor* Attacker, int32& OutIndex) const
{
	OutIndex = INDEX_NONE;
	if (!Attacker)
	{
		return nullptr;
	}
	for (const FTargetRing& Ring : Rings)
	{
		for (int32 Index = 0; Index < Ring.Slots.Num(); ++Index)
		{
			if (Ring.Slots[Index].Get() == Attacker)
			{
				OutIndex = Index;
				return &Ring;
			}
		}
	}
	return nullptr;
}

int32 UEngagementSubsystem::ClaimSlot(AActor* Attacker, AActor* Target, float RingRadius, const FEngagementSpacingConfig& Config)
{
	if (!Attacker || !Target || !Config.bUseSlots)
	{
		ReleaseSlot(Attacker);
		return INDEX_NONE;
	}
	PruneStale();
	int32 Held = INDEX_NONE;
	const FTargetRing* Current = FindRingOf(Attacker, Held);
	if (Current && Current->Target.Get() == Target)
	{
		return Held;
	}
	ReleaseSlot(Attacker); // It changed target.

	FTargetRing* Ring = FindRing(Target);
	if (!Ring)
	{
		// The first attacker sets the ring; later ones of another reach share it.
		FTargetRing& Added = Rings.AddDefaulted_GetRef();
		Added.Target = Target;
		Added.Radius = RingRadius;
		Added.Slots.SetNum(ComputeSlotCount(RingRadius, Config));
		Ring = &Added;
	}
	TArray<bool> Taken;
	Taken.Reserve(Ring->Slots.Num());
	for (const TWeakObjectPtr<AActor>& Slot : Ring->Slots)
	{
		Taken.Add(Slot.IsValid());
	}
	const int32 Index = PickNearestFreeSlot(Attacker->GetActorLocation(), Target->GetActorLocation(), Ring->Radius, Taken);
	if (Index != INDEX_NONE)
	{
		Ring->Slots[Index] = Attacker;
	}
	return Index;
}

void UEngagementSubsystem::ReleaseSlot(const AActor* Attacker)
{
	if (!Attacker)
	{
		return;
	}
	for (FTargetRing& Ring : Rings)
	{
		for (TWeakObjectPtr<AActor>& Slot : Ring.Slots)
		{
			if (Slot.Get() == Attacker)
			{
				Slot.Reset();
			}
		}
	}
}

bool UEngagementSubsystem::GetSlotLocation(const AActor* Attacker, FVector& OutLocation) const
{
	int32 Index = INDEX_NONE;
	const FTargetRing* Ring = FindRingOf(Attacker, Index);
	const AActor* Target = Ring ? Ring->Target.Get() : nullptr;
	if (!Target)
	{
		return false;
	}
	OutLocation = ComputeSlotLocation(Target->GetActorLocation(), Ring->Radius, Index, Ring->Slots.Num());
	return true;
}

int32 UEngagementSubsystem::GetSlotIndex(const AActor* Attacker) const
{
	int32 Index = INDEX_NONE;
	FindRingOf(Attacker, Index);
	return Index;
}

int32 UEngagementSubsystem::GetNumEngaged(const AActor* Target) const
{
	const FTargetRing* Ring = Rings.FindByPredicate([Target](const FTargetRing& R) { return R.Target.Get() == Target; });
	if (!Ring)
	{
		return 0;
	}
	int32 Count = 0;
	for (const TWeakObjectPtr<AActor>& Slot : Ring->Slots)
	{
		Count += Slot.IsValid() ? 1 : 0;
	}
	return Count;
}

void UEngagementSubsystem::RegisterAgent(AActor* Agent)
{
	if (Agent)
	{
		Agents.AddUnique(Agent);
	}
}

void UEngagementSubsystem::UnregisterAgent(const AActor* Agent)
{
	Agents.RemoveAll([Agent](const TWeakObjectPtr<AActor>& Other) { return Other.Get() == Agent; });
	ReleaseSlot(Agent);
}

FVector UEngagementSubsystem::GetSeparation(const AActor* Agent, const FEngagementSpacingConfig& Config) const
{
	if (!Agent)
	{
		return FVector::ZeroVector;
	}
	TArray<FVector> Others;
	for (const TWeakObjectPtr<AActor>& Other : Agents)
	{
		if (const AActor* OtherActor = Other.Get(); OtherActor && OtherActor != Agent)
		{
			Others.Add(OtherActor->GetActorLocation());
		}
	}
	return ComputeSeparation(Agent->GetActorLocation(), Others, Config);
}
