#include "DTKeyboardLayout.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <Windows.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace
{
	// Windows virtual-key codes used by the reference tables (same values on every platform; no Windows header needed).
	constexpr uint32 VkOemComma = 0xBC;
	constexpr uint32 VkOemSemicolon = 0xBA;

	/** Set-1 scan codes of the translated keys, by their QWERTY name. */
	const TMap<FName, uint32>& GetScanCodes()
	{
		static const TMap<FName, uint32> Codes = {
			{ EKeys::Q.GetFName(), 0x10 }, { EKeys::W.GetFName(), 0x11 }, { EKeys::E.GetFName(), 0x12 }, { EKeys::R.GetFName(), 0x13 },
			{ EKeys::T.GetFName(), 0x14 }, { EKeys::Y.GetFName(), 0x15 }, { EKeys::U.GetFName(), 0x16 }, { EKeys::I.GetFName(), 0x17 },
			{ EKeys::O.GetFName(), 0x18 }, { EKeys::P.GetFName(), 0x19 }, { EKeys::A.GetFName(), 0x1E }, { EKeys::S.GetFName(), 0x1F },
			{ EKeys::D.GetFName(), 0x20 }, { EKeys::F.GetFName(), 0x21 }, { EKeys::G.GetFName(), 0x22 }, { EKeys::H.GetFName(), 0x23 },
			{ EKeys::J.GetFName(), 0x24 }, { EKeys::K.GetFName(), 0x25 }, { EKeys::L.GetFName(), 0x26 }, { EKeys::Semicolon.GetFName(), 0x27 },
			{ EKeys::Z.GetFName(), 0x2C }, { EKeys::X.GetFName(), 0x2D }, { EKeys::C.GetFName(), 0x2E }, { EKeys::V.GetFName(), 0x2F },
			{ EKeys::B.GetFName(), 0x30 }, { EKeys::N.GetFName(), 0x31 }, { EKeys::M.GetFName(), 0x32 },
			{ EKeys::One.GetFName(), 0x02 }, { EKeys::Two.GetFName(), 0x03 }, { EKeys::Three.GetFName(), 0x04 }, { EKeys::Four.GetFName(), 0x05 },
			{ EKeys::Five.GetFName(), 0x06 }, { EKeys::Six.GetFName(), 0x07 }, { EKeys::Seven.GetFName(), 0x08 }, { EKeys::Eight.GetFName(), 0x09 },
			{ EKeys::Nine.GetFName(), 0x0A }, { EKeys::Zero.GetFName(), 0x0B }
		};
		return Codes;
	}

	/** US QWERTY: scan code -> (VK, unshifted char). */
	const TMap<uint32, DTKeyboardLayout::FKeyCodes>& GetQwertyTable()
	{
		static const TMap<uint32, DTKeyboardLayout::FKeyCodes> Table = [] {
			TMap<uint32, DTKeyboardLayout::FKeyCodes> T;
			const TCHAR* Rows[] = { TEXT("QWERTYUIOP"), TEXT("ASDFGHJKL"), TEXT("ZXCVBNM") };
			const uint32 RowStarts[] = { 0x10, 0x1E, 0x2C };
			for (int32 Row = 0; Row < 3; ++Row)
			{
				for (int32 Col = 0; Rows[Row][Col] != 0; ++Col)
				{
					const uint32 Char = static_cast<uint32>(Rows[Row][Col]);
					T.Add(RowStarts[Row] + Col, { Char, Char });
				}
			}
			T.Add(0x27, { VkOemSemicolon, ';' });
			const TCHAR* Digits = TEXT("1234567890");
			for (int32 Index = 0; Index < 10; ++Index)
			{
				const uint32 Digit = static_cast<uint32>(Digits[Index]);
				T.Add(0x02 + Index, { Digit, Digit });
			}
			return T;
		}();
		return Table;
	}

	/** French AZERTY (France): scan code -> (VK, unshifted char). Number row: VK '1'..'0', characters & e-acute " ' ( - e-grave _ c-cedilla a-grave. */
	const TMap<uint32, DTKeyboardLayout::FKeyCodes>& GetAzertyTable()
	{
		static const TMap<uint32, DTKeyboardLayout::FKeyCodes> Table = [] {
			TMap<uint32, DTKeyboardLayout::FKeyCodes> T = GetQwertyTable();
			T.Add(0x10, { 'A', 'A' });
			T.Add(0x11, { 'Z', 'Z' });
			T.Add(0x1E, { 'Q', 'Q' });
			T.Add(0x27, { 'M', 'M' });
			T.Add(0x2C, { 'W', 'W' });
			T.Add(0x32, { VkOemComma, ',' });
			const uint32 NumberRowChars[] = { '&', 0xE9, '"', '\'', '(', '-', 0xE8, '_', 0xE7, 0xE0 };
			const TCHAR* Digits = TEXT("1234567890");
			for (int32 Index = 0; Index < 10; ++Index)
			{
				T.Add(0x02 + Index, { static_cast<uint32>(Digits[Index]), NumberRowChars[Index] });
			}
			return T;
		}();
		return Table;
	}
}

uint32 DTKeyboardLayout::GetQwertyScanCode(const FKey& QwertyKey)
{
	const uint32* ScanCode = GetScanCodes().Find(QwertyKey.GetFName());
	return ScanCode ? *ScanCode : 0;
}

