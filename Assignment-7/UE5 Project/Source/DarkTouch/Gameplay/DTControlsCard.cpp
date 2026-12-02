#include "DTControlsCard.h"
#include "DTKeyboardLayout.h"
#include "InputAction.h"

#define LOCTEXT_NAMESPACE "DTControlsCard"

namespace DTControlsCardLocal
{
	/** Keycap of one binding as the player sees it: translated for the layout, with its chord. */
	FString BindingLabel(const FDTKeyBinding& Binding, EDTKeyboardLayoutMode Mode, bool bWithChord)
	{
		const FKey Key = Binding.bPhysicalPosition ? DTKeyboardLayout::TranslatePhysicalKey(Binding.Key, Mode) : Binding.Key;
		FString Label = DTKeyboardLayout::GetKeycapLabel(Key, Mode).ToString();
		if (bWithChord && Binding.bWithCtrl)
		{
			Label = TEXT("Ctrl + ") + Label;
		}
		if (bWithChord && Binding.bWithShift)
		{
			Label = TEXT("Shift + ") + Label;
		}
		return Label;
	}

	const FDTKeyBinding* FindBinding(const UDTInputConfig& Input, const UInputAction* Action)
	{
		if (!Action)
		{
			return nullptr;
		}
		return Input.Bindings.FindByPredicate([Action](const FDTKeyBinding& Binding) { return Binding.Action == Action && Binding.Key.IsValid(); });
	}

	/** Every key of one action, chords included, joined with " / ". */
	FString ActionKeys(const UDTInputConfig& Input, const UInputAction* Action, EDTKeyboardLayoutMode Mode)
	{
		TArray<FString> Labels;
		for (const FDTKeyBinding& Binding : Input.Bindings)
		{
			if (Action && Binding.Action == Action && Binding.Key.IsValid())
			{
				Labels.AddUnique(BindingLabel(Binding, Mode, /*bWithChord*/ true));
			}
		}
		return FString::Join(Labels, TEXT(" / "));
	}

	/** "1 2 3 4 5" -> "1-5" (runs of 3 or more consecutive digits); other labels kept, joined with spaces. */
	FString JoinCompact(const TArray<FString>& Labels)
	{
		auto Digit = [](const FString& Label) { return Label.Len() == 1 && FChar::IsDigit(Label[0]) ? Label[0] - TEXT('0') : -1; };
		TArray<FString> Parts;
		for (int32 Index = 0; Index < Labels.Num();)
		{
			int32 End = Index;
			const int32 First = Digit(Labels[Index]);
			while (First >= 0 && End + 1 < Labels.Num() && Digit(Labels[End + 1]) == Digit(Labels[End]) + 1)
			{
				++End;
			}
			if (End - Index >= 2)
			{
				Parts.Add(FString::Printf(TEXT("%s-%s"), *Labels[Index], *Labels[End]));
			}
			else
			{
				for (int32 Kept = Index; Kept <= End; ++Kept)
				{
					Parts.Add(Labels[Kept]);
				}
			}
			Index = End + 1;
		}
		return FString::Join(Parts, TEXT(" "));
	}

	/** Movement keys in reading order: forward, left, back, right (one key per direction). */
	FString MoveKeys(const UDTInputConfig& Input, EDTKeyboardLayoutMode Mode)
	{
		const EDTBindingShape Order[] = { EDTBindingShape::ToY, EDTBindingShape::Negate, EDTBindingShape::ToNegativeY, EDTBindingShape::None };
		TArray<FString> Labels;
		for (const EDTBindingShape Shape : Order)
		{
			const FDTKeyBinding* Binding = Input.Bindings.FindByPredicate([&Input, Shape](const FDTKeyBinding& Candidate)
			{
				return Input.MoveAction && Candidate.Action == Input.MoveAction && Candidate.Shape == Shape && Candidate.Key.IsValid();
			});
			if (Binding)
			{
				Labels.Add(BindingLabel(*Binding, Mode, /*bWithChord*/ false));
			}
		}
		return FString::Join(Labels, TEXT(" "));
	}

