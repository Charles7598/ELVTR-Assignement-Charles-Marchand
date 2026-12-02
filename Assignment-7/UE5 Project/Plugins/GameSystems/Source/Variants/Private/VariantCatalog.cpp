#include "VariantCatalog.h"
#include "SpellDefinition.h"

const FVariantInfo* UVariantCatalog::FindVariant(FName Id) const
{
	if (Id.IsNone())
	{
		return nullptr;
	}
	return Variants.FindByPredicate([Id](const FVariantInfo& Variant) { return Variant.Id == Id; });
}

TArray<const FVariantInfo*> UVariantCatalog::GetVariantsOf(const USpellDefinition* Spell) const
{
	TArray<const FVariantInfo*> Result;
	if (Spell)
	{
		for (const FVariantInfo& Variant : Variants)
		{
			if (Variant.Spell == Spell)
			{
				Result.Add(&Variant);
			}
		}
	}
	return Result;
}

int32 UVariantCatalog::GetOpenSlots(int32 PlayerLevel) const
{
	int32 Open = 0;
	for (const int32 Level : SlotUnlockLevels)
	{
		Open += Level <= PlayerLevel ? 1 : 0;
	}
	return Open;
}

int32 UVariantCatalog::GetSpellUnlockLevel(const USpellDefinition* Spell) const
{
	const FVariantSpellInfo* Info = Spells.FindByPredicate([Spell](const FVariantSpellInfo& Entry) { return Entry.Spell == Spell; });
	return Info ? FMath::Max(1, Info->UnlockLevel) : 1;
}

FName UVariantCatalog::GetSpellCategory(const USpellDefinition* Spell) const
{
	const FVariantSpellInfo* Info = Spells.FindByPredicate([Spell](const FVariantSpellInfo& Entry) { return Entry.Spell == Spell; });
	return Info ? Info->Category : NAME_None;
}

bool UVariantCatalog::IsUnlocked(const FVariantInfo& Variant, int32 PlayerLevel) const
{
	return Variant.UnlockLevel <= PlayerLevel && GetSpellUnlockLevel(Variant.Spell) <= PlayerLevel;
}

const FVariantSpellInfo* UVariantCatalog::FindSpell(const USpellDefinition* Spell) const
{
	return Spell ? Spells.FindByPredicate([Spell](const FVariantSpellInfo& Entry) { return Entry.Spell == Spell; }) : nullptr;
}
