#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "DTInputConfig.h"

/**
 * Physical key positions -> the FKey Unreal really produces on the player's keyboard layout.
 *
 * How Unreal reads a key press on Windows (WindowsApplication.cpp, WM_KEYDOWN): it takes the virtual key (VK) of
 * the key and its UNSHIFTED character (MapVirtualKey(VK, MAPVK_VK_TO_CHAR)), then FInputKeyManager::GetKeyFromCodes
 * picks the FKey, the character winning for printable keys. So on a French AZERTY layout:
 * - the key at the QWERTY "W" position prints Z and arrives as EKeys::Z;
 * - the number row prints & e-acute " ' ( - e-grave _ c-cedilla a-grave unshifted, so the key labelled 3 arrives
 *   as EKeys::Quote, NOT EKeys::Three.
 * Default bindings are written as QWERTY positions and translated here through that same engine lookup, so the
 * mapping holds exactly the key the engine will send.
 */
namespace DTKeyboardLayout
{
	/** What Windows sends for one physical key: its virtual key and its unshifted character. */
	struct FKeyCodes
	{
		uint32 VirtualKey = 0;
		uint32 CharCode = 0;
	};

	/** Set-1 scan code of a key written as its QWERTY position (letters, number row, a few punctuation keys). 0 = not a translated key. */
	DARKTOUCH_API uint32 GetQwertyScanCode(const FKey& QwertyKey);

	/** Built-in reference codes of a forced layout (ForceQwerty = US, ForceAzerty = French). No OS query. */
	DARKTOUCH_API bool GetReferenceCodes(uint32 ScanCode, EDTKeyboardLayoutMode Mode, FKeyCodes& OutCodes);

	/** Codes the OS gives for ScanCode on a layout (LayoutId 0 = the layout active on this thread). Windows only. */
	DARKTOUCH_API bool GetOSCodes(uint32 ScanCode, uint64 LayoutId, FKeyCodes& OutCodes);

	/** The FKey the engine produces for these codes (the same lookup Unreal does on every key press). */
	DARKTOUCH_API FKey KeyFromCodes(const FKeyCodes& Codes);

	/** Key at the same physical position as QwertyKey on the active (Auto) or forced layout. Other keys are returned as is. */
	DARKTOUCH_API FKey TranslatePhysicalKey(const FKey& QwertyKey, EDTKeyboardLayoutMode Mode);

	/** Same, on an explicit installed OS layout (tests, layout changes). LayoutId 0 = active layout. */
	DARKTOUCH_API FKey TranslatePhysicalKeyForLayout(const FKey& QwertyKey, uint64 LayoutId);

	/** Identifier of the keyboard layout active on this thread (Windows HKL). 0 on other platforms. */
	DARKTOUCH_API uint64 GetActiveLayoutId();

	/** An installed keyboard layout for a Windows language id (e.g. 0x040C = French (France)). 0 if not installed. */
	DARKTOUCH_API uint64 FindInstalledLayout(uint16 LanguageId);

	/**
	 * What the keycap shows for Key, for button labels: the digit for a number-row key (AZERTY Quote -> "3"),
	 * otherwise the key's short display name.
	 */
	DARKTOUCH_API FText GetKeycapLabel(const FKey& Key, EDTKeyboardLayoutMode Mode);

	/** Short name of the layout in use, for logs and the debug HUD. */
	DARKTOUCH_API FString DescribeLayout(EDTKeyboardLayoutMode Mode);
}
