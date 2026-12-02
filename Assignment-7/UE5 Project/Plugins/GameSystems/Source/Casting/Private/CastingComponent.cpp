#include "CastingComponent.h"
#include "CastingConfig.h"
#include "CastingTags.h"
#include "SpellDefinition.h"
#include "SpellEffect.h"
#include "CastCostPayer.h"
#include "GameFramework/Actor.h"

DEFINE_LOG_CATEGORY_STATIC(LogCasting, Log, All);

UCastingComponent::UCastingComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UCastingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	AdvanceTime(DeltaTime);
}

void UCastingComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CurrentSpell = nullptr;
	QueuedSpell = nullptr;
	Super::EndPlay(EndPlayReason);
}

ECastAttemptResult UCastingComponent::TryCast(USpellDefinition* Spell, FGameplayTag& OutFailReason)
{
	const ECastAttemptResult Result = TryCastInternal(Spell, OutFailReason, /*bFromQueue*/ false);
	if (Result == ECastAttemptResult::Failed)
	{
		OnCastFailed.Broadcast(Spell, OutFailReason);
	}
	return Result;
}

ECastAttemptResult UCastingComponent::TryCastInternal(USpellDefinition* Spell, FGameplayTag& OutFailReason, bool bFromQueue)
{
	OutFailReason = FGameplayTag();

	if (!Spell || !Config)
	{
		if (!Config)
		{
			UE_LOG(LogCasting, Warning, TEXT("%s: CastingComponent has no Config asset, cannot cast."), *GetNameSafe(GetOwner()));
		}
		OutFailReason = CastingTags::Fail_Invalid;
		return ECastAttemptResult::Failed;
	}

	if (bCastingBlocked)
	{
		OutFailReason = CastingTags::Fail_Blocked;
		return ECastAttemptResult::Failed;
	}

	if (GetCooldownRemaining(Spell) > 0.f)
	{
		OutFailReason = CastingTags::Fail_Cooldown;
		return ECastAttemptResult::Failed;
	}

	// Not enough resource: fails right away, never queued (the resource may never come).
	if (!CanPayCost(Spell))
	{
		OutFailReason = CastingTags::Fail_Cost;
		return ECastAttemptResult::Failed;
	}

	// Another cast is running: only instant spells flagged "castable during another cast" go through now;
	// anything else is queued if the cast is about to end.
	if (IsCasting())
	{
		const bool bCanWeave = Spell->bCastableDuringOtherCast && IsInstantNow(Spell);
		if (!bCanWeave)
		{
			if (!bFromQueue && GetQueueWindow() > 0.f && GetCastRemaining() <= GetQueueWindow())
			{
				SetQueuedSpell(Spell);
				return ECastAttemptResult::Queued;
			}
			OutFailReason = CastingTags::Fail_AlreadyCasting;
			return ECastAttemptResult::Failed;
		}
	}

	const float GCDRemaining = GetGCDRemaining();
	if (GCDRemaining > 0.f && !Spell->bCastableDuringGlobalCooldown)
	{
		if (!bFromQueue && GetQueueWindow() > 0.f && GCDRemaining <= GetQueueWindow())
		{
			SetQueuedSpell(Spell);
			return ECastAttemptResult::Queued;
		}
		OutFailReason = CastingTags::Fail_GlobalCooldown;
		return ECastAttemptResult::Failed;
	}

	if (bMovementInputActive && !CanCastWhileMovingNow(Spell))
	{
		OutFailReason = CastingTags::Fail_Moving;
		return ECastAttemptResult::Failed;
	}

	if (bAirborne && !CanCastWhileMovingNow(Spell))
	{
		OutFailReason = CastingTags::Fail_Airborne;
		return ECastAttemptResult::Failed;
	}

	// The spell goes now. A spell pressed directly replaces nothing in the queue unless it is the queued one.
	if (QueuedSpell == Spell)
	{
		SetQueuedSpell(nullptr);
	}

	// Rule: the global cooldown starts at the beginning of the cast.
	StartGlobalCooldown(Spell);

	if (IsInstantNow(Spell))
	{
		FireSpell(Spell);
		return ECastAttemptResult::Fired;
	}

	CurrentSpell = Spell;
	CastElapsed = 0.f;
	CastDuration = GetEffectiveCastTime(Spell);
	PushbackLockoutEndTime = 0.0; // A new cast starts unlocked.
	OnCastStarted.Broadcast(Spell, CastDuration);
	return ECastAttemptResult::Started;
}

