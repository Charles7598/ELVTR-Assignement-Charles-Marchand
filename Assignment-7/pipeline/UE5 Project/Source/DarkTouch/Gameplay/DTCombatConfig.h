#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DTCombatConfig.generated.h"

class USpellDefinition;
class USoundBase;

/**
 * The player's combat rules: Souls and the Splinters procs (canon, 2026-10-29). One asset (DA_CombatConfig).
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTCombatConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Souls cap (canon: 6). Gain above it is lost. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Souls", meta = (ClampMin = "1"))
	int32 SoulsMax = 6;

	/** Souls at the start of a fight (and after a respawn). Not in canon: 0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Souls", meta = (ClampMin = "0"))
	int32 SoulsAtStart = 0;

	/** The Splinters spell: its charges are granted by procs, its hits roll the free spender. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Splinters")
	TObjectPtr<USpellDefinition> SplintersSpell;

	/** Chance (0..1) that a player hit other than Splinters grants a free, empowered Splinters charge (canon: 10%). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Splinters", meta = (ClampMin = "0", ClampMax = "1"))
	float SplintersProcChance = 0.1f;

	/** Same chance for the later ticks of a damage over time, after its first hit (canon: Rot's later ticks 1%). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Splinters", meta = (ClampMin = "0", ClampMax = "1"))
	float LaterTickProcChance = 0.01f;

	/** Splinters procs held at most (canon: 2, so both charges can be empowered). A proc beyond is lost. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Splinters", meta = (ClampMin = "0"))
	int32 MaxHeldSplintersProcs = 2;

	/** Damage multiplier of an empowered Splinters (canon: double). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Splinters", meta = (ClampMin = "1"))
	float EmpoweredDamageMultiplier = 2.f;

	/** Extra Souls an empowered Splinters gives (canon: 2 with a proc instead of 1, so +1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Splinters", meta = (ClampMin = "0"))
	int32 EmpoweredSoulsBonus = 1;

	/** Chance (0..1), per enemy hit by Splinters, that the next spender costs no Souls (canon: 5%). Only one is stored. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Splinters", meta = (ClampMin = "0", ClampMax = "1"))
	float FreeSpenderChancePerTarget = 0.05f;

	/** Played when a Splinters proc lands (one picked at random). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> SplintersProcSounds;

	/** Played when a free spender is stored (one picked at random). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> FreeSpenderSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0"))
	float ProcVolume = 1.f;

	/** Seconds between the player's death and the respawn at the start, at full health. PLACEHOLDER (no run end yet). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Death", meta = (ClampMin = "0", Units = "s"))
	float PlayerRespawnDelay = 3.f;

	/** Spirit cap at player level 1 (canon: 100; Rank Odds board, economy/spirit maxBase). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spirit", meta = (ClampMin = "0"))
	int32 SpiritMaxBase = 100;

	/** Spirit cap added per player level above 1 (canon: +20; maxPerLevel). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spirit", meta = (ClampMin = "0"))
	int32 SpiritMaxPerLevel = 20;

	/** Player level used for the Spirit cap until levels exist (1..15). PLACEHOLDER: no progression yet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spirit", meta = (ClampMin = "1", ClampMax = "15"))
	int32 PlayerLevel = 1;

	/** Spirit gained on entering a section (canon: 50; sectionEntry). The graybox counts as one section: given at start. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spirit", meta = (ClampMin = "0"))
	int32 SpiritOnSectionEntry = 50;

	/** Army places (canon: 10, all open from the start). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Army", meta = (ClampMin = "0"))
	int32 ArmySize = 10;

	/** Spirit cap for a player level: SpiritMaxBase + SpiritMaxPerLevel per level above 1 (380 at level 15). */
	int32 GetSpiritMax(int32 Level) const { return SpiritMaxBase + SpiritMaxPerLevel * FMath::Max(0, Level - 1); }
};
