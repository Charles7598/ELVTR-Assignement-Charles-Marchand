#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GenericTeamAgentInterface.h"
#include "AimTargetable.h"
#include "DTVisualMesh.h"
#include "DTRankStyle.h"
#include "DTCorpseInfoWidget.h"
#include "DTEnemyCharacter.generated.h"

class UStatGradesComponent;
class UWidgetComponent;

class UAnimSequenceBase;
class UStaticMeshComponent;

/** One melee swing clip and the moment its blade hits. */
USTRUCT(BlueprintType)
struct DARKTOUCH_API FDTEnemyAttackAnimation
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	TObjectPtr<UAnimSequenceBase> Animation;

	/** Seconds into the clip (at play rate 1) where the blade hits; the clip is sped up or slowed so this moment
	 *  lands when the damage does (the enemy's AttackWindup). 0 = played at its own speed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0", Units = "s"))
	float HitTime = 0.f;

	/** More blade hits in the same clip (seconds into the clip, after HitTime), e.g. the second swing of a double
	 *  strike (designer, 2026-11-12: the Rogue). Each lands the attack's damage if the target is still in reach. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	TArray<float> FollowUpHitTimes;
};

/** An attack it launches while running in (designer, 2026-11-12: the Blademaster's spin). The clip's own forward
 *  movement carries the enemy TravelDistance by the hit, so it starts when the gap left is that distance. The clip plays
 *  in place (the anim instance never moves a character); the enemy is moved along TravelProfile, in a straight line. */
USTRUCT(BlueprintType)
struct DARKTOUCH_API FDTEnemyChargeAttack
{
	GENERATED_BODY()

	/** Played at its own speed, root locked. None = no charge attack. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Charge Attack")
	TObjectPtr<UAnimSequenceBase> Animation;

	/** How far forward the clip's root has gone at each moment: X = seconds, Y = cm (measured by the setup script). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Charge Attack")
	TArray<FVector2D> TravelProfile;

	/** Seconds into the clip where the blade hits. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Charge Attack", meta = (ClampMin = "0", Units = "s"))
	float HitTime = 0.f;

	/** How far the clip carries the enemy forward by HitTime, cm (measured from the clip by the setup script). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Charge Attack", meta = (ClampMin = "0", Units = "cm"))
	float TravelDistance = 0.f;
};

class UDTEnemyDefinition;
class UHealthComponent;
class UOverheadBarComponent;
class USkeletalMesh;
class UAnimInstance;
class UIKRetargeter;
class USkeletalMeshComponent;

class UAnimSequenceBase;
class UNiagaraSystem;
class UNiagaraComponent;
class UMaterialInstanceDynamic;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDTEnemyAttackSignature, AActor*, Target);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDTEnemyDiedSignature, ADTEnemyCharacter*, Enemy);

/**
 * An enemy soldier (Guard first; Rogue, Mage and Tank later). Numbers in a UDTEnemyDefinition; the AI is
 * ADTEnemyAIController. On death it falls and its corpse stays (Raise needs corpses); the HP bar hides.
 * The Blueprint subclass only assigns the mesh, animations, effects and sounds.
 */
UCLASS()
class DARKTOUCH_API ADTEnemyCharacter : public ACharacter, public IAimTargetable, public IGenericTeamAgentInterface
{
	GENERATED_BODY()

public:
	ADTEnemyCharacter();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch")
	TObjectPtr<UDTEnemyDefinition> Definition;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TObjectPtr<USkeletalMesh> BodyMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TSubclassOf<UAnimInstance> BodyAnimClass;

	/** Mesh placement inside the capsule (feet on the ground, facing forward). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	FTransform BodyMeshOffset;

	/** Optional mesh on its own skeleton (an AccuRIG rig) that the player sees. When set with VisualRetargeter, BodyMesh
	 *  only runs the animation, hidden, and this mesh copies its pose every frame (as the Hero does). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TObjectPtr<USkeletalMesh> VisualBodyMesh;

	/** IK Retargeter from BodyMesh's skeleton to VisualBodyMesh's skeleton. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TObjectPtr<UIKRetargeter> VisualRetargeter;

	/** The component that shows VisualBodyMesh (empty and hidden when the body mesh is shown). */
	USkeletalMeshComponent* GetVisualMesh() const { return VisualMesh; }

