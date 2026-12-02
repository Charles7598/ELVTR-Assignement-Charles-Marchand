#include "DTPlayerCombatComponent.h"
#include "Engine/World.h"
#include "CastingComponent.h"
#include "DTCombatConfig.h"
#include "DTEnemyCharacter.h"
#include "DTSpellEffect.h"
#include "DTGameplayTags.h"
#include "DTProjectile.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "ResourcePoolComponent.h"
#include "SpellDefinition.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTCombat, Log, All);

UDTPlayerCombatComponent::UDTPlayerCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	Random.GenerateNewSeed();
}

void UDTPlayerCombatComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!Config)
	{
		UE_LOG(LogDTCombat, Error, TEXT("%s: no combat config (DA_CombatConfig): Souls and procs are off."), *GetNameSafe(GetOwner()));
	}
	if (!Souls || !Casting || !Spirit)
	{
		AActor* Owner = GetOwner();
		Setup(Souls ? Souls.Get() : UResourcePoolComponent::FindPool(Owner, DTGameplayTags::Resource_Souls),
			Casting ? Casting.Get() : (Owner ? Owner->FindComponentByClass<UCastingComponent>() : nullptr),
			Spirit ? Spirit.Get() : UResourcePoolComponent::FindPool(Owner, DTGameplayTags::Resource_Spirit));
	}
	ResetCombat();
}

void UDTPlayerCombatComponent::Setup(UResourcePoolComponent* InSouls, UCastingComponent* InCasting, UResourcePoolComponent* InSpirit)
{
	Souls = InSouls;
	Casting = InCasting;
	Spirit = InSpirit;
	if (Souls && Config)
	{
		Souls->SetMaxValue(Config->SoulsMax);
	}
	if (Spirit && Config)
	{
		Spirit->SetMaxValue(Config->GetSpiritMax(Config->PlayerLevel));
	}
}

void UDTPlayerCombatComponent::SetSpellTarget(ADTEnemyCharacter* Corpse)
{
	SpellTarget = Corpse;
}

ADTEnemyCharacter* UDTPlayerCombatComponent::GetSpellTarget() const
{
	return SpellTarget.Get();
}

int32 UDTPlayerCombatComponent::GetSpirit() const
{
	return Spirit ? Spirit->GetValue() : 0;
}

int32 UDTPlayerCombatComponent::GetCastCost(const USpellDefinition* Spell) const
{
	if (!Spell)
	{
		return 0;
	}
	const UDTSpellEffect* Effect = Cast<UDTSpellEffect>(Spell->Effect);
	return Effect ? Effect->GetResourceCost(GetOwner(), Spell) : Spell->ResourceCost;
}

void UDTPlayerCombatComponent::ResetCombat()
{
	if (Souls && Config)
	{
		Souls->SetMaxValue(Config->SoulsMax);
		Souls->SetValue(Config->SoulsAtStart);
	}
	// The graybox is one section: its entry gain is the Spirit at start (canon: +50 on entering a section).
	if (Spirit && Config)
	{
		Spirit->SetMaxValue(Config->GetSpiritMax(Config->PlayerLevel));
		Spirit->SetValue(Config->SpiritOnSectionEntry);
	}
	SpellTarget.Reset();
	if (EmpoweredSplinters != 0)
	{
		EmpoweredSplinters = 0;
		OnEmpoweredChargesChanged.Broadcast(EmpoweredSplinters);
	}
	SetFreeSpender(false);
	bLastSplintersEmpowered = false;
}

int32 UDTPlayerCombatComponent::GetSouls() const
{
	return Souls ? Souls->GetValue() : 0;
}

const USpellDefinition* UDTPlayerCombatComponent::GetSplintersSpell() const
{
	return Config ? Config->SplintersSpell.Get() : nullptr;
}

bool UDTPlayerCombatComponent::IsSplinters(const USpellDefinition* Spell) const
{
	const USpellDefinition* Splinters = GetSplintersSpell();
	return Spell && Splinters && Spell == Splinters;
}

// --- Souls ---

bool UDTPlayerCombatComponent::CanPayCastCost(const USpellDefinition* Spell) const
{
	if (!Spell)
	{
		return true;
	}
	// Spirit: what the effect prices it now (Raise: the corpse's rank; MAX_int32 = its corpse is gone).
	if (Spell->ResourceTag == DTGameplayTags::Resource_Spirit)
	{
		const int32 Cost = GetCastCost(Spell);
		return Cost <= 0 || (Spirit && Spirit->CanSpend(Cost));
	}
	if (Spell->ResourceCost <= 0)
	{
		return true;
	}
	if (Spell->ResourceTag != DTGameplayTags::Resource_Souls)
	{
		return false; // Not a resource the player has.
	}
	// Rule: a stored free spender pays the next spender in full.
	return bFreeSpender || (Souls && Souls->CanSpend(Spell->ResourceCost));
}

