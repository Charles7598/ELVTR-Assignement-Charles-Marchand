#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CameraRigComponent.generated.h"

class UCameraRigConfig;
class USpringArmComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCameraZoomChangedSignature, float, WantedArmLength);

/**
 * Drives the owner's spring arm from a UCameraRigConfig: boom offset, arm length and mouse-wheel zoom.
 * The arm follows the controller rotation (the mouse always turns the camera).
 * Finds the first USpringArmComponent on its owner at BeginPlay (or use SetSpringArm).
 */
UCLASS(ClassGroup = (GameSystems), meta = (BlueprintSpawnableComponent))
class CAMERARIG_API UCameraRigComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCameraRigComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	TObjectPtr<UCameraRigConfig> Config;

	UPROPERTY(BlueprintAssignable, Category = "Camera|Events")
	FCameraZoomChangedSignature OnZoomChanged;

	/** Uses this spring arm instead of searching the owner. Applies the config right away. */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void SetSpringArm(USpringArmComponent* InSpringArm);

	/** Applies the config (offsets, default length) to the spring arm. */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void ApplyConfig();

	/** Zoom input: positive = notches toward the character (shorter arm), negative = away. */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void AddZoomInput(float Notches);

	UFUNCTION(BlueprintPure, Category = "Camera")
	float GetWantedArmLength() const { return WantedArmLength; }

	/** The zoom rule, shared with tests: new length after some wheel notches, clamped to the config range. */
	static float ComputeZoomedArmLength(const UCameraRigConfig& InConfig, float CurrentLength, float Notches);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<USpringArmComponent> SpringArm;

	float WantedArmLength = 0.f;
};
