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

/** A fallen soldier of Caster's own army (canon: revived for RevivePercent of its raise cost). */
static bool IsOwnFallenSoldier(const AActor* Caster, const ADTEnemyCharacter* Corpse)
{
	return Caster && Corpse && Corpse->IsSoldier() && Corpse->GetCommander() == Caster;
}

/** Does raising Corpse need a free army place? A revived soldier still in the army keeps its own place. */
static bool NeedsFreeArmyPlace(const AActor* Caster, const ADTEnemyCharacter* Corpse, const UArmyComponent* Army)
{
	if (IsOwnFallenSoldier(Caster, Corpse) && Army && Army->IsMember(Corpse))
	{
		return false;
	}
	return true;
}

int32 UDTSpellEffect_Raise::GetRaiseCost(const AActor* Caster, const ADTEnemyCharacter* Corpse) const
{
	if (!Corpse)
	{
		return 0;
	}

	// Canon: by rank (Shadow 50, Asset 75, Ace 110, General 150), +GradeCostStep per S grade, -GradeCostStep per B grade.
	int64 RaiseCost = Cost.Get(Corpse->Rank);
	if (const UStatGradesComponent* Grades = Corpse->GetGrades())
	{
		const int32 NumS = Grades->CountGrade(EStatGrade::S);
		const int32 NumB = Grades->CountGrade(EStatGrade::B);
		RaiseCost += static_cast<int64>(GradeCostStep) * (NumS - NumB);
	}
	RaiseCost = FMath::Max<int64>(0, RaiseCost);

	// Canon: a fallen soldier of the player's army comes back for RevivePercent of its cost, rounded down.
	if (IsOwnFallenSoldier(Caster, Corpse))
	{
		RaiseCost = (RaiseCost * FMath::Clamp(RevivePercent, 0, 100)) / 100;
	}

	return static_cast<int32>(FMath::Min<int64>(RaiseCost, MAX_int32 - 1));
}

FText UDTSpellEffect_Raise::GetCostLine(const AActor* Caster, const ADTEnemyCharacter* Corpse) const
{
	if (!Corpse || CostLineText.IsEmpty())
	{
		return FText::GetEmpty();
	}
	FFormatNamedArguments Args;
	Args.Add(TEXT("Cost"), FText::AsNumber(GetRaiseCost(Caster, Corpse)));
	return FText::Format(CostLineText, Args);
}

int32 UDTSpellEffect_Raise::GetResourceCost(const AActor* Caster, const USpellDefinition* Spell) const
{
	// The price of the locked corpse; no corpse any more = cannot be paid, so the spell does not fire.
	const ADTEnemyCharacter* Corpse = GetLockedCorpse(Caster);
	return Corpse ? GetRaiseCost(Caster, Corpse) : MAX_int32;
}

bool UDTSpellEffect_Raise::CanTake(const AActor* Caster, const ADTEnemyCharacter* Corpse, FGameplayTag& OutReason, FText& OutMessage) const
{
	if (!Super::CanTake(Caster, Corpse, OutReason, OutMessage))
	{
		return false;
	}

	// Army place (a revived soldier still in the army keeps its own).
	const UArmyComponent* Army = UArmyComponent::FindArmy(Caster);
	if (NeedsFreeArmyPlace(Caster, Corpse, Army) && (!Army || Army->IsFull()))
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Max"), FText::AsNumber(Army ? Army->MaxMembers : 0));
		OutReason = DTGameplayTags::Fail_ArmyFull;
		OutMessage = FText::Format(ArmyFullText, Args);
		return false;
	}

	const int32 RaiseCost = GetRaiseCost(Caster, Corpse);
	const UResourcePoolComponent* Spirit = UResourcePoolComponent::FindPool(Caster, DTGameplayTags::Resource_Spirit);
	const int32 SpiritNow = Spirit ? Spirit->GetValue() : 0;
	const int32 SpiritMax = Spirit ? Spirit->GetMaxValue() : 0;
	const FText RankText = UEnum::GetDisplayValueAsText(Corpse->Rank);

	// The cap itself is too low for this corpse (designer, W2-GP-38: early Generals and Aces).
	if (RaiseCost > SpiritMax)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Rank"), RankText);
		Args.Add(TEXT("Cost"), FText::AsNumber(RaiseCost));
		Args.Add(TEXT("Max"), FText::AsNumber(SpiritMax));
		OutReason = DTGameplayTags::Fail_SpiritMaxTooLow;
		OutMessage = FText::Format(SpiritMaxTooLowText, Args);
		return false;
	}

	if (!Spirit || !Spirit->CanSpend(RaiseCost))
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Rank"), RankText);
		Args.Add(TEXT("Cost"), FText::AsNumber(RaiseCost));
		Args.Add(TEXT("Spirit"), FText::AsNumber(SpiritNow));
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

	UArmyComponent* Army = UArmyComponent::FindArmy(Caster);
	const bool bNeedsPlace = NeedsFreeArmyPlace(Caster, Corpse, Army);
	if (bNeedsPlace && (!Army || Army->IsFull()))
	{
		UE_LOG(LogDTCorpseSpell, Warning, TEXT("Raise fired but %s could not join the army (no army or no free place)."),
			*GetNameSafe(Corpse));
		return;
	}

	const FVector Where = Corpse->GetCorpseLocation();

	// Join the army first: the army gives the new member its place and command group, and the raise
	// builds the soldier look (light soldier mist) from that membership. Raising before joining left
	// the soldier with the wrong mist. If the army refuses, nothing is raised.
	if (bNeedsPlace && Army && !Army->AddMember(Corpse))
	{
		UE_LOG(LogDTCorpseSpell, Error, TEXT("Raise: the army refused %s after the place check; the corpse is not raised."),
			*GetNameSafe(Corpse));
		return;
	}

	// Canon look: rises by RiseHeight, levitates LevitateTime while the summon aura appears, then drops and fights.
	Corpse->BeginRaise(Caster, LevitateTime, RiseHeight);

	SpawnSystemAt(Caster, RiseSystem, Where, FRotator::ZeroRotator);
	PlayRandomSoundAt(Caster, RiseSounds, Where, CastVolume);
	PlayCastSoundOnFire(Context, Where);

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