void UDTPlayerCombatComponent::PayCastCost(const USpellDefinition* Spell)
{
	if (Spell && Spell->ResourceTag == DTGameplayTags::Resource_Spirit)
	{
		const int32 Cost = GetCastCost(Spell);
		if (Spirit && Cost > 0)
		{
			Spirit->Spend(Cost); // A free spender never pays Spirit: it is a Souls proc.
		}
		return;
	}
	if (!Spell || Spell->ResourceCost <= 0 || Spell->ResourceTag != DTGameplayTags::Resource_Souls)
	{
		return;
	}
	if (bFreeSpender)
	{
		SetFreeSpender(false);
		return;
	}
	if (Souls)
	{
		Souls->Spend(Spell->ResourceCost);
	}
}

void UDTPlayerCombatComponent::GainCastResource(const USpellDefinition* Spell)
{
	// Rule (designer, 2026-11-08): firing gives no Soul; a spell that hits nobody generates no Soul. See GainSoulsOnHit.
	// Spirit is given when the spell fires (canon: Reap left click +5), never above the cap.
	if (Spell && Spirit && Spell->ResourceTag == DTGameplayTags::Resource_Spirit && Spell->ResourceGain > 0)
	{
		Spirit->Add(Spell->ResourceGain);
	}
}

void UDTPlayerCombatComponent::GainSoulsOnHit(const USpellDefinition* Spell)
{
	if (!Spell || !Souls || Spell->ResourceTag != DTGameplayTags::Resource_Souls)
	{
		return;
	}
	int32 Gain = Spell->ResourceGain;
	// Rule: an empowered Splinters gives 2 Souls instead of 1.
	if (IsSplinters(Spell) && bLastSplintersEmpowered && Config)
	{
		Gain += Config->EmpoweredSoulsBonus;
	}
	bLastSplintersEmpowered = false;
	Souls->Add(Gain); // Never above the cap.
}

// --- Procs ---

void UDTPlayerCombatComponent::NotifySpellHit(const USpellDefinition* Spell, AActor* Target, bool bLaterTick)
{
	if (!Config || !Spell)
	{
		return;
	}
	if (IsSplinters(Spell))
	{
		// Rule: each enemy hit by Splinters may store a free spender (only one is stored).
		if (!bFreeSpender && Random.FRand() < Config->FreeSpenderChancePerTarget)
		{
			SetFreeSpender(true);
		}
		return; // Splinters' own hits never proc Splinters.
	}
	if (Random.FRand() < (bLaterTick ? Config->LaterTickProcChance : Config->SplintersProcChance))
	{
		GrantSplintersProc();
	}
}

void UDTPlayerCombatComponent::GrantSplintersProc()
{
	if (!Config)
	{
		return;
	}
	// Rule: at most MaxHeldSplintersProcs held; a proc beyond is lost.
	if (EmpoweredSplinters >= Config->MaxHeldSplintersProcs)
	{
		return;
	}
	++EmpoweredSplinters;
	// The proc grants a charge; with charges full it empowers an existing one.
	if (Casting && Config->SplintersSpell)
	{
		Casting->AddCharge(Config->SplintersSpell);
	}
	PlayRandomSound(Config->SplintersProcSounds);
	OnSplintersProc.Broadcast(EmpoweredSplinters);
	OnEmpoweredChargesChanged.Broadcast(EmpoweredSplinters);
}

float UDTPlayerCombatComponent::ConsumeSplintersEmpower()
{
	bLastSplintersEmpowered = false;
	if (!Config || EmpoweredSplinters <= 0)
	{
		return 1.f;
	}
	--EmpoweredSplinters;
	bLastSplintersEmpowered = true;
	OnEmpoweredChargesChanged.Broadcast(EmpoweredSplinters);
	return Config->EmpoweredDamageMultiplier;
}

void UDTPlayerCombatComponent::SetFreeSpender(bool bValue)
{
	if (bFreeSpender == bValue)
	{
		return;
	}
	bFreeSpender = bValue;
	if (bValue && Config)
	{
		PlayRandomSound(Config->FreeSpenderSounds);
	}
	OnFreeSpenderChanged.Broadcast(bFreeSpender);
}

void UDTPlayerCombatComponent::PlayRandomSound(const TArray<TObjectPtr<USoundBase>>& Sounds) const
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->GetWorld() || !Config)
	{
		return;
	}
	if (USoundBase* Sound = ADTProjectile::PickRandomSound(Sounds))
	{
		UGameplayStatics::PlaySound2D(Owner, Sound, Config->ProcVolume);
	}
}

void UDTPlayerCombatComponent::GainSouls(int32 Amount)
{
	if (Souls && Amount > 0)
	{
		Souls->Add(Amount); // Never above the cap.
	}
}

int32 UDTPlayerCombatComponent::TakeStacksAndAddOne(FName Source, float Window)
{
	const UWorld* World = GetWorld();
	const double Now = World ? World->GetTimeSeconds() : 0.0;
	TPair<int32, double>& Entry = Stacks.FindOrAdd(Source, TPair<int32, double>(0, -1.0e9));
	const int32 Held = (Now - Entry.Value) <= Window ? Entry.Key : 0;
	Entry.Key = Held + 1;
	Entry.Value = Now;
	return Held;
}
