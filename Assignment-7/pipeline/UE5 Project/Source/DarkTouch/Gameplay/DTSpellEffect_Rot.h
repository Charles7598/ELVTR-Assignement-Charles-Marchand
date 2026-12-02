#pragma once

#include "CoreMinimal.h"
#include "DTSpellEffect.h"
#include "DTSpellEffect_Rot.generated.h"

class UMaterialInterface;
class UNiagaraSystem;
class USoundBase;
class UStaticMesh;

/**
 * Rot (canon): instant, no Souls; a hitscan curse on the enemy under the crosshair that deals TickDamage every
 * TickInterval for Duration. Several enemies can be cursed at once; casting it again on a cursed enemy brings its
 * curse back to the full Duration (no stacking). Its first hit rolls the normal Splinters proc chance, the later
 * ticks the lower LaterTickProcChance of the combat config.
 * Canon look (designer, 2026-11-08, concept 2026-11-13): a thin thread whips from the arm to the target, a mark
 * bursts where it strikes, cyan veins crawl over the body from there and pulse at each tick; dark smoke and rot
 * flakes peel off the body. The curse itself is UDTRotCurseComponent, added to the target. Every number is here.
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTSpellEffect_Rot : public UDTSpellEffect
{
	GENERATED_BODY()

public:
	// --- Rule ---

	/** How far the target may stand, in cm. PROVISIONAL (not in the canon). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rot", meta = (ClampMin = "0", Units = "cm"))
	float Range = 4000.f;

	/** With no enemy right under the crosshair, the one within this angle of the crosshair ray is taken... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rot", meta = (ClampMin = "0", Units = "deg"))
	float AimAngle = 6.f;

	/** ...or within this distance of it, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rot", meta = (ClampMin = "0", Units = "cm"))
	float AimRadius = 100.f;

	/** Damage of each tick. PROVISIONAL (not in the canon). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rot", meta = (ClampMin = "0"))
	float TickDamage = 12.f;

	/** Seconds between two ticks (canon: 1 s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rot", meta = (ClampMin = "0.01", Units = "s"))
	float TickInterval = 1.f;

	/** Seconds the curse lasts (canon: 10 s, so 10 ticks). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rot", meta = (ClampMin = "0", Units = "s"))
	float Duration = 10.f;

	// --- Variants (canon 2026-11-30; each works when its id, from DA_Variants, is equipped) ---

	/** Contagion: when the cursed enemy dies, the curse jumps to the nearest enemy, at full duration. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Contagion")
	FName ContagionVariant;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Contagion", meta = (ClampMin = "0", Units = "cm"))
	float ContagionRadius = 800.f;

	/** Weakening Rot: the cursed enemy deals less damage while cursed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Weakening")
	FName WeakeningVariant;

	/** Its damage is multiplied by this (0.8 = -20%). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Weakening", meta = (ClampMin = "0"))
	float WeakeningDamageScale = 0.8f;

	/** Shown when no enemy is under the crosshair within Range. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Messages")
	FText NoTargetText;

	// --- Cast: thread and strike ---

	/** The thread from the arm to the target: a mesh 100 cm tall along Z, 100 cm wide (the engine cylinder). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look|Cast")
	TObjectPtr<UStaticMesh> ThreadMesh;

	/** Material of the thread; its scalar "Opacity" fades it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look|Cast")
	TObjectPtr<UMaterialInterface> ThreadMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look|Cast", meta = (ClampMin = "0", Units = "cm"))
	float ThreadWidth = 3.f;

	/** Seconds the thread takes to fade. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look|Cast", meta = (ClampMin = "0", Units = "s"))
	float ThreadTime = 0.25f;

	/** Burst where the curse strikes the body. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look|Cast")
	TObjectPtr<UNiagaraSystem> StrikeSystem;

	/** Played where the curse strikes (one picked at random). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> StrikeSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0"))
	float StrikeVolume = 1.f;

	// --- Curse: veins, pulse, smoke ---

	/** Overlay material drawn on the cursed body: veins growing from the strike. Its parameters: vector "Origin" (the
	 *  strike, world), scalars "Reach" (cm from it the veins cover), "Pulse" (0..1, flash of a tick). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look|Curse")
	TObjectPtr<UMaterialInterface> VeinMaterial;

	/** How far from the strike the veins reach once they have spread, in cm (the whole body). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look|Curse", meta = (ClampMin = "0", Units = "cm"))
	float VeinReach = 160.f;

	/** Seconds the veins take to cover the body. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look|Curse", meta = (ClampMin = "0", Units = "s"))
	float SpreadTime = 1.f;

	/** Seconds the veins take to fade once the curse ends. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look|Curse", meta = (ClampMin = "0", Units = "s"))
	float FadeOutTime = 0.6f;

	/** Seconds the veins' flash lasts after each tick. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look|Curse", meta = (ClampMin = "0", Units = "s"))
	float PulseTime = 0.4f;

	/** Burst at the strike at each tick. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look|Curse")
	TObjectPtr<UNiagaraSystem> PulseSystem;

	/** A spike of smoke bursting off the body when the curse first strikes it (not on a refresh), born on the body;
	 *  stopped after StrikeSmokeTime, then it thins out. Same colours as MistSystem (MistColors, MistFloats). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look|Curse")
	TObjectPtr<UNiagaraSystem> StrikeSmokeSystem;

	/** Seconds the strike smoke keeps coming before it thins out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look|Curse", meta = (ClampMin = "0", Units = "s"))
	float StrikeSmokeTime = 0.5f;

	/** Smoke and rot flakes peeling off the body for the whole curse (born on the body). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look|Curse")
	TObjectPtr<UNiagaraSystem> MistSystem;

	/** Colour user parameters sent to MistSystem (AuraColor = the smoke, EdgeColor = its edges). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look|Curse")
	TMap<FName, FLinearColor> MistColors;

	/** Float user parameters sent to MistSystem (Glow, Fade). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look|Curse")
	TMap<FName, float> MistFloats;

	/** Played on the body at each tick (one picked at random). Empty = silent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> TickSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0"))
	float TickVolume = 1.f;

	/** The enemy this spell would curse now (under the crosshair, alive, hostile, within Range), or null.
	 *  OutStrike: where the curse strikes it. */
	AActor* FindTarget(const AActor* Caster, FVector* OutStrike = nullptr) const;

	/** Plays one sound of Sounds at Location. */
	void PlaySoundAt(const UObject* WorldContext, const TArray<TObjectPtr<USoundBase>>& Sounds, const FVector& Location, float Volume) const;

	virtual void Execute(const FSpellExecutionContext& Context) const override;
};
