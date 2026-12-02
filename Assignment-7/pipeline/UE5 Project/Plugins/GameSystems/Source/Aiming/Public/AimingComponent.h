#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AimResolver.h"
#include "AimingComponent.generated.h"

class UAimingConfig;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FAimResolverChangedSignature, int32, ResolverIndex, FText, ResolverName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCrosshairScreenPositionChangedSignature, FVector2D, NormalizedScreenPosition);

/**
 * Crosshair aiming. Traces from the camera through the crosshair's screen position (config, e.g. above the
 * character's head; screen centre by default), lets the active resolver (raw or soft target) pick the aim point,
 * and gives the direction from the spell origin socket (hand) to that point. Needs a pawn owner with a player
 * controller for the camera view; otherwise it aims along the owner's eyes.
 * The crosshair screen position has one source of truth: GetCrosshairScreenPosition() (+ its change event).
 */
UCLASS(ClassGroup = (GameSystems), meta = (BlueprintSpawnableComponent))
class AIMING_API UAimingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAimingComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aiming")
	TObjectPtr<UAimingConfig> Config;

	UPROPERTY(BlueprintAssignable, Category = "Aiming|Events")
	FAimResolverChangedSignature OnResolverChanged;

	/** Resolves the aim now. */
	UFUNCTION(BlueprintCallable, Category = "Aiming")
	FAimResult ComputeAim() const;

	/** World position spells leave from (origin socket, or actor location). */
	UFUNCTION(BlueprintPure, Category = "Aiming")
	FVector GetAimOrigin() const;

	/** Normalised direction from the spell origin to the current aim point. */
	UFUNCTION(BlueprintCallable, Category = "Aiming")
	FVector GetAimDirectionFromOrigin() const;

	/** Normalised direction from any world position to the current aim point (a spell that does not leave the origin socket). */
	UFUNCTION(BlueprintCallable, Category = "Aiming")
	FVector GetAimDirectionFrom(const FVector& Origin) const;

	/** Switches to the next resolver in the config (Raw -> SoftTarget -> Raw...). */
	UFUNCTION(BlueprintCallable, Category = "Aiming")
	void CycleResolver();

	UFUNCTION(BlueprintCallable, Category = "Aiming")
	void SetResolverIndex(int32 NewIndex);

	UFUNCTION(BlueprintPure, Category = "Aiming")
	int32 GetResolverIndex() const { return ResolverIndex; }

	UFUNCTION(BlueprintPure, Category = "Aiming")
	UAimResolver* GetActiveResolver() const;

	UFUNCTION(BlueprintPure, Category = "Aiming")
	FText GetActiveResolverName() const;

	/** The crosshair changed place on screen (SetCrosshairScreenPosition). The HUD crosshair follows it. */
	UPROPERTY(BlueprintAssignable, Category = "Aiming|Events")
	FCrosshairScreenPositionChangedSignature OnCrosshairScreenPositionChanged;

	/** Crosshair position on screen, as a fraction of the viewport (0..1). The aim ray goes through it. */
	UFUNCTION(BlueprintPure, Category = "Aiming")
	FVector2D GetCrosshairScreenPosition() const;

	/** Moves the crosshair at runtime (e.g. from a settings menu); overrides the config value until cleared. */
	UFUNCTION(BlueprintCallable, Category = "Aiming")
	void SetCrosshairScreenPosition(FVector2D NormalizedScreenPosition);

	/** Back to the config's crosshair position. */
	UFUNCTION(BlueprintCallable, Category = "Aiming")
	void ClearCrosshairScreenPositionOverride();

	/** Camera position and the direction of the ray through the crosshair. */
	UFUNCTION(BlueprintCallable, Category = "Aiming")
	void GetCrosshairRay(FVector& OutViewLocation, FVector& OutDirection) const;

	/**
	 * Direction of the ray from a perspective camera through a screen point (fraction of the viewport), with the
	 * horizontal field of view kept fixed (Unreal's default). Pure math, used when there is no viewport.
	 */
	static FVector ComputeScreenRayDirection(const FRotator& ViewRotation, float HorizontalFOVDegrees, float AspectRatio, const FVector2D& NormalizedScreenPosition);

protected:
	virtual void BeginPlay() override;

private:
	void GetView(FVector& OutLocation, FVector& OutDirection) const;
	void GatherCandidates(const FAimQuery& Query, const UAimResolver& Resolver, TArray<FAimCandidate>& OutCandidates) const;

	int32 ResolverIndex = 0;
	FVector2D CrosshairOverride = FVector2D::ZeroVector;
	bool bHasCrosshairOverride = false;
};