bool DTKeyboardLayout::GetReferenceCodes(uint32 ScanCode, EDTKeyboardLayoutMode Mode, FKeyCodes& OutCodes)
{
	const TMap<uint32, FKeyCodes>& Table = Mode == EDTKeyboardLayoutMode::ForceAzerty ? GetAzertyTable() : GetQwertyTable();
	if (const FKeyCodes* Codes = Table.Find(ScanCode))
	{
		OutCodes = *Codes;
		return true;
	}
	return false;
}

bool DTKeyboardLayout::GetOSCodes(uint32 ScanCode, uint64 LayoutId, FKeyCodes& OutCodes)
{
#if PLATFORM_WINDOWS
	const HKL Layout = LayoutId != 0 ? reinterpret_cast<HKL>(static_cast<UPTRINT>(LayoutId)) : ::GetKeyboardLayout(0);
	const uint32 Vk = ::MapVirtualKeyExW(ScanCode, MAPVK_VSC_TO_VK, Layout);
	if (Vk == 0)
	{
		return false;
	}
	OutCodes.VirtualKey = Vk;
	// Same call as the engine on WM_KEYDOWN (unshifted character; dead keys keep their high bit, as in the engine).
	OutCodes.CharCode = ::MapVirtualKeyExW(Vk, MAPVK_VK_TO_CHAR, Layout);
	return true;
#else
	return false;
#endif
}

FKey DTKeyboardLayout::KeyFromCodes(const FKeyCodes& Codes)
{
	return FInputKeyManager::Get().GetKeyFromCodes(Codes.VirtualKey, Codes.CharCode);
}

FKey DTKeyboardLayout::TranslatePhysicalKey(const FKey& QwertyKey, EDTKeyboardLayoutMode Mode)
{
	if (Mode == EDTKeyboardLayoutMode::Auto)
	{
		return TranslatePhysicalKeyForLayout(QwertyKey, 0);
	}
	const uint32 ScanCode = GetQwertyScanCode(QwertyKey);
	FKeyCodes Codes;
	if (ScanCode == 0 || !GetReferenceCodes(ScanCode, Mode, Codes))
	{
		return QwertyKey;
	}
	const FKey Translated = KeyFromCodes(Codes);
	return Translated.IsValid() ? Translated : QwertyKey;
}

FKey DTKeyboardLayout::TranslatePhysicalKeyForLayout(const FKey& QwertyKey, uint64 LayoutId)
{
	const uint32 ScanCode = GetQwertyScanCode(QwertyKey);
	FKeyCodes Codes;
	if (ScanCode == 0 || !GetOSCodes(ScanCode, LayoutId, Codes))
	{
		return QwertyKey;
	}
	const FKey Translated = KeyFromCodes(Codes);
	return Translated.IsValid() ? Translated : QwertyKey;
}

uint64 DTKeyboardLayout::GetActiveLayoutId()
{
#if PLATFORM_WINDOWS
	return static_cast<uint64>(reinterpret_cast<UPTRINT>(::GetKeyboardLayout(0)));
#else
	return 0;
#endif
}

uint64 DTKeyboardLayout::FindInstalledLayout(uint16 LanguageId)
{
#if PLATFORM_WINDOWS
	HKL Layouts[64];
	const int32 Count = ::GetKeyboardLayoutList(UE_ARRAY_COUNT(Layouts), Layouts);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const UPTRINT Id = reinterpret_cast<UPTRINT>(Layouts[Index]);
		if (static_cast<uint16>(Id & 0xFFFF) == LanguageId)
		{
			return static_cast<uint64>(Id);
		}
	}
#endif
	return 0;
}

FText DTKeyboardLayout::GetKeycapLabel(const FKey& Key, EDTKeyboardLayoutMode Mode)
{
	if (!Key.IsValid())
	{
		return FText::GetEmpty();
	}
	static const FKey Digits[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine, EKeys::Zero };
	static const TCHAR* DigitLabels[] = { TEXT("1"), TEXT("2"), TEXT("3"), TEXT("4"), TEXT("5"), TEXT("6"), TEXT("7"), TEXT("8"), TEXT("9"), TEXT("0") };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Digits); ++Index)
	{
		if (TranslatePhysicalKey(Digits[Index], Mode) == Key)
		{
			return FText::FromString(DigitLabels[Index]);
		}
	}
	return Key.GetDisplayName(/*bLongDisplayName*/ false);
}

FString DTKeyboardLayout::DescribeLayout(EDTKeyboardLayoutMode Mode)
{
	const FKey Forward = TranslatePhysicalKey(EKeys::W, Mode);
	const FKey Three = TranslatePhysicalKey(EKeys::Three, Mode);
	const TCHAR* Suffix = Mode == EDTKeyboardLayoutMode::Auto ? TEXT("auto") : TEXT("forced");
	const TCHAR* Name = Forward == EKeys::Z ? TEXT("AZERTY") : (Forward == EKeys::W ? TEXT("QWERTY") : TEXT("other layout"));
	return FString::Printf(TEXT("%s (%s; W position = %s, number-row 3 = %s)"), Name, Suffix, *Forward.ToString(), *Three.ToString());
}
