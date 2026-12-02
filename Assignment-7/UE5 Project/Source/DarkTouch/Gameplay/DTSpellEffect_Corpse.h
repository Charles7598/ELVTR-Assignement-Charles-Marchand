#pragma once

#include "CoreMinimal.h"
#include "DTSpellEffect.h"
#include "DTRankStyle.h"
#include "GameplayTagContainer.h"
#include "DTSpellEffect_Corpse.generated.h"

class ADTEnemyCharacter;
class UNiagaraSystem;
class USoundBase;

/** A number per rank (Raise costs...). */
USTRUCT(BlueprintType)
struct DARKTOUCH_API FDTRankValues
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranks", meta = (ClampMin = "0"))
	int32 Shadow = 50;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranks", meta = (ClampMin = "0"))
	int32 Asset = 75;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranks", meta = (ClampMin = "0"))
	int32 Ace = 110;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranks", meta = (ClampMin = "0"))
	int32 General = 150;

	int32 Get(EDTRank Rank) const;
};

/**
 * Base of the spells cast on a corpse (Raise, Reap): the corpse under the crosshair within Range, locked by the player
 * when the spell is cast (ADTPlayerCharacter::GetSpellTarget). All numbers in the asset.
 */
UCLASS(Abstract)
class DARKTOUCH_API UDTSpellEffect_Corpse : public UDTSpellEffect
{
	GENERATED_BODY()

public:
	/** How far from the player the corpse may lie, in cm (designer, 2026-11-11, W2-GP-37: 8 m). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Targeting", meta = (ClampMin = "0", Units = "cm"))
	float Range = 800.f;

	/** The corpse counts as aimed within this angle of the crosshair ray... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Targeting", meta = (ClampMin = "0", Units = "deg"))
	float AimAngle = 12.f;

	/** ...or within this distance of it, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Targeting", meta = (ClampMin = "0", Units = "cm"))
	float AimRadius = 150.f;

	/** Shown when no corpse is under the crosshair within Range. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Messages")
	FText NoCorpseText;

	/** The corpse this spell would take now (under the crosshair, within Range), or null. */
	ADTEnemyCharacter* FindCorpse(const AActor* Caster) const;

	/** Can Caster cast this spell on Corpse now? If not, OutReason (Casting.Fail.*) and OutMessage say why. */
	virtual bool CanTake(const AActor* Caster, const ADTEnemyCharacter* Corpse, FGameplayTag& OutReason, FText& OutMessage) const;

	/** The corpse the caster locked for this spell, if it can still be taken. */
	static ADTEnemyCharacter* GetLockedCorpse(const AActor* Caster);

	/** No locked corpse any more (reaped, raised meanwhile): the spell cannot be paid, so it does not fire. */
	virtual int32 GetResourceCost(const AActor* Caster, const USpellDefinition* Spell) const override;
};

