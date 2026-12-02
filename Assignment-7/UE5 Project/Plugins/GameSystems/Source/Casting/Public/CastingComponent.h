#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "CastingComponent.generated.h"

class UCastingConfig;
class USpellDefinition;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCastStartedSignature, USpellDefinition*, Spell, float, CastTime);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FCastPushedBackSignature, USpellDefinition*, Spell, float, AmountLost, float, OldElapsed, float, NewElapsed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCastSucceededSignature, USpellDefinition*, Spell);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCastEndedWithReasonSignature, USpellDefinition*, Spell, FGameplayTag, Reason);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FGlobalCooldownStartedSignature, float, Duration);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSpellCooldownStartedSignature, USpellDefinition*, Spell, float, Duration);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FQueuedSpellChangedSignature, USpellDefinition*, QueuedSpell);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSpellChargesChangedSignature, USpellDefinition*, Spell, int32, Charges);

/** What happened to a cast attempt. */
/** A recharge time that replaces a spell's own while a boost is on (e.g. a charged spell recharging faster). */
USTRUCT(BlueprintType)
struct CASTING_API FCastingRechargeOverride
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casting Boost")
	TObjectPtr<USpellDefinition> Spell;

	/** Seconds per charge (or cooldown) while the boost is on. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casting Boost", meta = (ClampMin = "0", Units = "s"))
	float Cooldown = 0.f;
};

/**
 * A temporary change of the casting rules (an offensive cooldown such as a "power" buff). Several boosts can be on at
 * once (each under its own source name): cast-time scales multiply, the shortest GCD cap and recharge win, and a spell
 * is made instant if any boost makes it instant.
 */
USTRUCT(BlueprintType)
struct CASTING_API FCastingBoost
{
	GENERATED_BODY()

	/** Cast times are multiplied by this (0.5 = halved). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casting Boost", meta = (ClampMin = "0"))
	float CastTimeScale = 1.f;

	/** When above 0, a global cooldown is never longer than this (a spell with a shorter one keeps its own). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casting Boost", meta = (ClampMin = "0", Units = "s"))
	float MaxGlobalCooldown = 0.f;

	/** Spells that cost this resource (spenders) become instant, so castable while moving. Empty = none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casting Boost")
	FGameplayTag InstantResourceTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casting Boost")
	TArray<FCastingRechargeOverride> RechargeOverrides;
};

UENUM(BlueprintType)
enum class ECastAttemptResult : uint8
{
	/** A cast-time spell started casting. */
	Started,
	/** An instant spell fired right away. */
	Fired,
	/** The spell was put in the spell queue and will fire as soon as possible. */
	Queued,
	/** The attempt failed; see the reason tag. */
	Failed
};

/**
 * Casts spells for its owner: cast times, global cooldown, own cooldowns, pushback, cancel, interrupt
 * and a WoW-style spell queue. Fully driven by a UCastingConfig and USpellDefinition assets.
 *
 * Rules:
 * - The global cooldown starts at the beginning of the cast; its duration is the spell's own (data) or the config default.
 * - Each hit taken (NotifyHit) pushes the current cast back by PushbackPerHit, no cap; progress stops at 0.
 *   After a pushback, hits within PushbackLockout seconds do not push back again.
 * - Only InterruptCast (e.g. a stun) interrupts; moving or jumping cancels a cast that is not castable while moving.
 * - A spell that is not castable while moving is cast on the ground only: it fails while airborne (jumping, falling).
 * - Instant spells (cast time 0) are always castable while moving; the no-move rule only applies to cast-time spells.
 * - A spell pressed within SpellQueueWindow of the end of the GCD or of the current cast is queued and fires
 *   as soon as it can. Off-GCD spells can be cast during the GCD and, if instant, during another cast.
 * - A spell with MaxCharges > 1 uses a charge per cast; Cooldown is then the recharge time of one charge, and the
 *   charges recharge one at a time. It can be cast while it has at least one charge. AddCharge grants one (procs).
 * - A spell with a ResourceCost needs the owner's ICastCostPayer (the actor or one of its components) to pay:
 *   checked when the cast starts and when it fires; paid when it fires; ResourceGain is given after the effect.
 *
 * Time is advanced by TickComponent (or AdvanceTime in tests), so the component never reads the world clock.
 */
