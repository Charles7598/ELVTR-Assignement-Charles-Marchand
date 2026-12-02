#include "DTPowerOfBelowComponent.h"
#include "SpellDefinition.h"
#include "CastingComponent.h"
#include "DTCombatLibrary.h"
#include "DTVariantLooks.h"
#include "DTProjectile.h"
#include "DTSpellEffect_PowerOfBelow.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "HealthComponent.h"
#include "NiagaraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTPowerOfBelow, Log, All);

namespace DTPowerOfBelowLocal
{
	const FName Intensity(TEXT("Intensity"));
	const FName FillOpacity(TEXT("FillOpacity"));
}

const FName UDTPowerOfBelowComponent::BoostSource(TEXT("PowerOfBelow"));

UDTPowerOfBelowComponent::UDTPowerOfBelowComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

UDTPowerOfBelowComponent* UDTPowerOfBelowComponent::Apply(AActor* Hero, const UDTSpellEffect_PowerOfBelow* Effect)
{
	if (!Hero || !Effect)
	{
		return nullptr;
	}
	UDTPowerOfBelowComponent* Power = Hero->FindComponentByClass<UDTPowerOfBelowComponent>();
	if (!Power)
	{
		Power = NewObject<UDTPowerOfBelowComponent>(Hero, NAME_None, RF_Transient);
		if (!Power)
		{
			return nullptr;
		}
		Power->RegisterComponent();
	}
	Power->Start(Effect);
	return Power;
}

void UDTPowerOfBelowComponent::Start(const UDTSpellEffect_PowerOfBelow* InEffect)
{
	AActor* Hero = GetOwner();
	if (!Hero || !InEffect)
	{
		return;
	}
	Effect = InEffect;
	// Rule: a recast restarts the time, it does not stack.
	TimeLeft = Effect->GetDurationFor(Hero);
	if (UCastingComponent* Casting = Hero->FindComponentByClass<UCastingComponent>())
	{
		Casting->SetBoost(BoostSource, Effect->MakeBoost());
	}
	else
	{
		UE_LOG(LogDTPowerOfBelow, Error, TEXT("%s has no CastingComponent: Power of Below changes nothing."), *Hero->GetName());
	}
	if (!Aura && !Circle)
	{
		ShowLook();
	}
	SetComponentTickEnabled(true);
	UE_LOG(LogDTPowerOfBelow, Log, TEXT("%s: Power of Below for %.1f s."), *Hero->GetName(), TimeLeft);
}

