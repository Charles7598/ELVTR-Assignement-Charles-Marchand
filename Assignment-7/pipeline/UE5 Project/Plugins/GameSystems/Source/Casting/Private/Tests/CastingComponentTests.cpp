#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CastingComponent.h"
#include "CastingConfig.h"
#include "CastingTags.h"
#include "SpellDefinition.h"
#include "UObject/Package.h"

namespace CastingTestUtils
{
	constexpr EAutomationTestFlags CastingTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	// The numbers below are the rule numbers the tests check (canon, 2026-10-27). The game's real values live
	// in data assets and are checked against canon by DarkTouch.Data.MatchesCanon.
	constexpr float GCD = 1.f;
	constexpr float Pushback = 1.5f;
	constexpr float PushbackLockout = 0.5f; // designer, 2026-11-07
	constexpr float QueueWindow = 0.4f;
	constexpr float DeathboltCastTime = 1.75f;

	struct FRig
	{
		UCastingComponent* Comp = nullptr;
		UCastingConfig* Config = nullptr;

		FRig()
		{
			Config = NewObject<UCastingConfig>(GetTransientPackage());
			Config->GlobalCooldown = GCD;
			Config->PushbackPerHit = Pushback;
			Config->PushbackLockout = PushbackLockout;
			Config->SpellQueueWindow = QueueWindow;
			Comp = NewObject<UCastingComponent>(GetTransientPackage());
			Comp->Config = Config;
		}
	};

	inline USpellDefinition* MakeSpell(float CastTime, bool bTriggersGCD = true, bool bDuringGCD = false, bool bDuringCast = false, bool bWhileMoving = false, float Cooldown = 0.f)
	{
		USpellDefinition* Spell = NewObject<USpellDefinition>(GetTransientPackage());
		Spell->CastTime = CastTime;
		Spell->bTriggersGlobalCooldown = bTriggersGCD;
		Spell->bCastableDuringGlobalCooldown = bDuringGCD;
		Spell->bCastableDuringOtherCast = bDuringCast;
		Spell->bCastableWhileMoving = bWhileMoving;
		Spell->Cooldown = Cooldown;
		return Spell;
	}
}

using namespace CastingTestUtils;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingGCDStartsAtCastStartTest, "GameSystems.Casting.GlobalCooldownIs1sFromCastStart", CastingTestFlags)
bool FCastingGCDStartsAtCastStartTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* Bolt = MakeSpell(DeathboltCastTime);
	FGameplayTag Reason;
	TestTrue(TEXT("Cast starts"), Rig.Comp->TryCast(Bolt, Reason) == ECastAttemptResult::Started);
	TestEqual(TEXT("GCD is 1 s at the start of the cast"), Rig.Comp->GetGCDRemaining(), 1.f, KINDA_SMALL_NUMBER);
	Rig.Comp->AdvanceTime(0.5f);
	TestEqual(TEXT("GCD counts down during the cast"), Rig.Comp->GetGCDRemaining(), 0.5f, KINDA_SMALL_NUMBER);
	Rig.Comp->AdvanceTime(0.5f);
	TestEqual(TEXT("GCD is over 1 s after the cast start, while still casting"), Rig.Comp->GetGCDRemaining(), 0.f, KINDA_SMALL_NUMBER);
	TestTrue(TEXT("Still casting"), Rig.Comp->IsCasting());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingCastTimeTest, "GameSystems.Casting.DeathboltCastTakes1_75s", CastingTestFlags)
bool FCastingCastTimeTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* Bolt = MakeSpell(DeathboltCastTime);
	FGameplayTag Reason;
	Rig.Comp->TryCast(Bolt, Reason);
	TestEqual(TEXT("Cast duration"), Rig.Comp->GetCastDuration(), DeathboltCastTime, KINDA_SMALL_NUMBER);
	Rig.Comp->AdvanceTime(1.5f);
	TestTrue(TEXT("Still casting at 1.5 s"), Rig.Comp->IsCasting());
	TestEqual(TEXT("Not fired yet"), Rig.Comp->GetFiredSpellCount(), 0);
	TestEqual(TEXT("Remaining 0.25 s"), Rig.Comp->GetCastRemaining(), 0.25f, KINDA_SMALL_NUMBER);
	Rig.Comp->AdvanceTime(0.25f);
	TestFalse(TEXT("Done at 1.75 s"), Rig.Comp->IsCasting());
	TestEqual(TEXT("Fired once"), Rig.Comp->GetFiredSpellCount(), 1);
	TestTrue(TEXT("Ended as succeeded"), Rig.Comp->GetLastCastEndReason() == CastingTags::End_Succeeded);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingPushbackTest, "GameSystems.Casting.HitPushesCastBack1_5s", CastingTestFlags)
bool FCastingPushbackTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* LongSpell = MakeSpell(5.f);
	FGameplayTag Reason;
	Rig.Comp->TryCast(LongSpell, Reason);
	Rig.Comp->AdvanceTime(4.f);
	Rig.Comp->NotifyHit();
	TestTrue(TEXT("A hit never interrupts"), Rig.Comp->IsCasting());
	TestEqual(TEXT("Progress 4 - 1.5 = 2.5 s"), Rig.Comp->GetCastElapsed(), 2.5f, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("Remaining 2.5 s"), Rig.Comp->GetCastRemaining(), 2.5f, KINDA_SMALL_NUMBER);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingPushbackStacksTest, "GameSystems.Casting.ThreeHitsPushBackThreeTimes", CastingTestFlags)
