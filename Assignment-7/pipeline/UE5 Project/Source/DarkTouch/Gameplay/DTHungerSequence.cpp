#include "DTHungerSequence.h"
#include "AimingComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DTCombatLibrary.h"
#include "DTVariantLooks.h"
#include "ArmyComponent.h"
#include "DTEnemyCharacter.h"
#include "DTRankStyle.h"
#include "DTSpellEffect_Hunger.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HealthComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"

namespace DTHungerLocal
{
	const FName OpacityParam(TEXT("Opacity"));

	UStaticMeshComponent* MakeJaw(AActor* Owner, USceneComponent* Root, const TCHAR* Name)
	{
		UStaticMeshComponent* Jaw = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Jaw->SetupAttachment(Root);
		Jaw->SetUsingAbsoluteLocation(true);
		Jaw->SetUsingAbsoluteRotation(true);
		Jaw->SetUsingAbsoluteScale(true);
		Jaw->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Jaw->SetCastShadow(false);
		Jaw->SetVisibility(false);
		return Jaw;
	}
}

ADTHungerSequence::ADTHungerSequence()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	UpperJaw = DTHungerLocal::MakeJaw(this, Root, TEXT("UpperJaw"));
	LowerJaw = DTHungerLocal::MakeJaw(this, Root, TEXT("LowerJaw"));
}

void ADTHungerSequence::Start(const UDTSpellEffect_Hunger* InEffect, APawn* InCaster, ADTEnemyCharacter* InSoldier)
{
	if (!InEffect || !InCaster || !InSoldier)
	{
		Destroy();
		return;
	}
	Effect = InEffect;
	Caster = InCaster;
	Soldier = InSoldier;
	bStarted = true;
	BitePoint = InSoldier->GetActorLocation();
	if (Effect->JawMesh)
	{
		if (Effect->JawMaterial)
		{
			JawMaterial = UMaterialInstanceDynamic::Create(Effect->JawMaterial, this);
		}
		for (UStaticMeshComponent* Jaw : { UpperJaw.Get(), LowerJaw.Get() })
		{
			Jaw->SetStaticMesh(Effect->JawMesh);
			if (JawMaterial)
			{
				Jaw->SetMaterial(0, JawMaterial);
			}
			Jaw->SetVisibility(true);
		}
	}
	PlaceJaws(0.f, 0.f);
	if (Effect->BiteTime <= 0.f)
	{
		Bite();
	}
}

FVector ADTHungerSequence::GetHand() const
{
	const APawn* Hero = Caster.Get();
	const UAimingComponent* Aiming = Hero ? Hero->FindComponentByClass<UAimingComponent>() : nullptr;
	return Aiming ? Aiming->GetAimOrigin() : (Hero ? Hero->GetActorLocation() : BitePoint);
}

FVector ADTHungerSequence::GetDrainTarget() const
{
	const APawn* Hero = Caster.Get();
	return Hero && Effect ? Hero->GetActorLocation() + FVector::UpVector * Effect->DrainTargetHeight : GetHand();
}

void ADTHungerSequence::PlaceJaws(float Closed, float Opacity, float Scale)
{
	if (!Effect)
	{
		return;
	}
	// The jaws face the hero: their plane (the mesh's XZ) stands across the line from the soldier to him.
	if (const APawn* Hero = Caster.Get())
	{
		FVector ToHero = Hero->GetActorLocation() - BitePoint;
		ToHero.Z = 0.f;
		if (!ToHero.IsNearlyZero())
		{
			JawFacing = FRotationMatrix::MakeFromYZ(ToHero.GetSafeNormal(), FVector::UpVector).Rotator();
		}
	}
	// Closed 0 = open by JawOpenGap, 1 = shut, above 1 = slammed past shut, below 0 = wound up wider.
	const float Gap = Effect->JawOpenGap * (1.f - Closed) - Effect->JawBiteDepth * Closed;
	const FQuat Facing = JawFacing.Quaternion();
	const FVector Up = Facing.GetUpVector();
	const FVector Size(Effect->JawScale * Scale);
	// The mesh is the upper jaw, its fangs pointing down at its origin; the lower jaw is it turned upside down.
	UpperJaw->SetWorldLocationAndRotation(BitePoint + Up * Gap, Facing);
	LowerJaw->SetWorldLocationAndRotation(BitePoint - Up * Gap, Facing * FQuat(FVector::ForwardVector, PI));
	UpperJaw->SetWorldScale3D(Size);
	LowerJaw->SetWorldScale3D(Size);
	if (JawMaterial)
	{
		JawMaterial->SetScalarParameterValue(DTHungerLocal::OpacityParam, Opacity);
	}
}

