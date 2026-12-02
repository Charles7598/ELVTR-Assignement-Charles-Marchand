#include "CharacterAnimSet.h"
#include "AnimNotify_CastRelease.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"

bool FCharacterSlotAction::IsSet() const
{
	for (const TObjectPtr<UAnimSequence>& Variant : Variants)
	{
		if (Variant)
		{
			return true;
		}
	}
	return false;
}

const FCharacterSlotAction& UCharacterAnimSet::GetHitReact(ECharacterHitDirection Direction) const
{
	switch (Direction)
	{
	case ECharacterHitDirection::Right: return HitReactRight;
	case ECharacterHitDirection::Back: return HitReactBack;
	case ECharacterHitDirection::Left: return HitReactLeft;
	case ECharacterHitDirection::Front:
	default: return HitReactFront;
	}
}

void UCharacterAnimSet::GetMissingEntries(TArray<FString>& OutMissing) const
{
	OutMissing.Reset();
	auto CheckClip = [&OutMissing](const FCharacterAnimClip& Clip, const TCHAR* Name)
	{
		if (!Clip.IsSet()) { OutMissing.Add(Name); }
	};
	auto CheckAction = [&OutMissing](const FCharacterSlotAction& Action, const TCHAR* Name)
	{
		if (!Action.IsSet()) { OutMissing.Add(Name); }
		for (int32 Index = 0; Index < Action.Variants.Num(); ++Index)
		{
			if (!Action.Variants[Index]) { OutMissing.Add(FString::Printf(TEXT("%s[%d]"), Name, Index)); }
		}
	};

	CheckClip(Idle, TEXT("Idle"));
	if (RunDirections.Num() == 0)
	{
		OutMissing.Add(TEXT("RunDirections"));
	}
	for (int32 Index = 0; Index < RunDirections.Num(); ++Index)
	{
		if (!RunDirections[Index].Sequence) { OutMissing.Add(FString::Printf(TEXT("RunDirections[%d]"), Index)); }
	}
	CheckClip(TurnLeft90, TEXT("TurnLeft90"));
	CheckClip(TurnRight90, TEXT("TurnRight90"));
	CheckClip(TurnLeft180, TEXT("TurnLeft180"));
	CheckClip(TurnRight180, TEXT("TurnRight180"));
	CheckClip(JumpStartStand, TEXT("JumpStartStand"));
	CheckClip(JumpStartRun, TEXT("JumpStartRun"));
	CheckClip(FallLoop, TEXT("FallLoop"));
	CheckClip(LandStand, TEXT("LandStand"));   // LandRun is optional (empty = back to the run loop)
	if (CastMontage)
	{
		if (UAnimNotify_CastRelease::FindReleaseTime(CastMontage) < 0.f) { OutMissing.Add(TEXT("CastMontage Cast Release notify")); }
		if (!CastMontage->IsValidSlot(UpperBodySlot) && !CastMontage->IsValidSlot(FullBodySlot)) { OutMissing.Add(TEXT("CastMontage on the upper- or full-body slot")); }
	}
	else
	{
		CheckAction(CastLoop, TEXT("CastLoop"));
		CheckAction(CastRelease, TEXT("CastRelease"));
	}
	CheckAction(HitReactFront, TEXT("HitReactFront"));
	CheckAction(HitReactRight, TEXT("HitReactRight"));
	CheckAction(HitReactBack, TEXT("HitReactBack"));
	CheckAction(HitReactLeft, TEXT("HitReactLeft"));
	CheckAction(Stun, TEXT("Stun"));
	if (UpperBodySlot.IsNone()) { OutMissing.Add(TEXT("UpperBodySlot")); }
	if (FullBodySlot.IsNone()) { OutMissing.Add(TEXT("FullBodySlot")); }
	if (UpperBodyRootBone.IsNone()) { OutMissing.Add(TEXT("UpperBodyRootBone")); }
}

void UCharacterAnimSet::GetAllSequences(TArray<UAnimSequence*>& OutSequences) const
{
	OutSequences.Reset();
	auto AddClip = [&OutSequences](const FCharacterAnimClip& Clip)
	{
		if (Clip.Sequence) { OutSequences.AddUnique(Clip.Sequence); }
	};
	auto AddAction = [&OutSequences](const FCharacterSlotAction& Action)
	{
		for (const TObjectPtr<UAnimSequence>& Variant : Action.Variants)
		{
			if (Variant) { OutSequences.AddUnique(Variant); }
		}
	};
	AddClip(Idle);
	for (const FCharacterRunDirection& Direction : RunDirections)
	{
		if (Direction.Sequence) { OutSequences.AddUnique(Direction.Sequence); }
	}
	AddClip(TurnAroundClip);
	AddClip(TurnLeft90);
	AddClip(TurnRight90);
	AddClip(TurnLeft180);
	AddClip(TurnRight180);
	AddClip(JumpStartStand);
	AddClip(JumpStartRun);
	AddClip(FallLoop);
	AddClip(LandStand);
	AddClip(LandRun);
	AddAction(CastLoop);
	AddAction(CastRelease);
	if (CastMontage)
	{
		for (const FSlotAnimationTrack& Track : CastMontage->SlotAnimTracks)
		{
			for (const FAnimSegment& Segment : Track.AnimTrack.AnimSegments)
			{
				if (UAnimSequence* Sequence = Cast<UAnimSequence>(Segment.GetAnimReference())) { OutSequences.AddUnique(Sequence); }
			}
		}
	}
	AddAction(HitReactFront);
	AddAction(HitReactRight);
	AddAction(HitReactBack);
	AddAction(HitReactLeft);
	AddAction(HitReactHead);
	AddAction(Stun);
}

void UCharacterAnimSet::GetSequencesNotOnSkeleton(const USkeleton* Skeleton, TArray<UAnimSequence*>& OutWrong) const
{
	OutWrong.Reset();
	TArray<UAnimSequence*> All;
	GetAllSequences(All);
	for (UAnimSequence* Sequence : All)
	{
		if (Sequence && Sequence->GetSkeleton() != Skeleton)
		{
			OutWrong.Add(Sequence);
		}
	}
}
