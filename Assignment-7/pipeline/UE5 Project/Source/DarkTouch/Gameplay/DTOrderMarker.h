#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DTOrderMarker.generated.h"

class UDecalComponent;
class UDTOrderMarkerStyle;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/** What a world marker shows (see UDTOrderMarkerStyle). */
UENUM(BlueprintType)
enum class EDTOrderMarkerKind : uint8
{
	/** The ring under the crosshair while the order bar is open, a dotted line from the hand to it. */
	Aim,
	/** Move: the ring snaps shut, a banner plants itself, a ripple runs out, then a small marker holds the place. */
	Move,
	/** Attack: crossed blades slam in at the enemy's feet, a chevron floats above its head; it follows the enemy. */
	Attack,
	/** Protect: a shield ring at the hero's feet pulses out once toward the soldiers. */
	Protect,
	/** The corpse a corpse spell aims at: a ring of thorns in its rank colour, light rising from it. */
	Corpse
};

/**
 * One world marker of the army orders (designer, 2026-11-19, W2-UI-12, from the concept). Spawned and driven by
 * UDTOrderMarkerComponent; every asset and number in UDTOrderMarkerStyle. A missing asset leaves its part out.
 */
UCLASS(NotBlueprintable)
class DARKTOUCH_API ADTOrderMarker : public AActor
{
	GENERATED_BODY()

public:
	ADTOrderMarker();

	void Init(const UDTOrderMarkerStyle* InStyle, EDTOrderMarkerKind InKind, const FLinearColor& InColor);

	/** Aim: where the ring stands, where the line starts, and whether an order would go there. */
	void SetAim(const FVector& Ground, const FVector& Hand, bool bValid);

	/** Attack, Corpse, Protect: the actor the marker stays under (an Attack's enemy, the aimed corpse, the hero). */
	void SetTarget(AActor* InTarget);
	AActor* GetTarget() const { return Target.Get(); }

	/** Moves the marker's colour (a corpse's rank). */
	void SetColor(const FLinearColor& InColor);

	/** Fades out, then the actor goes. */
	void FadeOut();
	bool IsFadingOut() const { return bFadingOut; }

	EDTOrderMarkerKind GetKind() const { return Kind; }
	bool IsValidAim() const { return bValidAim; }
	/** Opacity now (0 to 1), before the fade out. */
	float GetOpacity() const { return Opacity; }
	/** Move: the banner has planted itself. */
	bool HasPlanted() const { return bPlanted; }

	/** Advances the animation (called by Tick; tests call it directly). */
	void Advance(float DeltaSeconds);

	virtual void Tick(float DeltaSeconds) override;

private:
	UMaterialInstanceDynamic* MakeMaterial(UMaterialInterface* Parent);
	void SetupMesh(UStaticMeshComponent* Mesh, UStaticMesh* Asset);
	void ApplyLook(float RingScale, float RingOpacity, float GlowOpacity);
	FVector GetTargetGround() const;
	float GetRingRadius() const;
	void UpdateDots();

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UDecalComponent> Ring;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UDecalComponent> Ripple;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Pillar;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Banner;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BladeA;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BladeB;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Chevron;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> Dots;

	UPROPERTY(Transient)
	TObjectPtr<const UDTOrderMarkerStyle> Style;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RingMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RippleMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GlowMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GoldMaterial;

	TWeakObjectPtr<AActor> Target;
	EDTOrderMarkerKind Kind = EDTOrderMarkerKind::Aim;
	FLinearColor Color = FLinearColor::White;
	FVector AimHand = FVector::ZeroVector;
	float Age = 0.f;
	float Opacity = 0.f;
	float FadeLeft = 0.f;
	bool bValidAim = true;
	bool bFadingOut = false;
	bool bPlanted = false;
};