void ADTHungerSequence::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bStarted || !Effect)
	{
		return;
	}
	if (!bBitten)
	{
		ADTEnemyCharacter* Food = Soldier.Get();
		if (!UDTCombatLibrary::IsStandingSoldierOf(Food, Caster.Get()))
		{
			Destroy(); // It fell or went away before the bite: nothing to eat.
			return;
		}
		Elapsed += DeltaSeconds;
		BitePoint = Food->GetActorLocation();
		const float Appear = Effect->AppearTime > 0.f ? FMath::Clamp(Elapsed / Effect->AppearTime, 0.f, 1.f) : 1.f;
		const float CloseSpan = FMath::Max(Effect->BiteTime - Effect->AppearTime, KINDA_SMALL_NUMBER);
		const float T = FMath::Clamp((Elapsed - Effect->AppearTime) / CloseSpan, 0.f, 1.f);
		// Wind up (the jaws open wider), then slam shut and past it: slow, then very fast.
		float Closed;
		if (T < Effect->JawWindupShare)
		{
			Closed = -Effect->JawWindup * FMath::SmoothStep(0.f, 1.f, T / Effect->JawWindupShare);
		}
		else
		{
			const float U = (T - Effect->JawWindupShare) / (1.f - Effect->JawWindupShare);
			Closed = FMath::Lerp(-Effect->JawWindup, 1.f + Effect->JawOvershoot, U * U * U);
		}
		PlaceJaws(Closed, Appear);
		if (Elapsed >= Effect->BiteTime)
		{
			Bite();
		}
		return;
	}

	SinceBite += DeltaSeconds;
	// The impact: the jaws swell and recoil from past shut back to shut, then fade.
	const float Recoil = Effect->RecoilTime > 0.f ? FMath::Clamp(SinceBite / Effect->RecoilTime, 0.f, 1.f) : 1.f;
	const float Fade = Effect->JawFadeTime > 0.f ? FMath::Clamp((SinceBite - Effect->RecoilTime) / Effect->JawFadeTime, 0.f, 1.f) : 1.f;
	const float Ease = FMath::InterpEaseOut(0.f, 1.f, Recoil, 3.f);
	PlaceJaws(FMath::Lerp(1.f + Effect->JawOvershoot, 1.f, Ease), 1.f - Fade, 1.f + Effect->BitePunch * (1.f - Ease));
	if (Fade >= 1.f)
	{
		UpperJaw->SetVisibility(false);
		LowerJaw->SetVisibility(false);
	}
	UpdateWisps(DeltaSeconds);
	if (!bHealed)
	{
		if (SinceBite >= Effect->GetHealDelay())
		{
			Arrive();
		}
		return;
	}

	SinceArrive += DeltaSeconds;
	const float Glow = Effect->HealGlowTime > 0.f ? FMath::Clamp(SinceArrive / Effect->HealGlowTime, 0.f, 1.f) : 1.f;
	if (GlowMaterial)
	{
		GlowMaterial->SetScalarParameterValue(DTHungerLocal::OpacityParam, 1.f - Glow);
	}
	if (Glow >= 1.f && Fade >= 1.f)
	{
		Destroy();
	}
}