void UCastingComponent::StartGlobalCooldown(const USpellDefinition* Spell)
{
	if (!Spell || !Config)
	{
		return;
	}
	// Rule: a spell starts a GCD of its own duration (data); the caster's default (1 s) unless the spell overrides it.
	const float Duration = GetEffectiveGlobalCooldown(Spell);
	if (Duration <= 0.f)
	{
		return;
	}
	LastGCDDuration = Duration;
	GCDEndTime = Now + Duration;
	OnGCDStarted.Broadcast(LastGCDDuration);
}

void UCastingComponent::FireSpell(USpellDefinition* Spell)
{
	if (!Spell)
	{
		return;
	}

	// The resource may have changed during the cast: a spell that cannot be paid any more fizzles.
	ICastCostPayer* Payer = FindCostPayer();
	if (Spell->HasCost() && !CanPayCost(Spell))
	{
		LastCastEndSpell = Spell;
		LastCastEndReason = CastingTags::Fail_Cost;
		if (!IsInstantNow(Spell))
		{
			// A finished cast that fizzles ends like a cancelled one, so listeners stop its animation and sound.
			OnCastCancelled.Broadcast(Spell, CastingTags::Fail_Cost);
		}
		OnCastFailed.Broadcast(Spell, CastingTags::Fail_Cost);
		return;
	}

	++FiredSpellCount;
	LastCastEndSpell = Spell;
	LastCastEndReason = CastingTags::End_Succeeded;

	if (UsesCharges(Spell))
	{
		// Rule: each cast uses a charge; the recharge (Cooldown per charge) starts if it was not running.
		FChargeState& State = FindOrAddChargeState(Spell);
		State.Charges = FMath::Max(0, State.Charges - 1);
		if (State.NextChargeTime <= 0.0 && GetEffectiveCooldown(Spell) > 0.f)
		{
			State.NextChargeTime = Now + GetEffectiveCooldown(Spell);
		}
		else if (GetEffectiveCooldown(Spell) <= 0.f)
		{
			State.Charges = GetMaxCharges(Spell);
		}
		OnChargesChanged.Broadcast(Spell, State.Charges);
		if (State.Charges == 0)
		{
			OnCooldownStarted.Broadcast(Spell, GetCooldownRemaining(Spell));
		}
	}
	else if (GetEffectiveCooldown(Spell) > 0.f)
	{
		CooldownEndTimes.Add(Spell, Now + GetEffectiveCooldown(Spell));
		OnCooldownStarted.Broadcast(Spell, GetEffectiveCooldown(Spell));
	}

	OnSpellFiring.Broadcast(Spell);

	if (Payer && Spell->HasCost())
	{
		Payer->PayCastCost(Spell);
	}

	if (Spell->Effect && GetOwner())
	{
		FSpellExecutionContext Context;
		Context.Caster = GetOwner();
		Context.Spell = Spell;
		Spell->Effect->Execute(Context);
	}

	if (Payer && Spell->ResourceGain > 0)
	{
		Payer->GainCastResource(Spell);
	}

	OnCastSucceeded.Broadcast(Spell);
}

void UCastingComponent::AdvanceTime(float DeltaSeconds)
{
	if (DeltaSeconds <= 0.f)
	{
		return;
	}
	Now += DeltaSeconds;
	TickCharges();

	if (CurrentSpell)
	{
		CastElapsed += DeltaSeconds;
		if (CastElapsed >= CastDuration)
		{
			USpellDefinition* Finished = CurrentSpell;
			CurrentSpell = nullptr;
			CastElapsed = 0.f;
			CastDuration = 0.f;
			FireSpell(Finished);
		}
	}

	TryFireQueuedSpell();
}

void UCastingComponent::TryFireQueuedSpell()
{
	if (!QueuedSpell || IsCasting())
	{
		return;
	}
	if (GetGCDRemaining() > 0.f && !QueuedSpell->bCastableDuringGlobalCooldown)
	{
		return; // Still waiting for the GCD; the spell stays queued.
	}

	USpellDefinition* Spell = QueuedSpell;
	SetQueuedSpell(nullptr);

	FGameplayTag FailReason;
	if (TryCastInternal(Spell, FailReason, /*bFromQueue*/ true) == ECastAttemptResult::Failed)
	{
		OnCastFailed.Broadcast(Spell, FailReason);
	}
}

