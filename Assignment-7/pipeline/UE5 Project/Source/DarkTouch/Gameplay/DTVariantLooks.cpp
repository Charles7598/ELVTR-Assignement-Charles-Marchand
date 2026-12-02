#include "DTVariantLooks.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "Components/SceneComponent.h"
#include "DTCombatLibrary.h"
#include "DTPlayerCharacter.h"
#include "DTPlayerConfig.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "HealthComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "VariantCatalog.h"

namespace DTVariantLooksLocal
{
	const FName Pattern(TEXT("Pattern"));
	const FName ColorParam(TEXT("Color"));
	const FName IntensityParam(TEXT("Intensity"));
	const FName OpacityParam(TEXT("Opacity"));
	/** Decal sort order of the variant rings: drawn over the other decals. */
	constexpr int32 DrawAboveOtherDecals = 10;

	float CapsuleRadius(const AActor* Actor)
	{
		const ACharacter* Character = Cast<ACharacter>(Actor);
		const UCapsuleComponent* Capsule = Character ? Character->GetCapsuleComponent() : nullptr;
		return Capsule ? Capsule->GetScaledCapsuleRadius() : 40.f;
	}

	float CapsuleHalfHeight(const AActor* Actor)
	{
		const ACharacter* Character = Cast<ACharacter>(Actor);
		const UCapsuleComponent* Capsule = Character ? Character->GetCapsuleComponent() : nullptr;
		return Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 90.f;
	}

	UMaterialInstanceDynamic* MakeMaterial(UObject* Outer, const UDTVariantLookStyle& Style, UTexture* Texture, const FLinearColor& Color)
	{
		UMaterialInstanceDynamic* Material = Style.DecalMaterial ? UMaterialInstanceDynamic::Create(Style.DecalMaterial, Outer) : nullptr;
		if (Material)
		{
			if (Texture)
			{
				Material->SetTextureParameterValue(Pattern, Texture);
			}
			Material->SetVectorParameterValue(ColorParam, Color);
			Material->SetScalarParameterValue(IntensityParam, Style.Intensity);
			Material->SetScalarParameterValue(OpacityParam, 0.f);
		}
		return Material;
	}
}

// --- Style ---

const UDTVariantLookStyle* UDTVariantLookStyle::Get(const AActor* Caster)
{
	const ADTPlayerCharacter* Player = Cast<ADTPlayerCharacter>(Caster);
	return Player && Player->PlayerConfig ? Player->PlayerConfig->VariantLooks.Get() : nullptr;
}

bool UDTVariantLookStyle::GetTint(const AActor* Caster, FName VariantId, FLinearColor& OutColor)
{
	const ADTPlayerCharacter* Player = Cast<ADTPlayerCharacter>(Caster);
	const UVariantCatalog* Catalog = Player && Player->PlayerConfig ? Player->PlayerConfig->Variants.Get() : nullptr;
	const FVariantInfo* Variant = Catalog ? Catalog->FindVariant(VariantId) : nullptr;
	if (Variant)
	{
		OutColor = Variant->Tint;
	}
	return Variant != nullptr;
}

void UDTVariantLookStyle::Accent(const AActor* Caster, FName VariantId, const FVector& Location, float Radius)
{
	const UDTVariantLookStyle* Style = Get(Caster);
	FLinearColor Tint;
	if (!Style || !UDTCombatLibrary::HasVariant(Caster, VariantId) || !GetTint(Caster, VariantId, Tint))
	{
		return;
	}
	const float End = Radius > 0.f ? Radius : Style->AccentEndRadius;
	ADTVariantDecal::Show(Caster, Location, Style->AccentPattern, Tint, FMath::Min(Style->AccentStartRadius, End), End, Style->AccentTime);
}

void UDTVariantLookStyle::AccentAny(const AActor* Caster, std::initializer_list<FName> VariantIds, const FVector& Location, float Radius)
{
	for (const FName Id : VariantIds)
	{
		if (UDTCombatLibrary::HasVariant(Caster, Id))
		{
			Accent(Caster, Id, Location, Radius);
			return;
		}
	}
}

// --- Rings under a character ---