void ADTHungerSequence::Bite()
{
	bBitten = true;
	APawn* Hero = Caster.Get();
	ADTEnemyCharacter* Food = Soldier.Get();
	UWorld* World = GetWorld();
	if (!Effect || !Food || !World)
	{
		return;
	}
	Heal = Effect->ComputeHeal(Hero, Food);
	if (Effect->FlashSystem)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, Effect->FlashSystem, BitePoint, JawFacing);
	}
	Effect->PlaySoundAt(this, Effect->BiteSounds, BitePoint);
	// Its vital smoke leaves its body in wisps, in its own aura colours, each from a point of the body (taken now,
	// before it falls) and along its own arc; UpdateWisps flies them to the hand.
	if (Food->RankStyle)
	{
		const FDTRankAuraLook& Look = Food->RankStyle->GetLook(Food->Rank);
		DrainAura = Look.AuraColor;
		DrainEdge = Look.EdgeColor;
	}
	const USkeletalMeshComponent* Body = UDTCombatLibrary::FindVisibleBody(Food);
	const FVector Across = FRotationMatrix(JawFacing).GetUnitAxis(EAxis::X);
	const int32 Count = FMath::Max(1, Effect->DrainWisps);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FName Bone = Effect->DrainBones.Num() > 0 ? Effect->DrainBones[Index % Effect->DrainBones.Num()] : NAME_None;
		const bool bHasBone = Body && !Bone.IsNone() && Body->GetBoneIndex(Bone) != INDEX_NONE;
		WispStarts.Add(bHasBone ? Body->GetBoneLocation(Bone) : Food->GetActorLocation());
		// Alternate sides, wider for the later wisps, so the streams fan out and read apart.
		const float Side = (Index % 2 == 0 ? 1.f : -1.f) * (0.35f + 0.65f * Index / FMath::Max(1, Count - 1));
		WispSides.Add(Across * Side);
		WispLast.Add(WispStarts.Last());
		WispArrived.Add(false);
		Wisps.Add(nullptr);
	}
	// Canon: the eaten soldier becomes a corpse again (it keeps its army place, revivable for 60 % of its cost).
	if (UHealthComponent* Health = Food->GetHealth())
	{
		Health->ApplyDamage(static_cast<float>(Health->GetHealth()) + 1.f, Hero);
	}
	// Feast: the soldier is gone for good: out of the army, and its body can never rise again (Reap can still take it).
	if (UDTCombatLibrary::HasVariant(Hero, Effect->FeastVariant))
	{
		Food->SetNeverRaise(true);
		if (UArmyComponent* Army = UArmyComponent::FindArmy(Hero))
		{
			Army->RemoveMember(Food);
		}
	}
}

void ADTHungerSequence::UpdateWisps(float DeltaSeconds)
{
	UWorld* World = GetWorld();
	if (!Effect || !World)
	{
		return;
	}
	// The wisps end in the hero's chest and are absorbed there, like healing orbs (designer, 2026-11-15).
	const FVector Hand = GetDrainTarget();
	for (int32 Index = 0; Index < WispStarts.Num(); ++Index)
	{
		if (WispArrived[Index])
		{
			// Arrived: the smoke still flying keeps falling into the hand (designer, 2026-11-15: it stops on the hero).
			if (IsValid(Wisps[Index]))
			{
				Wisps[Index]->SetVariablePosition(TEXT("Target"), Hand);
			}
			continue;
		}
		const float T = (SinceBite - Effect->DrainStagger * Index) / Effect->DrainFlightTime;
		if (T < 0.f)
		{
			continue; // Not left yet.
		}
		if (!Wisps[Index] && Effect->DrainTrailSystem)
		{
			UNiagaraComponent* Wisp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, Effect->DrainTrailSystem, WispStarts[Index],
				FRotator::ZeroRotator, FVector::OneVector, /*bAutoDestroy*/ true);
			if (Wisp)
			{
				Wisp->SetVariableLinearColor(TEXT("AuraColor"), DrainAura);
				Wisp->SetVariableLinearColor(TEXT("EdgeColor"), DrainEdge);
				Wisp->SetVariableFloat(TEXT("Glow"), Effect->DrainGlow);
				Wisp->SetVariableFloat(TEXT("Fade"), 1.f);
			}
			Wisps[Index] = Wisp;
		}
		// Out of the body fast, then along its arc, then into the hand.
		const float Along = FMath::InterpEaseInOut(0.f, 1.f, FMath::Min(T, 1.f), 1.6f);
		const float Bulge = 4.f * Along * (1.f - Along);
		const FVector Position = FMath::Lerp(WispStarts[Index], Hand, Along) + FVector::UpVector * Effect->DrainArc * Bulge
			+ WispSides[Index] * Effect->DrainSpread * Bulge;
		if (UNiagaraComponent* Wisp = Wisps[Index])
		{
			Wisp->SetWorldLocation(Position);
			// The hand is the smoke's centre of gravity: it is pulled there and dies on contact, never going through.
			Wisp->SetVariablePosition(TEXT("Target"), Hand);
			// Its smoke is born with the wisp's own velocity, so it turns and stretches along the flight to the hero.
			if (DeltaSeconds > KINDA_SMALL_NUMBER)
			{
				Wisp->SetVariableVec3(TEXT("Flight"), (Position - WispLast[Index]) / DeltaSeconds * Effect->DrainSmokeSpeed);
			}
			if (T >= 1.f)
			{
				// Arrived: absorbed at once, all its smoke with it; nothing goes on through the hero.
				Wisp->DeactivateImmediate();
				Wisps[Index] = nullptr;
			}
		}
		WispLast[Index] = Position;
		if (T >= 1.f)
		{
			WispArrived[Index] = true; // Kept, to steer its last smoke into the hand.
		}
	}
}