UCLASS(ClassGroup = (GameSystems), meta = (BlueprintSpawnableComponent))
class CASTING_API UCastingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCastingComponent();

	/** Shared casting rules (GCD, pushback, queue window). Required. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casting")
	TObjectPtr<UCastingConfig> Config;

	// --- Events (for UI, feel, audio) ---

	/** A cast-time spell started. CastTime = full cast time in seconds. */
	UPROPERTY(BlueprintAssignable, Category = "Casting|Events")
	FCastStartedSignature OnCastStarted;

	/** The current cast was pushed back by a hit. AmountLost = seconds of progress really lost (after the 0 s floor); OldElapsed/NewElapsed = progress in seconds before/after. */
	UPROPERTY(BlueprintAssignable, Category = "Casting|Events")
	FCastPushedBackSignature OnCastPushedBack;

	/** A spell is about to fire (end of a cast, or an instant spell), just before its effect runs: e.g. turn the caster toward the aim. */
	UPROPERTY(BlueprintAssignable, Category = "Casting|Events")
	FCastSucceededSignature OnSpellFiring;

	/** A spell fired (end of a cast, or an instant spell). */
	UPROPERTY(BlueprintAssignable, Category = "Casting|Events")
	FCastSucceededSignature OnCastSucceeded;

	/** The current cast was cancelled by the caster (movement, jump, manual). Reason = Casting.End.Cancelled.* */
	UPROPERTY(BlueprintAssignable, Category = "Casting|Events")
	FCastEndedWithReasonSignature OnCastCancelled;

	/** The current cast was interrupted from outside (stun). Reason = Casting.End.Interrupted.* */
	UPROPERTY(BlueprintAssignable, Category = "Casting|Events")
	FCastEndedWithReasonSignature OnCastInterrupted;

	/** A cast attempt failed. Reason = Casting.Fail.* */
	UPROPERTY(BlueprintAssignable, Category = "Casting|Events")
	FCastEndedWithReasonSignature OnCastFailed;

	/** The global cooldown started. */
	UPROPERTY(BlueprintAssignable, Category = "Casting|Events")
	FGlobalCooldownStartedSignature OnGCDStarted;

	/** A spell's own cooldown started. */
	UPROPERTY(BlueprintAssignable, Category = "Casting|Events")
	FSpellCooldownStartedSignature OnCooldownStarted;

	/** The queued spell changed. Null = the queue was emptied (fired, cancelled, replaced by nothing). */
	UPROPERTY(BlueprintAssignable, Category = "Casting|Events")
	FQueuedSpellChangedSignature OnQueuedSpellChanged;

	/** A charged spell (MaxCharges > 1) gained or used a charge. Charges = charges held now. */
	UPROPERTY(BlueprintAssignable, Category = "Casting|Events")
	FSpellChargesChangedSignature OnChargesChanged;

	// --- Commands ---

	/** Grants one charge of a charged spell (e.g. a proc), never above MaxCharges. Returns true if a charge was added. */
	UFUNCTION(BlueprintCallable, Category = "Casting")
	bool AddCharge(USpellDefinition* Spell);

	/** Turns a casting boost on (or replaces the one under the same Source). A recharge already running that would
	 *  end later than the boost's recharge for that spell is brought in to it. */
	UFUNCTION(BlueprintCallable, Category = "Casting|Boost")
	void SetBoost(FName Source, const FCastingBoost& Boost);

	/** Turns the boost under Source off. */
	UFUNCTION(BlueprintCallable, Category = "Casting|Boost")
	void ClearBoost(FName Source);

	UFUNCTION(BlueprintPure, Category = "Casting|Boost")
	bool HasBoost(FName Source) const { return Boosts.Contains(Source); }

	/** The spell's cast time with the boosts on (0 = instant). */
	UFUNCTION(BlueprintPure, Category = "Casting|Boost")
	float GetEffectiveCastTime(const USpellDefinition* Spell) const;

	UFUNCTION(BlueprintPure, Category = "Casting|Boost")
	bool IsInstantNow(const USpellDefinition* Spell) const { return GetEffectiveCastTime(Spell) <= 0.f; }

	/** Instant now, or castable while moving by its data. */
	bool CanCastWhileMovingNow(const USpellDefinition* Spell) const;

	/** The spell's cooldown (per charge for a charged spell) with the boosts on. */
	UFUNCTION(BlueprintPure, Category = "Casting|Boost")
	float GetEffectiveCooldown(const USpellDefinition* Spell) const;

	/** The global cooldown the spell starts, with the boosts on. */
	UFUNCTION(BlueprintPure, Category = "Casting|Boost")
	float GetEffectiveGlobalCooldown(const USpellDefinition* Spell) const;

	/** Changes one spell's rules for good (e.g. a spell variant): its cooldown (per charge) and its charges.
	 *  Cooldown below 0 keeps the spell's own; MaxCharges 0 keeps the spell's own. A boost can still shorten it. */
	UFUNCTION(BlueprintCallable, Category = "Casting")
	void SetSpellOverride(USpellDefinition* Spell, float Cooldown, int32 MaxCharges);

	UFUNCTION(BlueprintCallable, Category = "Casting")
	void ClearSpellOverride(USpellDefinition* Spell);

	/** The spell's charges (its own, or its override). */
	UFUNCTION(BlueprintPure, Category = "Casting")
	int32 GetMaxCharges(const USpellDefinition* Spell) const;

	/** True when the spell has more than one charge (its own, or its override). */
	UFUNCTION(BlueprintPure, Category = "Casting")
	bool UsesCharges(const USpellDefinition* Spell) const { return GetMaxCharges(Spell) > 1; }

	/** Every spell off cooldown and charged spells full, global cooldown over (debug, tests). The cast in progress goes on. */
	UFUNCTION(BlueprintCallable, Category = "Casting")
	void ResetCooldowns();

	/** Tries to cast a spell. Returns what happened; OutFailReason is set when the result is Failed. */
	UFUNCTION(BlueprintCallable, Category = "Casting")
	ECastAttemptResult TryCast(USpellDefinition* Spell, FGameplayTag& OutFailReason);

	/** Call on each hit taken: pushes the current cast back. Never interrupts. */
	UFUNCTION(BlueprintCallable, Category = "Casting")
	void NotifyHit();

	/** Tell the component whether the owner currently has movement input. Movement cancels non-mobile casts. */
	UFUNCTION(BlueprintCallable, Category = "Casting")
	void SetMovementInputActive(bool bActive);

	/** Call when the owner jumps: cancels a non-mobile cast. */
	UFUNCTION(BlueprintCallable, Category = "Casting")
	void NotifyJumped();

	/** Tell the component whether the owner is off the ground (jumping, falling). A spell that is not castable while moving
	 *  can only be cast on the ground: it fails while airborne, and leaving the ground cancels it. */
	UFUNCTION(BlueprintCallable, Category = "Casting")
	void SetAirborne(bool bInAir);

	/** Cancels the current cast (no penalty). Reason should be a Casting.End.Cancelled.* tag. */
	UFUNCTION(BlueprintCallable, Category = "Casting")
	void CancelCast(FGameplayTag Reason);

	/** Interrupts the current cast from outside (e.g. stun). Reason should be a Casting.End.Interrupted.* tag. */
	UFUNCTION(BlueprintCallable, Category = "Casting")
	void InterruptCast(FGameplayTag Reason);

	/** Blocks or unblocks casting (stunned, dead). Blocking also empties the queue. */
	UFUNCTION(BlueprintCallable, Category = "Casting")
	void SetCastingBlocked(bool bBlocked);

	/** Empties the spell queue. */
	UFUNCTION(BlueprintCallable, Category = "Casting")
	void ClearQueuedSpell();

	/** Advances the casting clock. Called by TickComponent; tests call it directly. */
	void AdvanceTime(float DeltaSeconds);

	// --- Queries (for UI) ---

	UFUNCTION(BlueprintPure, Category = "Casting")
	bool IsCasting() const { return CurrentSpell != nullptr; }

	UFUNCTION(BlueprintPure, Category = "Casting")
	USpellDefinition* GetCurrentSpell() const { return CurrentSpell; }

	/** 0..1 progress of the current cast. 0 when not casting. */
	UFUNCTION(BlueprintPure, Category = "Casting")
	float GetCastProgress() const;

	/** Seconds already cast (after pushbacks). */
	UFUNCTION(BlueprintPure, Category = "Casting")
	float GetCastElapsed() const { return IsCasting() ? CastElapsed : 0.f; }

	/** Seconds left before the current cast fires. 0 when not casting. */
	UFUNCTION(BlueprintPure, Category = "Casting")
	float GetCastRemaining() const;

	/** Full cast time of the current cast. 0 when not casting. */
	UFUNCTION(BlueprintPure, Category = "Casting")
	float GetCastDuration() const { return IsCasting() ? CastDuration : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Casting")
	float GetGCDRemaining() const;

	/** Duration of the last global cooldown started. */
	UFUNCTION(BlueprintPure, Category = "Casting")
	float GetGCDDuration() const { return LastGCDDuration; }

	/** Seconds before the spell can be cast again. For a charged spell: 0 while it has a charge, else the time to the next one. */
	UFUNCTION(BlueprintPure, Category = "Casting")
	float GetCooldownRemaining(const USpellDefinition* Spell) const;

	/** Charges held now. A spell without charges (MaxCharges 1) reports 1 when off cooldown, else 0. */
	UFUNCTION(BlueprintPure, Category = "Casting")
	int32 GetCharges(const USpellDefinition* Spell) const;

	/** Seconds before the next charge of a charged spell comes back. 0 when all charges are full. */
	UFUNCTION(BlueprintPure, Category = "Casting")
	float GetChargeRechargeRemaining(const USpellDefinition* Spell) const;

	/** Can the owner pay this spell's resource cost now? True when it costs nothing. */
	UFUNCTION(BlueprintPure, Category = "Casting")
	bool CanPayCost(const USpellDefinition* Spell) const;

	UFUNCTION(BlueprintPure, Category = "Casting")
	USpellDefinition* GetQueuedSpell() const { return QueuedSpell; }

	UFUNCTION(BlueprintPure, Category = "Casting")
	bool IsCastingBlocked() const { return bCastingBlocked; }

	UFUNCTION(BlueprintPure, Category = "Casting")
	bool IsMovementInputActive() const { return bMovementInputActive; }

	UFUNCTION(BlueprintPure, Category = "Casting")
	bool IsAirborne() const { return bAirborne; }

	/** How the last cast ended (Casting.End.*), and which spell it was. For tests and debug. */
	UFUNCTION(BlueprintPure, Category = "Casting")
	FGameplayTag GetLastCastEndReason() const { return LastCastEndReason; }

	UFUNCTION(BlueprintPure, Category = "Casting")
	USpellDefinition* GetLastCastEndSpell() const { return LastCastEndSpell; }

	/** Number of spells that fired since BeginPlay. For tests and debug. */
	UFUNCTION(BlueprintPure, Category = "Casting")
	int32 GetFiredSpellCount() const { return FiredSpellCount; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	ECastAttemptResult TryCastInternal(USpellDefinition* Spell, FGameplayTag& OutFailReason, bool bFromQueue);
	void StartGlobalCooldown(const USpellDefinition* Spell);
	void FireSpell(USpellDefinition* Spell);
	void EndCurrentCast(FGameplayTag Reason);
	void SetQueuedSpell(USpellDefinition* Spell);
	void TryFireQueuedSpell();
	float GetQueueWindow() const;

	/** Charged spells: charges held and when the next one comes back (0 = not recharging). */
	struct FChargeState
	{
		int32 Charges = 0;
		double NextChargeTime = 0.0;
	};

	/** The owner's cost payer: the actor itself or its first component implementing ICastCostPayer. Null if none. */
	class ICastCostPayer* FindCostPayer() const;
	/** Charges are tracked from a spell's first use; before that a charged spell is full. */
	FChargeState& FindOrAddChargeState(USpellDefinition* Spell);
	void TickCharges();

	UPROPERTY(Transient)
	TObjectPtr<USpellDefinition> CurrentSpell;

	/** Keys are spell assets (kept alive by their package). */
	TMap<TObjectPtr<USpellDefinition>, FChargeState> ChargeStates;

	/** Casting boosts on, by source. */
	UPROPERTY(Transient)
	TMap<FName, FCastingBoost> Boosts;

	UPROPERTY(Transient)
	TObjectPtr<USpellDefinition> QueuedSpell;

	UPROPERTY(Transient)
	TObjectPtr<USpellDefinition> LastCastEndSpell;

	/** Spell -> (cooldown, charges) set by SetSpellOverride; -1 / 0 = the spell's own. */
	TMap<TWeakObjectPtr<const USpellDefinition>, TPair<float, int32>> SpellOverrides;

	/** Spell -> time on the casting clock when its own cooldown ends. */
	UPROPERTY(Transient)
	TMap<TObjectPtr<USpellDefinition>, double> CooldownEndTimes;

	FGameplayTag LastCastEndReason;
	double Now = 0.0;
	double GCDEndTime = 0.0;
	float LastGCDDuration = 0.f;
	float CastElapsed = 0.f;
	float CastDuration = 0.f;
	/** Time on the casting clock until which the current cast cannot be pushed back again. */
	double PushbackLockoutEndTime = 0.0;
	int32 FiredSpellCount = 0;
	bool bMovementInputActive = false;
	bool bAirborne = false;
	bool bCastingBlocked = false;
};
