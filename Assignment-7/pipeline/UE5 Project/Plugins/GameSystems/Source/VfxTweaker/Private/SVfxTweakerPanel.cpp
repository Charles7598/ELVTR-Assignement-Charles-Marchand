#include "SVfxTweakerPanel.h"
#include "VfxTweakerSettings.h"

#include "FileHelpers.h"
#include "NiagaraSystem.h"
#include "PackageTools.h"
#include "Styling/AppStyle.h"
#include "Widgets/Colors/SColorBlock.h"
#include "Widgets/Colors/SColorPicker.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "VfxTweaker"

DEFINE_LOG_CATEGORY_STATIC(LogVfxTweaker, Log, All);

namespace VfxTweakerPanelPrivate
{
	constexpr double DragApplyInterval = 0.1;   // s: while a value is dragged, the effect updates at most this often
	constexpr double LoopCheckInterval = 0.25;  // s
	const TCHAR* ComponentNames[] = { TEXT("X"), TEXT("Y"), TEXT("Z"), TEXT("W") };
	const TCHAR* ColorNames[] = { TEXT("R"), TEXT("G"), TEXT("B"), TEXT("A") };
	constexpr int32 CurveSamples = 48;
	constexpr float CurvePreviewHeight = 48.f;
}

/** Draws a curve's shape (time 0..1 across, its value range up, 0 included) with its keys as dots. */
class SVfxCurvePreview : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SVfxCurvePreview) {}
		SLATE_ARGUMENT(TFunction<const FVfxTweakable*()>, Source)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs) { Source = InArgs._Source; }

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(160.f, VfxTweakerPanelPrivate::CurvePreviewHeight); }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& WidgetStyle, bool bParentEnabled) const override
	{
		const FVfxTweakable* Curve = Source ? Source() : nullptr;
		const FVector2f Size = Geometry.GetLocalSize();
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId, Geometry.ToPaintGeometry(), FAppStyle::GetBrush("WhiteBrush"),
			ESlateDrawEffect::None, FLinearColor(0.02f, 0.02f, 0.02f, 1.f));
		if (!Curve || Curve->Keys.Num() == 0 || Size.X <= 2.f || Size.Y <= 2.f)
		{
			return LayerId + 1;
		}
		double Low = 0.0, High = 0.0;
		for (const FVfxCurveKey& Key : Curve->Keys)
		{
			Low = FMath::Min(Low, Key.Value);
			High = FMath::Max(High, Key.Value);
		}
		const double Range = FMath::Max(High - Low, 0.001);
		auto ToPoint = [&](double Time, double Value)
		{
			return FVector2f(static_cast<float>(Time) * (Size.X - 4.f) + 2.f, Size.Y - 2.f - static_cast<float>((Value - Low) / Range) * (Size.Y - 4.f));
		};
		TArray<FVector2f> Line;
		for (int32 Sample = 0; Sample <= VfxTweakerPanelPrivate::CurveSamples; ++Sample)
		{
			const double Time = static_cast<double>(Sample) / VfxTweakerPanelPrivate::CurveSamples;
			Line.Add(ToPoint(Time, Curve->EvaluateCurve(Time)));
		}
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 1, Geometry.ToPaintGeometry(), Line, ESlateDrawEffect::None, FLinearColor(0.3f, 0.9f, 0.8f), true, 1.5f);
		for (const FVfxCurveKey& Key : Curve->Keys)
		{
			const FVector2f Point = ToPoint(Key.Time, Key.Value);
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 2,
				Geometry.ToPaintGeometry(FVector2f(5.f, 5.f), FSlateLayoutTransform(Point - FVector2f(2.5f, 2.5f))),
				FAppStyle::GetBrush("WhiteBrush"), ESlateDrawEffect::None, FLinearColor::White);
		}
		return LayerId + 3;
	}

private:
	TFunction<const FVfxTweakable*()> Source;
};

