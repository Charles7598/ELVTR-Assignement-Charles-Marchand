#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "DTGameUserSettings.generated.h"

class UWorld;

/**
 * The player's settings, saved with the engine's graphics settings (GameUserSettings.ini).
 * The engine creates it from GameUserSettingsClassName in DefaultEngine.ini.
 */
UCLASS()
class DARKTOUCH_API UDTGameUserSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	/** The settings object of the running game. Null only before the engine exists. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch|Settings")
	static UDTGameUserSettings* Get();

	/** A raw mouse look input multiplied by the player's sensitivity. */
	static FVector2D ScaleLookInput(const FVector2D& LookInput);

	UFUNCTION(BlueprintPure, Category = "Dark Touch|Settings")
	float GetMouseSensitivity() const { return MouseSensitivity; }

	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Settings")
	void SetMouseSensitivity(float Value);

	UFUNCTION(BlueprintPure, Category = "Dark Touch|Settings")
	float GetMasterVolume() const { return MasterVolume; }

	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Settings")
	void SetMasterVolume(float Value);

	/** Sends the master volume to this world's audio device. */
	void ApplyMasterVolume(const UWorld* World) const;

	/** The main menu in its 2D version (the painted concept) instead of the 3D hero. The player's choice, kept. */
	UFUNCTION(BlueprintPure, Category = "Dark Touch|Settings")
	bool GetMainMenu2D() const { return bMainMenu2D; }

	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Settings")
	void SetMainMenu2D(bool bValue) { bMainMenu2D = bValue; }

	/** The controls card was shown once (it opens by itself only on the first game started on this machine). */
	UFUNCTION(BlueprintPure, Category = "Dark Touch|Settings")
	bool GetControlsCardSeen() const { return bControlsCardSeen; }

	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Settings")
	void SetControlsCardSeen(bool bValue) { bControlsCardSeen = bValue; }

private:
	UPROPERTY(Config)
	bool bControlsCardSeen = false;

	UPROPERTY(Config)
	float MouseSensitivity = 1.f;

	UPROPERTY(Config)
	float MasterVolume = 1.f;

	UPROPERTY(Config)
	bool bMainMenu2D = false;
};
