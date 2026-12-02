#include "DTOrderMarker.h"
#include "DTCombatLibrary.h"
#include "DTEnemyCharacter.h"
#include "DTOrderMarkerStyle.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace DTOrderMarkerLocal
{
	const FName Pattern(TEXT("Pattern"));
	const FName ColorParam(TEXT("Color"));
	const FName IntensityParam(TEXT("Intensity"));
	const FName OpacityParam(TEXT("Opacity"));
	constexpr float DecalDepth = 300.f;
	/** How far above the ground the banner starts its drop, in cm. */
	constexpr float BannerDrop = 150.f;
	/** The ring snaps in from this size, and the blades slam in from this lean. */
	constexpr float SnapFromScale = 1.6f;
	constexpr float BladeFromLean = 75.f;
	/** The aim ring's opacity follows its target at this rate (per second); the corpse ring fades in in this time. */
	constexpr float AimFadeSpeed = 10.f;
	constexpr float CorpseFadeIn = 0.15f;
	/** How fast the rings turn (degrees per second) and how much they breathe. */
	constexpr float SpinSpeed = 20.f;
	constexpr float Breath = 0.04f;
	/** The dots march along the line at this many dots per second. */
	constexpr float DotFlow = 3.f;

	float EaseOut(float T) { T = FMath::Clamp(T, 0.f, 1.f); return 1.f - (1.f - T) * (1.f - T); }
}

ADTOrderMarker::ADTOrderMarker()
{
	PrimaryActorTick.bCanEverTick = true;
	SetActorEnableCollision(false);
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	auto MakeDecal = [this](const TCHAR* Name)
	{
		UDecalComponent* Decal = CreateDefaultSubobject<UDecalComponent>(Name);
		Decal->SetupAttachment(Root);
		Decal->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
		Decal->SetVisibility(false);
		return Decal;
	};
	Ring = MakeDecal(TEXT("Ring"));
	Ripple = MakeDecal(TEXT("Ripple"));
	auto MakeMesh = [this](const TCHAR* Name)
	{
		UStaticMeshComponent* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Mesh->SetupAttachment(Root);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCastShadow(false);
		Mesh->SetReceivesDecals(false);
		Mesh->SetVisibility(false);
		return Mesh;
	};
	Pillar = MakeMesh(TEXT("Pillar"));
	Banner = MakeMesh(TEXT("Banner"));
	BladeA = MakeMesh(TEXT("BladeA"));
	BladeB = MakeMesh(TEXT("BladeB"));
	Chevron = MakeMesh(TEXT("Chevron"));
	Dots = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Dots"));
	Dots->SetupAttachment(Root);
	Dots->SetUsingAbsoluteLocation(true);
	Dots->SetUsingAbsoluteRotation(true);
	Dots->SetUsingAbsoluteScale(true);
	Dots->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Dots->SetCastShadow(false);
	Dots->SetReceivesDecals(false);
	Dots->SetVisibility(false);
}

UMaterialInstanceDynamic* ADTOrderMarker::MakeMaterial(UMaterialInterface* Parent)
{
	return Parent ? UMaterialInstanceDynamic::Create(Parent, this) : nullptr;
}

void ADTOrderMarker::SetupMesh(UStaticMeshComponent* Mesh, UStaticMesh* Asset)
{
	if (!Mesh || !Asset)
	{
		return;
	}
	Mesh->SetStaticMesh(Asset);
	for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
	{
		// Slot 1 of the banner is its gold; everything else glows in the marker's colour.
		UMaterialInstanceDynamic* Material = (Slot == 1 && GoldMaterial) ? GoldMaterial.Get() : GlowMaterial.Get();
		if (Material)
		{
			Mesh->SetMaterial(Slot, Material);
		}
	}
	Mesh->SetVisibility(true);
}