	/** Weapons and gear on the shown body (Guard: sword in hand_r, shield on lowerarm_l). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TArray<FDTHeldItem> HeldItems;

	/** The melee swings, one picked at random at the start of each attack, played in AnimSlot. Empty = no animation. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TArray<FDTEnemyAttackAnimation> AttackAnimations;

	/** Attack launched while running in, from the distance its clip covers (none by default). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	FDTEnemyChargeAttack ChargeAttack;

	/** Played now and then when nothing happens to it (no target, standing still, no swing), every
	 *  IdleBreakIntervalMin..Max seconds of its definition; one picked at random. Empty = none. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TArray<TObjectPtr<UAnimSequenceBase>> IdleBreakAnimations;

	/** How often the idle break checks whether anything happens, seconds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual", meta = (ClampMin = "0.05", Units = "s"))
	float IdleBreakCheckInterval = 0.25f;

	/** Rule of the charge attack: launched when the edge-to-edge gap is between TravelDistance and TravelDistance + Reach. */
	static bool IsInChargeWindow(float EdgeGap, float TravelDistance, float Reach);

	/** Distance a travel profile reaches at Time (linear between samples, held after the last). */
	static float SampleTravelProfile(const TArray<FVector2D>& Profile, float Time);

	/** Has a charge attack, is free to attack, and the target is in its window. */
	bool CanChargeAttack(const AActor* Target) const;

	/** Launches the charge attack (the AI calls it while running in). */
	void StartChargeAttack(AActor* Target);

	bool IsChargeAttacking() const { return bChargeAttacking; }

	/** Gap between the capsules' edges, cm. */
	float GetEdgeGap(const AActor* Target) const;

	/** Nothing happens to it: alive, no target, standing still, not swinging, not rooted or being raised. */
	bool IsQuietForIdleBreak() const;

	/** How many idle breaks it has played (tests, debug). */
	int32 GetIdleBreakCount() const { return IdleBreakCount; }

	/** Runs one idle-break check (timer; tests call it directly). */
	void TickIdleBreak();

	/** The play rate that makes Attack's HitTime land when the hit does (after AttackWindup seconds), within
	 *  [MinAttackPlayRate, MaxAttackPlayRate]. 1 when the clip has no HitTime or the windup is 0. */
	float GetAttackPlayRate(const FDTEnemyAttackAnimation& Attack) const;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual", meta = (ClampMin = "0.05"))
	float MinAttackPlayRate = 0.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual", meta = (ClampMin = "0.05"))
	float MaxAttackPlayRate = 2.f;

	/** The held items' components (created at BeginPlay, attached to the shown body). */
	const TArray<TObjectPtr<UStaticMeshComponent>>& GetHeldItemComponents() const { return HeldItemComponents; }

	/** Small, in-place hit reaction (canon: never the large ones, never steps back), played in AnimSlot. Empty = none. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TObjectPtr<UAnimSequenceBase> HitReactAnimation;

	/** Anim Blueprint slot the swing and the hit reaction play in. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	FName AnimSlot = TEXT("DefaultSlot");

	/** Blend in and out of the swing and hit reaction, seconds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual", meta = (ClampMin = "0", Units = "s"))
	float AnimBlendTime = 0.15f;

	/** Death animations (one picked at random); the body stays in its last pose as a corpse. Empty = ragdoll. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TArray<TObjectPtr<UAnimSequenceBase>> DeathAnimations;

	/** Played at the enemy's centre on each hit taken. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TObjectPtr<UNiagaraSystem> HitTakenSystem;

	/** Played when the swing starts (one picked at random). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Audio")
	TArray<TObjectPtr<USoundBase>> AttackSounds;

	/** Played when the hit lands on the target (one picked at random). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Audio")
	TArray<TObjectPtr<USoundBase>> AttackHitSounds;

	/** Rank of this unit, set per enemy in the level (designer, 2026-11-11). Shown by the aura on its corpse. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dark Touch")
	EDTRank Rank = EDTRank::Shadow;

	/** Rank colours and the corpse aura's material and mist (DA_RankStyle). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TObjectPtr<UDTRankStyle> RankStyle;

	/** Changes the rank while playing and updates the rank symbol on its health bar. */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch")
	void SetRank(EDTRank NewRank);

