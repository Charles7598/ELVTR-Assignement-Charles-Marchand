#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataAsset.h"
#include "GameFramework/Actor.h"
#include "DTVariantLooks.generated.h"

class UDecalComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class UTexture;

/** What a variant shows on a character while its effect lasts (a ring under the feet). */
UENUM(BlueprintType)
enum class EDTVariantLook : uint8
{
	/** A shield (Guarding Nova, Protective Swap): until it is used up or runs out. */
	Shield,
	/** Slowed (Grave Splinters, War Cry). */
	Slow,
	/** Takes more damage (Marking Bolt, Greedy Hands). */
	Vulnerable,
	/** Deals less damage (Weakening Rot). */
	Weakened,
	/** Moves faster (Smoke Swap). */
	Haste,
	/** Heals from its hits (Voracious Frenzy). */
	Lifesteal,
	/** Deals more damage (Reap Damage). */
	Empowered,
	/** Takes less damage (Reap Defence). */
	Guarded
};

/** The ring of one look: its pattern (the order markers' ring art), its colour, its size under the character. */
USTRUCT(BlueprintType)
struct DARKTOUCH_API FDTVariantRingLook
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UTexture> Pattern;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FLinearColor Color = FLinearColor(0.25f, 0.88f, 0.82f, 1.f);

	/** Ring radius, times the character's capsule radius. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0"))
	float RadiusScale = 3.f;

	/** Turning speed, degrees per second (negative: the other way). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float SpinSpeed = 25.f;
};

/**
 * The looks of the spell variants (designer, 2026-12-01: "a tint or a detail per variant, so the equipped one reads in
 * play"), built on the order markers' ring decal: an accent ring in the variant's colour where its spell lands, a ring
 * under each character a variant affects (shield, slow, mark...), and the rings of the variants that stay on the
 * ground. Set on DA_PlayerConfig (VariantLooks). All numbers here.
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTVariantLookStyle : public UDataAsset
{
	GENERATED_BODY()

public:
	/** The ring decal material (M_OrderDecal: Pattern, Color, Intensity, Opacity). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rings")
	TObjectPtr<UMaterialInterface> DecalMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rings", meta = (ClampMin = "0"))
	float Intensity = 1.6f;

	/** Seconds a ring takes to appear and to go. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rings", meta = (ClampMin = "0", Units = "s"))
	float FadeTime = 0.25f;

	/** How far the rings project, up and down, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rings", meta = (ClampMin = "1", Units = "cm"))
	float DecalDepth = 300.f;

	/** The ring of each look under a character. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rings")
	TMap<EDTVariantLook, FDTVariantRingLook> Rings;

	// --- Accent: the variant's colour where its spell lands ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accent")
	TObjectPtr<UTexture> AccentPattern;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accent", meta = (ClampMin = "0", Units = "cm"))
	float AccentStartRadius = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accent", meta = (ClampMin = "0", Units = "cm"))
	float AccentEndRadius = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accent", meta = (ClampMin = "0.05", Units = "s"))
	float AccentTime = 0.7f;

	// --- Zones: the variants that stay on the ground ---

	/** Grave Splinters' shards, Creeping Hands' circle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zones")
	TObjectPtr<UTexture> ZonePattern;

	/** Slow Nova's circle waiting for its second hit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zones")
	TObjectPtr<UTexture> PendingPattern;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zones", meta = (ClampMin = "0", ClampMax = "1"))
	float ZoneOpacity = 0.8f;

	/** The player's style (DA_PlayerConfig), or null. */
	static const UDTVariantLookStyle* Get(const AActor* Caster);

	/** The colour of a variant (DA_Variants), false when unknown. */
	static bool GetTint(const AActor* Caster, FName VariantId, FLinearColor& OutColor);

	/** An accent ring in the variant's colour at Location (on the ground below it), when Caster has it equipped. */
	static void Accent(const AActor* Caster, FName VariantId, const FVector& Location, float Radius = 0.f);

	/** Accent of the first of these variants Caster has equipped (one spell's variants: one is equipped at most). */
	static void AccentAny(const AActor* Caster, std::initializer_list<FName> VariantIds, const FVector& Location, float Radius = 0.f);
};

/**
 * The look rings under a character (one per look, refreshed when shown again), added to it the first time.
 */
UCLASS(ClassGroup = (DarkTouch))
class DARKTOUCH_API UDTVariantLookComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDTVariantLookComponent();

	/** Shows Look under Target for Duration seconds (a Shield ring also goes when the shield is used up). Colour:
	 *  the style's, unless Color has some alpha. */
	static void ShowRing(AActor* Target, const AActor* Caster, EDTVariantLook Look, float Duration, FLinearColor Color = FLinearColor::Transparent);

	/** True while Look's ring shows (tests). */
	bool IsShowing(EDTVariantLook Look) const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	struct FRing
	{
		EDTVariantLook Look = EDTVariantLook::Shield;
		TWeakObjectPtr<UDecalComponent> Decal;
		TWeakObjectPtr<UMaterialInstanceDynamic> Material;
		float TimeLeft = 0.f;
		float Fade = 0.f;
		float Spin = 0.f;
	};

	void Show(const UDTVariantLookStyle& InStyle, EDTVariantLook Look, float Duration, const FLinearColor& Color);

	UPROPERTY(Transient)
	TObjectPtr<const UDTVariantLookStyle> Style;

	/** Keeps the decals and their materials alive (FRing holds weak pointers). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UObject>> Owned;

	TArray<FRing> Rings;
};

/**
 * A ring on the ground at a place: a variant's accent (it grows and fades), or the look of a variant that stays on the
 * ground (its zone drives the radius).
 */
UCLASS(NotBlueprintable)
class DARKTOUCH_API ADTVariantDecal : public AActor
{
	GENERATED_BODY()

public:
	ADTVariantDecal();

	/** A ring on the ground below Location, from StartRadius to EndRadius over Duration, fading in and out. */
	static ADTVariantDecal* Show(const AActor* Caster, const FVector& Location, UTexture* Pattern, const FLinearColor& Color,
		float StartRadius, float EndRadius, float Duration, float Opacity = 1.f);

	virtual void Tick(float DeltaSeconds) override;

	/** Moves its clock (Tick does it; tests call it). */
	void AdvanceTime(float DeltaSeconds);

	float GetRadius() const { return Radius; }

private:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UDecalComponent> Decal;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Material;

	float StartRadius = 0.f;
	float EndRadius = 0.f;
	float Radius = 0.f;
	float Duration = 1.f;
	float Elapsed = 0.f;
	float FadeTime = 0.2f;
	float Opacity = 1.f;
	float Depth = 300.f;
};
