#include "AnimNotify_CastRelease.h"

#include "Animation/AnimMontage.h"

float UAnimNotify_CastRelease::FindReleaseTime(const UAnimMontage* Montage)
{
	if (!Montage)
	{
		return -1.f;
	}
	for (const FAnimNotifyEvent& Event : Montage->Notifies)
	{
		if (Event.Notify && Event.Notify->IsA<UAnimNotify_CastRelease>())
		{
			return Event.GetTime();
		}
	}
	return -1.f;
}