UDTVariantLookComponent::UDTVariantLookComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UDTVariantLookComponent::ShowRing(AActor* Target, const AActor* Caster, EDTVariantLook Look, float Duration, FLinearColor Color)
{
	const UDTVariantLookStyle* Style = UDTVariantLookStyle::Get(Caster);
	if (!Target || !Style || Duration <= 0.f)
	{
		return;
	}
	UDTVariantLookComponent* Looks = Target->FindComponentByClass<UDTVariantLookComponent>();
	if (!Looks)
	{
		Looks = NewObject<UDTVariantLookComponent>(Target, NAME_None, RF_Transient);
		if (!Looks)
		{
			return;
		}
		Looks->RegisterComponent();
	}
	Looks->Show(*Style, Look, Duration, Color);
}

bool UDTVariantLookComponent::IsShowing(EDTVariantLook Look) const
{
	return Rings.ContainsByPredicate([Look](const FRing& Ring) { return Ring.Look == Look && Ring.TimeLeft > 0.f; });
}

void UDTVariantLookComponent::Show(const UDTVariantLookStyle& InStyle, EDTVariantLook Look, float Duration, const FLinearColor& Color)
{
	Style = &InStyle;
	SetComponentTickEnabled(true);
	if (FRing* Existing = Rings.FindByPredicate([Look](const FRing& Ring) { return Ring.Look == Look; }))
	{
		Existing->TimeLeft = FMath::Max(Existing->TimeLeft, Duration); // A refresh never shortens it.
		return;
	}
	const FDTVariantRingLook* RingLook = InStyle.Rings.Find(Look);
	AActor* Owner = GetOwner();
	if (!RingLook || !Owner || !Owner->GetRootComponent())
	{
		return;
	}
	UDecalComponent* Decal = NewObject<UDecalComponent>(Owner, NAME_None, RF_Transient);
	UMaterialInstanceDynamic* Material = DTVariantLooksLocal::MakeMaterial(this, InStyle, RingLook->Pattern, Color.A > 0.f ? Color : RingLook->Color);
	if (!Decal || !Material)
	{
		return;
	}
	const float Radius = DTVariantLooksLocal::CapsuleRadius(Owner) * RingLook->RadiusScale;
	Decal->SetupAttachment(Owner->GetRootComponent());
	Decal->SortOrder = DTVariantLooksLocal::DrawAboveOtherDecals; // over a spell's own circle (Frenzy's, the cast zone)
	Decal->DecalSize = FVector(InStyle.DecalDepth, Radius, Radius);
	Decal->SetRelativeLocation(FVector(0.f, 0.f, -DTVariantLooksLocal::CapsuleHalfHeight(Owner)));
	Decal->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
	Decal->SetUsingAbsoluteRotation(true);
	Decal->RegisterComponent();
	// The material once registered (like the order markers): set before, the decal never showed.
	Decal->SetDecalMaterial(Material);
	Owned.Append({ Decal, Material });

	FRing& Ring = Rings.AddDefaulted_GetRef();
	Ring.Look = Look;
	Ring.Decal = Decal;
	Ring.Material = Material;
	Ring.TimeLeft = Duration;
}

void UDTVariantLookComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const AActor* Owner = GetOwner();
	const bool bAlive = UDTCombatLibrary::IsAlive(Owner);
	const UHealthComponent* Health = Owner ? Owner->FindComponentByClass<UHealthComponent>() : nullptr;
	const float FadeStep = Style && Style->FadeTime > KINDA_SMALL_NUMBER ? DeltaTime / Style->FadeTime : 1.f;
	for (FRing& Ring : Rings)
	{
		Ring.TimeLeft -= DeltaTime;
		// A shield ring goes with its shield; every ring goes with its character.
		if (!bAlive || (Ring.Look == EDTVariantLook::Shield && Health && Health->GetShield() <= 0))
		{
			Ring.TimeLeft = FMath::Min(Ring.TimeLeft, 0.f);
		}
		Ring.Fade = FMath::Clamp(Ring.Fade + (Ring.TimeLeft > 0.f ? FadeStep : -FadeStep), 0.f, 1.f);
		const FDTVariantRingLook* RingLook = Style ? Style->Rings.Find(Ring.Look) : nullptr;
		Ring.Spin += (RingLook ? RingLook->SpinSpeed : 0.f) * DeltaTime;
		if (UMaterialInstanceDynamic* Material = Ring.Material.Get())
		{
			Material->SetScalarParameterValue(DTVariantLooksLocal::OpacityParam, Ring.Fade);
		}
		if (UDecalComponent* Decal = Ring.Decal.Get())
		{
			// Turns around its projection axis (roll, like the order markers' rings): no render state rebuilt.
			Decal->SetWorldRotation(FRotator(-90.f, 0.f, 0.f) + FRotator(0.f, 0.f, Ring.Spin));
		}
	}
	// Gone and faded: the decal goes too.
	for (int32 Index = Rings.Num() - 1; Index >= 0; --Index)
	{
		if (Rings[Index].TimeLeft <= 0.f && Rings[Index].Fade <= 0.f)
		{
			if (UDecalComponent* Decal = Rings[Index].Decal.Get())
			{
				Owned.Remove(Decal);
				Owned.Remove(Rings[Index].Material.Get());
				Decal->DestroyComponent();
			}
			Rings.RemoveAt(Index);
		}
	}
	if (Rings.Num() == 0)
	{
		SetComponentTickEnabled(false);
	}
}

void UDTVariantLookComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (const FRing& Ring : Rings)
	{
		if (UDecalComponent* Decal = Ring.Decal.Get())
		{
			Decal->DestroyComponent();
		}
	}
	Rings.Reset();
	Owned.Reset();
	Super::EndPlay(EndPlayReason);
}

// --- A ring on the ground ---

ADTVariantDecal::ADTVariantDecal()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Decal = CreateDefaultSubobject<UDecalComponent>(TEXT("Decal"));
	Decal->SetupAttachment(RootComponent);
	Decal->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
}

ADTVariantDecal* ADTVariantDecal::Show(const AActor* Caster, const FVector& Location, UTexture* Pattern, const FLinearColor& Color,
	float InStartRadius, float InEndRadius, float InDuration, float InOpacity)
{
	const UDTVariantLookStyle* Style = UDTVariantLookStyle::Get(Caster);
	UWorld* World = Caster ? Caster->GetWorld() : nullptr;
	if (!Style || !World || !Style->DecalMaterial)
	{
		return nullptr;
	}
	const FVector Ground = UDTCombatLibrary::FindGroundBelow(World, Location, Caster);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADTVariantDecal* Ring = World->SpawnActor<ADTVariantDecal>(ADTVariantDecal::StaticClass(), Ground, FRotator::ZeroRotator, Params);
	if (!Ring)
	{
		return nullptr;
	}
	Ring->Material = DTVariantLooksLocal::MakeMaterial(Ring, *Style, Pattern, Color);
	Ring->Decal->SortOrder = DTVariantLooksLocal::DrawAboveOtherDecals;
	// Its full size once; the radius then moves with the scale (no render state rebuilt each frame: that flashed a
	// white box).
	Ring->Decal->DecalSize = FVector(Style->DecalDepth, FMath::Max(1.f, InEndRadius), FMath::Max(1.f, InEndRadius));
	Ring->Decal->MarkRenderStateDirty();
	Ring->Decal->SetDecalMaterial(Ring->Material);
	Ring->StartRadius = InStartRadius;
	Ring->EndRadius = InEndRadius;
	Ring->Duration = FMath::Max(0.05f, InDuration);
	Ring->FadeTime = FMath::Min(Style->FadeTime, Ring->Duration * 0.4f);
	Ring->Opacity = InOpacity;
	Ring->Depth = Style->DecalDepth;
	Ring->AdvanceTime(0.f);
	return Ring;
}

void ADTVariantDecal::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AdvanceTime(DeltaSeconds);
}

void ADTVariantDecal::AdvanceTime(float DeltaSeconds)
{
	Elapsed += DeltaSeconds;
	const float T = FMath::Clamp(Elapsed / Duration, 0.f, 1.f);
	Radius = FMath::Lerp(StartRadius, EndRadius, FMath::InterpEaseOut(0.f, 1.f, T, 2.f));
	if (Decal)
	{
		const float Scale = FMath::Max(0.01f, Radius / FMath::Max(1.f, EndRadius));
		Decal->SetRelativeScale3D(FVector(1.f, Scale, Scale));
	}
	const float FadeIn = FadeTime > 0.f ? FMath::Clamp(Elapsed / FadeTime, 0.f, 1.f) : 1.f;
	const float FadeOut = FadeTime > 0.f ? FMath::Clamp((Duration - Elapsed) / FadeTime, 0.f, 1.f) : 1.f;
	if (Material)
	{
		Material->SetScalarParameterValue(DTVariantLooksLocal::OpacityParam, Opacity * FMath::Min(FadeIn, FadeOut));
	}
	if (Elapsed >= Duration)
	{
		Destroy();
	}
}
