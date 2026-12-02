#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "DTInputConfig.h"
#include "DTControlsCard.generated.h"

/** Which input a row of the controls card shows the keys of (read from the player's input config). */
UENUM(BlueprintType)
enum class EDTControlsSource : uint8
{
	Move,
	Look,
	Jump,
	Zoom,
	/** Shows the mouse cursor (right click). */
	Cursor,
	/** Every action bar slot: the keys, then "Shift +" the same keys. */
	Spells,
	/** Launches a spell zone placed on the ground (left click). */
	ConfirmPlacement,
	ArmyPanel,
	ArmyScreen,
	/** The command group keys (Ctrl + 1 / 2 / 3). */
	CommandGroups,
	/** The pause key of the player controller (Escape). */
	Pause,
	/** No input: only the row's KeysOverride text. */
	Custom
};

/** One line of the controls card: what to do, and the keys that do it. */
USTRUCT(BlueprintType)
struct DARKTOUCH_API FDTControlsRow
{
	GENERATED_BODY()

	FDTControlsRow() = default;
	FDTControlsRow(const FText& InLabel, EDTControlsSource InSource, const FText& InKeysOverride)
		: Label(InLabel), Source(InSource), KeysOverride(InKeysOverride) {}

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Controls")
	FText Label;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Controls")
	EDTControlsSource Source = EDTControlsSource::Custom;

	/** Shown instead of the keys read from the input config when not empty (e.g. "Mouse" for the camera). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Controls")
	FText KeysOverride;
};

/**
 * The keys of the controls card, read from the default bindings of the input config and translated for the keyboard
 * layout (ZQSD on AZERTY, WASD on QWERTY), exactly as the player's input mapping is built.
 */
namespace DTControlsCard
{
	/** Keys of one source, e.g. "Z Q S D", "Ctrl + 1 / 2 / 3", "A E R F 1-5 · Shift + same". Empty if nothing is bound. */
	DARKTOUCH_API FText GetKeysText(const UDTInputConfig* Input, EDTControlsSource Source, EDTKeyboardLayoutMode Mode, const FKey& PauseKey);

	/** The row's override if it has one, else GetKeysText. */
	DARKTOUCH_API FText GetRowKeys(const FDTControlsRow& Row, const UDTInputConfig* Input, EDTKeyboardLayoutMode Mode, const FKey& PauseKey);
}
