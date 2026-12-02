#include "DTGameplayTags.h"

namespace DTGameplayTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Resource_Souls, "Resource.Souls", "Souls: built by fillers, spent by spenders (canon).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Resource_Spirit, "Resource.Spirit", "Spirit: spent on Raise and revives, gained by Reap and on entering a section (canon).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Fail_NoCorpse, "Casting.Fail.NoCorpse", "No corpse under the crosshair within the spell's range.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Fail_ArmyFull, "Casting.Fail.ArmyFull", "Every army place is taken.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Fail_NotEnoughSpirit, "Casting.Fail.NotEnoughSpirit", "Not enough Spirit for this corpse.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Fail_SpiritMaxTooLow, "Casting.Fail.SpiritMaxTooLow", "This corpse costs more Spirit than the player can hold yet.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Fail_NoTarget, "Casting.Fail.NoTarget", "No enemy under the crosshair within the spell's range.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Fail_NoSoldier, "Casting.Fail.NoSoldier", "None of the player's soldiers under the crosshair within the spell's range.");
}