bool FCastingPushbackStacksTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* LongSpell = MakeSpell(5.f);
	FGameplayTag Reason;
	Rig.Comp->TryCast(LongSpell, Reason);
	Rig.Comp->AdvanceTime(4.5f);
	Rig.Comp->NotifyHit();
	TestEqual(TEXT("After hit 1"), Rig.Comp->GetCastElapsed(), 3.f, KINDA_SMALL_NUMBER);
	Rig.Comp->AdvanceTime(PushbackLockout); // Hits spaced past the lockout: each one pushes back.
	Rig.Comp->NotifyHit();
	TestEqual(TEXT("After hit 2"), Rig.Comp->GetCastElapsed(), 2.f, KINDA_SMALL_NUMBER);
	Rig.Comp->AdvanceTime(PushbackLockout);
	Rig.Comp->NotifyHit();
	TestEqual(TEXT("After hit 3 (no cap)"), Rig.Comp->GetCastElapsed(), 1.f, KINDA_SMALL_NUMBER);
	TestTrue(TEXT("Still casting"), Rig.Comp->IsCasting());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingPushbackLockoutTest, "GameSystems.Casting.PushbackLockedFor0_5sAfterAPushback", CastingTestFlags)
bool FCastingPushbackLockoutTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* LongSpell = MakeSpell(5.f);
	FGameplayTag Reason;
	Rig.Comp->TryCast(LongSpell, Reason);
	Rig.Comp->AdvanceTime(4.f);
	Rig.Comp->NotifyHit();
	TestEqual(TEXT("Hit 1 pushes back: 4 - 1.5 = 2.5 s"), Rig.Comp->GetCastElapsed(), 2.5f, KINDA_SMALL_NUMBER);
	Rig.Comp->NotifyHit();
	TestEqual(TEXT("Hit 2 at the same moment: locked, no pushback"), Rig.Comp->GetCastElapsed(), 2.5f, KINDA_SMALL_NUMBER);
	Rig.Comp->AdvanceTime(0.4f);
	Rig.Comp->NotifyHit();
	TestEqual(TEXT("Hit 3 at 0.4 s: still locked (2.5 + 0.4)"), Rig.Comp->GetCastElapsed(), 2.9f, KINDA_SMALL_NUMBER);
	Rig.Comp->AdvanceTime(0.1f);
	Rig.Comp->NotifyHit();
	TestEqual(TEXT("Hit 4 at 0.5 s: pushes back again (3.0 - 1.5)"), Rig.Comp->GetCastElapsed(), 1.5f, KINDA_SMALL_NUMBER);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingPushbackLockoutNewCastTest, "GameSystems.Casting.NewCastStartsWithoutPushbackLockout", CastingTestFlags)
bool FCastingPushbackLockoutNewCastTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* LongSpell = MakeSpell(5.f, /*bTriggersGCD*/ false);
	FGameplayTag Reason;
	Rig.Comp->TryCast(LongSpell, Reason);
	Rig.Comp->AdvanceTime(2.f);
	Rig.Comp->NotifyHit();
	Rig.Comp->CancelCast(CastingTags::End_Cancelled_Movement);
	Rig.Comp->TryCast(LongSpell, Reason);
	Rig.Comp->AdvanceTime(0.2f);
	Rig.Comp->NotifyHit();
	TestEqual(TEXT("The new cast is pushed back by the first hit (0.2 s lost)"), Rig.Comp->GetCastElapsed(), 0.f, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("Remaining is the full cast time"), Rig.Comp->GetCastRemaining(), 5.f, KINDA_SMALL_NUMBER);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingPushbackFloorTest, "GameSystems.Casting.PushbackStopsAtZeroProgress", CastingTestFlags)
bool FCastingPushbackFloorTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* Bolt = MakeSpell(DeathboltCastTime);
	FGameplayTag Reason;
	Rig.Comp->TryCast(Bolt, Reason);
	Rig.Comp->AdvanceTime(0.5f);
	Rig.Comp->NotifyHit();
	Rig.Comp->NotifyHit();
	TestEqual(TEXT("Progress stops at 0"), Rig.Comp->GetCastElapsed(), 0.f, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("Remaining is the full cast time, no more"), Rig.Comp->GetCastRemaining(), DeathboltCastTime, KINDA_SMALL_NUMBER);
	Rig.Comp->AdvanceTime(DeathboltCastTime);
	TestEqual(TEXT("Fires after a full cast time"), Rig.Comp->GetFiredSpellCount(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingStunInterruptsTest, "GameSystems.Casting.OnlyStunInterrupts", CastingTestFlags)
bool FCastingStunInterruptsTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* Bolt = MakeSpell(DeathboltCastTime);
	FGameplayTag Reason;
	Rig.Comp->TryCast(Bolt, Reason);
	Rig.Comp->AdvanceTime(0.25f);
	Rig.Comp->NotifyHit();
	TestTrue(TEXT("A hit does not interrupt"), Rig.Comp->IsCasting());
	Rig.Comp->InterruptCast(CastingTags::End_Interrupted_Stun);
	TestFalse(TEXT("A stun interrupts"), Rig.Comp->IsCasting());
	TestTrue(TEXT("Reason is Interrupted.Stun"), Rig.Comp->GetLastCastEndReason() == CastingTags::End_Interrupted_Stun);
	TestEqual(TEXT("Nothing fired"), Rig.Comp->GetFiredSpellCount(), 0);
	TestEqual(TEXT("No extra penalty: GCD just keeps running"), Rig.Comp->GetGCDRemaining(), 0.75f, KINDA_SMALL_NUMBER);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingMoveCancelsTest, "GameSystems.Casting.MovingCancelsCast", CastingTestFlags)
