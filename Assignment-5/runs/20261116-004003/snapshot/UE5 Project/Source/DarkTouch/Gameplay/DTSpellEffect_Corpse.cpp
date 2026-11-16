#include "DTSpellEffect_Corpse.h"
#include "ArmyComponent.h"
#include "DTCombatLibrary.h"
#include "DTEnemyCharacter.h"
#include "DTGameplayTags.h"
#include "DTPlayerCombatComponent.h"
#include "DTReapBuffComponent.h"
#include "GameFramework/Actor.h"
#include "HealthComponent.h"
#include "ResourcePoolComponent.h"
#include "SpellDefinition.h"
#include "StatGradesComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTCorpseSpell, Log, All);

int32 FDTRankValues::Get(EDTRank Rank) const
{
	switch (Rank)
	{
	case EDTRank::Asset: return Asset;
	case EDTRank::Ace: return Ace;
	case EDTRank::General: return General;
	default: return Shadow;
	}
}

// --- Corpse spells ---

ADTEnemyCharacter* UDTSpellEffect_Corpse::FindCorpse(const AActor* Caster) const
{
	return UDTCombatLibrary::FindAimedCorpse(Caster, Range, AimAngle, AimRadius);
}

bool UDTSpellEffect_Corpse::CanTake(const AActor* Caster, const ADTEnemyCharacter* Corpse, FGameplayTag& OutReason, FText& OutMessage) const
{
	if (!Caster || !Corpse || !Corpse->CanBeTakenAsCorpse())
	{
		OutReason = DTGameplayTags::Fail_NoCorpse;
		OutMessage = NoCorpseText;
		return false;
	}
	return true;
}

ADTEnemyCharacter* UDTSpellEffect_Corpse::GetLockedCorpse(const AActor* Caster)
{
	const UDTPlayerCombatComponent* Combat = Caster ? Caster->FindComponentByClass<UDTPlayerCombatComponent>() : nullptr;
	ADTEnemyCharacter* Corpse = Combat ? Combat->GetSpellTarget() : nullptr;
	return Corpse && Corpse->CanBeTakenAsCorpse() ? Corpse : nullptr;
}

int32 UDTSpellEffect_Corpse::GetResourceCost(const AActor* Caster, const USpellDefinition* Spell) const
{
	return GetLockedCorpse(Caster) ? Super::GetResourceCost(Caster, Spell) : MAX_int32;
}

// --- Raise ---

int32 UDTSpellEffect_Raise::GetRaiseCost(const AActor* Caster, const ADTEnemyCharacter* Corpse) const
{
	// [agent-gap] body removed before the Assignment 5 run: the agent writes it from the GDD
	return {};
}

FText UDTSpellEffect_Raise::GetCostLine(const AActor* Caster, const ADTEnemyCharacter* Corpse) const
{
	// [agent-gap] body removed before the Assignment 5 run: the agent writes it from the GDD
	return {};
}

int32 UDTSpellEffect_Raise::GetResourceCost(const AActor* Caster, const USpellDefinition* Spell) const
{
	// [agent-gap] body removed before the Assignment 5 run: the agent writes it from the GDD
	return {};
}

bool UDTSpellEffect_Raise::CanTake(const AActor* Caster, const ADTEnemyCharacter* Corpse, FGameplayTag& OutReason, FText& OutMessage) const
{
	// [agent-gap] body removed before the Assignment 5 run: the agent writes it from the GDD
	return {};
}

void UDTSpellEffect_Raise::Execute(const FSpellExecutionContext& Context) const
{
	// [agent-gap] body removed before the Assignment 5 run: the agent writes it from the GDD
}

// --- Reap ---

void UDTSpellEffect_Reap::Execute(const FSpellExecutionContext& Context) const
{
	AActor* Caster = Context.Caster;
	ADTEnemyCharacter* Corpse = GetLockedCorpse(Caster);
	if (!Caster || !Corpse)
	{
		UE_LOG(LogDTCorpseSpell, Warning, TEXT("Reap fired with no corpse to eat (it was taken meanwhile)."));
		return;
	}
	if (HealPercent > 0.f)
	{
		if (UHealthComponent* Health = Caster->FindComponentByClass<UHealthComponent>())
		{
			Health->Heal(static_cast<float>(Health->GetMaxHealth()) * HealPercent, Caster);
		}
	}
	if (BuffDuration > 0.f && BuffHealPerSecond > 0.f)
	{
		if (UDTReapBuffComponent* Buff = Caster->FindComponentByClass<UDTReapBuffComponent>())
		{
			Buff->StartBuff(BuffDuration, BuffHealPerSecond);
		}
	}
	const FVector Where = Corpse->GetCorpseLocation();
	SpawnSystemAt(Caster, ConsumeSystem, Where, FRotator::ZeroRotator);
	PlayRandomSoundAt(Caster, ConsumeSounds, Where, CastVolume);
	PlayCastSoundOnFire(Context, Where);
	Corpse->ConsumeCorpse();
	if (UDTPlayerCombatComponent* Combat = Caster->FindComponentByClass<UDTPlayerCombatComponent>())
	{
		Combat->SetSpellTarget(nullptr);
	}
}

// --- Reap choice ---

void UDTSpellEffect_ReapChoice::Execute(const FSpellExecutionContext& Context) const
{
	UE_LOG(LogDTCorpseSpell, Warning, TEXT("The Reap key spell is never cast itself: it asks for a left or right click."));
}
