#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EngagementSubsystem.generated.h"

/** How melee attackers spread around one target and push apart. One per attacker type (in its data asset). */
USTRUCT(BlueprintType)
struct ENGAGEMENT_API FEngagementSpacingConfig
{
	GENERATED_BODY()

	/** Spread around the target on/off. Off: attackers walk straight at the target and may stack. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spacing")
	bool bUseSlots = true;

	/** Most places around one target. Attackers beyond them walk straight in and may overlap. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spacing", meta = (ClampMin = "1", ClampMax = "32"))
	int32 MaxSlots = 6;

	/** Smallest distance between two neighbouring places on the ring, in cm (fewer places on a small ring). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spacing", meta = (ClampMin = "1", Units = "cm"))
	float MinSlotSpacing = 130.f;

	/** An attacker counts as on its place within this distance of it, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spacing", meta = (ClampMin = "1", Units = "cm"))
	float SlotArriveTolerance = 60.f;

	/** Two agents closer than this push each other apart, in cm (centre to centre). 0 = no push. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Push", meta = (ClampMin = "0", Units = "cm"))
	float SeparationRadius = 110.f;

	/** Strength of the push at full overlap, as a fraction of the walk speed (0..1). Fades to 0 at SeparationRadius. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Push", meta = (ClampMin = "0", ClampMax = "1"))
	float SeparationStrength = 0.35f;

	/** With more neighbours than this inside SeparationRadius there is no push: a crowd is allowed to overlap. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Push", meta = (ClampMin = "0"))
	int32 MaxNeighboursForPush = 3;
};

/**
 * Melee spacing for one world. Attackers claim a free place on a ring around their target (the nearest free one), walk
 * to it and fight from there; when every place is taken they walk straight in. Registered agents push apart lightly
 * when only a few are close. Places are fixed world directions around the target, so they follow it as it moves.
 */
UCLASS()
class ENGAGEMENT_API UEngagementSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// --- Places ---

	/** Claims (or keeps) a place around Target for Attacker on a ring of RingRadius cm. Returns the place index, or
	 *  INDEX_NONE when every place is taken (the attacker then walks straight in). */
	int32 ClaimSlot(AActor* Attacker, AActor* Target, float RingRadius, const FEngagementSpacingConfig& Config);

	/** Frees the attacker's place, if any. */
	void ReleaseSlot(const AActor* Attacker);

	/** World location of the attacker's place (on the target's ground height). False if it holds none. */
	bool GetSlotLocation(const AActor* Attacker, FVector& OutLocation) const;

	/** Index of the attacker's place, or INDEX_NONE. */
	int32 GetSlotIndex(const AActor* Attacker) const;

	/** Number of places taken around Target. */
	int32 GetNumEngaged(const AActor* Target) const;

	// --- Push ---

	void RegisterAgent(AActor* Agent);
	void UnregisterAgent(const AActor* Agent);

	/** The push away from the other registered agents (horizontal, length <= SeparationStrength). */
	FVector GetSeparation(const AActor* Agent, const FEngagementSpacingConfig& Config) const;

	// --- Pure rules (tested) ---

	/** Places on a ring: as many as fit at MinSlotSpacing apart, between 1 and MaxSlots. */
	static int32 ComputeSlotCount(float RingRadius, const FEngagementSpacingConfig& Config);

	/** Place Index of Count on a ring of Radius around Center (place 0 along +X, then counter-clockwise). */
	static FVector ComputeSlotLocation(const FVector& Center, float Radius, int32 Index, int32 Count);

	/** The free place nearest to From. INDEX_NONE if none is free. */
	static int32 PickNearestFreeSlot(const FVector& From, const FVector& Center, float Radius, const TArray<bool>& Taken);

	/** Push for an agent at Self from agents at Others (horizontal, fades with distance, none in a crowd). */
	static FVector ComputeSeparation(const FVector& Self, const TArray<FVector>& Others, const FEngagementSpacingConfig& Config);

private:
	struct FTargetRing
	{
		TWeakObjectPtr<AActor> Target;
		float Radius = 0.f;
		TArray<TWeakObjectPtr<AActor>> Slots;
	};

	FTargetRing* FindRing(const AActor* Target);
	const FTargetRing* FindRingOf(const AActor* Attacker, int32& OutIndex) const;
	void PruneStale();

	TArray<FTargetRing> Rings;
	TArray<TWeakObjectPtr<AActor>> Agents;
};
