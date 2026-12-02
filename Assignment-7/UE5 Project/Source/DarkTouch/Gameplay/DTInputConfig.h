#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "InputCoreTypes.h"
#include "DTInputConfig.generated.h"

class UInputAction;

/** How a key's raw value is reshaped before reaching its action (what the template IMC did with modifiers). */
UENUM(BlueprintType)
enum class EDTBindingShape : uint8
{
	/** Value as is (D = +X, mouse wheel, buttons). */
	None,
	/** -X (A / Q strafe left). */
	Negate,
	/** Key value goes to +Y (W / Z forward). */
	ToY,
	/** Key value goes to -Y (S back). */
	ToNegativeY,
	/** 2D value with Y inverted (mouse look). */
	NegateY
};

/** Which keyboard layout the physical-position keys are translated for. */
UENUM(BlueprintType)
enum class EDTKeyboardLayoutMode : uint8
{
	/** Ask the OS which layout is active and translate physical positions (Windows). */
	Auto,
	/** No translation: keys are taken as written. */
	ForceQwerty,
	/** Translate as French AZERTY (W->Z, A->Q, Q->A, Z->W, number row 3 -> Quote...), for testing on a QWERTY machine. */
	ForceAzerty
};

/** One default key binding. Keys are written as their position on a QWERTY keyboard. */
USTRUCT(BlueprintType)
struct DARKTOUCH_API FDTKeyBinding
{
	GENERATED_BODY()

	/** Unique name used by Player Mappable Keys (rebinding, save). E.g. "MoveForward", "Slot07". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	FName MappingName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> Action;

	/** Key, written as its QWERTY position (W = top-left letter row, second key). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	FKey Key;

	/** Translate Key by physical position for the player's keyboard layout (letters and number row). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	bool bPhysicalPosition = true;

	/** Needs Shift held (Shift + key). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	bool bWithShift = false;

	/** Needs Ctrl held (Ctrl + key: the command groups). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	bool bWithCtrl = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	EDTBindingShape Shape = EDTBindingShape::None;

	/** Name shown in a future rebinding menu. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	FText DisplayName;
};

/**
 * Every input action of the player and its default keys. The player's input mapping is built from this at
 * runtime, translated for the keyboard layout (AZERTY ZQSD / QWERTY WASD on the same physical keys).
 */
UCLASS(BlueprintType)
class DARKTOUCH_API UDTInputConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions")
	TObjectPtr<UInputAction> ZoomAction;

	/** Debug: switch aim resolver (raw / soft target). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions")
	TObjectPtr<UInputAction> ToggleAimModeAction;

	/** Shows the mouse cursor (the camera stops following the mouse); pressed again, hides it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions")
	TObjectPtr<UInputAction> ToggleCursorAction;

	/** Shows the army panel (Tab, W2-UI-06); pressed again, hides it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions")
	TObjectPtr<UInputAction> ToggleArmyPanelAction;

	/** Opens the army screen (T, W2-UI-06 proposal B); pressed again or Escape, closes it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions")
	TObjectPtr<UInputAction> ToggleArmyScreenAction;

	/** Launches a spell whose zone is being placed on the ground (left click). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions")
	TObjectPtr<UInputAction> ConfirmPlacementAction;

	/** Optional own key for the second choice of a spell that asks for a mouse choice (Reap: eat the corpse for health).
	 *  Unbound by default: the right click (ToggleCursorAction) answers the choice while one waits. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions")
	TObjectPtr<UInputAction> AlternateChoiceAction;

	/** Held Shift, used as the chord for Shift + key slots. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions")
	TObjectPtr<UInputAction> ShiftModifierAction;

	/** Held Ctrl, used as the chord for Ctrl + key bindings (the command groups). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions")
	TObjectPtr<UInputAction> CtrlModifierAction;

	/** Command group keys, in order: action g selects group g (canon: Ctrl+1, Ctrl+2, Ctrl+3). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions")
	TArray<TObjectPtr<UInputAction>> SelectGroupActions;

	/** Action bar slots, in order: slot i casts the spell in ActionBarLayout slot i. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions")
	TArray<TObjectPtr<UInputAction>> SlotActions;

	/** Default keys. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Keys")
	TArray<FDTKeyBinding> Bindings;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Keys")
	EDTKeyboardLayoutMode LayoutMode = EDTKeyboardLayoutMode::Auto;

	/** Auto mode: how often (seconds) the game checks whether the player switched keyboard layout (Alt+Shift, Win+Space)
	 *  and rebuilds the default keys for the new layout. Keys the player rebound are kept. 0 = check only at start. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Keys", meta = (ClampMin = "0", Units = "s"))
	float LayoutCheckInterval = 0.5f;
};
