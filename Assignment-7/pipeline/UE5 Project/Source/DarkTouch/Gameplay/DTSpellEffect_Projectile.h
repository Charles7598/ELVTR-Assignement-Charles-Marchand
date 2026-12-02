#pragma once

#include "CoreMinimal.h"
#include "DTSpellEffect.h"
#include "DTSpellEffect_Projectile.generated.h"

class ADTProjectile;
class USoundBase;
class USpellDefinition;

/**
 * Fires a projectile toward the crosshair aim point, from the caster's spell origin (hand socket) or from the place
 * where it formed in the air during the cast. Used by Deathbolt and Unholy Impale. All numbers live in the asset.
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTSpellEffect_Projectile : public UDTSpellEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile")
	TSubclassOf<ADTProjectile> ProjectileClass;

	/** Damage on hit (rounded down by the target's health). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile", meta = (ClampMin = "0"))
	float Damage = 0.f;

	/** Speed in cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile", meta = (ClampMin = "0", Units = "cm/s"))
	float ProjectileSpeed = 0.f;

	/** Seconds before an unhit projectile is removed (range is infinite; this is only clean-up). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile", meta = (ClampMin = "0", Units = "s"))
	float ProjectileLifetime = 0.f;

	/** The projectile forms in the air next to the caster during the cast, and leaves from there instead of the hand. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile")
	bool bFormsAboveCaster = false;

	/** Where it forms, from the centre of the caster: X forward, Y to the right, Z up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile", meta = (EditCondition = "bFormsAboveCaster", Units = "cm"))
	FVector FormOffset = FVector::ZeroVector;

	/** Turn added while it forms, on top of pointing at the crosshair, to show it better (degrees: Pitch up, Yaw right, Roll around its length). The flight is not affected. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile", meta = (EditCondition = "bFormsAboveCaster"))
	FRotator FormRotation = FRotator::ZeroRotator;

	// --- Variants (canon 2026-11-30; each works when its id, from DA_Variants, is equipped; None = not this spell's) ---

	/** Piercing Bolt: goes through the first enemy and hits the next one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Pierce")
	FName PierceVariant;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Pierce", meta = (ClampMin = "0"))
	int32 PierceExtraTargets = 1;

	/** Damage on each next enemy, times the one before (0.6 = -40%). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Pierce", meta = (ClampMin = "0"))
	float PierceDamageScale = 0.6f;

	/** Marking Bolt: the enemy hit takes more damage from the caster's soldiers for a while. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Mark")
	FName MarkVariant;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Mark", meta = (ClampMin = "0"))
	float MarkSoldierDamageScale = 1.15f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Mark", meta = (ClampMin = "0", Units = "s"))
	float MarkDuration = 4.f;

	/** Nailing Lance: the enemy hit is rooted (it still strikes around it). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Pin")
	FName PinVariant;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Pin", meta = (ClampMin = "0", Units = "s"))
	float PinDuration = 2.f;

	/** Executioner's Lance: more damage on a target low on health; a kill gives Souls back. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Execute")
	FName ExecuteVariant;

	/** Health fraction under which the bonus applies (0.3 = 30%). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Execute", meta = (ClampMin = "0", ClampMax = "1"))
	float ExecuteHealthThreshold = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Execute", meta = (ClampMin = "0"))
	float ExecuteDamageScale = 1.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Execute", meta = (ClampMin = "0"))
	int32 ExecuteSoulsOnKill = 1;

	/** Building Lance: each cast raises the damage of the next one for a while, stacking. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Build Up")
	FName BuildUpVariant;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Build Up", meta = (ClampMin = "0"))
	float BuildUpBonusPerStack = 0.25f;

	/** Seconds a stack waits for the next cast. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Build Up", meta = (ClampMin = "0", Units = "s"))
	float BuildUpWindow = 3.f;

	/** Looping sound carried by the projectile while it flies (one picked at random per bolt). Use a SoundWave set to Looping. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> FlightSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0"))
	float FlightVolume = 1.f;

	/** Fade-out of the flight sound when the projectile hits. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0", Units = "s"))
	float FlightSoundImpactFadeOut = 0.1f;

	/** Played at the impact point when the projectile hits (one picked at random each hit). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> ImpactSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0"))
	float ImpactVolume = 1.f;

	virtual void Execute(const FSpellExecutionContext& Context) const override;
	virtual bool GetCastForm(const AActor* Caster, FDTCastForm& OutForm) const override;

private:
	/** Where the projectile leaves from right now, and its direction toward the crosshair. */
	void GetLaunch(const AActor& Caster, FVector& OutOrigin, FVector& OutDirection) const;
};
