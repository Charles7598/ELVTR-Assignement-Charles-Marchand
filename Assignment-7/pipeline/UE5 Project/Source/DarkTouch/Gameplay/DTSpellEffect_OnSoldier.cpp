#include "DTSpellEffect_OnSoldier.h"
#include "DTCombatLibrary.h"
#include "DTEnemyCharacter.h"
#include "DTGameplayTags.h"
#include "DTPlayerCombatComponent.h"

ADTEnemyCharacter* UDTSpellEffect_OnSoldier::FindSoldier(const AActor* Caster) const
{
	return UDTCombatLibrary::FindAimedSoldier(Caster, Range, AimAngle, AimRadius);
}

bool UDTSpellEffect_OnSoldier::CanTake(const AActor* Caster, const ADTEnemyCharacter* Soldier, FGameplayTag& OutReason, FText& OutMessage) const
{
	if (!UDTCombatLibrary::IsStandingSoldierOf(Soldier, Caster))
	{
		OutReason = DTGameplayTags::Fail_NoSoldier;
		OutMessage = NoSoldierText;
		return false;
	}
	return true;
}

ADTEnemyCharacter* UDTSpellEffect_OnSoldier::GetLockedSoldier(const AActor* Caster)
{
	const UDTPlayerCombatComponent* Combat = Caster ? Caster->FindComponentByClass<UDTPlayerCombatComponent>() : nullptr;
	ADTEnemyCharacter* Soldier = Combat ? Combat->GetSpellTarget() : nullptr;
	return UDTCombatLibrary::IsStandingSoldierOf(Soldier, Caster) ? Soldier : nullptr;
}