void ADTOrderMarker::Init(const UDTOrderMarkerStyle* InStyle, EDTOrderMarkerKind InKind, const FLinearColor& InColor)
{
	Style = InStyle;
	Kind = InKind;
	Color = InColor;
	if (!Style)
	{
		return;
	}
	UTexture* RingPattern = nullptr;
	switch (Kind)
	{
	case EDTOrderMarkerKind::Aim: RingPattern = Style->AimPattern; break;
	case EDTOrderMarkerKind::Move: RingPattern = Style->MovePattern; break;
	case EDTOrderMarkerKind::Attack: RingPattern = Style->AttackPattern; break;
	case EDTOrderMarkerKind::Protect: RingPattern = Style->ProtectPattern; break;
	case EDTOrderMarkerKind::Corpse: RingPattern = Style->CorpsePattern; break;
	}
	GlowMaterial = MakeMaterial(Style->GlowMaterial);
	GoldMaterial = MakeMaterial(Style->GoldMaterial);
	RingMaterial = MakeMaterial(Style->DecalMaterial);
	const float Radius = GetRingRadius();
	if (RingMaterial && RingPattern)
	{
		RingMaterial->SetTextureParameterValue(DTOrderMarkerLocal::Pattern, RingPattern);
		Ring->SetDecalMaterial(RingMaterial);
		Ring->DecalSize = FVector(DTOrderMarkerLocal::DecalDepth, Radius, Radius);
		Ring->SetVisibility(true);
	}
	switch (Kind)
	{
	case EDTOrderMarkerKind::Aim:
		SetupMesh(Pillar, Style->PillarMesh);
		if (Style->DotMesh && Style->DotCount > 0)
		{
			Dots->SetStaticMesh(Style->DotMesh);
			if (GlowMaterial)
			{
				Dots->SetMaterial(0, GlowMaterial);
			}
			for (int32 Index = 0; Index < Style->DotCount; ++Index)
			{
				Dots->AddInstance(FTransform::Identity, /*bWorldSpace*/ true);
			}
			Dots->SetVisibility(true);
		}
		break;
	case EDTOrderMarkerKind::Move:
		RippleMaterial = MakeMaterial(Style->DecalMaterial);
		if (RippleMaterial && RingPattern)
		{
			RippleMaterial->SetTextureParameterValue(DTOrderMarkerLocal::Pattern, RingPattern);
			Ripple->SetDecalMaterial(RippleMaterial);
			Ripple->DecalSize = FVector(DTOrderMarkerLocal::DecalDepth, Radius, Radius);
		}
		SetupMesh(Banner, Style->BannerMesh);
		Banner->SetRelativeScale3D(FVector(Style->BannerScale));
		// The cloth hangs in the mesh's XZ plane: turned a quarter so it faces the marker's X (toward the camera).
		Banner->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
		SetupMesh(Pillar, Style->PillarMesh);
		break;
	case EDTOrderMarkerKind::Attack:
		SetupMesh(BladeA, Style->BladeMesh);
		SetupMesh(BladeB, Style->BladeMesh);
		SetupMesh(Chevron, Style->ChevronMesh);
		Chevron->SetUsingAbsoluteLocation(true);
		Chevron->SetRelativeScale3D(FVector(Style->ChevronScale));
		break;
	case EDTOrderMarkerKind::Corpse:
		SetupMesh(Pillar, Style->PillarMesh);
		break;
	case EDTOrderMarkerKind::Protect:
	default:
		break;
	}
	SetColor(Color);
	Advance(0.f);
}

void ADTOrderMarker::SetColor(const FLinearColor& InColor)
{
	Color = InColor;
	if (!Style)
	{
		return;
	}
	// The ring: the marker's colour, but an Attack's ring is the enemy's and an aimed corpse's ring its rank's.
	FLinearColor RingColor = Color;
	FLinearColor GlowColor = Color;
	if (Kind == EDTOrderMarkerKind::Attack)
	{
		RingColor = Style->AttackRingColor;
	}
	else if (Kind == EDTOrderMarkerKind::Corpse)
	{
		GlowColor = Style->CorpseWispColor;
	}
	else if (Kind == EDTOrderMarkerKind::Aim && !bValidAim)
	{
		RingColor = GlowColor = Style->InvalidColor;
	}
	for (UMaterialInstanceDynamic* Material : { RingMaterial.Get(), RippleMaterial.Get() })
	{
		if (Material)
		{
			Material->SetVectorParameterValue(DTOrderMarkerLocal::ColorParam, RingColor);
			Material->SetScalarParameterValue(DTOrderMarkerLocal::IntensityParam, Style->Intensity);
		}
	}
	if (GlowMaterial)
	{
		GlowMaterial->SetVectorParameterValue(DTOrderMarkerLocal::ColorParam, GlowColor);
		GlowMaterial->SetScalarParameterValue(DTOrderMarkerLocal::IntensityParam, Style->Intensity);
	}
	if (GoldMaterial)
	{
		GoldMaterial->SetScalarParameterValue(DTOrderMarkerLocal::IntensityParam, Style->Intensity);
	}
}