void SVfxTweakerPanel::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(6.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 6.f, 0.f)
			[
				SNew(STextBlock).Text(LOCTEXT("Effect", "Effect"))
			]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SAssignNew(EffectCombo, SComboBox<TSharedPtr<FAssetData>>)
				.OptionsSource(&Effects)
				.OnGenerateWidget_Lambda([](TSharedPtr<FAssetData> Item)
				{
					return SNew(STextBlock).Text(FText::FromName(Item.IsValid() ? Item->AssetName : NAME_None));
				})
				.OnSelectionChanged_Lambda([this](TSharedPtr<FAssetData> Item, ESelectInfo::Type)
				{
					SelectEffect(Item);
				})
				[
					SNew(STextBlock).Text_Lambda([this]()
					{
						return SelectedEffect.IsValid() ? FText::FromName(SelectedEffect->AssetName) : LOCTEXT("Pick", "Pick an effect...");
					})
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(6.f, 0.f, 0.f, 0.f)
			[
				SNew(SButton).Text(LOCTEXT("Refresh", "Refresh list"))
				.OnClicked_Lambda([this]() { RefreshEffectList(); return FReply::Handled(); })
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(6.f, 0.f, 6.f, 6.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SCheckBox)
				.IsChecked_Lambda([this]() { return bOnCharacter ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
				.OnCheckStateChanged_Lambda([this](ECheckBoxState State)
				{
					bOnCharacter = State == ECheckBoxState::Checked;
					SelectEffect(SelectedEffect);
				})
				[
					SNew(STextBlock).Text(LOCTEXT("OnCharacter", "On the preview character"))
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(12.f, 0.f, 0.f, 0.f)
			[
				SNew(SButton).Text(LOCTEXT("Restart", "Restart"))
				.OnClicked_Lambda([this]() { Preview.Restart(); return FReply::Handled(); })
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(6.f, 0.f, 0.f, 0.f)
			[
				SNew(SButton).Text(LOCTEXT("Save", "Save effect"))
				.ToolTipText(LOCTEXT("SaveTip", "Writes the current values into the effect asset."))
				.OnClicked_Lambda([this]() { Save(); return FReply::Handled(); })
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(6.f, 0.f, 0.f, 0.f)
			[
				SNew(SButton).Text(LOCTEXT("Revert", "Revert"))
				.ToolTipText(LOCTEXT("RevertTip", "Drops the unsaved changes: reloads the effect from disk."))
				.OnClicked_Lambda([this]() { Revert(); return FReply::Handled(); })
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(6.f, 0.f, 6.f, 6.f)
		[
			SAssignNew(StatusText, STextBlock).ColorAndOpacity(FSlateColor::UseSubduedForeground())
		]
		+ SVerticalBox::Slot().FillHeight(1.f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			[
				SAssignNew(ValuesBox, SVerticalBox)
			]
		]
	];
	RefreshEffectList();
}

SVfxTweakerPanel::~SVfxTweakerPanel()
{
	Preview.Clear();
}

void SVfxTweakerPanel::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	if (InCurrentTime - LastLoopCheck > VfxTweakerPanelPrivate::LoopCheckInterval)
	{
		LastLoopCheck = InCurrentTime;
		Preview.KeepLooping();
	}
}

void SVfxTweakerPanel::RefreshEffectList()
{
	TArray<FString> Folders;
	for (const FDirectoryPath& Folder : GetDefault<UVfxTweakerSettings>()->EffectFolders)
	{
		Folders.Add(Folder.Path);
	}
	Effects.Reset();
	for (const FAssetData& Asset : FVfxTweakerModel::FindEffects(Folders))
	{
		Effects.Add(MakeShared<FAssetData>(Asset));
	}
	if (EffectCombo.IsValid())
	{
		EffectCombo->RefreshOptions();
	}
	SetStatus(Folders.Num() == 0
		? LOCTEXT("NoFolders", "No effect folder set: Project Settings > Plugins > VFX Tweaker > Effect Folders.")
		: FText::Format(LOCTEXT("Found", "{0} effect(s) found."), Effects.Num()));
}

bool SVfxTweakerPanel::SelectByName(const FString& EffectName)
{
	for (const TSharedPtr<FAssetData>& Effect : Effects)
	{
		if (Effect.IsValid() && Effect->AssetName.ToString().Equals(EffectName, ESearchCase::IgnoreCase))
		{
			EffectCombo->SetSelectedItem(Effect);   // calls SelectEffect through OnSelectionChanged
			return true;
		}
	}
	return false;
}

UNiagaraSystem* SVfxTweakerPanel::GetSystem() const
{
	return SelectedEffect.IsValid() ? Cast<UNiagaraSystem>(SelectedEffect->GetAsset()) : nullptr;
}

void SVfxTweakerPanel::SelectEffect(TSharedPtr<FAssetData> Effect)
{
	SelectedEffect = Effect;
	UNiagaraSystem* System = GetSystem();
	Preview.Show(System, bOnCharacter);
	RebuildValues();
}

void SVfxTweakerPanel::RebuildValues()
{
	ValuesBox->ClearChildren();
	TArray<FText> Errors;
	Tweakables = FVfxTweakerModel::CollectTweakables(GetSystem(), &Errors);
	for (const FText& Error : Errors)
	{
		UE_LOG(LogVfxTweaker, Warning, TEXT("%s"), *Error.ToString());
	}

	TSharedPtr<SVerticalBox> EmitterBox;
	FName CurrentEmitter, CurrentModule;
	for (int32 Index = 0; Index < Tweakables.Num(); ++Index)
	{
		const FVfxTweakable& Tweakable = Tweakables[Index];
		if (Tweakable.Emitter != CurrentEmitter || !EmitterBox.IsValid())
		{
			CurrentEmitter = Tweakable.Emitter;
			CurrentModule = NAME_None;
			ValuesBox->AddSlot().AutoHeight().Padding(4.f)
			[
				SNew(SExpandableArea)
				.AreaTitle(FText::FromName(CurrentEmitter))
				.InitiallyCollapsed(false)
				.BodyContent()
				[
					SAssignNew(EmitterBox, SVerticalBox)
				]
			];
		}
		if (Tweakable.Module != CurrentModule)
		{
			CurrentModule = Tweakable.Module;
			EmitterBox->AddSlot().AutoHeight().Padding(4.f, 8.f, 4.f, 2.f)
			[
				SNew(STextBlock)
				.Text(FText::FromName(CurrentModule))
				.Font(FAppStyle::GetFontStyle("BoldFont"))
			];
		}
		EmitterBox->AddSlot().AutoHeight().Padding(16.f, 1.f, 4.f, 1.f)
		[
			MakeValueRow(Index)
		];
	}
	if (SelectedEffect.IsValid())
	{
		SetStatus(FText::Format(LOCTEXT("Values", "{0}: {1} values. Edits apply live; Save writes them into the effect."),
			FText::FromName(SelectedEffect->AssetName), Tweakables.Num()));
	}
}

TSharedRef<SWidget> SVfxTweakerPanel::MakeValueRow(int32 Index)
{
	const FVfxTweakable& Tweakable = Tweakables[Index];
	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(0.4f).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Text(FText::FromString(Tweakable.GetInputLabel())).ToolTipText(FText::FromString(Tweakable.GetLabel()))
		];

	if (Tweakable.Type == EVfxTweakableType::Curve)
	{
		Row->AddSlot().FillWidth(0.6f)[ MakeCurveEditor(Index) ];
		return Row;
	}
	if (Tweakable.Type == EVfxTweakableType::Bool)
	{
		Row->AddSlot().FillWidth(0.6f)
		[
			SNew(SCheckBox)
			.IsChecked_Lambda([this, Index]()
			{
				return Tweakables.IsValidIndex(Index) && Tweakables[Index].Value.X > 0.5 ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
			})
			.OnCheckStateChanged_Lambda([this, Index](ECheckBoxState State)
			{
				SetComponent(Index, 0, State == ECheckBoxState::Checked ? 1.0 : 0.0, true);
			})
		];
		return Row;
	}

	TSharedRef<SHorizontalBox> Fields = SNew(SHorizontalBox);
	for (int32 Component = 0; Component < Tweakable.NumComponents(); ++Component)
	{
		Fields->AddSlot().FillWidth(1.f).Padding(1.f, 0.f)[ MakeComponentBox(Index, Component) ];
	}
	if (Tweakable.Type == EVfxTweakableType::Color)
	{
		Fields->AddSlot().AutoWidth().Padding(4.f, 0.f, 0.f, 0.f).VAlign(VAlign_Center)
		[
			SNew(SColorBlock)
			.Size(FVector2D(28.f, 16.f))
			.Color_Lambda([this, Index]()
			{
				const FVector4d V = Tweakables.IsValidIndex(Index) ? Tweakables[Index].Value : FVector4d(0.0, 0.0, 0.0, 1.0);
				return FLinearColor(static_cast<float>(V.X), static_cast<float>(V.Y), static_cast<float>(V.Z), static_cast<float>(V.W));
			})
			.OnMouseButtonDown_Lambda([this, Index](const FGeometry&, const FPointerEvent&)
			{
				if (!Tweakables.IsValidIndex(Index))
				{
					return FReply::Unhandled();
				}
				const FVector4d V = Tweakables[Index].Value;
				FColorPickerArgs Args;
				Args.bIsModal = false;
				Args.bUseAlpha = true;
				Args.bOnlyRefreshOnOk = false;
				Args.InitialColor = FLinearColor(static_cast<float>(V.X), static_cast<float>(V.Y), static_cast<float>(V.Z), static_cast<float>(V.W));
				Args.OnColorCommitted = FOnLinearColorValueChanged::CreateLambda([this, Index](FLinearColor Color)
				{
					if (Tweakables.IsValidIndex(Index))
					{
						Tweakables[Index].Value = FVector4d(Color.R, Color.G, Color.B, Color.A);
						Apply(Index);
					}
				});
				OpenColorPicker(Args);
				return FReply::Handled();
			})
		];
	}
	Row->AddSlot().FillWidth(0.6f)[ Fields ];
	return Row;
}

TSharedRef<SWidget> SVfxTweakerPanel::MakeComponentBox(int32 Index, int32 Component)
{
	using namespace VfxTweakerPanelPrivate;
	const FVfxTweakable& Tweakable = Tweakables[Index];
	const bool bInt = Tweakable.Type == EVfxTweakableType::Int;
	const TCHAR* Prefix = Tweakable.NumComponents() == 1 ? TEXT("")
		: (Tweakable.Type == EVfxTweakableType::Color ? ColorNames[Component] : ComponentNames[Component]);
	return SNew(SSpinBox<double>)
		.Delta(bInt ? 1.0 : 0.0)
		.MinFractionalDigits(bInt ? 0 : 1)
		.MaxFractionalDigits(bInt ? 0 : 3)
		.ToolTipText(FText::FromString(Prefix))
		.Value_Lambda([this, Index, Component]()
		{
			return Tweakables.IsValidIndex(Index) ? Tweakables[Index].Value[Component] : 0.0;
		})
		.OnValueChanged_Lambda([this, Index, Component](double NewValue)
		{
			SetComponent(Index, Component, NewValue, false);   // live while dragging (throttled)
		})
		.OnValueCommitted_Lambda([this, Index, Component](double NewValue, ETextCommit::Type)
		{
			SetComponent(Index, Component, NewValue, true);
		})
		.OnEndSliderMovement_Lambda([this, Index, Component](double NewValue)
		{
			SetComponent(Index, Component, NewValue, true);
		});
}

TSharedRef<SWidget> SVfxTweakerPanel::MakeCurveEditor(int32 Index)
{
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f)
		[
			SNew(SVfxCurvePreview).Source([this, Index]()
			{
				return Tweakables.IsValidIndex(Index) ? &Tweakables[Index] : nullptr;
			})
		];
	for (int32 Key = 0; Key < Tweakables[Index].Keys.Num(); ++Key)
	{
		Box->AddSlot().AutoHeight().Padding(0.f, 1.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 4.f, 0.f)
			[
				SNew(STextBlock).Text(LOCTEXT("KeyTime", "time"))
			]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(SSpinBox<double>).MinValue(0.0).MaxValue(1.0).MinFractionalDigits(2).MaxFractionalDigits(3)
				.ToolTipText(LOCTEXT("KeyTimeTip", "When, from 0 (birth) to 1 (death) for curves over the particle's life."))
				.Value_Lambda([this, Index, Key]() { return Tweakables.IsValidIndex(Index) && Tweakables[Index].Keys.IsValidIndex(Key) ? Tweakables[Index].Keys[Key].Time : 0.0; })
				.OnValueChanged_Lambda([this, Index, Key](double V) { SetKey(Index, Key, true, V, false); })
				.OnValueCommitted_Lambda([this, Index, Key](double V, ETextCommit::Type) { SetKey(Index, Key, true, V, true); })
				.OnEndSliderMovement_Lambda([this, Index, Key](double V) { SetKey(Index, Key, true, V, true); })
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f, 4.f, 0.f)
			[
				SNew(STextBlock).Text(LOCTEXT("KeyValue", "value"))
			]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(SSpinBox<double>).MinFractionalDigits(2).MaxFractionalDigits(3)
				.Value_Lambda([this, Index, Key]() { return Tweakables.IsValidIndex(Index) && Tweakables[Index].Keys.IsValidIndex(Key) ? Tweakables[Index].Keys[Key].Value : 0.0; })
				.OnValueChanged_Lambda([this, Index, Key](double V) { SetKey(Index, Key, false, V, false); })
				.OnValueCommitted_Lambda([this, Index, Key](double V, ETextCommit::Type) { SetKey(Index, Key, false, V, true); })
				.OnEndSliderMovement_Lambda([this, Index, Key](double V) { SetKey(Index, Key, false, V, true); })
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(4.f, 0.f, 0.f, 0.f)
			[
				SNew(SButton).Text(LOCTEXT("RemoveKey", "-")).ToolTipText(LOCTEXT("RemoveKeyTip", "Remove this key"))
				.IsEnabled_Lambda([this, Index]() { return Tweakables.IsValidIndex(Index) && Tweakables[Index].Keys.Num() > 1; })
				.OnClicked_Lambda([this, Index, Key]()
				{
					if (Tweakables.IsValidIndex(Index) && Tweakables[Index].Keys.IsValidIndex(Key) && Tweakables[Index].Keys.Num() > 1)
					{
						Tweakables[Index].Keys.RemoveAt(Key);
						Apply(Index);
						RebuildValues();
					}
					return FReply::Handled();
				})
			]
		];
	}
	Box->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 2.f)
	[
		SNew(SButton).Text(LOCTEXT("AddKey", "+ Add key"))
		.ToolTipText(LOCTEXT("AddKeyTip", "Adds a key halfway between the two farthest-apart keys."))
		.OnClicked_Lambda([this, Index]()
		{
			if (!Tweakables.IsValidIndex(Index))
			{
				return FReply::Handled();
			}
			FVfxTweakable& Curve = Tweakables[Index];
			FVfxCurveKey NewKey;
			if (Curve.Keys.Num() < 2)
			{
				NewKey.Time = Curve.Keys.Num() == 1 ? FMath::Clamp(Curve.Keys[0].Time + 0.5, 0.0, 1.0) : 0.0;
				NewKey.Value = Curve.EvaluateCurve(NewKey.Time);
			}
			else
			{
				int32 Widest = 1;
				for (int32 Key = 1; Key < Curve.Keys.Num(); ++Key)
				{
					if (Curve.Keys[Key].Time - Curve.Keys[Key - 1].Time > Curve.Keys[Widest].Time - Curve.Keys[Widest - 1].Time)
					{
						Widest = Key;
					}
				}
				NewKey.Time = 0.5 * (Curve.Keys[Widest].Time + Curve.Keys[Widest - 1].Time);
				NewKey.Value = Curve.EvaluateCurve(NewKey.Time);
			}
			Curve.Keys.Add(NewKey);
			Curve.Keys.Sort([](const FVfxCurveKey& A, const FVfxCurveKey& B) { return A.Time < B.Time; });
			Apply(Index);
			RebuildValues();
			return FReply::Handled();
		})
	];
	return Box;
}

