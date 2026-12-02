#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EffectWarmUpSubsystem.generated.h"

class AActor;
class UMaterialInterface;
class UNiagaraSystem;
class UStaticMesh;

/** How a warm-up runs. */
USTRUCT(BlueprintType)
struct EFFECTWARMUP_API FEffectWarmUpSettings
{
	GENERATED_BODY()

	/** Where the hidden copies of the effects are created (out of sight, e.g. far under the level). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warm Up")
	FVector Location = FVector(0.f, 0.f, -50000.f);

	/** How many references deep the search follows from the roots (data asset -> spell -> effect class -> its components). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warm Up", meta = (ClampMin = "1"))
	int32 MaxDepth = 8;

	/** The warm-up never lasts longer than this, even if the GPU driver is still compiling. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warm Up", meta = (ClampMin = "0", Units = "s"))
	float MaxSeconds = 20.f;

	/** It lasts at least this long, so the engine has issued its requests before the count is read. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warm Up", meta = (ClampMin = "0", Units = "s"))
	float MinSeconds = 0.5f;

	/** The mesh that carries surface materials found on their own (not on a mesh or an effect). None = skip them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warm Up")
	TObjectPtr<UStaticMesh> SurfaceMesh;
};

/** What a search found: every effect, mesh and material the roots can show. */
USTRUCT(BlueprintType)
struct EFFECTWARMUP_API FEffectWarmUpAssets
{
	GENERATED_BODY()

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Warm Up")
	TArray<TObjectPtr<UNiagaraSystem>> Systems;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Warm Up")
	TArray<TObjectPtr<UStaticMesh>> Meshes;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Warm Up")
	TArray<TObjectPtr<UMaterialInterface>> SurfaceMaterials;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Warm Up")
	TArray<TObjectPtr<UMaterialInterface>> DecalMaterials;

	int32 Num() const { return Systems.Num() + Meshes.Num() + SurfaceMaterials.Num() + DecalMaterials.Num(); }
};

/**
 * Effect warm-up. A packaged game compiles the GPU pipeline states (PSOs) of a mesh, material or Niagara effect the
 * first time it appears, and by default the engine does not draw it until they are ready
 * (r.PSOPrecache.ProxyCreationStrategy 1): a short effect is then never seen the first time it plays.
 * Start() finds every effect the given roots can show (following object and class references: data assets, spell
 * effects, Blueprint classes and their components), creates a hidden copy of each one so the engine compiles them,
 * waits until the compile queue is empty, then removes the copies. The game shows a loading screen meanwhile.
 */
UCLASS()
class EFFECTWARMUP_API UEffectWarmUpSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Every Niagara system, static mesh and material reachable from Roots (MaxDepth references deep). */
	static FEffectWarmUpAssets CollectAssets(const TArray<UObject*>& Roots, int32 MaxDepth);

	/** Creates the hidden copies and starts waiting. A warm-up already running is replaced. */
	void Start(const TArray<UObject*>& Roots, const FEffectWarmUpSettings& InSettings);

	UFUNCTION(BlueprintPure, Category = "Warm Up")
	bool IsWarmingUp() const { return bWarmingUp; }

	/** Effects, meshes and materials of the current (or last) warm-up. */
	UFUNCTION(BlueprintPure, Category = "Warm Up")
	int32 GetAssetCount() const { return Assets.Num(); }

	/** PSO compiles still queued in the whole engine, the warm-up's and everything else's (for the log). */
	static int32 GetPendingCompiles();

	/** Hidden copies whose PSOs are still compiling (0 when precaching is off, e.g. in the editor). The warm-up waits
	 *  for these only, at high priority. */
	UFUNCTION(BlueprintPure, Category = "Warm Up")
	int32 GetPendingCopies() const;

	/** Advances the warm-up (called every frame, the game paused or not). Ends it once done or out of time. */
	void Advance(float DeltaSeconds);

	/** Broadcast once when a warm-up ends. */
	FSimpleMulticastDelegate OnFinished;

	// UTickableWorldSubsystem
	virtual void Tick(float DeltaSeconds) override;
	virtual bool IsTickable() const override { return bWarmingUp; }
	virtual bool IsTickableWhenPaused() const override { return true; }
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

private:
	void Finish();

	UPROPERTY(Transient)
	FEffectWarmUpAssets Assets;

	UPROPERTY(Transient)
	TObjectPtr<AActor> Holder;

	/** The hidden copies the engine draws with PSOs (meshes and Niagara effects). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPrimitiveComponent>> Copies;

	UPROPERTY(Transient)
	FEffectWarmUpSettings Settings;

	float Elapsed = 0.f;
	bool bWarmingUp = false;
};