void ADTOrderMarker::SetAim(const FVector& Ground, const FVector& Hand, bool bValid)
{
	SetActorLocation(Ground);
	AimHand = Hand;
	if (bValid != bValidAim)
	{
		bValidAim = bValid;
		SetColor(Color);
	}
}

void ADTOrderMarker::SetTarget(AActor* InTarget)
{
	Target = InTarget;
	if (InTarget)
	{
		SetActorLocation(GetTargetGround());
	}
}

void ADTOrderMarker::FadeOut()
{
	if (!bFadingOut)
	{
		bFadingOut = true;
		FadeLeft = Style ? Style->FadeOutTime : 0.f;
	}
}

float ADTOrderMarker::GetRingRadius() const
{
	if (!Style)
	{
		return 100.f;
	}
	switch (Kind)
	{
	case EDTOrderMarkerKind::Aim: return Style->AimRadius;
	case EDTOrderMarkerKind::Move: return Style->MoveRadius;
	case EDTOrderMarkerKind::Attack: return Style->AttackRadius;
	case EDTOrderMarkerKind::Protect: return Style->ProtectRadius;
	case EDTOrderMarkerKind::Corpse: return Style->CorpseRadius;
	}
	return 100.f;
}

FVector ADTOrderMarker::GetTargetGround() const
{
	const AActor* Actor = Target.Get();
	if (!Actor)
	{
		return GetActorLocation();
	}
	FVector From = Actor->GetActorLocation();
	if (const ADTEnemyCharacter* Unit = Cast<ADTEnemyCharacter>(Actor); Unit && Kind == EDTOrderMarkerKind::Corpse)
	{
		From = Unit->GetCorpseLocation(); // A thrown body lies away from its capsule.
	}
	return UDTCombatLibrary::FindGroundBelow(GetWorld(), From, Actor);
}

void ADTOrderMarker::ApplyLook(float RingScale, float RingOpacity, float GlowOpacity)
{
	const float Fade = bFadingOut && Style ? FMath::Clamp(FadeLeft / Style->FadeOutTime, 0.f, 1.f) : 1.f;
	Ring->SetRelativeScale3D(FVector(1.f, RingScale, RingScale));
	// The rings turn slowly (around the world's up axis: the decal looks down).
	Ring->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f) + FRotator(0.f, 0.f, Age * DTOrderMarkerLocal::SpinSpeed));
	if (RingMaterial)
	{
		RingMaterial->SetScalarParameterValue(DTOrderMarkerLocal::OpacityParam, RingOpacity * Fade);
	}
	if (GlowMaterial)
	{
		GlowMaterial->SetScalarParameterValue(DTOrderMarkerLocal::OpacityParam, GlowOpacity * Fade);
	}
	if (GoldMaterial)
	{
		GoldMaterial->SetScalarParameterValue(DTOrderMarkerLocal::OpacityParam, GlowOpacity * Fade);
	}
}

void ADTOrderMarker::UpdateDots()
{
	if (!Style || !Dots->IsVisible() || Dots->GetInstanceCount() == 0)
	{
		return;
	}
	// A dotted arc from the hand to the ring, its dots marching toward the ring.
	const FVector Start = AimHand;
	const FVector End = GetActorLocation();
	const FVector Control = (Start + End) * 0.5f + FVector(0.f, 0.f, Style->ArcHeight);
	const int32 Count = Dots->GetInstanceCount();
	const float Flow = FMath::Fmod(Age * DTOrderMarkerLocal::DotFlow, 1.f);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float T = FMath::Clamp((Index + Flow) / Count, 0.f, 1.f);
		const FVector Point = FMath::Lerp(FMath::Lerp(Start, Control, T), FMath::Lerp(Control, End, T), T);
		// The dots shrink toward both ends.
		const float Size = Style->DotScale * FMath::Sin(T * PI) + Style->DotScale * 0.2f;
		Dots->UpdateInstanceTransform(Index, FTransform(FRotator::ZeroRotator, Point, FVector(Size)), /*bWorldSpace*/ true,
			/*bMarkRenderStateDirty*/ Index == Count - 1, /*bTeleport*/ true);
	}
}