bool FCastingMoveCancelsTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* Bolt = MakeSpell(DeathboltCastTime);
	FGameplayTag Reason;
	Rig.Comp->TryCast(Bolt, Reason);
	Rig.Comp->AdvanceTime(1.f);
	Rig.Comp->SetMovementInputActive(true);
	TestFalse(TEXT("Moving cancels"), Rig.Comp->IsCasting());
	TestTrue(TEXT("Reason is Cancelled.Movement (not Interrupted)"), Rig.Comp->GetLastCastEndReason() == CastingTags::End_Cancelled_Movement);
	TestTrue(TEXT("Cannot start a cast while moving"), Rig.Comp->TryCast(Bolt, Reason) == ECastAttemptResult::Failed);
	TestTrue(TEXT("Fail reason Moving"), Reason == CastingTags::Fail_Moving);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingJumpCancelsTest, "GameSystems.Casting.JumpingCancelsCast", CastingTestFlags)
bool FCastingJumpCancelsTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* Bolt = MakeSpell(DeathboltCastTime);
	FGameplayTag Reason;
	Rig.Comp->TryCast(Bolt, Reason);
	Rig.Comp->AdvanceTime(1.f);
	Rig.Comp->NotifyJumped();
	TestFalse(TEXT("Jumping cancels"), Rig.Comp->IsCasting());
	TestTrue(TEXT("Reason is Cancelled.Jump"), Rig.Comp->GetLastCastEndReason() == CastingTags::End_Cancelled_Jump);
	return true;
}

/** A cast spell is cast on the ground only (designer 2026-11-03): airborne (jump or fall, even without movement input)
 *  it fails, and leaving the ground cancels it. Instant spells are not concerned. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingAirborneTest, "GameSystems.Casting.CastSpellsGroundOnly", CastingTestFlags)
bool FCastingAirborneTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* Bolt = MakeSpell(DeathboltCastTime);
	FGameplayTag Reason;
	Rig.Comp->SetAirborne(true);
	TestTrue(TEXT("Cannot start a cast while airborne, even without movement input"), Rig.Comp->TryCast(Bolt, Reason) == ECastAttemptResult::Failed);
	TestTrue(TEXT("Fail reason Airborne"), Reason == CastingTags::Fail_Airborne);
	Rig.Comp->SetAirborne(false);
	TestTrue(TEXT("Back on the ground the cast starts"), Rig.Comp->TryCast(Bolt, Reason) == ECastAttemptResult::Started);
	Rig.Comp->AdvanceTime(0.5f);
	Rig.Comp->SetAirborne(true);
	TestFalse(TEXT("Leaving the ground cancels the cast"), Rig.Comp->IsCasting());
	TestTrue(TEXT("Reason is Cancelled.Movement"), Rig.Comp->GetLastCastEndReason() == CastingTags::End_Cancelled_Movement);
	Rig.Comp->AdvanceTime(2.f);
	USpellDefinition* Instant = MakeSpell(0.f);
	TestTrue(TEXT("An instant spell still goes while airborne"), Rig.Comp->TryCast(Instant, Reason) != ECastAttemptResult::Failed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingMobileSpellTest, "GameSystems.Casting.MobileSpellNotCancelled", CastingTestFlags)
bool FCastingMobileSpellTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* Mobile = MakeSpell(2.f, true, false, false, /*bWhileMoving*/ true);
	FGameplayTag Reason;
	Rig.Comp->SetMovementInputActive(true);
	TestTrue(TEXT("Mobile spell starts while moving"), Rig.Comp->TryCast(Mobile, Reason) == ECastAttemptResult::Started);
	Rig.Comp->AdvanceTime(0.5f);
	Rig.Comp->SetMovementInputActive(true);
	Rig.Comp->NotifyJumped();
	TestTrue(TEXT("Moving and jumping do not cancel it"), Rig.Comp->IsCasting());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingQueueAfterGCDTest, "GameSystems.Casting.QueuedSpellFiresWhenGCDEnds", CastingTestFlags)
bool FCastingQueueAfterGCDTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* InstantA = MakeSpell(0.f);
	USpellDefinition* InstantB = MakeSpell(0.f);
	FGameplayTag Reason;
	TestTrue(TEXT("A fires"), Rig.Comp->TryCast(InstantA, Reason) == ECastAttemptResult::Fired);
	Rig.Comp->AdvanceTime(0.5f);
	TestTrue(TEXT("Too early for the queue (0.5 s left > window)"), Rig.Comp->TryCast(InstantB, Reason) == ECastAttemptResult::Failed);
	TestTrue(TEXT("Fail reason GCD"), Reason == CastingTags::Fail_GlobalCooldown);
	Rig.Comp->AdvanceTime(0.25f);
	TestTrue(TEXT("Inside the window: queued"), Rig.Comp->TryCast(InstantB, Reason) == ECastAttemptResult::Queued);
	TestTrue(TEXT("B is the queued spell"), Rig.Comp->GetQueuedSpell() == InstantB);
	Rig.Comp->AdvanceTime(0.25f);
	TestEqual(TEXT("B fired as soon as the GCD ended"), Rig.Comp->GetFiredSpellCount(), 2);
	TestTrue(TEXT("Queue empty"), Rig.Comp->GetQueuedSpell() == nullptr);
	TestEqual(TEXT("B started a new GCD"), Rig.Comp->GetGCDRemaining(), 1.f, KINDA_SMALL_NUMBER);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingQueueAfterCastTest, "GameSystems.Casting.QueuedSpellFiresWhenCastEnds", CastingTestFlags)
bool FCastingQueueAfterCastTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* Bolt = MakeSpell(DeathboltCastTime);
	FGameplayTag Reason;
	Rig.Comp->TryCast(Bolt, Reason);
	Rig.Comp->AdvanceTime(1.5f);
	TestTrue(TEXT("Pressed 0.25 s before the end: queued"), Rig.Comp->TryCast(Bolt, Reason) == ECastAttemptResult::Queued);
	Rig.Comp->AdvanceTime(0.25f);
	TestEqual(TEXT("First bolt fired"), Rig.Comp->GetFiredSpellCount(), 1);
	TestTrue(TEXT("Second bolt started right away"), Rig.Comp->IsCasting());
	TestEqual(TEXT("Second bolt at its start"), Rig.Comp->GetCastElapsed(), 0.f, KINDA_SMALL_NUMBER);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingOffGCDTest, "GameSystems.Casting.OffGCDSpellCastableDuringGCDAndCast", CastingTestFlags)
bool FCastingOffGCDTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* Bolt = MakeSpell(DeathboltCastTime);
	USpellDefinition* OffGCD = MakeSpell(0.f, /*bTriggersGCD*/ false, /*bDuringGCD*/ true, /*bDuringCast*/ true);
	FGameplayTag Reason;
	Rig.Comp->TryCast(Bolt, Reason);
	Rig.Comp->AdvanceTime(0.25f);
	TestTrue(TEXT("Off-GCD spell fires during the GCD and the cast"), Rig.Comp->TryCast(OffGCD, Reason) == ECastAttemptResult::Fired);
	TestTrue(TEXT("The cast keeps going"), Rig.Comp->IsCasting() && Rig.Comp->GetCurrentSpell() == Bolt);
	TestEqual(TEXT("It does not restart the GCD"), Rig.Comp->GetGCDRemaining(), 0.75f, KINDA_SMALL_NUMBER);

	USpellDefinition* Normal = MakeSpell(0.f);
	TestTrue(TEXT("A normal spell cannot be cast during the cast"), Rig.Comp->TryCast(Normal, Reason) == ECastAttemptResult::Failed);
	TestTrue(TEXT("Fail reason AlreadyCasting"), Reason == CastingTags::Fail_AlreadyCasting);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingCooldownTest, "GameSystems.Casting.SpellCooldownBlocksRecast", CastingTestFlags)
bool FCastingCooldownTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* WithCooldown = MakeSpell(0.f, true, false, false, false, /*Cooldown*/ 10.f);
	FGameplayTag Reason;
	Rig.Comp->TryCast(WithCooldown, Reason);
	Rig.Comp->AdvanceTime(2.f);
	TestTrue(TEXT("On cooldown"), Rig.Comp->TryCast(WithCooldown, Reason) == ECastAttemptResult::Failed);
	TestTrue(TEXT("Fail reason Cooldown"), Reason == CastingTags::Fail_Cooldown);
	TestEqual(TEXT("8 s left"), Rig.Comp->GetCooldownRemaining(WithCooldown), 8.f, KINDA_SMALL_NUMBER);
	Rig.Comp->AdvanceTime(8.f);
	TestTrue(TEXT("Ready again"), Rig.Comp->TryCast(WithCooldown, Reason) == ECastAttemptResult::Fired);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingStunBlocksTest, "GameSystems.Casting.BlockedCannotCast", CastingTestFlags)
bool FCastingStunBlocksTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* Bolt = MakeSpell(DeathboltCastTime);
	FGameplayTag Reason;
	Rig.Comp->SetCastingBlocked(true);
	TestTrue(TEXT("Blocked"), Rig.Comp->TryCast(Bolt, Reason) == ECastAttemptResult::Failed);
	TestTrue(TEXT("Fail reason Blocked"), Reason == CastingTags::Fail_Blocked);
	Rig.Comp->SetCastingBlocked(false);
	TestTrue(TEXT("Unblocked"), Rig.Comp->TryCast(Bolt, Reason) == ECastAttemptResult::Started);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingCancelClearsQueueTest, "GameSystems.Casting.CancelAndStunEmptyTheQueue", CastingTestFlags)
bool FCastingCancelClearsQueueTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* Bolt = MakeSpell(DeathboltCastTime);
	FGameplayTag Reason;
	Rig.Comp->TryCast(Bolt, Reason);
	Rig.Comp->AdvanceTime(1.5f);
	Rig.Comp->TryCast(Bolt, Reason);
	TestTrue(TEXT("Queued"), Rig.Comp->GetQueuedSpell() == Bolt);
	Rig.Comp->SetMovementInputActive(true);
	TestTrue(TEXT("Moving empties the queue"), Rig.Comp->GetQueuedSpell() == nullptr);
	Rig.Comp->SetMovementInputActive(false);

	Rig.Comp->AdvanceTime(1.f);
	Rig.Comp->TryCast(Bolt, Reason);
	Rig.Comp->AdvanceTime(1.5f);
	Rig.Comp->TryCast(Bolt, Reason);
	TestTrue(TEXT("Queued again"), Rig.Comp->GetQueuedSpell() == Bolt);
	Rig.Comp->InterruptCast(CastingTags::End_Interrupted_Stun);
	TestTrue(TEXT("A stun empties the queue"), Rig.Comp->GetQueuedSpell() == nullptr);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingMoveWithoutCastKeepsQueueTest, "GameSystems.Casting.MoveWithoutCastKeepsQueue", CastingTestFlags)
bool FCastingMoveWithoutCastKeepsQueueTest::RunTest(const FString& Parameters)
{
	// Rule (W1-GP-26): moving clears the spell queue only while a cast is in progress.
	FRig Rig;
	USpellDefinition* InstantA = MakeSpell(0.f);
	USpellDefinition* InstantB = MakeSpell(0.f);
	FGameplayTag Reason;
	TestTrue(TEXT("A fires (no cast in progress, only the GCD)"), Rig.Comp->TryCast(InstantA, Reason) == ECastAttemptResult::Fired);
	Rig.Comp->AdvanceTime(GCD - QueueWindow * 0.5f);
	TestTrue(TEXT("B queued inside the window"), Rig.Comp->TryCast(InstantB, Reason) == ECastAttemptResult::Queued);
	TestFalse(TEXT("No cast in progress"), Rig.Comp->IsCasting());
	Rig.Comp->SetMovementInputActive(true);
	TestTrue(TEXT("Moving without a cast keeps the queue"), Rig.Comp->GetQueuedSpell() == InstantB);
	Rig.Comp->AdvanceTime(QueueWindow * 0.5f);
	TestEqual(TEXT("B fired when the GCD ended"), Rig.Comp->GetFiredSpellCount(), 2);
	TestTrue(TEXT("Queue empty after firing"), Rig.Comp->GetQueuedSpell() == nullptr);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingInstantWhileMovingTest, "GameSystems.Casting.InstantSpellsCastableWhileMoving", CastingTestFlags)
bool FCastingInstantWhileMovingTest::RunTest(const FString& Parameters)
{
	// Rule (W1-GP-22): every instant spell (cast time 0) can be cast while moving, whatever its bCastableWhileMoving flag.
	FRig Rig;
	USpellDefinition* Instant = MakeSpell(0.f, true, false, false, /*bWhileMoving*/ false);
	USpellDefinition* Bolt = MakeSpell(DeathboltCastTime, true, false, false, /*bWhileMoving*/ false);
	FGameplayTag Reason;
	Rig.Comp->SetMovementInputActive(true);
	TestTrue(TEXT("Instant spell fires while moving"), Rig.Comp->TryCast(Instant, Reason) == ECastAttemptResult::Fired);
	TestEqual(TEXT("It fired once"), Rig.Comp->GetFiredSpellCount(), 1);
	Rig.Comp->AdvanceTime(GCD);
	TestTrue(TEXT("A cast-time spell still cannot start while moving"), Rig.Comp->TryCast(Bolt, Reason) == ECastAttemptResult::Failed);
	TestTrue(TEXT("Fail reason Moving"), Reason == CastingTags::Fail_Moving);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingPerSpellGCDTest, "GameSystems.Casting.PerSpellGCDDuration", CastingTestFlags)
bool FCastingPerSpellGCDTest::RunTest(const FString& Parameters)
{
	// Rule (W1-GP-21): a spell can start a GCD of its own duration (Reap: 0.5 s); default = the caster's 1 s GCD.
	constexpr float ShortGCD = 0.5f;
	FRig Rig;
	USpellDefinition* Short = MakeSpell(0.f);
	Short->bOverrideGlobalCooldown = true;
	Short->GlobalCooldownOverride = ShortGCD;
	USpellDefinition* Default = MakeSpell(0.f);
	FGameplayTag Reason;

	TestTrue(TEXT("Short-GCD spell fires"), Rig.Comp->TryCast(Short, Reason) == ECastAttemptResult::Fired);
	TestEqual(TEXT("Its GCD is 0.5 s"), Rig.Comp->GetGCDRemaining(), ShortGCD, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("GCD duration reported 0.5 s"), Rig.Comp->GetGCDDuration(), ShortGCD, KINDA_SMALL_NUMBER);
	Rig.Comp->AdvanceTime(ShortGCD);
	TestEqual(TEXT("GCD over after 0.5 s"), Rig.Comp->GetGCDRemaining(), 0.f, KINDA_SMALL_NUMBER);

	TestTrue(TEXT("Default spell fires"), Rig.Comp->TryCast(Default, Reason) == ECastAttemptResult::Fired);
	TestEqual(TEXT("Default spell's GCD is the global 1 s"), Rig.Comp->GetGCDRemaining(), GCD, KINDA_SMALL_NUMBER);
	Rig.Comp->AdvanceTime(ShortGCD);
	TestTrue(TEXT("Short-GCD spell waits for the running GCD like any other spell"), Rig.Comp->TryCast(Short, Reason) != ECastAttemptResult::Fired);
	return true;
}