	/** Puts the rank symbol (shape and colour from RankStyle) left of its health bar. */
	void RefreshRankSymbol();

	/** True once the rank aura shows on the corpse. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	bool IsCorpseAuraShown() const { return bCorpseAuraShown; }

	/** 0..1 while the corpse aura fades in. */
	float GetCorpseAuraFade() const { return CorpseAuraFade; }
	UNiagaraComponent* GetCorpseMist() const { return CorpseMist; }

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Audio")
	TArray<TObjectPtr<USoundBase>> DeathSounds;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Audio", meta = (ClampMin = "0"))
	float SoundVolume = 1.f;

	/** The swing started (windup): for feel and UI hooks. */
	UPROPERTY(BlueprintAssignable, Category = "Dark Touch|Events")
	FDTEnemyAttackSignature OnAttackStarted;

	/** The hit landed on Target. */
	UPROPERTY(BlueprintAssignable, Category = "Dark Touch|Events")
	FDTEnemyAttackSignature OnAttackHit;

	UPROPERTY(BlueprintAssignable, Category = "Dark Touch|Events")
	FDTEnemyDiedSignature OnDied;

	/** Starts a swing at Target: the hit lands after AttackWindup if the target is still in reach. */
	void StartAttack(AActor* Target);

	/** Holds the enemy in place for Duration seconds: it cannot walk, but still turns and hits what is in reach.
	 *  A new root replaces the time left if it lasts longer. */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch")
	void ApplyRoot(float Duration);

	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	bool IsRooted() const { return bRooted; }

	/** Is the target within reach (capsule edge to capsule edge), with an optional extra tolerance? */
	bool IsInAttackRange(const AActor* Target, float ExtraTolerance = 0.f) const;

	/** Back to its spawn point, alive at full health (debug DTResetEnemies, and later encounters). */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch")
	void ResetEnemy();

	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	bool IsDead() const;

	/** A dead enemy whose body is still there (a target for Raise). */
	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	bool IsCorpse() const { return IsDead() && !IsHidden(); }

	/** False once the body can never rise again (devoured by Hunger's Feast); Reap can still take it. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	bool CanBeRaised() const { return !bNeverRaise; }

	/** The body can never rise again (Feast). Back to normal when the enemy is reset. */
	void SetNeverRaise(bool bInNeverRaise) { bNeverRaise = bInNeverRaise; }

	/** A corpse Raise or Reap can take: lying there, not being raised. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	bool CanBeTakenAsCorpse() const { return IsCorpse() && !bBeingRaised; }

	/** Where the body the player sees lies (its pelvis): a thrown body lands up to 1.3 m from where it died. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	FVector GetCorpseLocation() const;

	// --- Soldier (raised by the player) ---

	/** Serves a commander (the player): raised, alive or fallen. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch|Soldier")
	bool IsSoldier() const { return Commander.IsValid(); }

	UFUNCTION(BlueprintPure, Category = "Dark Touch|Soldier")
	AActor* GetCommander() const { return Commander.Get(); }

	/** Rising from the dead: no AI, no hits, until it lands. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch|Soldier")
	bool IsBeingRaised() const { return bBeingRaised; }

	/** 0..1 through the raise (the levitation). */
	float GetRaiseProgress() const { return RaiseDuration > 0.f ? FMath::Clamp(RaiseElapsed / RaiseDuration, 0.f, 1.f) : 0.f; }

