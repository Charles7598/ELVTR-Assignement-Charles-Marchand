#include "DTSpellEffect_Corpse.h"
#include "ArmyComponent.h"
#include "DTCombatLibrary.h"
#include "DTVariantLooks.h"
#include "DTEnemyCharacter.h"
#include "DTGameplayTags.h"
#include "DTPlayerCombatComponent.h"
#include "DTReapBuffComponent.h"
#include "DTStatusComponent.h"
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

/** True when Corpse is a fallen soldier of Caster's own army (a revive, not a new raise). */
static bool IsOwnFallenSoldier(const AActor* Caster, const ADTEnemyCharacter* Corpse)
{
	return Caster && Corpse && Corpse->IsSoldier() && Corpse->GetCommander() == Caster;
}

/** True when raising Corpse needs a free army place: it does not already hold one (a revive keeps its own). */
static bool NeedsArmyPlace(const UArmyComponent* Army, const ADTEnemyCharacter* Corpse)
{
	return !(Army && Corpse && Army->IsMember(Corpse));
}

int32 UDTSpellEffect_Raise::GetRaiseCost(const AActor* Caster, const ADTEnemyCharacter* Corpse) const
{
	if (!Corpse)
	{
		return 0;
	}

	// By rank, then each S grade adds the step and each B grade takes it off (never below 0).
	int32 RaiseCost = Cost.Get(Corpse->Rank);
	if (const UStatGradesComponent* Grades = Corpse->GetGrades())
	{
		const int32 NumS = Grades->CountGrade(EStatGrade::S);
		const int32 NumB = Grades->CountGrade(EStatGrade::B);
		RaiseCost += GradeCostStep * (NumS - NumB);
	}
	RaiseCost = FMath::Max(0, RaiseCost);

	// A fallen soldier of the caster's own army comes back for RevivePercent of it, rounded down.
	if (IsOwnFallenSoldier(Caster, Corpse))
	{
		const int64 Percent = FMath::Clamp(RevivePercent, 0, 100);
		RaiseCost = static_cast<int32>((static_cast<int64>(RaiseCost) * Percent) / 100);
	}
	return RaiseCost;
}

FText UDTSpellEffect_Raise::GetCostLine(const AActor* Caster, const ADTEnemyCharacter* Corpse) const
{
	if (!Corpse)
	{
		return FText::GetEmpty();
	}
	FFormatNamedArguments Args;
	Args.Add(TEXT("Cost"), FText::AsNumber(GetRaiseCost(Caster, Corpse)));
	return FText::Format(CostLineText, Args);
}

int32 UDTSpellEffect_Raise::GetResourceCost(const AActor* Caster, const USpellDefinition* Spell) const
{
	const ADTEnemyCharacter* Corpse = GetLockedCorpse(Caster);
	if (!Corpse)
	{
		// The locked corpse is gone (reaped, raised meanwhile): the spell cannot be paid, so it does not fire.
		return MAX_int32;
	}
	return GetRaiseCost(Caster, Corpse);
}

bool UDTSpellEffect_Raise::CanTake(const AActor* Caster, const ADTEnemyCharacter* Corpse, FGameplayTag& OutReason, FText& OutMessage) const
{
	if (!Super::CanTake(Caster, Corpse, OutReason, OutMessage))
	{
		return false;
	}
	// A soldier devoured by Feast can never rise again (its corpse can still be reaped).
	if (!Caster || !Corpse || !Corpse->CanBeRaised())
	{
		OutReason = DTGameplayTags::Fail_NoCorpse;
		OutMessage = NoCorpseText;
		return false;
	}

	// Army: a new soldier needs a free place; a revived one keeps its own.
	const UArmyComponent* Army = UArmyComponent::FindArmy(Caster);
	if (Army && NeedsArmyPlace(Army, Corpse) && Army->IsFull())
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Max"), FText::AsNumber(Army->MaxMembers));
		OutReason = DTGameplayTags::Fail_ArmyFull;
		OutMessage = FText::Format(ArmyFullText, Args);
		return false;
	}

	// Spirit: the cap first (it can never be afforded yet), then what is held now.
	const int32 RaiseCost = GetRaiseCost(Caster, Corpse);
	const UResourcePoolComponent* Spirit = UResourcePoolComponent::FindPool(Caster, DTGameplayTags::Resource_Spirit);
	const int32 Held = Spirit ? Spirit->GetValue() : 0;
	const FText RankText = UEnum::GetDisplayValueAsText(Corpse->Rank);

	if (Spirit && RaiseCost > Spirit->GetMaxValue())
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Rank"), RankText);
		Args.Add(TEXT("Cost"), FText::AsNumber(RaiseCost));
		Args.Add(TEXT("Max"), FText::AsNumber(Spirit->GetMaxValue()));
		OutReason = DTGameplayTags::Fail_SpiritMaxTooLow;
		OutMessage = FText::Format(SpiritMaxTooLowText, Args);
		return false;
	}
	if (RaiseCost > Held)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Rank"), RankText);
		Args.Add(TEXT("Cost"), FText::AsNumber(RaiseCost));
		Args.Add(TEXT("Spirit"), FText::AsNumber(Held));
		OutReason = DTGameplayTags::Fail_NotEnoughSpirit;
		OutMessage = FText::Format(NotEnoughSpiritText, Args);
		return false;
	}
	return true;
}

