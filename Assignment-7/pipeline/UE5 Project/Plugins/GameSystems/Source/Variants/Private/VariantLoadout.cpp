#include "VariantLoadout.h"
#include "VariantCatalog.h"

namespace VariantLoadoutLocal
{
	/** Index in Loadout.Equipped of the spell's variant, or INDEX_NONE. */
	int32 FindEquippedIndex(const FVariantLoadout& Loadout, const UVariantCatalog& Catalog, const USpellDefinition* Spell)
	{
		for (int32 Index = 0; Index < Loadout.Equipped.Num(); ++Index)
		{
			const FVariantInfo* Variant = Catalog.FindVariant(Loadout.Equipped[Index]);
			if (Variant && Variant->Spell == Spell)
			{
				return Index;
			}
		}
		return INDEX_NONE;
	}
}

EVariantEquipResult UVariantLoadoutLibrary::ToggleVariant(FVariantLoadout& Loadout, const UVariantCatalog* Catalog, int32 PlayerLevel, FName VariantId)
{
	const FVariantInfo* Variant = Catalog ? Catalog->FindVariant(VariantId) : nullptr;
	if (!Variant)
	{
		return EVariantEquipResult::Unknown;
	}
	if (Loadout.Equipped.Contains(VariantId))
	{
		Loadout.Equipped.Remove(VariantId);
		return EVariantEquipResult::Removed;
	}
	if (!Catalog->IsUnlocked(*Variant, PlayerLevel))
	{
		return EVariantEquipResult::Locked;
	}
	const int32 SameSpell = VariantLoadoutLocal::FindEquippedIndex(Loadout, *Catalog, Variant->Spell);
	if (SameSpell != INDEX_NONE)
	{
		Loadout.Equipped[SameSpell] = VariantId;
		return EVariantEquipResult::Replaced;
	}
	if (Loadout.Equipped.Num() >= Catalog->GetOpenSlots(PlayerLevel))
	{
		return EVariantEquipResult::NoFreeSlot;
	}
	Loadout.Equipped.Add(VariantId);
	return EVariantEquipResult::Equipped;
}

bool UVariantLoadoutLibrary::ClearSpell(FVariantLoadout& Loadout, const UVariantCatalog* Catalog, const USpellDefinition* Spell)
{
	const int32 Index = Catalog ? VariantLoadoutLocal::FindEquippedIndex(Loadout, *Catalog, Spell) : INDEX_NONE;
	if (Index == INDEX_NONE)
	{
		return false;
	}
	Loadout.Equipped.RemoveAt(Index);
	return true;
}

FName UVariantLoadoutLibrary::GetEquippedVariant(const FVariantLoadout& Loadout, const UVariantCatalog* Catalog, const USpellDefinition* Spell)
{
	const int32 Index = Catalog ? VariantLoadoutLocal::FindEquippedIndex(Loadout, *Catalog, Spell) : INDEX_NONE;
	return Index != INDEX_NONE ? Loadout.Equipped[Index] : NAME_None;
}

bool UVariantLoadoutLibrary::IsNew(const FVariantLoadout& Loadout, const UVariantCatalog* Catalog, int32 PlayerLevel, FName VariantId)
{
	const FVariantInfo* Variant = Catalog ? Catalog->FindVariant(VariantId) : nullptr;
	return Variant && Catalog->IsUnlocked(*Variant, PlayerLevel) && !Loadout.Seen.Contains(VariantId);
}

bool UVariantLoadoutLibrary::HasNewVariant(const FVariantLoadout& Loadout, const UVariantCatalog* Catalog, int32 PlayerLevel, const USpellDefinition* Spell)
{
	if (!Catalog)
	{
		return false;
	}
	for (const FVariantInfo* Variant : Catalog->GetVariantsOf(Spell))
	{
		if (IsNew(Loadout, Catalog, PlayerLevel, Variant->Id))
		{
			return true;
		}
	}
	return false;
}

bool UVariantLoadoutLibrary::MarkSpellSeen(FVariantLoadout& Loadout, const UVariantCatalog* Catalog, int32 PlayerLevel, const USpellDefinition* Spell)
{
	bool bHadNew = false;
	if (Catalog)
	{
		for (const FVariantInfo* Variant : Catalog->GetVariantsOf(Spell))
		{
			if (IsNew(Loadout, Catalog, PlayerLevel, Variant->Id))
			{
				Loadout.Seen.Add(Variant->Id);
				bHadNew = true;
			}
		}
	}
	return bHadNew;
}

void UVariantLoadoutLibrary::MarkAllSeen(FVariantLoadout& Loadout, const UVariantCatalog* Catalog, int32 PlayerLevel)
{
	if (Catalog)
	{
		for (const FVariantInfo& Variant : Catalog->Variants)
		{
			if (IsNew(Loadout, Catalog, PlayerLevel, Variant.Id))
			{
				Loadout.Seen.Add(Variant.Id);
			}
		}
	}
}

int32 UVariantLoadoutLibrary::Prune(FVariantLoadout& Loadout, const UVariantCatalog* Catalog, int32 PlayerLevel)
{
	const int32 Before = Loadout.Equipped.Num();
	if (!Catalog)
	{
		Loadout.Equipped.Reset();
		return Before;
	}
	TArray<FName> Kept;
	TSet<const USpellDefinition*> Spells;
	const int32 Open = Catalog->GetOpenSlots(PlayerLevel);
	for (const FName Id : Loadout.Equipped)
	{
		const FVariantInfo* Variant = Catalog->FindVariant(Id);
		if (!Variant || !Catalog->IsUnlocked(*Variant, PlayerLevel) || Spells.Contains(Variant->Spell) || Kept.Num() >= Open)
		{
			continue;
		}
		Spells.Add(Variant->Spell);
		Kept.Add(Id);
	}
	Loadout.Equipped = MoveTemp(Kept);
	return Before - Loadout.Equipped.Num();
}