	/**
	 * Raise (canon look): the body rises slowly by RiseHeight in its rank's mist, levitates for Duration seconds while
	 * the summon aura fades in, then drops to the ground where it lay, standing, and fights for InCommander (its team).
	 */
	void BeginRaise(AActor* InCommander, float Duration, float RiseHeight);

	/** Reap: the corpse is consumed (gone until the enemy is reset). A fallen soldier also leaves its army. */
	void ConsumeCorpse();

	/** The corpse is under the player's crosshair: its aura glows brighter (AimedGlowScale) and its widget shows
	 *  (canon: name, rank, grades; CostLine = what Raise costs on it for the player). */
	void SetAimedAsCorpse(bool bAimed, const FText& CostLine = FText::GetEmpty());

	// --- Identity (canon: names and grades) ---

	/** Its name. Empty in the level = one drawn at random from the definition's Names when it appears. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dark Touch")
	FText UnitName;

	/** An elite (canon: any mob can be one; gold outline). PLACEHOLDER: no elite stats or palette yet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dark Touch")
	bool bElite = false;

	UStatGradesComponent* GetGrades() const { return Grades; }

	/** The widget above the corpse. */
	UWidgetComponent* GetCorpseInfoComponent() const { return CorpseInfo; }

	/** What its corpse widget shows (filled even where no widget can be drawn, e.g. in tests). */
	const FDTCorpseInfo& GetCorpseInfo() const { return CorpseInfoData; }

	/** Each graded stat with its grade, read now (a soldier never aimed as a corpse has them too: the army panel). */
	TArray<FDTCorpseInfoGrade> GetGradeLines() const;

	/** What its swing deals: the definition's damage, times its Attack grade and rank once raised. */
	float GetAttackDamage() const;

	/** A timed buff from its commander (Frenzy): its swings deal DamageScale times their damage and come AttackRateScale
	 *  times as often, wind-up and recovery included. (1, 1) ends it. */
	void SetCombatBuff(float DamageScale, float AttackRateScale);

	float GetBuffDamageScale() const { return BuffDamageScale; }
	float GetAttackRateScale() const { return BuffAttackRate; }

	/** Seconds between two swings now (the definition's AttackInterval, shortened by a buff). */
	float GetAttackInterval() const;

	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	bool IsAimedAsCorpse() const { return bAimedAsCorpse; }

	/** Raised: it stands and fights for its commander now. */
	UPROPERTY(BlueprintAssignable, Category = "Dark Touch|Events")
	FDTEnemyDiedSignature OnRaised;

	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	bool IsAttacking() const { return bAttacking; }

	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	UHealthComponent* GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "Dark Touch")
	UOverheadBarComponent* GetOverheadBar() const { return OverheadBar; }

	/** The actor that last hit this enemy (it notices its attacker). */
	AActor* GetLastAttacker() const { return LastAttacker.Get(); }

	// IAimTargetable
	virtual bool IsAimTargetable() const override;
	virtual FVector GetAimTargetPoint() const override;

	// IGenericTeamAgentInterface
	virtual FGenericTeamId GetGenericTeamId() const override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void ApplyDefinition();
	/** Shows VisualBodyMesh over the hidden animated body when it is set (see FDTVisualMesh). */
	void ApplyVisualMesh();
	void PlaySlotAnimation(UAnimSequenceBase* Animation, float PlayRate);
	void StopSlotAnimation();
	void LandAttack();
	void EndAttack();
	void EndRoot();
	/** Starts the rank aura on the corpse (after the death animation) and fades it in. */
	void ShowCorpseAura();
	/** The rank aura (outline + mist) on the shown body: a corpse's, or a soldier's (stronger, with the summon palette).
	 *  Fades in over FadeInTime (0 = at once). */
	void ShowRankAura(bool bSummon, float FadeInTime);
	void TickCorpseAuraFade();
	void HideCorpseAura();
	/** Glow of the aura now: the rank's, scaled for a summon or an aimed corpse. */
	float GetAuraGlow() const;
	void ApplyAuraGlow();
	void TickRaise();
	void FinishRaise();
	/** The shown body (the AccuRIG mesh when there is one). */
	USkeletalMeshComponent* GetShownMesh() const;
	/** Draws its name and grades (once). */
	void RollIdentity();
	/** A raised soldier's stats (canon): base x grade x rank, for Vitality (max HP), Attack (damage), Speed (move). */
	void ApplySoldierStats();
	/** Back to the type's shared stats (an enemy). */
	void ResetUnitStats();
	/** Fills the corpse widget's info (name, rank, grades, the cost line given). */
	void RefreshCorpseInfo(const FText& CostLine);

