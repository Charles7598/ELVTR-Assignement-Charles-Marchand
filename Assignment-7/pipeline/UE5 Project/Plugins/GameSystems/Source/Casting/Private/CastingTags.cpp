#include "CastingTags.h"

namespace CastingTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(End_Succeeded, "Casting.End.Succeeded", "The cast completed and the spell fired.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(End_Cancelled, "Casting.End.Cancelled", "The cast was cancelled by the caster, no penalty.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(End_Cancelled_Movement, "Casting.End.Cancelled.Movement", "Cancelled because the caster moved.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(End_Cancelled_Jump, "Casting.End.Cancelled.Jump", "Cancelled because the caster jumped.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(End_Cancelled_Manual, "Casting.End.Cancelled.Manual", "Cancelled on purpose by code or a cancel key.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(End_Interrupted, "Casting.End.Interrupted", "The cast was interrupted by an outside effect.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(End_Interrupted_Stun, "Casting.End.Interrupted.Stun", "Interrupted by a stun.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Fail_Invalid, "Casting.Fail.Invalid", "No spell, or no casting config.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Fail_Blocked, "Casting.Fail.Blocked", "Casting is blocked: stunned, dead.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Fail_Cooldown, "Casting.Fail.Cooldown", "The spell is on its own cooldown.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Fail_GlobalCooldown, "Casting.Fail.GlobalCooldown", "The global cooldown is running and the queue window is not open yet.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Fail_AlreadyCasting, "Casting.Fail.AlreadyCasting", "Another cast is in progress and the queue window is not open yet.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Fail_Moving, "Casting.Fail.Moving", "This spell cannot be cast while moving.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Fail_Airborne, "Casting.Fail.Airborne", "This spell can only be cast on the ground (not while jumping or falling).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Fail_Cost, "Casting.Fail.Cost", "The caster cannot pay the spell's resource cost.");
}