namespace CastingTestUtils
{
	// Splinters (canon): 2 charges, 5 s recharge per charge, instant.
	constexpr int32 SplintersCharges = 2;
	constexpr float SplintersRecharge = 5.f;

	inline USpellDefinition* MakeChargedSpell()
	{
		// Off-GCD so the test checks only the charges.
		USpellDefinition* Spell = MakeSpell(0.f, /*GCD*/ false, /*DuringGCD*/ true, false, false, SplintersRecharge);
		Spell->MaxCharges = SplintersCharges;
		return Spell;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingChargesTest, "GameSystems.Casting.TwoChargesRechargeOneAtATime5s", CastingTestFlags)
bool FCastingChargesTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* Splinters = MakeChargedSpell();
	FGameplayTag Reason;
	TestEqual(TEXT("Starts full"), Rig.Comp->GetCharges(Splinters), 2);
	TestTrue(TEXT("First charge fires"), Rig.Comp->TryCast(Splinters, Reason) == ECastAttemptResult::Fired);
	TestEqual(TEXT("1 charge left"), Rig.Comp->GetCharges(Splinters), 1);
	TestEqual(TEXT("No cooldown while a charge is left"), Rig.Comp->GetCooldownRemaining(Splinters), 0.f, KINDA_SMALL_NUMBER);
	Rig.Comp->AdvanceTime(1.f);
	TestTrue(TEXT("Second charge fires"), Rig.Comp->TryCast(Splinters, Reason) == ECastAttemptResult::Fired);
	TestEqual(TEXT("0 charges"), Rig.Comp->GetCharges(Splinters), 0);
	TestTrue(TEXT("No charge: fails"), Rig.Comp->TryCast(Splinters, Reason) == ECastAttemptResult::Failed);
	TestTrue(TEXT("Fail reason is cooldown"), Reason == CastingTags::Fail_Cooldown);
	TestEqual(TEXT("Next charge in 4 s (recharge started with the first cast)"), Rig.Comp->GetCooldownRemaining(Splinters), 4.f, KINDA_SMALL_NUMBER);
	Rig.Comp->AdvanceTime(4.f);
	TestEqual(TEXT("1 charge back 5 s after the first cast"), Rig.Comp->GetCharges(Splinters), 1);
	TestEqual(TEXT("Next charge recharges at once"), Rig.Comp->GetChargeRechargeRemaining(Splinters), 5.f, KINDA_SMALL_NUMBER);
	Rig.Comp->AdvanceTime(5.f);
	TestEqual(TEXT("2 charges back after 10 s"), Rig.Comp->GetCharges(Splinters), 2);
	TestEqual(TEXT("Recharge stops when full"), Rig.Comp->GetChargeRechargeRemaining(Splinters), 0.f, KINDA_SMALL_NUMBER);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingAddChargeTest, "GameSystems.Casting.AddChargeNeverAboveMax", CastingTestFlags)
bool FCastingAddChargeTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* Splinters = MakeChargedSpell();
	FGameplayTag Reason;
	TestFalse(TEXT("Full: no charge added"), Rig.Comp->AddCharge(Splinters));
	Rig.Comp->TryCast(Splinters, Reason);
	Rig.Comp->TryCast(Splinters, Reason);
	TestTrue(TEXT("Empty: a charge is added"), Rig.Comp->AddCharge(Splinters));
	TestEqual(TEXT("1 charge"), Rig.Comp->GetCharges(Splinters), 1);
	TestTrue(TEXT("Castable again at once"), Rig.Comp->TryCast(Splinters, Reason) == ECastAttemptResult::Fired);
	Rig.Comp->AddCharge(Splinters);
	Rig.Comp->AddCharge(Splinters);
	TestFalse(TEXT("Third add does nothing"), Rig.Comp->AddCharge(Splinters));
	TestEqual(TEXT("Never above 2"), Rig.Comp->GetCharges(Splinters), 2);
	TestEqual(TEXT("Full: recharge stopped"), Rig.Comp->GetChargeRechargeRemaining(Splinters), 0.f, KINDA_SMALL_NUMBER);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingCostWithoutPayerTest, "GameSystems.Casting.CostNeedsAPayer", CastingTestFlags)
bool FCastingCostWithoutPayerTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* Spender = MakeSpell(2.f);
	Spender->ResourceCost = 3;
	USpellDefinition* Free = MakeSpell(2.f);
	FGameplayTag Reason;
	AddExpectedMessage(TEXT("no ICastCostPayer"), EAutomationExpectedMessageFlags::Contains, 0);
	TestTrue(TEXT("A spell with a cost and nobody to pay it fails"), Rig.Comp->TryCast(Spender, Reason) == ECastAttemptResult::Failed);
	TestTrue(TEXT("Fail reason is cost"), Reason == CastingTags::Fail_Cost);
	TestTrue(TEXT("A free spell casts"), Rig.Comp->TryCast(Free, Reason) == ECastAttemptResult::Started);
	return true;
}

/** Rule: a variable-cost spell (priced by the payer on each cast) needs a payer even when its ResourceCost is 0. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingVariableCostTest, "GameSystems.Casting.VariableCostAsksThePayer", CastingTestFlags)
bool FCastingVariableCostTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* Priced = MakeSpell(0.f);
	Priced->ResourceCost = 0;
	Priced->bVariableCost = true;
	TestTrue(TEXT("A variable cost counts as a cost"), Priced->HasCost());
	FGameplayTag Reason;
	AddExpectedMessage(TEXT("no ICastCostPayer"), EAutomationExpectedMessageFlags::Contains, 0);
	TestTrue(TEXT("Nobody to price it: it fails"), Rig.Comp->TryCast(Priced, Reason) == ECastAttemptResult::Failed);
	TestTrue(TEXT("Fail reason is cost"), Reason == CastingTags::Fail_Cost);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingResetCooldownsTest, "GameSystems.Casting.ResetCooldownsMakesEverySpellReady", CastingTestFlags)
bool FCastingResetCooldownsTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* WithCooldown = MakeSpell(0.f, true, false, false, false, /*Cooldown*/ 10.f);
	USpellDefinition* Splinters = MakeChargedSpell();
	FGameplayTag Reason;
	Rig.Comp->TryCast(WithCooldown, Reason);
	Rig.Comp->TryCast(Splinters, Reason);
	Rig.Comp->TryCast(Splinters, Reason);
	TestEqual(TEXT("Charges used"), Rig.Comp->GetCharges(Splinters), 0);
	Rig.Comp->ResetCooldowns();
	TestEqual(TEXT("No cooldown left"), Rig.Comp->GetCooldownRemaining(WithCooldown), 0.f);
	TestEqual(TEXT("No global cooldown left"), Rig.Comp->GetGCDRemaining(), 0.f);
	TestEqual(TEXT("Charges full"), Rig.Comp->GetCharges(Splinters), SplintersCharges);
	TestTrue(TEXT("Castable at once"), Rig.Comp->TryCast(WithCooldown, Reason) == ECastAttemptResult::Fired);
	return true;
}

// --- Casting boosts (an offensive cooldown; Dark Touch's Power of Below, canon 2026-10-29: GCD 0.75 s, cast times
// halved, spenders instant, Splinters recharge 3 s).
namespace CastingBoostTestUtils
{
	constexpr float BoostGCD = 0.75f;
	constexpr float BoostCastScale = 0.5f;
	constexpr float BoostRecharge = 3.f;
	constexpr float NormalRecharge = 5.f;
	const FName Source = TEXT("Power");
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingBoostCastTimeTest, "GameSystems.Casting.Boost.HalvesCastTimesAndCapsGCD", CastingTestFlags)
bool FCastingBoostCastTimeTest::RunTest(const FString& Parameters)
{
	using namespace CastingBoostTestUtils;
	FRig Rig;
	USpellDefinition* Bolt = MakeSpell(2.f);
	USpellDefinition* Quick = MakeSpell(0.f);
	Quick->bOverrideGlobalCooldown = true;
	Quick->GlobalCooldownOverride = 0.5f;
	FCastingBoost Boost;
	Boost.CastTimeScale = BoostCastScale;
	Boost.MaxGlobalCooldown = BoostGCD;
	Rig.Comp->SetBoost(Source, Boost);
	TestEqual(TEXT("Cast time halved"), Rig.Comp->GetEffectiveCastTime(Bolt), 1.f);
	FGameplayTag Reason;
	TestTrue(TEXT("Cast starts"), Rig.Comp->TryCast(Bolt, Reason) == ECastAttemptResult::Started);
	TestEqual(TEXT("GCD capped at 0.75 s"), Rig.Comp->GetGCDDuration(), BoostGCD);
	Rig.Comp->AdvanceTime(0.99f);
	TestTrue(TEXT("Still casting just before the halved time"), Rig.Comp->IsCasting());
	Rig.Comp->AdvanceTime(0.02f);
	TestFalse(TEXT("Done at the halved time"), Rig.Comp->IsCasting());
	TestEqual(TEXT("A spell with a shorter GCD keeps its own"), Rig.Comp->GetEffectiveGlobalCooldown(Quick), 0.5f);
	Rig.Comp->ClearBoost(Source);
	TestFalse(TEXT("Off"), Rig.Comp->HasBoost(Source));
	TestEqual(TEXT("Back to its own cast time"), Rig.Comp->GetEffectiveCastTime(Bolt), 2.f);
	TestEqual(TEXT("Back to the 1 s GCD"), Rig.Comp->GetEffectiveGlobalCooldown(Bolt), GCD);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingBoostSpendersTest, "GameSystems.Casting.Boost.SpendersInstantAndCastableWhileMoving", CastingTestFlags)
