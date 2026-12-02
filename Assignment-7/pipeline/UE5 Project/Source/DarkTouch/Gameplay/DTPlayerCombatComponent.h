#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CastCostPayer.h"
#include "DTPlayerCombatComponent.generated.h"

class UDTCombatConfig;
class UResourcePoolComponent;
class UCastingComponent;
class USpellDefinition;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDTSplintersProcSignature, int32, EmpoweredCharges);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDTFreeSpenderChangedSignature, bool, bHasFreeSpender);

/**
 * The player's combat rules: pays spells in Souls or Spirit and runs the Splinters procs (canon).
 * - Spirit spells (Raise) cost what their effect prices them (Raise: the corpse's rank) and give their ResourceGain
 *   when they fire (Reap left click: +5); Spirit never goes above its cap (100 + 20 per level above 1).
 * - Spells cost Souls when they fire and give them only when they hit a target, once per cast
 *   (USpellDefinition ResourceCost / ResourceGain, Resource.Souls), never above the cap.
 * - Any player spell hit other than Splinters has SplintersProcChance to grant a Splinters charge and empower one
 *   (double damage, +1 Soul). At most MaxHeldSplintersProcs are held; a proc beyond is lost.
 * - Each enemy hit by Splinters has FreeSpenderChancePerTarget to make the next spender free. Only one is stored.
 * Every number lives in UDTCombatConfig.
 */
UCLASS(ClassGroup = (DarkTouch), meta = (BlueprintSpawnableComponent))
class DARKTOUCH_API UDTPlayerCombatComponent : public UActorComponent, public ICastCostPayer
{
	GENERATED_BODY()

public:
	UDTPlayerCombatComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	TObjectPtr<UDTCombatConfig> Config;

	/** A Splinters proc landed. EmpoweredCharges = empowered charges held now. */
	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FDTSplintersProcSignature OnSplintersProc;

	/** The empowered charge count changed (proc or use). */
	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FDTSplintersProcSignature OnEmpoweredChargesChanged;

	/** A free spender was stored or used. */
	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FDTFreeSpenderChangedSignature OnFreeSpenderChanged;

	/** Uses the given pools and casting component (the player passes its own; tests pass theirs). */
	void Setup(UResourcePoolComponent* InSouls, UCastingComponent* InCasting, UResourcePoolComponent* InSpirit = nullptr);

	/** The corpse a corpse spell (Raise, Reap) was cast on: locked when the spell is cast, read when it fires. */
	void SetSpellTarget(class ADTEnemyCharacter* Corpse);
	class ADTEnemyCharacter* GetSpellTarget() const;

	UResourcePoolComponent* GetSpiritPool() const { return Spirit; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	int32 GetSpirit() const;

	/** What a spell costs now in its own resource (the effect may price it, e.g. Raise by the corpse's rank). */
	int32 GetCastCost(const USpellDefinition* Spell) const;

	/** One of the player's spells hit Target (called once per target hit). Rolls the procs. bLaterTick: a damage over
	 *  time ticking after its first hit, which rolls LaterTickProcChance instead (canon: Rot's later ticks 1%). */
	void NotifySpellHit(const USpellDefinition* Spell, AActor* Target, bool bLaterTick = false);

	/** A cast of this spell hit at least one target: gives its Souls. Call once per cast, however many targets it hit. */
	void GainSoulsOnHit(const USpellDefinition* Spell);

	/** Gives Souls back (a variant's refund), never above the cap. */
	void GainSouls(int32 Amount);

	/** A stacking bonus (Building Lance): returns the stacks held now (each added within Window seconds of the last),
	 *  then adds one and restarts the window. */
	int32 TakeStacksAndAddOne(FName Source, float Window);

	/** Splinters fires: uses one empowered charge if there is one. Returns the damage multiplier (1 or empowered). */
	float ConsumeSplintersEmpower();

	/** Back to the start of a fight: Souls at start, Spirit at the section entry gain, no proc, no free spender. */
	void ResetCombat();

	/** Debug: a Splinters proc as if a spell had procced. */
	void DebugForceSplintersProc() { GrantSplintersProc(); }

	/** Same random rolls every time (tests). */
	void SetRandomSeed(int32 Seed) { Random.Initialize(Seed); }

	UFUNCTION(BlueprintPure, Category = "Combat")
	int32 GetSouls() const;

	UFUNCTION(BlueprintPure, Category = "Combat")
	int32 GetEmpoweredSplinters() const { return EmpoweredSplinters; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool HasFreeSpender() const { return bFreeSpender; }

	UResourcePoolComponent* GetSoulsPool() const { return Souls; }
	const USpellDefinition* GetSplintersSpell() const;

	// ICastCostPayer
	virtual bool CanPayCastCost(const USpellDefinition* Spell) const override;
	virtual void PayCastCost(const USpellDefinition* Spell) override;
	virtual void GainCastResource(const USpellDefinition* Spell) override;

protected:
	virtual void BeginPlay() override;

private:
	void GrantSplintersProc();
	void SetFreeSpender(bool bValue);
	bool IsSplinters(const USpellDefinition* Spell) const;
	void PlayRandomSound(const TArray<TObjectPtr<class USoundBase>>& Sounds) const;

	UPROPERTY(Transient)
	TObjectPtr<UResourcePoolComponent> Souls;

	UPROPERTY(Transient)
	TObjectPtr<UCastingComponent> Casting;

	/** Spirit (Resource.Spirit), capped by the combat config and the player level. */
	UPROPERTY(Transient)
	TObjectPtr<UResourcePoolComponent> Spirit;

	TWeakObjectPtr<class ADTEnemyCharacter> SpellTarget;

	FRandomStream Random;
	/** Source -> (stacks, world time of the last one). */
	TMap<FName, TPair<int32, double>> Stacks;

	int32 EmpoweredSplinters = 0;
	bool bFreeSpender = false;
	/** The Splinters that just fired was empowered (read by GainSoulsOnHit if it hit something). */
	bool bLastSplintersEmpowered = false;
};