void SVfxTweakerPanel::SetKey(int32 Index, int32 Key, bool bTime, double Value, bool bForceApply)
{
	if (!Tweakables.IsValidIndex(Index) || !Tweakables[Index].Keys.IsValidIndex(Key))
	{
		return;
	}
	FVfxCurveKey& Edited = Tweakables[Index].Keys[Key];
	(bTime ? Edited.Time : Edited.Value) = Value;
	const double Now = FPlatformTime::Seconds();
	if (bForceApply || Now - LastApplyTime > VfxTweakerPanelPrivate::DragApplyInterval)
	{
		LastApplyTime = Now;
		Apply(Index);
	}
}

void SVfxTweakerPanel::SetComponent(int32 Index, int32 Component, double Value, bool bForceApply)
{
	if (!Tweakables.IsValidIndex(Index))
	{
		return;
	}
	Tweakables[Index].Value[Component] = Value;
	const double Now = FPlatformTime::Seconds();
	if (bForceApply || Now - LastApplyTime > VfxTweakerPanelPrivate::DragApplyInterval)
	{
		LastApplyTime = Now;
		Apply(Index);
	}
}

void SVfxTweakerPanel::Apply(int32 Index)
{
	TArray<FText> Errors;
	if (!FVfxTweakerModel::ApplyTweakable(GetSystem(), Tweakables[Index], &Errors))
	{
		const FText Message = Errors.Num() > 0 ? Errors[0] : LOCTEXT("ApplyFailed", "The value could not be applied.");
		UE_LOG(LogVfxTweaker, Warning, TEXT("%s: %s"), *Tweakables[Index].GetLabel(), *Message.ToString());
		SetStatus(Message);
		return;
	}
	SetStatus(FText::Format(LOCTEXT("Applied", "{0} applied (unsaved)."), FText::FromString(Tweakables[Index].GetLabel())));
}

void SVfxTweakerPanel::Save()
{
	UNiagaraSystem* System = GetSystem();
	if (!System)
	{
		return;
	}
	const bool bSaved = FEditorFileUtils::PromptForCheckoutAndSave({ System->GetOutermost() }, false, false) == FEditorFileUtils::PR_Success;
	SetStatus(bSaved ? LOCTEXT("Saved", "Effect saved.") : LOCTEXT("NotSaved", "The effect was not saved."));
}

void SVfxTweakerPanel::Revert()
{
	UNiagaraSystem* System = GetSystem();
	if (!System)
	{
		return;
	}
	Preview.Clear();
	FText Error;
	UPackageTools::ReloadPackages({ System->GetOutermost() }, Error, EReloadPackagesInteractionMode::AssumePositive);
	SelectEffect(SelectedEffect);   // the reloaded asset replaces the old object: resolve it again
	SetStatus(Error.IsEmpty() ? LOCTEXT("Reverted", "Unsaved changes dropped.") : Error);
}

void SVfxTweakerPanel::SetStatus(const FText& Text)
{
	if (StatusText.IsValid())
	{
		StatusText->SetText(Text);
	}
}

#undef LOCTEXT_NAMESPACE
