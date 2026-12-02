#pragma once

#include "CoreMinimal.h"
#include "AssetRegistry/AssetData.h"

class UNiagaraSystem;

/** Value types the tweaker can edit (plain local values of a module input). */
enum class EVfxTweakableType : uint8
{
	Float,
	Int,
	Bool,
	Vector2,
	Vector3,
	Vector4,
	Color,
	/** A float curve (e.g. sprite size or alpha over the particle's life): its keys. */
	Curve
};

/** One key of a float curve: time (0..1 of the life for "over life" curves) and value. */
struct VFXTWEAKER_API FVfxCurveKey
{
	double Time = 0.0;
	double Value = 0.0;
};

/**
 * One editable value of an effect: a local value (number, vector, colour, bool) or a float curve, of a module input in an
 * emitter stack, possibly nested inside dynamic inputs (SubPath, e.g. Scale Factor > Value > FloatCurve).
 */
struct VFXTWEAKER_API FVfxTweakable
{
	FName Emitter;
	FName Script;     // EmitterSpawnScript, EmitterUpdateScript, ParticleSpawnScript, ParticleUpdateScript
	FName Module;
	FName Input;
	/** Inputs of the dynamic inputs leading to this value, below Input (empty for a direct value). */
	TArray<FName> SubPath;
	EVfxTweakableType Type = EVfxTweakableType::Float;
	/** Components (x, y, z, w or r, g, b, a); Float/Int/Bool use [0]. */
	FVector4d Value = FVector4d(0.0, 0.0, 0.0, 0.0);
	/** Curve keys, sorted by time (Type == Curve). */
	TArray<FVfxCurveKey> Keys;
	/** Curve: the data interface's full settings as read (Json), so writing the keys keeps everything else. */
	FString CurveSettingsJson;

	int32 NumComponents() const;
	/** "Input > Sub > Path" */
	FString GetInputLabel() const;
	/** "Emitter / Module / Input > Sub > Path" */
	FString GetLabel() const;
	/** Curve value at Time (linear between keys, flat outside): for previews. */
	double EvaluateCurve(double Time) const;
};

/** Reads and writes the tweakable values of Niagara systems. No UI: the panel and the tests use it. */
struct VFXTWEAKER_API FVfxTweakerModel
{
	/** Niagara systems in the given content folders (subfolders included), sorted by name. */
	static TArray<FAssetData> FindEffects(const TArray<FString>& Folders);

	/** Every visible, editable local value input of every module of every emitter, in stack order. */
	static TArray<FVfxTweakable> CollectTweakables(UNiagaraSystem* System, TArray<FText>* OutErrors = nullptr);

	/** Writes Tweakable.Value into the system (it recompiles; running previews restart). Returns false on error. */
	static bool ApplyTweakable(UNiagaraSystem* System, const FVfxTweakable& Tweakable, TArray<FText>* OutErrors = nullptr);
};