void UCastingComponent::NotifyHit()
{
	if (!IsCasting() || !Config)
	{
		return;
	}
	// Rule: after a pushback the cast is locked for PushbackLockout seconds: hits meanwhile cost nothing.
	if (Now < PushbackLockoutEndTime)
	{
		return;
	}
	PushbackLockoutEndTime = Now + Config->PushbackLockout;
	// Rule: each hit pushes the cast back by PushbackPerHit, no cap; progress never goes below 0.
	const float OldElapsed = CastElapsed;
	const float Lost = FMath::Min(CastElapsed, Config->PushbackPerHit);
	CastElapsed -= Lost;
	OnCastPushedBack.Broadcast(CurrentSpell, Lost, OldElapsed, CastElapsed);
}

void UCastingComponent::SetMovementInputActive(bool bActive)
{
	bMovementInputActive = bActive;
	if (bActive && CurrentSpell && !CanCastWhileMovingNow(CurrentSpell))
	{
		CancelCast(CastingTags::End_Cancelled_Movement);
	}
}

void UCastingComponent::NotifyJumped()
{
	if (CurrentSpell && !CanCastWhileMovingNow(CurrentSpell))
	{
		CancelCast(CastingTags::End_Cancelled_Jump);
	}
}

void UCastingComponent::SetAirborne(bool bInAir)
{
	bAirborne = bInAir;
	if (bInAir && CurrentSpell && !CanCastWhileMovingNow(CurrentSpell))
	{
		CancelCast(CastingTags::End_Cancelled_Movement);
	}
}

void UCastingComponent::EndCurrentCast(FGameplayTag Reason)
{
	LastCastEndSpell = CurrentSpell;
	LastCastEndReason = Reason;
	CurrentSpell = nullptr;
	CastElapsed = 0.f;
	CastDuration = 0.f;
}

void UCastingComponent::CancelCast(FGameplayTag Reason)
{
	// Canon is silent on the queue when a cast is cancelled; the validated UI mockup assumes the queue empties.
	ClearQueuedSpell();
	if (!IsCasting())
	{
		return;
	}
	USpellDefinition* Spell = CurrentSpell;
	EndCurrentCast(Reason.IsValid() ? Reason : CastingTags::End_Cancelled_Manual);
	OnCastCancelled.Broadcast(Spell, LastCastEndReason);
}

void UCastingComponent::InterruptCast(FGameplayTag Reason)
{
	ClearQueuedSpell();
	if (!IsCasting())
	{
		return;
	}
	USpellDefinition* Spell = CurrentSpell;
	EndCurrentCast(Reason.IsValid() ? Reason : CastingTags::End_Interrupted);
	OnCastInterrupted.Broadcast(Spell, LastCastEndReason);
}

void UCastingComponent::SetCastingBlocked(bool bBlocked)
{
	bCastingBlocked = bBlocked;
	if (bBlocked)
	{
		ClearQueuedSpell();
	}
}

void UCastingComponent::ClearQueuedSpell()
{
	SetQueuedSpell(nullptr);
}

void UCastingComponent::SetQueuedSpell(USpellDefinition* Spell)
{
	if (QueuedSpell == Spell)
	{
		return;
	}
	QueuedSpell = Spell;
	OnQueuedSpellChanged.Broadcast(QueuedSpell);
}

float UCastingComponent::GetQueueWindow() const
{
	return Config ? Config->SpellQueueWindow : 0.f;
}

float UCastingComponent::GetCastProgress() const
{
	if (!IsCasting() || CastDuration <= 0.f)
	{
		return 0.f;
	}
	return FMath::Clamp(CastElapsed / CastDuration, 0.f, 1.f);
}

float UCastingComponent::GetCastRemaining() const
{
	return IsCasting() ? FMath::Max(0.f, CastDuration - CastElapsed) : 0.f;
}

float UCastingComponent::GetGCDRemaining() const
{
	return static_cast<float>(FMath::Max(0.0, GCDEndTime - Now));
}

void UCastingComponent::TickCharges()
{
	for (TPair<TObjectPtr<USpellDefinition>, FChargeState>& Pair : ChargeStates)
	{
		USpellDefinition* Spell = Pair.Key;
		FChargeState& State = Pair.Value;
		if (!Spell || State.NextChargeTime <= 0.0)
		{
			continue;
		}
		bool bChanged = false;
		// Rule: charges come back one at a time, one per Cooldown.
		while (State.NextChargeTime > 0.0 && Now >= State.NextChargeTime)
		{
			State.Charges = FMath::Min(GetMaxCharges(Spell), State.Charges + 1);
			State.NextChargeTime = (State.Charges < GetMaxCharges(Spell) && GetEffectiveCooldown(Spell) > 0.f) ? State.NextChargeTime + GetEffectiveCooldown(Spell) : 0.0;
			bChanged = true;
		}
		if (bChanged)
		{
			OnChargesChanged.Broadcast(Spell, State.Charges);
		}
	}
}

