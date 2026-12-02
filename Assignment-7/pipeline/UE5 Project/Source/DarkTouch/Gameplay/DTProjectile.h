#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DTProjectile.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UProjectileMovementComponent;
class UStaticMesh;
class UMaterialInterface;
class UNiagaraComponent;
class UNiagaraSystem;
class USoundBase;
class UAudioComponent;
class USpellDefinition;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDTProjectileImpactSignature, AActor*, HitActor, FVector, ImpactPoint);

/**
 * A straight, gravity-free spell projectile. Damage, speed and lifetime come from the spell effect asset
 * that spawns it (InitProjectile). The Blueprint subclass only assigns the mesh, material and effects.
 */
UCLASS()
class DARKTOUCH_API ADTProjectile : public AActor
{
	GENERATED_BODY()

public:
	ADTProjectile();

	/** Visual mesh (placeholder sphere for now). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TObjectPtr<UStaticMesh> VisualMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TObjectPtr<UMaterialInterface> VisualMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	FVector VisualScale = FVector::OneVector;

	/** Trail that follows the projectile (Niagara). On impact it stops spawning and its particles fade out. Empty = none. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TObjectPtr<UNiagaraSystem> TrailSystem;

	/** Burst played once at the impact point, facing back along the hit normal. Empty = none. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual")
	TObjectPtr<UNiagaraSystem> ImpactSystem;

	/** Sound played once at the impact point. Empty = none. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Audio")
	TObjectPtr<USoundBase> ImpactSound;

	/** Seconds the projectile stays after impact (hidden, no collision) so its trail fades out instead of popping. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual", meta = (ClampMin = "0", Units = "s"))
	float TrailFadeTime = 1.f;

	/** Collision radius in cm. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Visual", meta = (ClampMin = "1", Units = "cm"))
	float CollisionRadius = 10.f;

	/** The projectile plants itself in what it hits (wall or enemy) instead of vanishing. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Stuck")
	bool bStickOnImpact = false;

	/** Share of the mesh's length that goes past the impact point (0.5 = planted halfway). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Stuck", meta = (EditCondition = "bStickOnImpact", ClampMin = "0", ClampMax = "1"))
	float EmbedFraction = 0.f;

	/** Seconds it stays planted, at full size, before it starts shrinking. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Stuck", meta = (EditCondition = "bStickOnImpact", ClampMin = "0", Units = "s"))
	float StuckDuration = 0.f;

	/** Seconds it takes to shrink to nothing; it is then destroyed. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Stuck", meta = (EditCondition = "bStickOnImpact", ClampMin = "0", Units = "s"))
	float ShrinkDuration = 0.f;

	/** Bone an enemy carries the projectile on, so it follows the body and the ragdoll. No such bone = the part that was hit. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dark Touch|Stuck", meta = (EditCondition = "bStickOnImpact"))
	FName StuckBoneName = NAME_None;

	/** Fired when the projectile hits something (for VFX and sound hooks). */
	UPROPERTY(BlueprintAssignable, Category = "Dark Touch|Events")
	FDTProjectileImpactSignature OnImpact;

	/** Sets damage, speed and lifetime and launches the projectile along Direction. Call right after spawning. */
	void InitProjectile(float InDamage, float Speed, float Lifetime, const FVector& Direction);

	/** The spell that fired this projectile (its hits roll the caster's procs). Set by the spell effect. */
	void SetSourceSpell(const USpellDefinition* Spell) { SourceSpell = Spell; }
	const USpellDefinition* GetSourceSpell() const { return SourceSpell; }

	/** Sounds played at the impact point on hit (one picked at random). Set by the spell effect right after spawning. */
	void SetImpactSounds(const TArray<TObjectPtr<USoundBase>>& Sounds, float Volume);

	/** Starts a sound attached to the projectile for its flight (meant to be a looping sound); faded out on impact. */
	void StartFlightSound(USoundBase* Sound, float Volume, float FadeOutOnImpact);

	float GetDamage() const { return Damage; }
	const TArray<TObjectPtr<USoundBase>>& GetImpactSounds() const { return ImpactSounds; }
	USoundBase* GetFlightSound() const { return FlightSound; }
	bool HasHit() const { return bHasHit; }
	bool IsStuck() const { return bHasHit && bStickOnImpact; }
	bool IsShrinking() const { return bShrinking; }
	UNiagaraComponent* GetTrail() const { return Trail; }
	UStaticMeshComponent* GetVisual() const { return Visual; }

	/** One sound picked at random from the list, skipping empty entries. Null if there is none. */
	static USoundBase* PickRandomSound(const TArray<TObjectPtr<USoundBase>>& Sounds);

	// --- Spell variants (set by the spell effect at launch) ---

	/** Piercing Bolt: the projectile goes through ExtraTargets enemies; each next one takes DamageScale times the
	 *  damage of the one before. Walls still stop it. */
	void SetPierce(int32 ExtraTargets, float DamageScale);

	/** Multiplies the damage of a hit on this target (Executioner's Lance: a target low on health). */
	TFunction<float(const AActor* Target)> HitDamageScale;

	/** Called after each enemy hit (bKilled: the hit killed it): a mark, a pin, a refund. */
	TFunction<void(AActor* Target, bool bKilled)> OnTargetHit;

	/** Enemies hit so far. */
	int32 GetTargetsHit() const { return TargetsHit; }

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaSeconds) override;

private:
	UFUNCTION()
	void HandleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	UFUNCTION()
	void HandlePierceOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Deals this projectile's damage to an enemy (variants included), its effects and sound. True when it hurt. */
	bool HitEnemy(AActor* OtherActor, const FVector& Point, const FVector& Normal);

	int32 PierceLeft = 0;
	float PierceDamageScale = 1.f;
	int32 TargetsHit = 0;
	TArray<TWeakObjectPtr<AActor>> PiercedActors;

	/** Ends the flight: fades the flight sound, stops the movement and turns the collision off. */
	void StopFlight();

	/** Hides and stops the bolt, then lets the trail fade out for TrailFadeTime before the actor goes. */
	void StopAfterImpact();

	/** Plants the projectile in what it hit, EmbedFraction of its length past the impact point, then waits StuckDuration. */
	void StickInto(AActor* OtherActor, UPrimitiveComponent* OtherComp, const FHitResult& Hit);

	void StartShrinking();

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Visual;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UNiagaraComponent> Trail;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UProjectileMovementComponent> Movement;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USoundBase>> ImpactSounds;

	UPROPERTY(Transient)
	TObjectPtr<const USpellDefinition> SourceSpell;

	/** The flight sound asked for (kept even when there is no audio device, e.g. in tests). */
	UPROPERTY(Transient)
	TObjectPtr<USoundBase> FlightSound;

	/** The playing flight sound. Null when silent or without an audio device. */
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> FlightAudio;

	float FlightFadeOut = 0.f;
	float ImpactVolume = 1.f;
	float Damage = 0.f;
	bool bHasHit = false;
	bool bShrinking = false;
	float ShrinkElapsed = 0.f;
	FTimerHandle StuckTimer;
};
