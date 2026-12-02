#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "VariantCatalog.generated.h"

class USpellDefinition;

/** One variant of a spell: what it is called, what it does, its colour, the player level that unlocks it. */
USTRUCT(BlueprintType)
struct VARIANTS_API FVariantInfo
{
	GENERATED_BODY()

	/** Unique id, saved in the player's loadout (e.g. "Deathbolt.Piercing"). Never rename a shipped id. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variant")
	FName Id;

	/** The spell this variant changes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variant")
	TObjectPtr<USpellDefinition> Spell;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variant")
	FText DisplayName;

	/** What it does, as shown on its card. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variant", meta = (MultiLine = "true"))
	FText Description;

	/** Its colour: the card, the gem on the bar, and later the tint of the spell's effect. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variant")
	FLinearColor Tint = FLinearColor(0.25f, 0.88f, 0.82f, 1.f);

	/** Player level that unlocks it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variant", meta = (ClampMin = "1"))
	int32 UnlockLevel = 1;
};

/** A spell as the loadout screen shows it: its group and the level that unlocks the spell itself. */
USTRUCT(BlueprintType)
struct VARIANTS_API FVariantSpellInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variant")
	TObjectPtr<USpellDefinition> Spell;

	/** Group of the spell (e.g. Fillers, Spenders, Army, Mastery). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variant")
	FName Category;

	/** Player level that unlocks the spell; its variants stay locked before it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variant", meta = (ClampMin = "1"))
	int32 UnlockLevel = 1;

	/** What the spell does without a variant, as shown on its base card. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variant", meta = (MultiLine = "true"))
	FText BaseDescription;
};

/**
 * Every spell variant of the game, and the variant slots the player level opens. Data only; the rules that use it are
 * in UVariantLoadoutLibrary.
 */
UCLASS(BlueprintType)
class VARIANTS_API UVariantCatalog : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants", meta = (TitleProperty = "Id"))
	TArray<FVariantInfo> Variants;

	/** The spells, their group and their unlock level. A spell not listed is open from level 1, in no group. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants")
	TArray<FVariantSpellInfo> Spells;

	/** One entry per variant slot: the player level that opens it, lowest first. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Variants")
	TArray<int32> SlotUnlockLevels;

	/** The variant with this id, or null. */
	const FVariantInfo* FindVariant(FName Id) const;

	/** The variants of a spell, in catalog order. */
	TArray<const FVariantInfo*> GetVariantsOf(const USpellDefinition* Spell) const;

	/** Number of variant slots open at this player level. */
	UFUNCTION(BlueprintPure, Category = "Variants")
	int32 GetOpenSlots(int32 PlayerLevel) const;

	/** Player level that unlocks the spell (1 when not listed). */
	UFUNCTION(BlueprintPure, Category = "Variants")
	int32 GetSpellUnlockLevel(const USpellDefinition* Spell) const;

	/** The group of the spell (None when not listed). */
	FName GetSpellCategory(const USpellDefinition* Spell) const;

	/** The spell's entry, or null when not listed. */
	const FVariantSpellInfo* FindSpell(const USpellDefinition* Spell) const;

	/** True when the player level unlocks both the variant and its spell. */
	bool IsUnlocked(const FVariantInfo& Variant, int32 PlayerLevel) const;
};