void UDTSpellEffect_Raise::Execute(const FSpellExecutionContext& Context) const
{
	AActor* Caster = Context.Caster;
	ADTEnemyCharacter* Corpse = GetLockedCorpse(Caster);
	if (!Caster || !Corpse)
	{
		UE_LOG(LogDTCorpseSpell, Warning, TEXT("Raise fired with no corpse to raise (it was taken meanwhile)."));
		return;
	}

	// The Spirit is paid by the caster's cost payer (GetResourceCost); here the corpse joins the army.
	UArmyComponent* Army = UArmyComponent::FindArmy(Caster);
	if (Army && NeedsArmyPlace(Army, Corpse))
	{
		if (!Army->AddMember(Corpse))
		{
			UE_LOG(LogDTCorpseSpell, Warning, TEXT("Raise fired but %s could not join the army (full)."), *GetNameSafe(Corpse));
			return;
		}
	}
	else if (!Army)
	{
		UE_LOG(LogDTCorpseSpell, Warning, TEXT("Raise: %s has no army component; %s rises without joining one."), *GetNameSafe(Caster), *GetNameSafe(Corpse));
	}

	// Effects where the body lies, before it starts to rise.
	const FVector Where = Corpse->GetCorpseLocation();
	SpawnSystemAt(Caster, RiseSystem.Get(), Where, FRotator::ZeroRotator);
	PlayRandomSoundAt(Caster, RiseSounds, Where, CastVolume);
	PlayCastSoundOnFire(Context, Where);

	Corpse->BeginRaise(Caster, LevitateTime, RiseHeight);

	if (UDTPlayerCombatComponent* Combat = Caster->FindComponentByClass<UDTPlayerCombatComponent>())
	{
		Combat->SetSpellTarget(nullptr);
	}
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
	// The army buff: the base heal, or the equipped Reap variant in its place.
	const bool bDamage = UDTCombatLibrary::HasVariant(Caster, DamageVariant);
	const bool bDefence = UDTCombatLibrary::HasVariant(Caster, DefenceVariant);
	const float HealRate = UDTCombatLibrary::HasVariant(Caster, RegenVariant) ? RegenHealPerSecond : ((bDamage || bDefence) ? 0.f : BuffHealPerSecond);
	if (BuffDuration > 0.f && HealRate > 0.f)
	{
		if (UDTReapBuffComponent* Buff = Caster->FindComponentByClass<UDTReapBuffComponent>())
		{
			Buff->StartBuff(BuffDuration, HealRate);
		}
	}
	const bool bRegen = UDTCombatLibrary::HasVariant(Caster, RegenVariant);
	if (BuffDuration > 0.f && (bDamage || bDefence || bRegen))
	{
		// The variant's ring under every soldier for the buff's time.
		const EDTVariantLook Look = bDamage ? EDTVariantLook::Empowered : (bDefence ? EDTVariantLook::Guarded : EDTVariantLook::Lifesteal);
		for (ADTEnemyCharacter* Soldier : UDTCombatLibrary::GatherSoldiersInRadius(Caster, Caster->GetActorLocation(), TNumericLimits<float>::Max()))
		{
			UDTVariantLookComponent::ShowRing(Soldier, Caster, Look, BuffDuration);
			if (bDamage)
			{
				if (UDTStatusComponent* Status = UDTStatusComponent::Get(Soldier, /*bCreate*/ true))
				{
					Status->SetStatus(EDTStatus::DamageDealt, DamageVariant, DamageDealtScale, BuffDuration);
				}
			}
			if (bDefence)
			{
				if (UHealthComponent* SoldierHealth = Soldier->GetHealth())
				{
					SoldierHealth->SetDamageTakenModifier(DefenceVariant, DefenceDamageTakenScale, BuffDuration);
				}
			}
		}
	}
	const FVector Where = Corpse->GetCorpseLocation();
	SpawnSystemAt(Caster, ConsumeSystem, Where, FRotator::ZeroRotator);
	UDTVariantLookStyle::AccentAny(Caster, { RegenVariant, DamageVariant, DefenceVariant }, Where);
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
