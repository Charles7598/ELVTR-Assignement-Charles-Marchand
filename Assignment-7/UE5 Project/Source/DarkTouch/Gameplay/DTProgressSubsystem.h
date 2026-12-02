#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "VariantLoadout.h"
#include "DTProgressSubsystem.generated.h"

/** What the player keeps between runs (saved on disk): the player level and the variant loadout. */
UCLASS()
class DARKTOUCH_API UDTProgressSave : public USaveGame
{
	GENERATED_BODY()

public:
	/** Version of this save's layout, for later upgrades. */
	UPROPERTY(SaveGame)
	int32 Version = 1;

	UPROPERTY(SaveGame)
	int32 PlayerLevel = 1;

	UPROPERTY(SaveGame)
	FVariantLoadout Variants;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDTProgressChangedSignature);

/**
 * The player's progress between runs, loaded when the game starts and written on every change. The player level is
 * set by the end of a run (not built yet) or by the debug command DTSetPlayerLevel.
 */
UCLASS()
class DARKTOUCH_API UDTProgressSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** The progress of the game instance of WorldContext, or null. */
	static UDTProgressSubsystem* Get(const UObject* WorldContext);

	UFUNCTION(BlueprintPure, Category = "Dark Touch|Progress")
	int32 GetPlayerLevel() const;

	/** Sets the player level (at least 1) and saves. */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Progress")
	void SetPlayerLevel(int32 Level);

	/** The variant loadout, to read or change; call Save() after a change. */
	FVariantLoadout& GetVariants();
	const FVariantLoadout& GetVariants() const;

	/** Writes the progress to disk (unless saving is off), then tells the listeners. */
	UFUNCTION(BlueprintCallable, Category = "Dark Touch|Progress")
	void Save();

	/** Off: changes stay in memory (tests, so they never touch the player's save). */
	void SetSaveToDisk(bool bInSaveToDisk) { bSaveToDisk = bInSaveToDisk; }

	/** Starts again from level 1 with nothing equipped (in memory; Save() writes it). */
	void ResetProgress();

	UPROPERTY(BlueprintAssignable, Category = "Dark Touch|Progress")
	FDTProgressChangedSignature OnProgressChanged;

	/** Save slot name on disk (Saved/SaveGames/<SlotName>.sav). */
	static const TCHAR* SlotName;

private:
	UPROPERTY(Transient)
	TObjectPtr<UDTProgressSave> Progress;

	bool bSaveToDisk = true;
};
