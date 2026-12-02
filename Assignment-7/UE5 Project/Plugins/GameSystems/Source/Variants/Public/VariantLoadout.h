#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "VariantLoadout.generated.h"

class UVariantCatalog;
class USpellDefinition;

/** The player's variants between runs: what is equipped and which unlocked variants were already seen. Saved. */
USTRUCT(BlueprintType)
struct VARIANTS_API FVariantLoadout
{
	GENERATED_BODY()

	/** Equipped variant ids, in the order they took their slot. At most one per spell. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Variants")
	TArray<FName> Equipped;

	/** Variant ids the player has seen since they unlocked (no "new" badge any more). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Variants")
	TArray<FName> Seen;
};

/** What a click on a variant did. */
UENUM(BlueprintType)
enum class EVariantEquipResult : uint8
{
	/** Took a free slot. */
	Equipped,
	/** Took the place of the spell's other variant (no extra slot). */
	Replaced,
	/** Was equipped: now removed. */
	Removed,
	/** Its level (or its spell's) is not reached. */
	Locked,
	/** Every open slot is used and the spell had no variant equipped. */
	NoFreeSlot,
	/** No such variant in the catalog. */
	Unknown
};

/**
 * The rules of the variant loadout: one variant per spell at most, as many as the open slots, only unlocked ones;
 * a variant is "new" from its unlock until the player sees it.
 */
UCLASS()
class VARIANTS_API UVariantLoadoutLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Equips the variant, or removes it when it is equipped (see EVariantEquipResult). */
	UFUNCTION(BlueprintCallable, Category = "Variants")
	static EVariantEquipResult ToggleVariant(UPARAM(ref) FVariantLoadout& Loadout, const UVariantCatalog* Catalog, int32 PlayerLevel, FName VariantId);

	/** Removes the spell's variant (back to the base spell). True when one was equipped. */
	UFUNCTION(BlueprintCallable, Category = "Variants")
	static bool ClearSpell(UPARAM(ref) FVariantLoadout& Loadout, const UVariantCatalog* Catalog, const USpellDefinition* Spell);

	/** The spell's equipped variant id, or None. */
	UFUNCTION(BlueprintPure, Category = "Variants")
	static FName GetEquippedVariant(const FVariantLoadout& Loadout, const UVariantCatalog* Catalog, const USpellDefinition* Spell);

	/** True when the variant is unlocked and not yet seen. */
	UFUNCTION(BlueprintPure, Category = "Variants")
	static bool IsNew(const FVariantLoadout& Loadout, const UVariantCatalog* Catalog, int32 PlayerLevel, FName VariantId);

	/** True when one of the spell's variants is new. */
	UFUNCTION(BlueprintPure, Category = "Variants")
	static bool HasNewVariant(const FVariantLoadout& Loadout, const UVariantCatalog* Catalog, int32 PlayerLevel, const USpellDefinition* Spell);

	/** Marks the spell's unlocked variants as seen (the badge goes). True when one was new. */
	UFUNCTION(BlueprintCallable, Category = "Variants")
	static bool MarkSpellSeen(UPARAM(ref) FVariantLoadout& Loadout, const UVariantCatalog* Catalog, int32 PlayerLevel, const USpellDefinition* Spell);

	/** Marks every unlocked variant as seen (a new save starts with nothing new). */
	UFUNCTION(BlueprintCallable, Category = "Variants")
	static void MarkAllSeen(UPARAM(ref) FVariantLoadout& Loadout, const UVariantCatalog* Catalog, int32 PlayerLevel);

	/** Drops what the level no longer allows: unknown or locked variants, two on one spell, more than the open slots
	 *  (the last equipped go first). Returns how many were dropped. */
	UFUNCTION(BlueprintCallable, Category = "Variants")
	static int32 Prune(UPARAM(ref) FVariantLoadout& Loadout, const UVariantCatalog* Catalog, int32 PlayerLevel);
};
