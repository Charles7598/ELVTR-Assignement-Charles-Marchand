#pragma once

#include "CoreMinimal.h"
#include "DTRankStyle.h"
#include "DTSpellEffect_OnSoldier.h"
#include "DTSpellEffect_Hunger.generated.h"

class ADTEnemyCharacter;
class UMaterialInterface;
class UNiagaraSystem;
class USoundBase;
class UStaticMesh;

/** A fraction per rank (Hunger's heal caps). */
USTRUCT(BlueprintType)
struct DARKTOUCH_API FDTRankFractions
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranks", meta = (ClampMin = "0", ClampMax = "1"))
	float Shadow = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranks", meta = (ClampMin = "0", ClampMax = "1"))
	float Asset = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranks", meta = (ClampMin = "0", ClampMax = "1"))
	float Ace = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranks", meta = (ClampMin = "0", ClampMax = "1"))
	float General = 0.6f;

	float Get(EDTRank Rank) const;
};

/**
 * Hunger (canon): instant, aimed at one of the player's own soldiers; it consumes it and heals the player by its
 * remaining health, capped by its rank (canon: 30 % of the player's max health for a Shadow, 40 % Asset, 50 % Ace,
 * 60 % General). The eaten soldier becomes a corpse again, still in the army, revivable for 60 % of its raise cost.
 * Canon look (designer, 2026-11-08, concept 2026-11-14): two arcs of fangs open around the soldier and snap shut in a
 * star flash; its life flows back into the hero's arm as a cyan stream and the hero glows as he heals; the soldier
 * collapses. The effect spawns an ADTHungerSequence that plays it. Every number and every asset lives in this asset.
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTSpellEffect_Hunger : public UDTSpellEffect_OnSoldier
{
	GENERATED_BODY()

public:
	// --- Rule ---

	/** Heal cap per rank of the eaten soldier, as a fraction of the player's max health (canon: 30/40/50/60 %). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hunger")
	FDTRankFractions HealCap;

	// --- Variants (canon 2026-11-30; each works when its id, from DA_Variants, is equipped) ---

	/** Feast: a higher heal cap, but the devoured soldier leaves the army and can never be raised again. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Feast")
	FName FeastVariant;

	/** Added to every rank's cap (0.1 = 10 points of the player's max health). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Feast", meta = (ClampMin = "0"))
	float FeastCapBonus = 0.1f;

	/** Shared Hunger: part of the heal goes to the soldiers near the hero, shared between them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Shared")
	FName SharedVariant;

	/** Part of the heal given to the soldiers (0.5 = half). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Shared", meta = (ClampMin = "0", ClampMax = "1"))
	float SharedFraction = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Shared", meta = (ClampMin = "0", Units = "cm"))
	float SharedRadius = 800.f;

	// --- Timing ---

	/** Seconds the jaws take to appear, open, around the soldier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", Units = "s"))
	float AppearTime = 0.06f;

	/** Seconds from the cast to the bite (the jaws snap shut, the soldier falls). Short: the bite is a snap. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", Units = "s"))
	float BiteTime = 0.16f;

	/** Seconds the jaws stay clenched, recoiling from the bite, before they fade. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", Units = "s"))
	float RecoilTime = 0.12f;

	/** Seconds the jaws take to fade after the recoil. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", Units = "s"))
	float JawFadeTime = 0.2f;

	/** Seconds one wisp of the soldier's smoke takes to fly from its body to the hero's hand. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0.01", Units = "s"))
	float DrainFlightTime = 0.45f;

	/** Seconds between two wisps leaving the body. The hero is healed when the last one arrives. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", Units = "s"))
	float DrainStagger = 0.06f;

	/** Seconds the hero glows once healed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", Units = "s"))
	float HealGlowTime = 0.8f;

	// --- Look ---

	/** One jaw: an arc of fangs in its XZ plane, opening downward (the upper jaw; the lower one is it upside down). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UStaticMesh> JawMesh;

	/** Material of the jaws; its scalar "Opacity" fades them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UMaterialInterface> JawMaterial;

	/** Size of the jaws (1 = the mesh, about 1.6 m wide). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0.01"))
	float JawScale = 1.f;

	/** How far each jaw stands from the bite point while open, in cm (above the head, below the chest). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0", Units = "cm"))
	float JawOpenGap = 70.f;

	/** Shut, each jaw sinks this far past the bite point, in cm, so the fangs of both jaws cross (they start 40 cm from the jaw's centre). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0", Units = "cm"))
	float JawBiteDepth = 38.f;

	/** Just before the snap the jaws open this much wider (fraction of the gap): the windup. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0"))
	float JawWindup = 0.35f;

	/** Share of the closing time spent winding up before the snap (the rest is the slam). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0", ClampMax = "0.95"))
	float JawWindupShare = 0.45f;

	/** The jaws slam this far past shut (fraction of the gap) and recoil: the impact. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0"))
	float JawOvershoot = 0.15f;

	/** The jaws swell by this much at the bite, then settle back (0.2 = 20 % bigger). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0"))
	float BitePunch = 0.25f;

	/** Flash where the fangs meet, at the bite. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UNiagaraSystem> FlashSystem;

	/** The trail one wisp of the soldier's vital smoke leaves as it flies to the hero's hand (NS_HungerDrainTrail). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UNiagaraSystem> DrainTrailSystem;

	/** How many wisps leave the soldier's body. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "1", ClampMax = "16"))
	int32 DrainWisps = 3;

	/** Share of a wisp's speed its smoke is born with (User.Flight): the smoke turns and stretches toward the hero. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0"))
	float DrainSmokeSpeed = 0.35f;

	/** Height above the hero's centre where the wisps are absorbed, in cm (his chest: the smoke ends in him, like a healing orb). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (Units = "cm"))
	float DrainTargetHeight = 30.f;

	/** Bones of the soldier the wisps leave from (one each, in turn). A missing bone: its body's centre. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TArray<FName> DrainBones = { TEXT("spine_03"), TEXT("head"), TEXT("upperarm_l"), TEXT("upperarm_r"), TEXT("pelvis"), TEXT("thigh_l"), TEXT("thigh_r") };

	/** How high the wisps' arcs rise, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0", Units = "cm"))
	float DrainArc = 70.f;

	/** How far the wisps' arcs swing to the sides, in cm (each wisp its own way). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0", Units = "cm"))
	float DrainSpread = 60.f;

	/** Glow sent to the trail; the colours are the soldier's own aura (AuraColor, EdgeColor of its rank). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0"))
	float DrainGlow = 4.f;

	/** Overlay drawn on the hero while he glows; its scalar "Opacity" fades it. Empty = no glow. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UMaterialInterface> HealGlowMaterial;

	// --- Audio ---

	/** Played at the bite (one picked at random). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> BiteSounds;

	/** Played on the hero when he is healed (one picked at random). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> HealSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0"))
	float Volume = 1.f;

	/** What eating Soldier would heal Caster: its health now, capped by its rank's fraction of Caster's max health. */
	int32 ComputeHeal(const AActor* Caster, const ADTEnemyCharacter* Soldier) const;

	/** Seconds from the bite to the heal: when the last wisp of smoke reaches the hand. */
	float GetHealDelay() const { return DrainFlightTime + DrainStagger * FMath::Max(0, DrainWisps - 1); }

	/** Plays one sound of Sounds at Location. */
	void PlaySoundAt(const UObject* WorldContext, const TArray<TObjectPtr<USoundBase>>& Sounds, const FVector& Location) const;

	virtual void Execute(const FSpellExecutionContext& Context) const override;
};