bool FCastingBoostSpendersTest::RunTest(const FString& Parameters)
{
	using namespace CastingBoostTestUtils;
	FRig Rig;
	const FGameplayTag Resource = CastingTags::Fail_Cost; // Any tag stands for the resource here.
	USpellDefinition* Spender = MakeSpell(1.5f);
	Spender->ResourceTag = Resource;
	Spender->ResourceCost = 2;
	USpellDefinition* Builder = MakeSpell(1.5f);
	TestFalse(TEXT("A spender has a cast time"), Rig.Comp->IsInstantNow(Spender));
	TestFalse(TEXT("Not castable while moving"), Rig.Comp->CanCastWhileMovingNow(Spender));
	FCastingBoost Boost;
	Boost.CastTimeScale = BoostCastScale;
	Boost.InstantResourceTag = Resource;
	Rig.Comp->SetBoost(Source, Boost);
	TestTrue(TEXT("Boosted: the spender is instant"), Rig.Comp->IsInstantNow(Spender));
	TestTrue(TEXT("So castable while moving"), Rig.Comp->CanCastWhileMovingNow(Spender));
	TestEqual(TEXT("A spell that spends nothing is only halved"), Rig.Comp->GetEffectiveCastTime(Builder), 0.75f);
	TestFalse(TEXT("And still not castable while moving"), Rig.Comp->CanCastWhileMovingNow(Builder));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingBoostRechargeTest, "GameSystems.Casting.Boost.ChargesRecharge3sInsteadOf5s", CastingTestFlags)
bool FCastingBoostRechargeTest::RunTest(const FString& Parameters)
{
	using namespace CastingBoostTestUtils;
	FRig Rig;
	USpellDefinition* Splinters = MakeSpell(0.f, /*bTriggersGCD*/ false, false, false, false, NormalRecharge);
	Splinters->MaxCharges = 2;
	FGameplayTag Reason;
	Rig.Comp->TryCast(Splinters, Reason);
	Rig.Comp->TryCast(Splinters, Reason);
	TestEqual(TEXT("Both charges used"), Rig.Comp->GetCharges(Splinters), 0);
	Rig.Comp->AdvanceTime(1.f);
	FCastingBoost Boost;
	Boost.RechargeOverrides.Add({ Splinters, BoostRecharge });
	Rig.Comp->SetBoost(Source, Boost);
	TestTrue(TEXT("The running recharge is brought in to 3 s"), Rig.Comp->GetChargeRechargeRemaining(Splinters) <= BoostRecharge + KINDA_SMALL_NUMBER);
	Rig.Comp->AdvanceTime(BoostRecharge);
	TestEqual(TEXT("A charge after 3 s"), Rig.Comp->GetCharges(Splinters), 1);
	Rig.Comp->AdvanceTime(BoostRecharge);
	TestEqual(TEXT("The next one 3 s later"), Rig.Comp->GetCharges(Splinters), 2);
	Rig.Comp->ClearBoost(Source);
	Rig.Comp->TryCast(Splinters, Reason);
	TestEqual(TEXT("Boost off: back to 5 s"), Rig.Comp->GetChargeRechargeRemaining(Splinters), NormalRecharge);
	return true;
}

/** Rule: a spell override (a variant) changes the spell's charges and cooldown for good, until cleared. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCastingSpellOverrideTest, "GameSystems.Casting.SpellOverrideChangesChargesAndCooldown", CastingTestFlags)
bool FCastingSpellOverrideTest::RunTest(const FString& Parameters)
{
	FRig Rig;
	USpellDefinition* Splinters = MakeSpell(0.f, /*bTriggersGCD*/ false, false, false, false, 5.f);
	Splinters->MaxCharges = 2;
	FGameplayTag Reason;
	Rig.Comp->SetSpellOverride(Splinters, -1.f, 1);
	TestEqual(TEXT("One charge"), Rig.Comp->GetMaxCharges(Splinters), 1);
	TestFalse(TEXT("No longer a charged spell"), Rig.Comp->UsesCharges(Splinters));
	TestTrue(TEXT("Fires"), Rig.Comp->TryCast(Splinters, Reason) == ECastAttemptResult::Fired);
	TestTrue(TEXT("Then on its own 5 s cooldown"), Rig.Comp->TryCast(Splinters, Reason) == ECastAttemptResult::Failed);
	TestEqual(TEXT("5 s"), Rig.Comp->GetCooldownRemaining(Splinters), 5.f, KINDA_SMALL_NUMBER);
	Rig.Comp->ClearSpellOverride(Splinters);
	Rig.Comp->ResetCooldowns();
	TestEqual(TEXT("Cleared: two charges again"), Rig.Comp->GetCharges(Splinters), 2);

	USpellDefinition* Power = MakeSpell(0.f, /*bTriggersGCD*/ false, false, false, false, 120.f);
	Rig.Comp->SetSpellOverride(Power, 150.f, 0);
	TestEqual(TEXT("Cooldown 150 s instead of 120 s"), Rig.Comp->GetEffectiveCooldown(Power), 150.f, KINDA_SMALL_NUMBER);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
