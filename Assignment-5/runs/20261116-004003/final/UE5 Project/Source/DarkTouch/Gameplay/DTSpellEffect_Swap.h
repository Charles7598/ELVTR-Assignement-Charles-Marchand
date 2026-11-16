#pragma once

#include "CoreMinimal.h"
#include "DTSpellEffect_OnSoldier.h"
#include "DTSpellEffect_Swap.generated.h"

class ADTEnemyCharacter;
class UMaterialInterface;
class UNiagaraSystem;
class USoundBase;
class UStaticMesh;

/**
 * Swap (canon): the player swaps places with one of his soldiers, the one under the crosshair within Range.
 * Canon look (designer, 2026-11-08 and the concept of 2026-11-13): a thread links the arm to the soldier over a rune;
 * the camera travels to the soldier first while both collapse into smoke; two streaks cross in a flash, and each one
 * comes out of the smoke in the other's place, leaving a fading shadow afterimage where it stood.
 * The effect spawns an ADTSwapSequence that plays all of it. Every number and every asset lives in this asset.
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTSpellEffect_Swap : public UDTSpellEffect_OnSoldier
{
	GENERATED_BODY()

public:
	// --- Timing ---

	/** Seconds from the cast to the exchange: the camera travels and both bodies sink into the smoke meanwhile. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", Units = "s"))
	float TravelTime = 0.4f;

	/** The camera follows the swap (canon: it travels to the soldier first). Off = it jumps with the player. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing")
	bool bCameraTravels = true;

	/** Seconds the view takes to settle back on the player's own camera after the exchange. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", Units = "s"))
	float CameraReturnBlend = 0.15f;

	/** Seconds the smoke keeps coming after the exchange (it hides the arrival), then it thins out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", Units = "s"))
	float SmokeAfterSwap = 0.35f;

	/** Seconds the shadow afterimage left at each starting place takes to fade. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", Units = "s"))
	float AfterimageTime = 0.8f;

	// --- Look ---

	/** The thread from the arm to the soldier: a mesh 100 cm tall along Z, 100 cm wide (the engine cylinder). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UStaticMesh> LinkMesh;

	/** Material of the thread. Its scalar "Opacity" fades it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UMaterialInterface> LinkMaterial;

	/** Thickness of the thread, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0", Units = "cm"))
	float LinkWidth = 4.f;

	/** Rune drawn on the ground under the soldier until the exchange (a decal material). Empty = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UMaterialInterface> RuneMaterial;

	/** Radius of the rune, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0", Units = "cm"))
	float RuneRadius = 110.f;

	/** Smoke each body collapses into, attached to it from the cast until SmokeAfterSwap after the exchange. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UNiagaraSystem> SmokeSystem;

	/** Colour user parameters sent to SmokeSystem (NS_SwapSmoke: AuraColor = the smoke, EdgeColor = its edges). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TMap<FName, FLinearColor> SmokeColors;

	/** Float user parameters sent to SmokeSystem (NS_SwapSmoke: Glow = light given off by the edges, Fade). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TMap<FName, float> SmokeFloats;

	/** Flash where the two streaks cross, halfway between them, at the exchange (X along the thread). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UNiagaraSystem> FlashSystem;

	/** Ring of smoke and sparks at each arrival point, at the exchange. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UNiagaraSystem> ArrivalSystem;

	/** Material of the shadow afterimages (skeletal mesh). Its scalar "Opacity" fades them. Empty = no afterimage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UMaterialInterface> AfterimageMaterial;

	// --- Audio ---

	/** Played at both places at the exchange (one picked at random each time). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> SwapSounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0"))
	float SwapVolume = 1.f;

	/** Plays one of SwapSounds at Location. */
	void PlaySwapSound(const UObject* WorldContext, const FVector& Location) const;

	virtual void Execute(const FSpellExecutionContext& Context) const override;
};