	UFUNCTION()
	void HandleDamaged(int32 Amount, AActor* DamageInstigator);

	UFUNCTION()
	void HandleDeath(AActor* Killer);

	UFUNCTION()
	void HandleHealthChanged(int32 OldHealth, int32 NewHealth, int32 MaxHealth, AActor* InstigatorActor);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UHealthComponent> Health;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UOverheadBarComponent> OverheadBar;

	/** Shows VisualBodyMesh, posed from the Mesh component through VisualRetargeter. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USkeletalMeshComponent> VisualMesh;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> HeldItemComponents;

	/** Hidden grades (Vitality, Attack, Speed). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStatGradesComponent> Grades;

	/** The widget above the aimed corpse (screen space). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UWidgetComponent> CorpseInfo;

	FDTCorpseInfo CorpseInfoData;
	/** Its swing's damage multiplier (Attack grade x rank once raised; 1 as an enemy). */
	float DamageMultiplier = 1.f;
	/** Combat buff (Frenzy): damage and attack-rate scales, 1 when none. */
	float BuffDamageScale = 1.f;
	float BuffAttackRate = 1.f;

	TWeakObjectPtr<AActor> AttackTarget;
	TWeakObjectPtr<AActor> LastAttacker;
	FTimerHandle AttackHitTimer;
	FTimerHandle AttackEndTimer;
	FTimerHandle RootTimer;
	FTimerHandle CorpseAuraTimer;
	FTransform SpawnTransform;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> CorpseRim;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> CorpseMist;

	float CorpseAuraFade = 0.f;
	/** Seconds the current aura takes to fade in. */
	float AuraFadeDuration = 1.f;
	bool bCorpseAuraShown = false;
	bool bSummonAura = false;
	bool bAimedAsCorpse = false;

	TWeakObjectPtr<AActor> Commander;
	FTimerHandle RaiseTimer;
	float RaiseElapsed = 0.f;
	float RaiseDuration = 0.f;
	float RaiseHeight = 0.f;
	/** Where the soldier will stand: under the body, on the ground. */
	FVector RaiseLandLocation = FVector::ZeroVector;
	bool bBeingRaised = false;
	bool bNeverRaise = false;
	/** After landing: the body drops from RaiseHeight to its place in this many seconds. */
	float RaiseDropElapsed = -1.f;
	bool bAttacking = false;
	bool bRooted = false;
	bool bChargeAttacking = false;
	/** Seconds from each hit of the current attack to the next one (its follow-up hits, at its play rate). */
	TArray<float> PendingHitDelays;
	/** Hits landed by the current attack so far (tests, debug). */
	int32 AttackHitsLanded = 0;
public:
	int32 GetAttackHitsLanded() const { return AttackHitsLanded; }
private:
	/** Moves the enemy along ChargeAttack.TravelProfile while the charge attack plays. */
	void TickChargeMove();
	void StopChargeMove();
	FTimerHandle ChargeMoveTimer;
	FVector ChargeDirection = FVector::ForwardVector;
	float ChargeElapsed = 0.f;
	float ChargeTravelled = 0.f;

	// --- Idle break
	void StopIdleBreak();
	float PickIdleBreakDelay() const;
	FTimerHandle IdleBreakTimer;
	float QuietTime = 0.f;
	/** Seconds of quiet before the next break; negative = not drawn yet. */
	float NextIdleBreakDelay = -1.f;
	float IdleBreakEndTime = 0.f;
	int32 IdleBreakCount = 0;
	bool bPlayingIdleBreak = false;
};
