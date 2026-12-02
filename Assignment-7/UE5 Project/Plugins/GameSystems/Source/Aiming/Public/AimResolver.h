#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "AimResolver.generated.h"

/** What the aiming component knows when it resolves the aim: the camera ray and what it hit. */
USTRUCT(BlueprintType)
struct AIMING_API FAimQuery
{
	GENERATED_BODY()

	/** Camera position. */
	UPROPERTY(BlueprintReadOnly, Category = "Aiming")
	FVector ViewOrigin = FVector::ZeroVector;

	/** Camera forward (through the screen-centre crosshair), normalised. */
	UPROPERTY(BlueprintReadOnly, Category = "Aiming")
	FVector ViewDirection = FVector::ForwardVector;

	/** Where the crosshair ray ends: the first blocking hit, or the end of the trace. */
	UPROPERTY(BlueprintReadOnly, Category = "Aiming")
	FVector TracePoint = FVector::ZeroVector;

	/** The actor the crosshair ray hit, if any. */
	UPROPERTY(BlueprintReadOnly, Category = "Aiming")
	TWeakObjectPtr<AActor> TraceActor;
};

/** A possible soft target near the crosshair ray. */
USTRUCT(BlueprintType)
struct AIMING_API FAimCandidate
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Aiming")
	TWeakObjectPtr<AActor> Actor;

	UPROPERTY(BlueprintReadOnly, Category = "Aiming")
	FVector Point = FVector::ZeroVector;
};

/** The resolved aim. */
USTRUCT(BlueprintType)
struct AIMING_API FAimResult
{
	GENERATED_BODY()

	/** The world point spells should travel to. */
	UPROPERTY(BlueprintReadOnly, Category = "Aiming")
	FVector AimPoint = FVector::ZeroVector;

	/** The targeted actor, if any (the actor under the crosshair, or the soft target). */
	UPROPERTY(BlueprintReadOnly, Category = "Aiming")
	TWeakObjectPtr<AActor> Target;

	/** True when the target was picked by aim assist rather than by the raw crosshair ray. */
	UPROPERTY(BlueprintReadOnly, Category = "Aiming")
	bool bAssisted = false;
};

/**
 * Decides where the player is aiming from the camera ray. A data asset, so a game swaps or adds resolvers
 * without code changes in the aiming component. Resolvers are stateless.
 */
UCLASS(Abstract, BlueprintType)
class AIMING_API UAimResolver : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Shown in debug and in the HUD when the designer toggles resolvers. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aiming")
	FText DisplayName;

	/** Radius around the crosshair ray in which the component gathers candidates. 0 = no candidates needed. */
	virtual float GetCandidateSearchRadius() const { return 0.f; }

	/** Max distance from the camera at which candidates are gathered. */
	virtual float GetCandidateSearchDistance() const { return 0.f; }

	virtual FAimResult Resolve(const FAimQuery& Query, const TArray<FAimCandidate>& Candidates) const PURE_VIRTUAL(UAimResolver::Resolve, return FAimResult(););
};

/** Raw aim: exactly what is under the crosshair. */
UCLASS(BlueprintType)
class AIMING_API UAimResolver_Raw : public UAimResolver
{
	GENERATED_BODY()

public:
	virtual FAimResult Resolve(const FAimQuery& Query, const TArray<FAimCandidate>& Candidates) const override;
};

/**
 * Soft-target assist: if a targetable actor is close enough to the crosshair ray, aim at it.
 * Picks the candidate with the smallest angle to the ray. Otherwise falls back to raw aim.
 */
UCLASS(BlueprintType)
class AIMING_API UAimResolver_SoftTarget : public UAimResolver
{
	GENERATED_BODY()

public:
	/** Max angle between the crosshair ray and the direction to the target, in degrees. PLACEHOLDER. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aiming", meta = (ClampMin = "0", ClampMax = "90", Units = "deg"))
	float MaxAngleDegrees = 6.f;

	/** Max distance between the crosshair ray and the target point, in cm. PLACEHOLDER. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aiming", meta = (ClampMin = "0", Units = "cm"))
	float MaxDistanceFromRay = 150.f;

	/** Targets further than this from the camera are ignored, in cm. PLACEHOLDER. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aiming", meta = (ClampMin = "0", Units = "cm"))
	float MaxTargetDistance = 5000.f;

	virtual float GetCandidateSearchRadius() const override { return MaxDistanceFromRay; }
	virtual float GetCandidateSearchDistance() const override { return MaxTargetDistance; }
	virtual FAimResult Resolve(const FAimQuery& Query, const TArray<FAimCandidate>& Candidates) const override;
};