void UDTPowerOfBelowComponent::ShowLook()
{
	AActor* Hero = GetOwner();
	if (!Hero || !Effect)
	{
		return;
	}
	Fade = 0.f;
	// The arm's aura over the whole body: on the body the player sees.
	USkeletalMeshComponent* Body = UDTCombatLibrary::FindVisibleBody(Hero);
	if (Effect->AuraSystem && Body)
	{
		Aura = NewObject<UNiagaraComponent>(Hero, NAME_None, RF_Transient);
		if (Aura)
		{
			Aura->SetAsset(Effect->AuraSystem);
			Aura->SetupAttachment(Body);
			Aura->SetAutoActivate(false);
			Aura->RegisterComponent();
			// An equipped variant gives the aura its colour (its look); the edge stays a brighter shade of it.
			FLinearColor AuraColor = Effect->AuraColor;
			FLinearColor EdgeColor = Effect->AuraEdgeColor;
			for (const FName Id : { Effect->LongVariant, Effect->RageVariant })
			{
				FLinearColor Tint;
				if (UDTCombatLibrary::HasVariant(Hero, Id) && UDTVariantLookStyle::GetTint(Hero, Id, Tint))
				{
					AuraColor = Tint;
					EdgeColor = FLinearColor::LerpUsingHSV(Tint, FLinearColor::White, 0.4f);
				}
			}
			Aura->SetVariableLinearColor(TEXT("AuraColor"), AuraColor);
			Aura->SetVariableLinearColor(TEXT("EdgeColor"), EdgeColor);
			Aura->SetVariableFloat(TEXT("Glow"), Effect->AuraGlow);
			Aura->SetVariableFloat(TEXT("Fade"), 0.f);
			Aura->Activate(/*bReset*/ true);
		}
	}
	// The cyan circle on the ground, following the hero.
	const ACharacter* Character = Cast<ACharacter>(Hero);
	UCapsuleComponent* Capsule = Character ? Character->GetCapsuleComponent() : nullptr;
	if (Effect->CircleMaterial && Capsule)
	{
		CircleMaterial = UMaterialInstanceDynamic::Create(Effect->CircleMaterial, this);
		Circle = NewObject<UDecalComponent>(Hero, NAME_None, RF_Transient);
		if (Circle && CircleMaterial)
		{
			CircleMaterial->GetScalarParameterValue(DTPowerOfBelowLocal::Intensity, CircleIntensity);
			CircleMaterial->GetScalarParameterValue(DTPowerOfBelowLocal::FillOpacity, CircleFill);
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
}

void UDTPowerOfBelowComponent::SetLookFade(float InFade)
{
	Fade = FMath::Clamp(InFade, 0.f, 1.f);
	if (Aura)
	{
		Aura->SetVariableFloat(TEXT("Fade"), Fade);
	}
	if (CircleMaterial)
	{
		CircleMaterial->SetScalarParameterValue(DTPowerOfBelowLocal::Intensity, CircleIntensity * Fade);
		CircleMaterial->SetScalarParameterValue(DTPowerOfBelowLocal::FillOpacity, CircleFill * Fade);
	}
}

void UDTPowerOfBelowComponent::AdvanceTime(float DeltaSeconds)
{
	if (!Effect || !GetOwner())
	{
		return;
	}
	const float FadeStep = Effect->FadeTime > KINDA_SMALL_NUMBER ? DeltaSeconds / Effect->FadeTime : 1.f;
	if (TimeLeft > 0.f)
	{
		// Rule: it ends with its time, or at once when the hero dies.
		const UHealthComponent* Health = GetOwner()->FindComponentByClass<UHealthComponent>();
		if (Health && Health->IsDead())
		{
			TimeLeft = 0.f;
			End();
			ClearLook();
			DestroyComponent();
			return;
		}
		SetLookFade(Fade + FadeStep);
		TimeLeft -= DeltaSeconds;
		if (TimeLeft <= 0.f)
		{
			TimeLeft = 0.f;
			End();
		}
		return;
	}
	// Over: the look fades out, then the component goes.
	SetLookFade(Fade - FadeStep);
	if (Fade <= 0.f)
	{
		ClearLook();
		DestroyComponent();
	}
}

void UDTPowerOfBelowComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	AdvanceTime(DeltaTime);
}

void UDTPowerOfBelowComponent::End()
{
	AActor* Hero = GetOwner();
	if (!Hero)
	{
		return;
	}
	if (UCastingComponent* Casting = Hero->FindComponentByClass<UCastingComponent>())
	{
		Casting->ClearBoost(BoostSource);
	}
	if (USoundBase* Sound = Effect ? ADTProjectile::PickRandomSound(Effect->EndSounds) : nullptr)
	{
		UGameplayStatics::PlaySoundAtLocation(Hero, Sound, Hero->GetActorLocation(), Effect->EndVolume);
	}
	UE_LOG(LogDTPowerOfBelow, Log, TEXT("%s: Power of Below ends."), *Hero->GetName());
}

void UDTPowerOfBelowComponent::ClearLook()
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
}

void UDTPowerOfBelowComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (TimeLeft > 0.f)
	{
		End();
	}
	ClearLook();
	Super::EndPlay(EndPlayReason);
}

float UDTPowerOfBelowComponent::GetSpellDamageScale(const AActor* Hero, const USpellDefinition* Spell)
{
	const UDTPowerOfBelowComponent* Power = Hero ? Hero->FindComponentByClass<UDTPowerOfBelowComponent>() : nullptr;
	const UDTSpellEffect_PowerOfBelow* PowerEffect = Power && Power->IsActive() ? Power->Effect.Get() : nullptr;
	if (!PowerEffect || !Spell || !UDTCombatLibrary::HasVariant(Hero, PowerEffect->RageVariant))
	{
		return 1.f;
	}
	// The spenders: the spells that cost the spender resource (Souls).
	const bool bSpender = Spell->ResourceTag == PowerEffect->SpenderResource && Spell->ResourceCost > 0;
	return bSpender ? PowerEffect->RageSpenderDamageScale : 1.f;
}
