#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CameraRigConfig.generated.h"

/** Third-person over-the-shoulder camera numbers: boom offset, arm length and mouse-wheel zoom. */
UCLASS(BlueprintType)
class CAMERARIG_API UCameraRigConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Spring arm socket offset (camera end of the arm), in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	FVector SocketOffset = FVector(20.f, 0.f, 70.f);

	/** Spring arm target offset (character end of the arm), in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	FVector TargetOffset = FVector::ZeroVector;

	/** Arm length at start, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Zoom", meta = (ClampMin = "0"))
	float DefaultArmLength = 200.f;

	/** Shortest arm length the wheel can reach, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Zoom", meta = (ClampMin = "0"))
	float MinArmLength = 0.f;

	/** Longest arm length the wheel can reach, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Zoom", meta = (ClampMin = "0"))
	float MaxArmLength = 600.f;

	/** Arm length change per mouse-wheel notch, in cm. PLACEHOLDER (not in canon). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Zoom", meta = (ClampMin = "0"))
	float ZoomStep = 50.f;

	/** How fast the arm reaches the wanted length (interp speed, 0 = instant). PLACEHOLDER (not in canon). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Zoom", meta = (ClampMin = "0"))
	float ZoomInterpSpeed = 10.f;

	/** Pull the camera in when a wall is between it and the character. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	bool bDoCollisionTest = true;
};
