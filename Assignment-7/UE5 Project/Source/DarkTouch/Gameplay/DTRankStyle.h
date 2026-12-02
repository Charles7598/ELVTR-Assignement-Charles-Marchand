#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "UIKitTypes.h"
#include "DTRankStyle.generated.h"

class UMaterialInterface;
class UNiagaraSystem;

/** Rank of a unit (canon: Shadow = 1, Asset = 2, Ace = 3, General = 4). */
UENUM(BlueprintType)
enum class EDTRank : uint8
{
	Shadow,
	Asset,
	Ace,
	General
};

/** How one rank's aura looks on a corpse (art direction: rank colours). */
USTRUCT(BlueprintType)
struct DARKTOUCH_API FDTRankAuraLook
{
	GENERATED_BODY()

	/** Colour of the glow along the corpse's outline and of its mist. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aura")
	FLinearColor AuraColor = FLinearColor::White;

	/** Thin edge at the very rim (Ace: silver around black; General: black around red). Same as AuraColor = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aura")
	FLinearColor EdgeColor = FLinearColor::White;

	/** Light given off by the glow (0 = a dark aura that only tints, as Ace's black). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aura", meta = (ClampMin = "0"))
	float Glow = 2.f;
};

/**
 * Corpse rank aura (designer, 2026-11-11, concept): a faint glow hugging the corpse's outline plus thin tongues of mist
 * curling up from it, in the rank's colour, weaker than a summon's aura. One asset (DA_RankStyle).
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTRankStyle : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranks")
	FDTRankAuraLook Shadow;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranks")
	FDTRankAuraLook Asset;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranks")
	FDTRankAuraLook Ace;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranks")
	FDTRankAuraLook General;

	/** Overlay material drawn over the corpse (parameters AuraColor, EdgeColor, Glow, Fade). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corpse Aura")
	TObjectPtr<UMaterialInterface> CorpseRimMaterial;

	/** Mist rising from the corpse (user parameters AuraColor, EdgeColor, Glow). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corpse Aura")
	TObjectPtr<UNiagaraSystem> CorpseMistSystem;

	/** Seconds after the death animation ends before the aura starts (the body settles first). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corpse Aura", meta = (ClampMin = "0", Units = "s"))
	float AuraDelay = 0.2f;

	/** Seconds for the aura to fade in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corpse Aura", meta = (ClampMin = "0", Units = "s"))
	float AuraFadeInTime = 1.f;

	/** The corpse under the crosshair (Raise, Reap) glows this much brighter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corpse Aura", meta = (ClampMin = "1"))
	float AimedGlowScale = 2.5f;

	/** Mist of a raised soldier once it has landed (designer, 2026-11-11: ten times fewer and smaller tongues than on
	 *  a corpse; the outline stays). It rises in the full corpse mist. Empty = the corpse mist. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Summon Aura")
	TObjectPtr<UNiagaraSystem> SummonMistSystem;

	/** A raised soldier keeps its rank aura, stronger (canon: the aura dominates the summon palette). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Summon Aura", meta = (ClampMin = "0"))
	float SummonGlowScale = 1.5f;

	/** Cold summon palette washed over the whole body (art direction: slate #5E6670). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Summon Aura")
	FLinearColor SummonTint = FLinearColor(0.11f, 0.13f, 0.16f);

	/** How much of the body the summon palette covers (0 = none, 1 = the body is fully the tint). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Summon Aura", meta = (ClampMin = "0", ClampMax = "1"))
	float SummonTintOpacity = 0.45f;

	/** Each rank above Shadow adds this to every stat of a soldier (canon: x(1 + (rank - 1) x 0.5): Shadow 1x, Asset
	 *  1.5x, Ace 2x, General 2.5x). Alive, all units of a type share the same stats. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranks", meta = (ClampMin = "0"))
	float StatBonusPerRank = 0.5f;

	/** Rank symbol left of a living mob's health bar, in the rank's colour (canon, shapes provisional). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Bar Symbol")
	EUIKitBadgeShape ShadowSymbol = EUIKitBadgeShape::Circle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Bar Symbol")
	EUIKitBadgeShape AssetSymbol = EUIKitBadgeShape::Rhombus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Bar Symbol")
	EUIKitBadgeShape AceSymbol = EUIKitBadgeShape::RoundedSquare;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Bar Symbol")
	EUIKitBadgeShape GeneralSymbol = EUIKitBadgeShape::Gem;

	EUIKitBadgeShape GetBarSymbol(EDTRank Rank) const;

	/** Corpse widget: height above the body, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corpse Widget", meta = (Units = "cm"))
	float CorpseInfoHeight = 90.f;

	const FDTRankAuraLook& GetLook(EDTRank Rank) const;

	/** The multiplier a rank gives every soldier stat. */
	float GetRankStatFactor(EDTRank Rank) const { return 1.f + static_cast<float>(static_cast<uint8>(Rank)) * StatBonusPerRank; }

	/** A colour that reads on screen for the rank's name (the aura, or its edge when the aura is dark, as Ace's). */
	FLinearColor GetRankTextColor(EDTRank Rank) const;
};