UCastingComponent::FChargeState& UCastingComponent::FindOrAddChargeState(USpellDefinition* Spell)
{
	if (FChargeState* Existing = ChargeStates.Find(Spell))
	{
		return *Existing;
	}
	FChargeState Full;
	Full.Charges = Spell ? GetMaxCharges(Spell) : 0;
	return ChargeStates.Add(Spell, Full);
}

void UCastingComponent::ResetCooldowns()
{
	CooldownEndTimes.Reset();
	GCDEndTime = FMath::Min(GCDEndTime, Now);
	// Charged spells are full again: before its next use a spell with no state counts as full.
	TArray<TPair<USpellDefinition*, int32>> Refilled;
	for (const TPair<TObjectPtr<USpellDefinition>, FChargeState>& Pair : ChargeStates)
	{
		if (Pair.Key && Pair.Value.Charges < GetMaxCharges(Pair.Key))
		{
			Refilled.Emplace(Pair.Key, GetMaxCharges(Pair.Key));
		}
	}
	ChargeStates.Reset();
	for (const TPair<USpellDefinition*, int32>& Spell : Refilled)
	{
		OnChargesChanged.Broadcast(Spell.Key, Spell.Value);
	}
}

bool UCastingComponent::AddCharge(USpellDefinition* Spell)
{
	if (!Spell || !UsesCharges(Spell))
	{
		return false;
	}
	FChargeState& State = FindOrAddChargeState(Spell);
	if (State.Charges >= GetMaxCharges(Spell))
	{
		return false;
	}
	++State.Charges;
	if (State.Charges >= GetMaxCharges(Spell))
	{
		State.NextChargeTime = 0.0; // Full: the recharge stops.
	}
	OnChargesChanged.Broadcast(Spell, State.Charges);
	return true;
}

int32 UCastingComponent::GetCharges(const USpellDefinition* Spell) const
{
	if (!Spell)
	{
		return 0;
	}
	if (!UsesCharges(Spell))
	{
		return GetCooldownRemaining(Spell) > 0.f ? 0 : 1;
	}
	const FChargeState* State = ChargeStates.Find(const_cast<USpellDefinition*>(Spell));
	return State ? State->Charges : GetMaxCharges(Spell);
}

float UCastingComponent::GetChargeRechargeRemaining(const USpellDefinition* Spell) const
{
	const FChargeState* State = Spell ? ChargeStates.Find(const_cast<USpellDefinition*>(Spell)) : nullptr;
	if (!State || State->NextChargeTime <= 0.0)
	{
		return 0.f;
	}
	return static_cast<float>(FMath::Max(0.0, State->NextChargeTime - Now));
}

ICastCostPayer* UCastingComponent::FindCostPayer() const
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return nullptr;
	}
	if (ICastCostPayer* ActorPayer = Cast<ICastCostPayer>(Owner))
	{
		return ActorPayer;
	}
	for (UActorComponent* Component : Owner->GetComponents())
	{
		if (ICastCostPayer* ComponentPayer = Cast<ICastCostPayer>(Component))
		{
			return ComponentPayer;
		}
	}
	return nullptr;
}

bool UCastingComponent::CanPayCost(const USpellDefinition* Spell) const
{
	if (!Spell || !Spell->HasCost())
	{
		return true;
	}
	const ICastCostPayer* Payer = FindCostPayer();
	if (!Payer)
	{
		UE_LOG(LogCasting, Warning, TEXT("%s: spell %s costs %d but the owner has no ICastCostPayer, it cannot be paid."), *GetNameSafe(GetOwner()), *GetNameSafe(Spell), Spell->ResourceCost);
		return false;
	}
	return Payer->CanPayCastCost(Spell);
}

float UCastingComponent::GetCooldownRemaining(const USpellDefinition* Spell) const
{
	if (!Spell)
	{
		return 0.f;
	}
	if (UsesCharges(Spell))
	{
		return GetCharges(Spell) > 0 ? 0.f : GetChargeRechargeRemaining(Spell);
	}
	const double* EndTime = CooldownEndTimes.Find(const_cast<USpellDefinition*>(Spell));
	return EndTime ? static_cast<float>(FMath::Max(0.0, *EndTime - Now)) : 0.f;
}

// ---------------------------------------------------------------------------------------------------------------
// Casting boosts
// ---------------------------------------------------------------------------------------------------------------