	/** The action bar: plain keys, then the Shift keys ("Shift + same" when they are the same keys). */
	FString SpellKeys(const UDTInputConfig& Input, EDTKeyboardLayoutMode Mode)
	{
		TArray<FString> Plain;
		TArray<FString> Shifted;
		for (const TObjectPtr<UInputAction>& Slot : Input.SlotActions)
		{
			if (const FDTKeyBinding* Binding = FindBinding(Input, Slot))
			{
				(Binding->bWithShift ? Shifted : Plain).Add(BindingLabel(*Binding, Mode, /*bWithChord*/ false));
			}
		}
		FString Result = JoinCompact(Plain);
		if (Shifted.Num() > 0)
		{
			const FString ShiftedText = Shifted == Plain ? FString(TEXT("same")) : JoinCompact(Shifted);
			Result += Result.IsEmpty() ? TEXT("Shift + ") + ShiftedText : TEXT("  ·  Shift + ") + ShiftedText;
		}
		return Result;
	}

	/** The command groups: "Ctrl + 1 / 2 / 3". */
	FString GroupKeys(const UDTInputConfig& Input, EDTKeyboardLayoutMode Mode)
	{
		TArray<FString> Labels;
		bool bCtrl = false;
		bool bShift = false;
		for (const TObjectPtr<UInputAction>& Group : Input.SelectGroupActions)
		{
			if (const FDTKeyBinding* Binding = FindBinding(Input, Group))
			{
				Labels.Add(BindingLabel(*Binding, Mode, /*bWithChord*/ false));
				bCtrl |= Binding->bWithCtrl;
				bShift |= Binding->bWithShift;
			}
		}
		if (Labels.Num() == 0)
		{
			return FString();
		}
		FString Prefix = bCtrl ? TEXT("Ctrl + ") : TEXT("");
		if (bShift)
		{
			Prefix = TEXT("Shift + ") + Prefix;
		}
		return Prefix + FString::Join(Labels, TEXT(" / "));
	}
}

FText DTControlsCard::GetKeysText(const UDTInputConfig* Input, EDTControlsSource Source, EDTKeyboardLayoutMode Mode, const FKey& PauseKey)
{
	using namespace DTControlsCardLocal;
	if (Source == EDTControlsSource::Pause)
	{
		return PauseKey.IsValid() ? DTKeyboardLayout::GetKeycapLabel(PauseKey, Mode) : FText::GetEmpty();
	}
	if (!Input)
	{
		return FText::GetEmpty();
	}
	FString Keys;
	switch (Source)
	{
	case EDTControlsSource::Move:             Keys = MoveKeys(*Input, Mode); break;
	case EDTControlsSource::Look:             Keys = ActionKeys(*Input, Input->LookAction, Mode); break;
	case EDTControlsSource::Jump:             Keys = ActionKeys(*Input, Input->JumpAction, Mode); break;
	case EDTControlsSource::Zoom:             Keys = ActionKeys(*Input, Input->ZoomAction, Mode); break;
	case EDTControlsSource::Cursor:           Keys = ActionKeys(*Input, Input->ToggleCursorAction, Mode); break;
	case EDTControlsSource::Spells:           Keys = SpellKeys(*Input, Mode); break;
	case EDTControlsSource::ConfirmPlacement: Keys = ActionKeys(*Input, Input->ConfirmPlacementAction, Mode); break;
	case EDTControlsSource::ArmyPanel:        Keys = ActionKeys(*Input, Input->ToggleArmyPanelAction, Mode); break;
	case EDTControlsSource::ArmyScreen:       Keys = ActionKeys(*Input, Input->ToggleArmyScreenAction, Mode); break;
	case EDTControlsSource::CommandGroups:    Keys = GroupKeys(*Input, Mode); break;
	default: break;
	}
	return FText::FromString(Keys);
}

FText DTControlsCard::GetRowKeys(const FDTControlsRow& Row, const UDTInputConfig* Input, EDTKeyboardLayoutMode Mode, const FKey& PauseKey)
{
	if (!Row.KeysOverride.IsEmpty())
	{
		return Row.KeysOverride;
	}
	return GetKeysText(Input, Row.Source, Mode, PauseKey);
}

#undef LOCTEXT_NAMESPACE
