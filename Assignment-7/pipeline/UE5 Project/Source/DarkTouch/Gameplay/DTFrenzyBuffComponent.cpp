#include "DTFrenzyBuffComponent.h"
#include "DTCombatLibrary.h"
#include "DTEnemyCharacter.h"
#include "DTRankStyle.h"
#include "DTProjectile.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "DTSpellEffect_Frenzy.h"
#include "NiagaraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTFrenzy, Log, All);

namespace DTFrenzyLocal
{
	const FName Intensity(TEXT("Intensity"));
	const FName FillOpacity(TEXT("FillOpacity"));
}

UDTFrenzyBuffComponent::UDTFrenzyBuffComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

UDTFrenzyBuffComponent* UDTFrenzyBuffComponent::Apply(ADTEnemyCharacter* Soldier, const UDTSpellEffect_Frenzy* Effect, float Delay, float BonusOverride)
{
	if (!Soldier || !Effect)
	{
		return nullptr;
	}
	UDTFrenzyBuffComponent* Buff = Soldier->FindComponentByClass<UDTFrenzyBuffComponent>();
	if (!Buff)
	{
		Buff = NewObject<UDTFrenzyBuffComponent>(Soldier, NAME_None, RF_Transient);
		if (!Buff)
		{
			return nullptr;
		}
		Buff->RegisterComponent();
	}
	Buff->Start(Effect, Delay, BonusOverride);
	return Buff;
}

void UDTFrenzyBuffComponent::Start(const UDTSpellEffect_Frenzy* InEffect, float Delay, float BonusOverride)
{
	ADTEnemyCharacter* Soldier = Cast<ADTEnemyCharacter>(GetOwner());
	if (!Soldier || !InEffect)
	{
		return;
	}
	Effect = InEffect;
	TimeLeft = Effect->Duration;
	// The rule starts with the cast; the look waits for the wave (a restart keeps the look already shown).
	// Focused Frenzy gives its one soldier a bigger bonus (BonusOverride) on both.
	Soldier->SetCombatBuff(1.f + (BonusOverride >= 0.f ? BonusOverride : Effect->DamageBonus), 1.f + (BonusOverride >= 0.f ? BonusOverride : Effect->AttackSpeedBonus));
	if (!bLookShown)
	{
		LookDelay = FMath::Max(0.f, Delay);
		if (LookDelay <= 0.f)
		{
			ShowLook();
		}
	}
	SetComponentTickEnabled(true);
	UE_LOG(LogDTFrenzy, Log, TEXT("%s rages for %.1f s (damage x%.2f, attack speed x%.2f)."), *Soldier->GetName(), TimeLeft,
		Soldier->GetBuffDamageScale(), Soldier->GetAttackRateScale());
}

void UDTFrenzyBuffComponent::ShowLook()
{
	ADTEnemyCharacter* Soldier = Cast<ADTEnemyCharacter>(GetOwner());
	if (!Soldier || !Effect || bLookShown)
	{
		return;
	}
	bLookShown = true;
	Fade = 0.f;
	FLinearColor AuraColor = FLinearColor::White;
	FLinearColor EdgeColor = FLinearColor::White;
	if (Soldier->RankStyle)
	{
		const FDTRankAuraLook& Look = Soldier->RankStyle->GetLook(Soldier->Rank);
		AuraColor = Look.AuraColor;
		EdgeColor = Look.EdgeColor;
	}
	// The raging aura: on the body the player sees, in the soldier's own rank colours.
	USkeletalMeshComponent* Body = UDTCombatLibrary::FindVisibleBody(Soldier);
	if (Effect->AuraSystem && Body)
	{
		Aura = NewObject<UNiagaraComponent>(Soldier, NAME_None, RF_Transient);
		if (Aura)
		{
			Aura->SetAsset(Effect->AuraSystem);
			Aura->SetupAttachment(Body);
			Aura->SetAutoActivate(false);
			Aura->RegisterComponent();
			Aura->SetVariableLinearColor(TEXT("AuraColor"), AuraColor);
			Aura->SetVariableLinearColor(TEXT("EdgeColor"), EdgeColor);
			Aura->SetVariableFloat(TEXT("Glow"), Effect->AuraGlow);
			Aura->SetVariableFloat(TEXT("Fade"), 0.f);
			Aura->Activate(/*bReset*/ true);
		}
	}
	// The red circle at its feet, following it.
	UCapsuleComponent* Capsule = Soldier->GetCapsuleComponent();
	if (Effect->CircleMaterial && Capsule)
	{
		CircleMaterial = UMaterialInstanceDynamic::Create(Effect->CircleMaterial, this);
		Circle = NewObject<UDecalComponent>(Soldier, NAME_None, RF_Transient);
		if (Circle && CircleMaterial)
		{
			CircleMaterial->GetScalarParameterValue(DTFrenzyLocal::Intensity, CircleIntensity);
			CircleMaterial->GetScalarParameterValue(DTFrenzyLocal::FillOpacity, CircleFill);
			Circle->SetDecalMaterial(CircleMaterial);
			Circle->DecalSize = FVector(100.f, Effect->CircleRadius, Effect->CircleRadius);
			Circle->SetupAttachment(Capsule);
			Circle->SetUsingAbsoluteRotation(true);
			Circle->SetRelativeLocation(FVector(0.f, 0.f, -Capsule->GetScaledCapsuleHalfHeight()));
			Circle->SetWorldRotation(FRotator(-90.f, 0.f, 0.f));
			Circle->RegisterComponent();
		}
	}
	SetLookFade(0.f);
	if (USoundBase* Sound = ADTProjectile::PickRandomSound(Effect->RageSounds))
	{
		UGameplayStatics::PlaySoundAtLocation(Soldier, Sound, Soldier->GetActorLocation(), Effect->RageVolume);
	}
}