void UCastingComponent::SetBoost(FName Source, const FCastingBoost& Boost)
{
	Boosts.Add(Source, Boost);
	// A recharge already running that would end later than the boosted recharge is brought in to it.
	for (TPair<TObjectPtr<USpellDefinition>, FChargeState>& Pair : ChargeStates)
	{
		USpellDefinition* Spell = Pair.Key;
		FChargeState& State = Pair.Value;
		const float Recharge = GetEffectiveCooldown(Spell);
		if (Spell && State.NextChargeTime > 0.0 && Recharge > 0.f && State.NextChargeTime > Now + Recharge)
		{
			State.NextChargeTime = Now + Recharge;
		}
	}
	for (TPair<TObjectPtr<USpellDefinition>, double>& Pair : CooldownEndTimes)
	{
		const float Cooldown = GetEffectiveCooldown(Pair.Key);
		if (Pair.Key && Cooldown > 0.f && Pair.Value > Now + Cooldown)
		{
			Pair.Value = Now + Cooldown;
		}
	}
}

void UCastingComponent::ClearBoost(FName Source)
{
	Boosts.Remove(Source);
}

float UCastingComponent::GetEffectiveCastTime(const USpellDefinition* Spell) const
{
	if (!Spell)
	{
		return 0.f;
	}
	float CastTime = Spell->CastTime;
	for (const TPair<FName, FCastingBoost>& Pair : Boosts)
	{
		const FCastingBoost& Boost = Pair.Value;
		// Rule: a spender (a spell that costs the boost's resource) becomes instant.
		if (Boost.InstantResourceTag.IsValid() && Spell->ResourceCost > 0 && Spell->ResourceTag.MatchesTagExact(Boost.InstantResourceTag))
		{
			return 0.f;
		}
		CastTime *= FMath::Max(0.f, Boost.CastTimeScale);
	}
	return CastTime;
}

bool UCastingComponent::CanCastWhileMovingNow(const USpellDefinition* Spell) const
{
	return Spell && (IsInstantNow(Spell) || Spell->bCastableWhileMoving);
}

float UCastingComponent::GetEffectiveCooldown(const USpellDefinition* Spell) const
{
	if (!Spell)
	{
		return 0.f;
	}
	float Cooldown = Spell->Cooldown;
	if (const TPair<float, int32>* Override = SpellOverrides.Find(Spell))
	{
		Cooldown = Override->Key >= 0.f ? Override->Key : Cooldown;
	}
	for (const TPair<FName, FCastingBoost>& Pair : Boosts)
	{
		for (const FCastingRechargeOverride& Override : Pair.Value.RechargeOverrides)
		{
			if (Override.Spell == Spell)
			{
				Cooldown = FMath::Min(Cooldown, FMath::Max(0.f, Override.Cooldown));
			}
		}
	}
	return Cooldown;
}

float UCastingComponent::GetEffectiveGlobalCooldown(const USpellDefinition* Spell) const
{
	if (!Spell || !Config)
	{
		return 0.f;
	}
	float Duration = Spell->GetGlobalCooldownDuration(Config->GlobalCooldown);
	for (const TPair<FName, FCastingBoost>& Pair : Boosts)
	{
		// Rule: a boost caps the GCD; a spell with a shorter one keeps its own.
		if (Duration > 0.f && Pair.Value.MaxGlobalCooldown > 0.f)
		{
			Duration = FMath::Min(Duration, Pair.Value.MaxGlobalCooldown);
		}
	}
	return Duration;
}

void UCastingComponent::SetSpellOverride(USpellDefinition* Spell, float Cooldown, int32 MaxCharges)
{
	if (!Spell)
	{
		return;
	}
	SpellOverrides.Add(Spell, TPair<float, int32>(Cooldown, FMath::Max(0, MaxCharges)));
	// The charges held start again from the new maximum (a variant is set before a run).
	ChargeStates.Remove(Spell);
	OnChargesChanged.Broadcast(Spell, GetCharges(Spell));
}

void UCastingComponent::ClearSpellOverride(USpellDefinition* Spell)
{
	if (Spell && SpellOverrides.Remove(Spell) > 0)
	{
		ChargeStates.Remove(Spell);
		OnChargesChanged.Broadcast(Spell, GetCharges(Spell));
	}
}

int32 UCastingComponent::GetMaxCharges(const USpellDefinition* Spell) const
{
	if (!Spell)
	{
		return 0;
	}
	const TPair<float, int32>* Override = SpellOverrides.Find(Spell);
	return Override && Override->Value > 0 ? Override->Value : Spell->MaxCharges;
}
