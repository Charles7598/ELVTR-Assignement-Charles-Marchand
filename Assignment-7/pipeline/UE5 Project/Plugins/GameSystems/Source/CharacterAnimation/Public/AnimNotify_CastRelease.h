#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "AnimNotify_CastRelease.generated.h"

/**
 * Marks the moment the spell leaves the hand in a cast montage (UCharacterAnimSet::CastMontage). The anim instance
 * scales the wind-up (montage start up to this notify) so it lands exactly when the cast completes: move it in the
 * montage to change which frame the spell is released on.
 */
UCLASS(meta = (DisplayName = "Cast Release"))
class CHARACTERANIMATION_API UAnimNotify_CastRelease : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual FString GetNotifyName_Implementation() const override { return TEXT("Cast Release"); }

	/** Time of the first Cast Release notify in Montage (seconds of the montage), or a negative value if it has none. */
	static float FindReleaseTime(const UAnimMontage* Montage);
};