void ADTHungerSequence::Arrive()
{
	bHealed = true;
	APawn* Hero = Caster.Get();
	UHealthComponent* Health = Hero ? Hero->FindComponentByClass<UHealthComponent>() : nullptr;
	if (!Health || Health->IsDead() || !Effect)
	{
		return;
	}
	// Shared Hunger: part of the heal is shared between the soldiers near the hero; the hero keeps the rest.
	float HeroHeal = static_cast<float>(Heal);
	if (UDTCombatLibrary::HasVariant(Hero, Effect->SharedVariant))
	{
		const TArray<ADTEnemyCharacter*> Near = UDTCombatLibrary::GatherSoldiersInRadius(Hero, Hero->GetActorLocation(), Effect->SharedRadius);
		if (Near.Num() > 0)
		{
			const float Shared = HeroHeal * Effect->SharedFraction;
			HeroHeal -= Shared;
			for (ADTEnemyCharacter* NearSoldier : Near)
			{
				if (UHealthComponent* SoldierHealth = NearSoldier->GetHealth())
				{
					SoldierHealth->Heal(Shared / Near.Num(), Hero);
				}
				UDTVariantLookComponent::ShowRing(NearSoldier, Hero, EDTVariantLook::Lifesteal, 1.5f);
			}
		}
	}
	Health->Heal(HeroHeal, Hero);
	UDTVariantLookStyle::AccentAny(Hero, { Effect->FeastVariant, Effect->SharedVariant }, Hero->GetActorLocation());
	Effect->PlaySoundAt(this, Effect->HealSounds, Hero->GetActorLocation());
	// The hero glows as he heals: an overlay over his body, if nothing else is drawn over it.
	GlowBody = UDTCombatLibrary::FindVisibleBody(Hero);
	if (GlowBody && Effect->HealGlowMaterial && !GlowBody->GetOverlayMaterial())
	{
		GlowMaterial = UMaterialInstanceDynamic::Create(Effect->HealGlowMaterial, this);
		GlowBody->SetOverlayMaterial(GlowMaterial);
		GlowMaterial->SetScalarParameterValue(DTHungerLocal::OpacityParam, 1.f);
	}
}

void ADTHungerSequence::ClearGlow()
{
	if (GlowBody && GlowMaterial && GlowBody->GetOverlayMaterial() == GlowMaterial)
	{
		GlowBody->SetOverlayMaterial(nullptr);
	}
	GlowMaterial = nullptr;
}

void ADTHungerSequence::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearGlow();
	for (UNiagaraComponent* Wisp : Wisps)
	{
		if (IsValid(Wisp))
		{
			Wisp->Deactivate();
		}
	}
	Wisps.Reset();
	Super::EndPlay(EndPlayReason);
}
