#pragma once

#include "NativeGameplayTags.h"

/** Dark Touch gameplay tags (native, so code and data use the same names). */
namespace DTGameplayTags
{
	/** The Souls resource (canon: short-loop resource, max 6). */
	DARKTOUCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Resource_Souls);

	/** The Spirit resource (canon: spent only on Raise and revives). */
	DARKTOUCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Resource_Spirit);

	/** A corpse spell (Raise, Reap) found no corpse under the crosshair within its range. */
	DARKTOUCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fail_NoCorpse);

	/** Raise: every army place is taken. */
	DARKTOUCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fail_ArmyFull);

	/** Raise: the corpse costs more Spirit than the player holds. */
	DARKTOUCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fail_NotEnoughSpirit);

	/** Raise: the corpse costs more Spirit than the player can ever hold (Spirit max too low for its rank). */
	DARKTOUCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fail_SpiritMaxTooLow);

	/** Swap: none of the player's soldiers under the crosshair within the spell's range. */
	DARKTOUCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fail_NoSoldier);

	/** A spell aimed at an enemy (Rot) found no enemy under the crosshair within its range. */
	DARKTOUCH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fail_NoTarget);
}