void UDTFrenzyBuffComponent::SetLookFade(float InFade)
{
	Fade = FMath::Clamp(InFade, 0.f, 1.f);
	if (Aura)
	{
		Aura->SetVariableFloat(TEXT("Fade"), Fade);
	}
	if (CircleMaterial)
	{
		CircleMaterial->SetScalarParameterValue(DTFrenzyLocal::Intensity, CircleIntensity * Fade);
		CircleMaterial->SetScalarParameterValue(DTFrenzyLocal::FillOpacity, CircleFill * Fade);
	}
}

void UDTFrenzyBuffComponent::AdvanceTime(float DeltaSeconds)
{
	const ADTEnemyCharacter* Soldier = Cast<ADTEnemyCharacter>(GetOwner());
	if (!Effect || !Soldier)
	{
		return;
	}
	const float FadeStep = Effect->FadeTime > KINDA_SMALL_NUMBER ? DeltaSeconds / Effect->FadeTime : 1.f;
	if (TimeLeft > 0.f)
	{
		// Rule: the rage ends with its time, or at once when the soldier falls or leaves the army.
		if (Soldier->IsDead() || !Soldier->IsSoldier())
		{
			TimeLeft = 0.f;
			EndRage();
			ClearLook();
			DestroyComponent();
			return;
		}
		if (!bLookShown && LookDelay > 0.f)
		{
			LookDelay -= DeltaSeconds;
			if (LookDelay <= 0.f)
			{
				ShowLook();
			}
		}
		if (bLookShown)
		{
			SetLookFade(Fade + FadeStep);
		}
		TimeLeft -= DeltaSeconds;
		if (TimeLeft <= 0.f)
		{
			TimeLeft = 0.f;
			EndRage();
		}
		return;
	}
	// Over: the look fades out, then the component goes.
	SetLookFade(Fade - FadeStep);
	if (Fade <= 0.f || !bLookShown)
	{
		ClearLook();
		DestroyComponent();
	}
}

void UDTFrenzyBuffComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	AdvanceTime(DeltaTime);
}

void UDTFrenzyBuffComponent::EndRage()
{
	if (ADTEnemyCharacter* Soldier = Cast<ADTEnemyCharacter>(GetOwner()))
	{
		Soldier->SetCombatBuff(1.f, 1.f);
		UE_LOG(LogDTFrenzy, Log, TEXT("%s's rage ends."), *Soldier->GetName());
	}
}

void UDTFrenzyBuffComponent::ClearLook()
{
	if (Aura)
	{
		Aura->DestroyComponent();
		Aura = nullptr;
	}
	if (Circle)
	{
		Circle->DestroyComponent();
		Circle = nullptr;
	}
	CircleMaterial = nullptr;
	bLookShown = false;
}

void UDTFrenzyBuffComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (TimeLeft > 0.f)
	{
		EndRage();
	}
	ClearLook();
	Super::EndPlay(EndPlayReason);
}
