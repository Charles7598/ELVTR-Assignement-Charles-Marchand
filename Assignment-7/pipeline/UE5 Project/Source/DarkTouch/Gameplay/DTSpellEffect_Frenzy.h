#pragma once

#include "CoreMinimal.h"
#include "DTSpellEffect.h"
#include "DTSpellEffect_Frenzy.generated.h"

class ADTEnemyCharacter;
class UMaterialInterface;
class UNiagaraSystem;
class USoundBase;

/**
 * Frenzy (canon: a timed buff on the soldiers; unlocked by player level): the hero shouts, a wave of cyan smoke leaves
 * him, and every soldier it reaches rages for Duration seconds: its swings deal more and come faster.
 * Canon look (designer, 2026-11-08, concept 2026-11-15): a shout on the player; the soldiers' rank aura doubles in
 * volume and a transparent red circle at their feet shows the buff. Each soldier gets a UDTFrenzyBuffComponent.
 * Canon numbers (designer, 2026-11-15, W2-GP-54): 10 s, +30 % damage, +30 % attack speed, every soldier, 60 s
 * cooldown (on the spell), no cost. Every number lives in this asset.
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTSpellEffect_Frenzy : public UDTSpellEffect
{
	GENERATED_BODY()

public:
	// --- Rule ---

	/** Seconds the soldiers rage. A new Frenzy restarts it (no stacking). Canon: 10 s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Frenzy", meta = (ClampMin = "0", Units = "s"))
	float Duration = 10.f;

	/** Extra damage per swing during the rage (0.3 = +30 %). Canon: 30 %. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Frenzy", meta = (ClampMin = "0"))
	float DamageBonus = 0.3f;

	/** Extra attack speed during the rage (0.3 = 30 % more swings: wind-up, recovery and interval all shorter). Canon: 30 %. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Frenzy", meta = (ClampMin = "0"))
	float AttackSpeedBonus = 0.3f;

	/** Soldiers farther than this from the hero are not reached, in cm. 0 = all of them, wherever they are. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Frenzy", meta = (ClampMin = "0", Units = "cm"))
	float Range = 0.f;

	/** Shown when no soldier stands to be reached (the spell is not cast). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Messages")
	FText NoSoldierText;

	// --- Variants (canon 2026-11-30; each works when its id, from DA_Variants, is equipped) ---

	/** Voracious Frenzy: during the rage, the soldiers heal part of the damage they deal. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Voracious")
	FName VoraciousVariant;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Voracious", meta = (ClampMin = "0", ClampMax = "1"))
	float VoraciousLifesteal = 0.1f;

	/** War Cry: the cry also slows the enemies near the hero. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|War Cry")
	FName WarCryVariant;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|War Cry", meta = (ClampMin = "0", Units = "cm"))
	float WarCryRadius = 1000.f;

	/** Movement speed of the enemies it reaches (0.7 = slowed by 30%). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|War Cry", meta = (ClampMin = "0"))
	float WarCrySlowScale = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|War Cry", meta = (ClampMin = "0", Units = "s"))
	float WarCryDuration = 3.f;

	/** Focused Frenzy: only one soldier (the one aimed at, else the nearest), with a bigger bonus. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Focused")
	FName FocusedVariant;

	/** Damage and attack speed bonus of the one soldier (0.75 = +75%). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Focused", meta = (ClampMin = "0"))
	float FocusedBonus = 0.75f;

	// --- Look ---

	/** The shout's wave, played at the hero's feet. Receives the float user parameter "Radius" (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UNiagaraSystem> ShoutSystem;

	/** Radius sent to ShoutSystem, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0", Units = "cm"))
	float ShoutRadius = 1200.f;

	/** How fast the wave travels, in cm/s: a soldier's aura and circle light up when it reaches him (0 = all at once). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0", Units = "cm/s"))
	float WaveSpeed = 3000.f;

	/** The raging aura on each soldier: big flames of smoke in its rank colours (AuraColor, EdgeColor, Glow, Fade). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UNiagaraSystem> AuraSystem;

	/** Glow sent to the raging aura. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0"))
	float AuraGlow = 3.f;

	/** The circle under each raging soldier (a decal; its scalars "Intensity" and "FillOpacity" are faded by the game). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UMaterialInterface> CircleMaterial;

	/** Radius of that circle, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "1", Units = "cm"))
	float CircleRadius = 90.f;

	/** Seconds the aura and the circle take to appear and to fade at the end. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0", Units = "s"))
	float FadeTime = 0.3f;

	// --- Audio ---

	/** Played on each soldier as the wave reaches him (one picked at random). Empty = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> RageSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0"))
	float RageVolume = 0.6f;

	/** The soldiers this Frenzy would reach now: Caster's own, standing (not rising, not fallen), within Range. */
	TArray<ADTEnemyCharacter*> FindSoldiers(const AActor* Caster) const;

	virtual void Execute(const FSpellExecutionContext& Context) const override;
};
