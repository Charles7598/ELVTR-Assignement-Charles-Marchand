#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DTOrderMarkerStyle.generated.h"

class UMaterialInterface;
class USoundBase;
class UStaticMesh;
class UTexture;

/**
 * How the world markers of the army orders look (designer, 2026-11-19, W2-UI-12, concept review/... order markers):
 * an aim ring that follows the crosshair while the order bar is open, the Move banner planted where the group goes,
 * crossed blades and a chevron on the enemy of an Attack, a shield ring pulsing at the hero's feet for Protect, and a
 * ring of thorns in the rank colour under the corpse a corpse spell aims at. Every asset and number lives here
 * (DA_OrderMarkerStyle, set on the player config). Read by UDTOrderMarkerComponent and ADTOrderMarker.
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTOrderMarkerStyle : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// --- Materials ---

	/** Decal of every ring: its texture parameter "Pattern" (white on black), vector "Color", scalars "Intensity", "Opacity". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Materials")
	TObjectPtr<UMaterialInterface> DecalMaterial;

	/** Glowing meshes (banner cloth, blades, chevron, light pillar, aim dots): vector "Color", scalars "Intensity", "Opacity". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Materials")
	TObjectPtr<UMaterialInterface> GlowMaterial;

	/** The gold parts (banner pole tip): same parameters as GlowMaterial, its own colour. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Materials")
	TObjectPtr<UMaterialInterface> GoldMaterial;

	// --- Ring patterns (decal textures) ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Patterns")
	TObjectPtr<UTexture> AimPattern;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Patterns")
	TObjectPtr<UTexture> MovePattern;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Patterns")
	TObjectPtr<UTexture> AttackPattern;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Patterns")
	TObjectPtr<UTexture> ProtectPattern;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Patterns")
	TObjectPtr<UTexture> CorpsePattern;

	// --- Meshes ---

	/** The Move banner: pole and cloth (material slot 0 glows in the group colour, slot 1 is gold). Pivot at the pole's foot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Meshes")
	TObjectPtr<UStaticMesh> BannerMesh;

	/** One spectral blade of the Attack marker, along +Z, pivot at its hilt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Meshes")
	TObjectPtr<UStaticMesh> BladeMesh;

	/** The chevron floating above the attacked enemy, pointing down. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Meshes")
	TObjectPtr<UStaticMesh> ChevronMesh;

	/** A soft column of light rising from a ring (1 m tall, 1 m wide; its V coordinate fades it upward). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Meshes")
	TObjectPtr<UStaticMesh> PillarMesh;

	/** One dot of the dotted line from the hand to the aim ring. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Meshes")
	TObjectPtr<UStaticMesh> DotMesh;

	// --- Colours ---

	/** Colour of each command group's markers (group I, II, III), like the HUD's group colours. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colours")
	TArray<FLinearColor> GroupColors = { FLinearColor(0.25f, 0.88f, 0.82f), FLinearColor(0.88f, 0.48f, 0.25f), FLinearColor(0.42f, 0.61f, 0.94f) };

	/** The aim ring out of range: greyed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colours")
	FLinearColor InvalidColor = FLinearColor(0.35f, 0.38f, 0.4f);

	/** The ring at the attacked enemy's feet (the blades and chevron take the group colour). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colours")
	FLinearColor AttackRingColor = FLinearColor(0.9f, 0.25f, 0.08f);

	/** The light rising from the aimed corpse's ring (its ring takes the corpse's rank colour). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colours")
	FLinearColor CorpseWispColor = FLinearColor(0.05f, 0.745f, 0.63f);

	/** Glow of every marker. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colours", meta = (ClampMin = "0"))
	float Intensity = 4.f;

	/** Opacity of an invalid aim ring. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colours", meta = (ClampMin = "0", ClampMax = "1"))
	float InvalidOpacity = 0.35f;

	/** Opacity of a Move or Attack marker once settled (it stays while the order holds). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colours", meta = (ClampMin = "0", ClampMax = "1"))
	float HoldOpacity = 0.55f;

	// --- Sizes (cm) ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sizes", meta = (ClampMin = "1", Units = "cm"))
	float AimRadius = 110.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sizes", meta = (ClampMin = "1", Units = "cm"))
	float MoveRadius = 140.f;

	/** Once settled, the Move ring shrinks to this share of MoveRadius. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sizes", meta = (ClampMin = "0.05", ClampMax = "1"))
	float MoveHoldScale = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sizes", meta = (ClampMin = "1", Units = "cm"))
	float AttackRadius = 110.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sizes", meta = (ClampMin = "1", Units = "cm"))
	float ProtectRadius = 220.f;

	/** The Protect ring grows to this radius as it pulses out toward the soldiers. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sizes", meta = (ClampMin = "1", Units = "cm"))
	float ProtectPulseRadius = 900.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sizes", meta = (ClampMin = "1", Units = "cm"))
	float CorpseRadius = 110.f;

	/** The Move ripple grows to this many times MoveRadius. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sizes", meta = (ClampMin = "1"))
	float RippleScale = 3.f;

	/** Size of the banner (1 = the mesh, about 2 m tall). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sizes", meta = (ClampMin = "0.01"))
	float BannerScale = 1.f;

	/** Size of the blades (1 = the mesh, about 1.6 m long). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sizes", meta = (ClampMin = "0.01"))
	float BladeScale = 1.f;

	/** How far the crossed blades lean from upright, in degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sizes", meta = (ClampMin = "0", ClampMax = "80", Units = "deg"))
	float BladeLean = 38.f;

	/** How high above the attacked enemy's head the chevron floats, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sizes", meta = (Units = "cm"))
	float ChevronHeight = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sizes", meta = (ClampMin = "0.01"))
	float ChevronScale = 1.f;

	/** Height of the light rising from the aim ring and the aimed corpse's ring, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sizes", meta = (ClampMin = "0", Units = "cm"))
	float PillarHeight = 120.f;

	/** Dots of the line from the hand to the aim ring, how high its arc rises (cm) and each dot's size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sizes", meta = (ClampMin = "0", ClampMax = "64"))
	int32 DotCount = 16;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sizes", meta = (ClampMin = "0", Units = "cm"))
	float ArcHeight = 140.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sizes", meta = (ClampMin = "0.001"))
	float DotScale = 0.06f;

	/** The bone of the hero's spell hand, where the dotted line starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sizes")
	FName HandBone = TEXT("hand_r");

	// --- Timing (s) ---

	/** The Move ring snaps shut, then the banner drops and plants itself. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", Units = "s"))
	float SnapTime = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", Units = "s"))
	float PlantTime = 0.2f;

	/** The ripple of a planted banner, and the time a Move or Attack marker takes to settle to HoldOpacity. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0.01", Units = "s"))
	float RippleTime = 0.6f;

	/** The Attack blades slam in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", Units = "s"))
	float LockTime = 0.15f;

	/** The Protect pulse. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0.01", Units = "s"))
	float ProtectPulseTime = 0.7f;

	/** Markers fade out in this time when their order ends. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0.01", Units = "s"))
	float FadeOutTime = 0.3f;

	/** The chevron bobs up and down this far (cm), this many times per second; the rings breathe with it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", Units = "cm"))
	float BobAmplitude = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0"))
	float BobSpeed = 1.2f;

	// --- Audio ---

	/** Played when each order is given (one picked at random). Empty = silent (review/sons.csv). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> MoveSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> AttackSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> ProtectSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0"))
	float Volume = 0.8f;

	/** The colour of command group Group (0-based); white when the list has none for it. */
	FLinearColor GetGroupColor(int32 Group) const { return GroupColors.IsValidIndex(Group) ? GroupColors[Group] : FLinearColor::White; }
};
