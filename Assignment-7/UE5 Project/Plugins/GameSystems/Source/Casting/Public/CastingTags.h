#pragma once

#include "NativeGameplayTags.h"

/**
 * Gameplay Tags used by the Casting system to say why a cast ended or why a cast attempt failed.
 * Listeners (UI, feel, audio) switch on these tags instead of on game-specific enums.
 */
namespace CastingTags
{
	// Why a cast ended.
	CASTING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(End_Succeeded);
	CASTING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(End_Cancelled);
	CASTING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(End_Cancelled_Movement);
	CASTING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(End_Cancelled_Jump);
	CASTING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(End_Cancelled_Manual);
	CASTING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(End_Interrupted);
	CASTING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(End_Interrupted_Stun);

	// Why a cast attempt failed.
	CASTING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fail_Invalid);
	CASTING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fail_Blocked);
	CASTING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fail_Cooldown);
	CASTING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fail_GlobalCooldown);
	CASTING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fail_AlreadyCasting);
	CASTING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fail_Moving);
	CASTING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fail_Airborne);
	CASTING_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fail_Cost);
}
