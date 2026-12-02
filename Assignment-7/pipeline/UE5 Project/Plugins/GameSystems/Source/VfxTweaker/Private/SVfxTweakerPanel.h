#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "AssetRegistry/AssetData.h"
#include "VfxTweakerModel.h"
#include "VfxTweakerPreview.h"

class SVerticalBox;
class STextBlock;
template <typename OptionType> class SComboBox;
class UNiagaraSystem;

/**
 * VFX Tweaker panel: pick an effect, it plays in a loop in the lab level, and every number of its emitters is listed
 * here; editing one updates the effect right away. Save writes the asset, Revert reloads it from disk.
 */
class SVfxTweakerPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SVfxTweakerPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~SVfxTweakerPanel() override;

	/** Selects the listed effect with this asset name (case-insensitive). Returns false if it is not listed. */
	bool SelectByName(const FString& EffectName);
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:
	void RefreshEffectList();
	void SelectEffect(TSharedPtr<FAssetData> Effect);
	void RebuildValues();
	TSharedRef<SWidget> MakeValueRow(int32 Index);
	TSharedRef<SWidget> MakeComponentBox(int32 Index, int32 Component);
	/** A curve: its shape, then one row per key (time, value, remove) and an Add key button. */
	TSharedRef<SWidget> MakeCurveEditor(int32 Index);
	void SetKey(int32 Index, int32 Key, bool bTime, double Value, bool bForceApply);
	void SetComponent(int32 Index, int32 Component, double Value, bool bForceApply);
	void Apply(int32 Index);
	void Save();
	void Revert();
	void SetStatus(const FText& Text);
	UNiagaraSystem* GetSystem() const;

	TArray<TSharedPtr<FAssetData>> Effects;
	TSharedPtr<FAssetData> SelectedEffect;
	TSharedPtr<SComboBox<TSharedPtr<FAssetData>>> EffectCombo;
	TSharedPtr<SVerticalBox> ValuesBox;
	TSharedPtr<STextBlock> StatusText;
	TArray<FVfxTweakable> Tweakables;
	FVfxTweakerPreview Preview;
	bool bOnCharacter = true;
	double LastApplyTime = 0.0;
	double LastLoopCheck = 0.0;
};