void ADTOrderMarker::Advance(float DeltaSeconds)
{
	if (!Style)
	{
		return;
	}
	Age += DeltaSeconds;
	if (bFadingOut)
	{
		FadeLeft -= DeltaSeconds;
		if (FadeLeft <= 0.f)
		{
			Destroy();
			return;
		}
	}
	const float Breath = 1.f + DTOrderMarkerLocal::Breath * FMath::Sin(Age * Style->BobSpeed * 2.f * PI);
	const float Pillar01 = Style->PillarHeight / 100.f;
	switch (Kind)
	{
	case EDTOrderMarkerKind::Aim:
	{
		const float Wanted = bValidAim ? 1.f : Style->InvalidOpacity;
		Opacity = FMath::FInterpTo(Opacity, Wanted, DeltaSeconds, DTOrderMarkerLocal::AimFadeSpeed);
		if (DeltaSeconds <= 0.f)
		{
			Opacity = Wanted;
		}
		Pillar->SetRelativeScale3D(FVector(Style->AimRadius / 100.f * 0.3f, Style->AimRadius / 100.f * 0.3f, Pillar01));
		Pillar->SetVisibility(bValidAim && Style->PillarMesh != nullptr);
		ApplyLook(Breath, Opacity, Opacity);
		UpdateDots();
		break;
	}
	case EDTOrderMarkerKind::Move:
	{
		// The banner's cloth faces the camera when it is planted, and stays so.
		if (Age <= DeltaSeconds || DeltaSeconds <= 0.f)
		{
			if (const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
			{
				SetActorRotation(FRotator(0.f, (Camera->GetCameraLocation() - GetActorLocation()).Rotation().Yaw, 0.f));
			}
		}
		const float SnapEnd = Style->SnapTime;
		const float PlantEnd = SnapEnd + Style->PlantTime;
		float RingScale = 1.f;
		float RingOpacity = 1.f;
		if (Age < SnapEnd)
		{
			const float T = SnapEnd > 0.f ? Age / SnapEnd : 1.f;
			RingScale = FMath::Lerp(DTOrderMarkerLocal::SnapFromScale, 1.f, DTOrderMarkerLocal::EaseOut(T));
			RingOpacity = T;
		}
		// The banner drops and plants itself; the ripple runs out from the plant.
		const float PlantT = Style->PlantTime > 0.f ? FMath::Clamp((Age - SnapEnd) / Style->PlantTime, 0.f, 1.f) : (Age >= SnapEnd ? 1.f : 0.f);
		Banner->SetRelativeLocation(FVector(0.f, 0.f, (1.f - PlantT * PlantT) * DTOrderMarkerLocal::BannerDrop));
		bPlanted = Age >= PlantEnd;
		const float RippleT = bPlanted ? FMath::Clamp((Age - PlantEnd) / Style->RippleTime, 0.f, 1.f) : 0.f;
		const bool bRippling = bPlanted && RippleT < 1.f;
		Ripple->SetVisibility(bRippling && RippleMaterial != nullptr);
		if (RippleMaterial)
		{
			const float RippleScale = FMath::Lerp(1.f, Style->RippleScale, DTOrderMarkerLocal::EaseOut(RippleT));
			Ripple->SetRelativeScale3D(FVector(1.f, RippleScale, RippleScale));
			RippleMaterial->SetScalarParameterValue(DTOrderMarkerLocal::OpacityParam, 1.f - RippleT);
		}
		// A flash of light at the plant, then it settles to a small marker that holds the place.
		Pillar->SetVisibility(bRippling && Style->PillarMesh != nullptr);
		Pillar->SetRelativeScale3D(FVector(Style->MoveRadius / 100.f * 0.4f, Style->MoveRadius / 100.f * 0.4f, Pillar01 * 2.f * (1.f - RippleT)));
		if (bPlanted)
		{
			RingScale = FMath::Lerp(1.f, Style->MoveHoldScale, RippleT) * Breath;
			RingOpacity = FMath::Lerp(1.f, Style->HoldOpacity, RippleT);
		}
		Opacity = RingOpacity;
		ApplyLook(RingScale, RingOpacity, FMath::Max(RingOpacity, Style->HoldOpacity));
		break;
	}
	case EDTOrderMarkerKind::Attack:
	{
		const AActor* Enemy = Target.Get();
		if (Enemy)
		{
			SetActorLocation(GetTargetGround());
			// The blades cross facing the camera.
			if (const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
			{
				const FVector ToCamera = Camera->GetCameraLocation() - GetActorLocation();
				SetActorRotation(FRotator(0.f, ToCamera.Rotation().Yaw, 0.f));
			}
		}
		const float LockT = Style->LockTime > 0.f ? FMath::Clamp(Age / Style->LockTime, 0.f, 1.f) : 1.f;
		const float Lean = FMath::Lerp(DTOrderMarkerLocal::BladeFromLean, Style->BladeLean, DTOrderMarkerLocal::EaseOut(LockT));
		const float Length = Style->BladeMesh ? Style->BladeMesh->GetBounds().BoxExtent.Z * 2.f * Style->BladeScale : 0.f;
		// Two blades leaning toward each other, crossing halfway up.
		const float Offset = Length * 0.5f * FMath::Sin(FMath::DegreesToRadians(Lean));
		BladeA->SetRelativeLocationAndRotation(FVector(0.f, -Offset, 0.f), FRotator(0.f, 0.f, Lean));
		BladeB->SetRelativeLocationAndRotation(FVector(0.f, Offset, 0.f), FRotator(0.f, 0.f, -Lean));
		BladeA->SetRelativeScale3D(FVector(Style->BladeScale));
		BladeB->SetRelativeScale3D(FVector(Style->BladeScale));
		// The chevron above its head, bobbing.
		if (Enemy)
		{
			const ACharacter* Character = Cast<ACharacter>(Enemy);
			const float HalfHeight = Character && Character->GetCapsuleComponent() ? Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.f;
			const float Bob = Style->BobAmplitude * FMath::Sin(Age * Style->BobSpeed * 2.f * PI);
			Chevron->SetWorldLocation(Enemy->GetActorLocation() + FVector(0.f, 0.f, HalfHeight + Style->ChevronHeight + Bob));
		}
		const float SettleT = FMath::Clamp((Age - Style->LockTime) / Style->RippleTime, 0.f, 1.f);
		Opacity = FMath::Lerp(1.f, Style->HoldOpacity, SettleT);
		const float RingScale = FMath::Lerp(DTOrderMarkerLocal::SnapFromScale, 1.f, DTOrderMarkerLocal::EaseOut(LockT)) * Breath;
		ApplyLook(RingScale, Opacity * FMath::Min(1.f, LockT * 2.f), FMath::Max(Opacity, Style->HoldOpacity));
		break;
	}
	case EDTOrderMarkerKind::Protect:
	{
		if (Target.IsValid())
		{
			SetActorLocation(GetTargetGround());
		}
		const float T = FMath::Clamp(Age / Style->ProtectPulseTime, 0.f, 1.f);
		const float Radius = FMath::Lerp(Style->ProtectRadius, Style->ProtectPulseRadius, DTOrderMarkerLocal::EaseOut(T));
		Opacity = 1.f - T;
		ApplyLook(Radius / FMath::Max(1.f, Style->ProtectRadius), Opacity, Opacity);
		if (T >= 1.f)
		{
			Destroy();
		}
		break;
	}
	case EDTOrderMarkerKind::Corpse:
	{
		if (Target.IsValid())
		{
			SetActorLocation(GetTargetGround());
		}
		Opacity = FMath::Clamp(Age / DTOrderMarkerLocal::CorpseFadeIn, 0.f, 1.f);
		Pillar->SetRelativeScale3D(FVector(Style->CorpseRadius / 100.f * 0.35f, Style->CorpseRadius / 100.f * 0.35f, Pillar01 * Breath));
		ApplyLook(Breath, Opacity, Opacity * 0.8f);
		break;
	}
	}
}

void ADTOrderMarker::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Advance(DeltaSeconds);
}
