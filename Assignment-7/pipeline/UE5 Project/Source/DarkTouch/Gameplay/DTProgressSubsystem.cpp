#include "DTProgressSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTProgress, Log, All);

const TCHAR* UDTProgressSubsystem::SlotName = TEXT("DarkTouchProgress");

void UDTProgressSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// Automation tests never read (nor write) the player's save: they start from level 1 with nothing equipped.
	if (GIsAutomationTesting)
	{
		bSaveToDisk = false;
	}
	else if (UGameplayStatics::DoesSaveGameExist(SlotName, 0))
	{
		Progress = Cast<UDTProgressSave>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
		if (!Progress)
		{
			UE_LOG(LogDTProgress, Warning, TEXT("The progress save '%s' could not be read: starting from level 1."), SlotName);
		}
	}
	if (!Progress)
	{
		ResetProgress();
	}
}

UDTProgressSubsystem* UDTProgressSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UDTProgressSubsystem>() : nullptr;
}

void UDTProgressSubsystem::ResetProgress()
{
	Progress = Cast<UDTProgressSave>(UGameplayStatics::CreateSaveGameObject(UDTProgressSave::StaticClass()));
}

int32 UDTProgressSubsystem::GetPlayerLevel() const
{
	return Progress ? FMath::Max(1, Progress->PlayerLevel) : 1;
}

void UDTProgressSubsystem::SetPlayerLevel(int32 Level)
{
	if (!Progress)
	{
		ResetProgress();
	}
	if (Progress)
	{
		Progress->PlayerLevel = FMath::Max(1, Level);
		Save();
	}
}

FVariantLoadout& UDTProgressSubsystem::GetVariants()
{
	if (!Progress)
	{
		ResetProgress();
	}
	check(Progress);
	return Progress->Variants;
}

const FVariantLoadout& UDTProgressSubsystem::GetVariants() const
{
	static const FVariantLoadout Empty;
	return Progress ? Progress->Variants : Empty;
}

void UDTProgressSubsystem::Save()
{
	if (Progress && bSaveToDisk && !UGameplayStatics::SaveGameToSlot(Progress, SlotName, 0))
	{
		UE_LOG(LogDTProgress, Error, TEXT("Could not write the progress save '%s'."), SlotName);
	}
	OnProgressChanged.Broadcast();
}
