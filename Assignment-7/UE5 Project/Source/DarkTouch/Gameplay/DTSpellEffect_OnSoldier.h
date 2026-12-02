#pragma once

#include "CoreMinimal.h"
#include "DTSpellEffect.h"
#include "GameplayTagContainer.h"
#include "DTSpellEffect_OnSoldier.generated.h"

class ADTEnemyCharacter;

/**
 * Base of the spells cast on one of the player's own soldiers (Swap, Hunger): the soldier under the crosshair within
 * Range, standing and fighting (not rising, not fallen), locked by the player when the spell is cast
 * (ADTPlayerCharacter::CastOnAimedSoldier). Every number lives in the asset.
 */
UCLASS(Abstract)
class DARKTOUCH_API UDTSpellEffect_OnSoldier : public UDTSpellEffect
{
	GENERATED_BODY()

public:
	/** How far the soldier may stand from the player, in cm. PROVISIONAL (not in the canon). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Targeting", meta = (ClampMin = "0", Units = "cm"))
	float Range = 3000.f;

	/** The soldier counts as aimed within this angle of the crosshair ray... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Targeting", meta = (ClampMin = "0", Units = "deg"))
	float AimAngle = 12.f;

	/** ...or within this distance of it, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Targeting", meta = (ClampMin = "0", Units = "cm"))
	float AimRadius = 150.f;

	/** Shown when none of the player's soldiers is under the crosshair within Range. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Messages")
	FText NoSoldierText;

	/** The soldier this spell would take now (under the crosshair, within Range), or null. */
	ADTEnemyCharacter* FindSoldier(const AActor* Caster) const;

	/** Can Caster cast this spell on Soldier now? If not, OutReason (Casting.Fail.*) and OutMessage say why. */
	virtual bool CanTake(const AActor* Caster, const ADTEnemyCharacter* Soldier, FGameplayTag& OutReason, FText& OutMessage) const;

	/** The soldier the caster locked for this spell, if it still stands. */
	static ADTEnemyCharacter* GetLockedSoldier(const AActor* Caster);
};
