#include "DTRotCurseComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DTCombatLibrary.h"
#include "DTVariantLooks.h"
#include "DTBeamFlash.h"
#include "DTStatusComponent.h"
#include "DTSpellEffect_Rot.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

namespace DTRotLocal
{
	const FName OriginParam(TEXT("Origin"));
	const FName ReachParam(TEXT("Reach"));
	const FName PulseParam(TEXT("Pulse"));
}

UDTRotCurseComponent::UDTRotCurseComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

UDTRotCurseComponent* UDTRotCurseComponent::Find(const AActor* Actor)
{
	return Actor ? Actor->FindComponentByClass<UDTRotCurseComponent>() : nullptr;
}

UDTRotCurseComponent* UDTRotCurseComponent::Apply(AActor* Target, AActor* Caster, const UDTSpellEffect_Rot* Effect, const USpellDefinition* Spell, const FVector& Strike)
{
	if (!Target || !Effect || !UDTCombatLibrary::IsAlive(Target))
	{
		return nullptr;
	}
	// Weakening Rot: the cursed enemy deals less damage for as long as the curse lasts (a recast refreshes both).
	if (UDTCombatLibrary::HasVariant(Caster, Effect->WeakeningVariant))
	{
		if (UDTStatusComponent* Status = UDTStatusComponent::Get(Target, /*bCreate*/ true))
		{
			Status->SetStatus(EDTStatus::DamageDealt, Effect->WeakeningVariant, Effect->WeakeningDamageScale, Effect->Duration);
		}
		UDTVariantLookComponent::ShowRing(Target, Caster, EDTVariantLook::Weakened, Effect->Duration);
	}
	UDTRotCurseComponent* Curse = Find(Target);
	if (Curse && !Curse->bFinished)
	{
		// Canon: casting it again brings the curse back to its full duration; it never stacks.
		Curse->Caster = Caster;
		Curse->Spell = Spell;
		Curse->TicksLeft = FMath::Max(1, FMath::RoundToInt(Effect->Duration / Effect->TickInterval));
		Curse->bFirstHitPending = true;
		return Curse;
	}
	if (Curse)
	{
		Curse->ClearLook();
		Curse->DestroyComponent();
	}
	Curse = NewObject<UDTRotCurseComponent>(Target);
	if (!Curse)
	{
		return nullptr;
	}
	Curse->RegisterComponent();
	Curse->Start(Caster, Effect, Spell, Strike);
	return Curse;
}

void UDTRotCurseComponent::Start(AActor* InCaster, const UDTSpellEffect_Rot* InEffect, const USpellDefinition* InSpell, const FVector& Strike)
{
	Caster = InCaster;
	Effect = InEffect;
	Spell = InSpell;
	TicksLeft = FMath::Max(1, FMath::RoundToInt(Effect->Duration / Effect->TickInterval));
	UntilNextTick = Effect->TickInterval;
	SincePulse = Effect->PulseTime;

	Body = UDTCombatLibrary::FindVisibleSkin(GetOwner());
	if (!Body)
	{
		return; // A curse on a body we cannot see still ticks.
	}
	StrikeLocal = Body->GetComponentTransform().InverseTransformPosition(Strike);
	// The veins: an overlay drawn over the body, if nothing else is drawn over it (a living enemy has none).
	if (Effect->VeinMaterial && !Body->GetOverlayMaterial())
	{
		Veins = UMaterialInstanceDynamic::Create(Effect->VeinMaterial, this);
		Body->SetOverlayMaterial(Veins);
		Veins->SetScalarParameterValue(DTRotLocal::ReachParam, 0.f);
		Veins->SetScalarParameterValue(DTRotLocal::PulseParam, 0.f);
		Veins->SetVectorParameterValue(DTRotLocal::OriginParam, FLinearColor(Strike));
	}
	Mist = SpawnSmoke(Effect->MistSystem);
	// Designer, 2026-11-13: the first strike shows as a spike of smoke off the body (no burst).
	StrikeSmoke = SpawnSmoke(Effect->StrikeSmokeSystem);
}

UNiagaraComponent* UDTRotCurseComponent::SpawnSmoke(UNiagaraSystem* System) const
{
	if (!System || !Body || !Effect)
	{
		return nullptr;
	}
	UNiagaraComponent* Smoke = UNiagaraFunctionLibrary::SpawnSystemAttached(System, Body, NAME_None, FVector::ZeroVector, FRotator::ZeroRotator,
		EAttachLocation::KeepRelativeOffset, /*bAutoDestroy*/ true);
	if (Smoke)
	{
		for (const TPair<FName, FLinearColor>& Color : Effect->MistColors)
		{
			Smoke->SetVariableLinearColor(Color.Key, Color.Value);
		}
		for (const TPair<FName, float>& Value : Effect->MistFloats)
		{
			Smoke->SetVariableFloat(Value.Key, Value.Value);
		}
	}
	return Smoke;
}

FVector UDTRotCurseComponent::GetStrikeWorld() const
{
	return Body ? Body->GetComponentTransform().TransformPosition(StrikeLocal) : (GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector);
}

void UDTRotCurseComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!Effect)
	{
		DestroyComponent();
		return;
	}
	if (!bFinished && !UDTCombatLibrary::IsAlive(GetOwner()))
	{
		// Contagion: the curse jumps to the nearest enemy, at full duration.
		AActor* CurseCaster = Caster.Get();
		if (CurseCaster && UDTCombatLibrary::HasVariant(CurseCaster, Effect->ContagionVariant))
		{
			if (AActor* Next = UDTCombatLibrary::FindNearestEnemy(CurseCaster, GetOwner()->GetActorLocation(), Effect->ContagionRadius, GetOwner()))
			{
				// The thread jumps from the dead to the next one, in the variant's look.
				ADTBeamFlash::Show(GetWorld(), GetOwner()->GetActorLocation(), Next->GetActorLocation(), Effect->ThreadMesh, Effect->ThreadMaterial, Effect->ThreadWidth, Effect->ThreadTime * 2.f);
				UDTVariantLookStyle::Accent(CurseCaster, Effect->ContagionVariant, Next->GetActorLocation());
				Apply(Next, CurseCaster, Effect, Spell, Next->GetActorLocation());
			}
		}
		Finish(/*bAtOnce*/ true);
		return;
	}
	SinceApplied += DeltaTime;
	SincePulse += DeltaTime;
	if (StrikeSmoke && SinceApplied >= Effect->StrikeSmokeTime)
	{
		StrikeSmoke->Deactivate(); // Stops spawning; the spike thins out by itself.
		StrikeSmoke = nullptr;
	}
	if (!bFinished)
	{
		UntilNextTick -= DeltaTime;
		while (UntilNextTick <= KINDA_SMALL_NUMBER && TicksLeft > 0 && !bFinished)
		{
			UntilNextTick += Effect->TickInterval;
			DealTick();
		}
		if (!bFinished && TicksLeft <= 0)
		{
			Finish(/*bAtOnce*/ false);
		}
	}
	else
	{
		SinceFinished += DeltaTime;
		if (SinceFinished >= Effect->FadeOutTime)
		{
			ClearLook();
			DestroyComponent();
			return;
		}
	}
	if (Veins)
	{
		const float Spread = Effect->SpreadTime > 0.f ? FMath::Clamp(SinceApplied / Effect->SpreadTime, 0.f, 1.f) : 1.f;
		const float Fade = bFinished && Effect->FadeOutTime > 0.f ? 1.f - FMath::Clamp(SinceFinished / Effect->FadeOutTime, 0.f, 1.f) : 1.f;
		const float Pulse = Effect->PulseTime > 0.f ? 1.f - FMath::Clamp(SincePulse / Effect->PulseTime, 0.f, 1.f) : 0.f;
		Veins->SetVectorParameterValue(DTRotLocal::OriginParam, FLinearColor(GetStrikeWorld()));
		Veins->SetScalarParameterValue(DTRotLocal::ReachParam, Effect->VeinReach * FMath::InterpEaseOut(0.f, 1.f, Spread, 2.f) * Fade);
		Veins->SetScalarParameterValue(DTRotLocal::PulseParam, Pulse);
	}
}

void UDTRotCurseComponent::DealTick()
{
	AActor* Target = GetOwner();
	--TicksLeft;
	// Canon: the first hit rolls the usual Splinters proc chance, the later ticks a lower one.
	const bool bLaterTick = !bFirstHitPending;
	bFirstHitPending = false;
	if (!UDTCombatLibrary::DealSpellDamage(Caster.Get(), Target, Effect->TickDamage, Spell, Caster.Get(), bLaterTick))
	{
		Finish(/*bAtOnce*/ !UDTCombatLibrary::IsAlive(Target));
		return;
	}
	++TicksDealt;
	SincePulse = 0.f;
	const FVector Strike = GetStrikeWorld();
	if (Effect->PulseSystem)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Effect->PulseSystem, Strike, FRotator::ZeroRotator);
	}
	Effect->PlaySoundAt(this, Effect->TickSounds, Strike, Effect->TickVolume);
	if (!UDTCombatLibrary::IsAlive(Target))
	{
		Finish(/*bAtOnce*/ true);
	}
}

void UDTRotCurseComponent::Finish(bool bAtOnce)
{
	bFinished = true;
	TicksLeft = 0;
	SinceFinished = 0.f;
	if (Mist)
	{
		Mist->Deactivate(); // Stops spawning; the smoke left thins out by itself.
		Mist = nullptr;
	}
	if (bAtOnce)
	{
		ClearLook();
		DestroyComponent();
	}
}

void UDTRotCurseComponent::ClearLook()
{
	if (Body && Veins && Body->GetOverlayMaterial() == Veins)
	{
		Body->SetOverlayMaterial(nullptr);
	}
	Veins = nullptr;
	for (TObjectPtr<UNiagaraComponent>* Smoke : { &Mist, &StrikeSmoke })
	{
		if (*Smoke)
		{
			(*Smoke)->Deactivate();
			*Smoke = nullptr;
		}
	}
}

void UDTRotCurseComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearLook();
	Super::EndPlay(EndPlayReason);
}
