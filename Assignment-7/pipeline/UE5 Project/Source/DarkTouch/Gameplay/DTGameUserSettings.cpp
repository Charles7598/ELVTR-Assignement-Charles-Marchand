#include "DTGameUserSettings.h"
#include "AudioDevice.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

UDTGameUserSettings* UDTGameUserSettings::Get()
{
	return GEngine ? Cast<UDTGameUserSettings>(GEngine->GetGameUserSettings()) : nullptr;
}

FVector2D UDTGameUserSettings::ScaleLookInput(const FVector2D& LookInput)
{
	const UDTGameUserSettings* Settings = Get();
	return Settings ? LookInput * Settings->MouseSensitivity : LookInput;
}

void UDTGameUserSettings::SetMouseSensitivity(float Value)
{
	MouseSensitivity = FMath::Max(Value, 0.f);
}

void UDTGameUserSettings::SetMasterVolume(float Value)
{
	MasterVolume = FMath::Clamp(Value, 0.f, 1.f);
}

void UDTGameUserSettings::ApplyMasterVolume(const UWorld* World) const
{
	if (!World)
	{
		return;
	}
	FAudioDeviceHandle AudioDevice = World->GetAudioDevice();
	if (AudioDevice.IsValid())
	{
		AudioDevice->SetTransientPrimaryVolume(MasterVolume);
	}
}