/**
 * Raise: the locked corpse rises and fights for the player (canon look: it rises slowly in its mist, levitates
 * LevitateTime seconds while the summon aura appears, then drops and is functional).
 * Costs Spirit by rank (canon: Shadow 50, Asset 75, Ace 110, General 150); a fallen soldier of the player's army
 * comes back for RevivePercent of that, rounded down (canon: 60 %). Needs a free army place (revive: its own).
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTSpellEffect_Raise : public UDTSpellEffect_Corpse
{
	GENERATED_BODY()

public:
	/** Spirit cost per rank (Rank Odds board, economy/spirit). Grades (+-10) come later. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Raise")
	FDTRankValues Cost;

	/** Each S grade adds this to the cost, each B grade takes it off (canon: +-10, so 20 to 180). Never below 0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Raise", meta = (ClampMin = "0"))
	int32 GradeCostStep = 10;

	/** The price line on the corpse widget. Format: {Cost}. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Messages")
	FText CostLineText;

	/** A fallen soldier of the player's army is revived for this % of its cost, rounded down (canon: 60). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Raise", meta = (ClampMin = "0", ClampMax = "100", Units = "%"))
	int32 RevivePercent = 60;

	/** Seconds the body levitates before it lands (canon: 2 s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Raise", meta = (ClampMin = "0", Units = "s"))
	float LevitateTime = 2.f;

	/** How high the body rises, in cm. PLACEHOLDER. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Raise", meta = (ClampMin = "0", Units = "cm"))
	float RiseHeight = 80.f;

	/** Played on the corpse when it starts to rise. Empty = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Raise")
	TObjectPtr<UNiagaraSystem> RiseSystem;

	/** Played on the corpse when it starts to rise (one picked at random). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> RiseSounds;

	/** Format: {Max} = army places. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Messages")
	FText ArmyFullText;

	/** Format: {Rank}, {Cost}, {Spirit} (held now). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Messages")
	FText NotEnoughSpiritText;

	/** Format: {Rank}, {Cost}, {Max} (Spirit cap). Early on a General costs more than the cap (designer, W2-GP-38). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Messages")
	FText SpiritMaxTooLowText;

	/** Spirit to raise this corpse for Caster: by rank and grades, or RevivePercent of it for Caster's own fallen soldier. */
	int32 GetRaiseCost(const AActor* Caster, const ADTEnemyCharacter* Corpse) const;

	/** The price line for the corpse widget ("Raise : 60 Spirit"). */
	FText GetCostLine(const AActor* Caster, const ADTEnemyCharacter* Corpse) const;

	virtual bool CanTake(const AActor* Caster, const ADTEnemyCharacter* Corpse, FGameplayTag& OutReason, FText& OutMessage) const override;
	virtual int32 GetResourceCost(const AActor* Caster, const USpellDefinition* Spell) const override;
	virtual void Execute(const FSpellExecutionContext& Context) const override;
};

/**
 * Reap: eats the locked corpse (no Souls). Heals the player by HealPercent of its max health (right click: 0.2) and
 * starts the Reap buff on the army (canon, no variant: every soldier heals BuffHealPerSecond of its max health per
 * second for BuffDuration). The Spirit (left click: +5) is the spell's ResourceGain in Resource.Spirit.
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTSpellEffect_Reap : public UDTSpellEffect_Corpse
{
	GENERATED_BODY()

public:
	/** Player heal, fraction of max health (canon: right click 20 %; left click 0). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reap", meta = (ClampMin = "0", ClampMax = "1"))
	float HealPercent = 0.f;

	/** Seconds of the army heal (canon: 10 s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reap", meta = (ClampMin = "0", Units = "s"))
	float BuffDuration = 10.f;

	/** Army heal, fraction of each soldier's max health per second (canon: 1 %). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reap", meta = (ClampMin = "0", ClampMax = "1"))
	float BuffHealPerSecond = 0.01f;

	// --- Variants (canon 2026-11-30): one replaces the base buff, for BuffDuration seconds ---

	/** Regeneration: the soldiers heal faster. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Regeneration")
	FName RegenVariant;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Regeneration", meta = (ClampMin = "0", ClampMax = "1"))
	float RegenHealPerSecond = 0.02f;

	/** Damage: the soldiers deal more damage (no heal). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Damage")
	FName DamageVariant;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Damage", meta = (ClampMin = "0"))
	float DamageDealtScale = 1.15f;

	/** Defence: the soldiers take less damage (no heal). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Defence")
	FName DefenceVariant;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants|Defence", meta = (ClampMin = "0"))
	float DefenceDamageTakenScale = 0.8f;

	/** Played where the corpse lay when it is eaten. Empty = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reap")
	TObjectPtr<UNiagaraSystem> ConsumeSystem;

	/** Played on the corpse when it is eaten (one picked at random). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> ConsumeSounds;

	virtual void Execute(const FSpellExecutionContext& Context) const override;
};

/**
 * The Reap key (canon): pressing it asks for a mouse choice on the corpse under the crosshair. Left click casts
 * LeftClickSpell (instant, +5 Spirit), right click RightClickSpell (2 s cast, +20 % health). Never cast itself.
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTSpellEffect_ReapChoice : public UDTSpellEffect_Corpse
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Choice")
	TObjectPtr<USpellDefinition> LeftClickSpell;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Choice")
	TObjectPtr<USpellDefinition> RightClickSpell;

	/** Shown while the choice waits for a click. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Messages")
	FText PromptText;

	virtual void Execute(const FSpellExecutionContext& Context) const override;
};
