#include "VfxTweakerModel.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Modules/ModuleManager.h"
#include "NiagaraExternalSystemEditorUtilities.h"
#include "NiagaraSystem.h"
#include "NiagaraTypes.h"
#include "Dom/JsonObject.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace VfxTweakerPrivate
{
	const FName ScriptNames[] = { TEXT("EmitterSpawnScript"), TEXT("EmitterUpdateScript"), TEXT("ParticleSpawnScript"), TEXT("ParticleUpdateScript") };

	bool ReadValue(const FNiagaraExt_StackInputValue& In, FVfxTweakable& Out)
	{
		const UScriptStruct* Struct = In.GetScriptStruct();
		const uint8* Memory = In.GetMemory();
		if (!Struct || !Memory)
		{
			return false;
		}
		const FName Name = Struct->GetFName();
		if (Struct == FNiagaraFloat::StaticStruct())
		{
			Out.Type = EVfxTweakableType::Float;
			Out.Value.X = reinterpret_cast<const FNiagaraFloat*>(Memory)->Value;
		}
		else if (Struct == FNiagaraInt32::StaticStruct())
		{
			Out.Type = EVfxTweakableType::Int;
			Out.Value.X = reinterpret_cast<const FNiagaraInt32*>(Memory)->Value;
		}
		else if (Struct == FNiagaraBool::StaticStruct())
		{
			Out.Type = EVfxTweakableType::Bool;
			Out.Value.X = reinterpret_cast<const FNiagaraBool*>(Memory)->GetValue() ? 1.0 : 0.0;
		}
		else if (Name == TEXT("Vector2f"))
		{
			const FVector2f& V = *reinterpret_cast<const FVector2f*>(Memory);
			Out.Type = EVfxTweakableType::Vector2;
			Out.Value = FVector4d(V.X, V.Y, 0.0, 0.0);
		}
		else if (Name == TEXT("Vector3f"))
		{
			const FVector3f& V = *reinterpret_cast<const FVector3f*>(Memory);
			Out.Type = EVfxTweakableType::Vector3;
			Out.Value = FVector4d(V.X, V.Y, V.Z, 0.0);
		}
		else if (Name == TEXT("Vector4f"))
		{
			const FVector4f& V = *reinterpret_cast<const FVector4f*>(Memory);
			Out.Type = EVfxTweakableType::Vector4;
			Out.Value = FVector4d(V.X, V.Y, V.Z, V.W);
		}
		else if (Struct == TBaseStructure<FLinearColor>::Get())
		{
			const FLinearColor& C = *reinterpret_cast<const FLinearColor*>(Memory);
			Out.Type = EVfxTweakableType::Color;
			Out.Value = FVector4d(C.R, C.G, C.B, C.A);
		}
		else
		{
			return false;   // linked, dynamic, enum, data interface...: not a plain number
		}
		return true;
	}

	/** A float curve data interface ("Curve": {"keys": [{time, value, ...}]}): its keys. */
	bool ReadCurve(const FNiagaraExt_StackInputValue& In, FVfxTweakable& Out)
	{
		if (In.GetScriptStruct() != FNiagaraExt_StackInputData_DataInterface::StaticStruct() || !In.GetMemory())
		{
			return false;
		}
		const FString& Json = reinterpret_cast<const FNiagaraExt_StackInputData_DataInterface*>(In.GetMemory())->PropertyValues;
		TSharedPtr<FJsonObject> Root;
		const TSharedPtr<FJsonObject>* Curve = nullptr;
		const TArray<TSharedPtr<FJsonValue>>* Keys = nullptr;
		if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root.IsValid()
			|| !Root->TryGetObjectField(TEXT("Curve"), Curve) || !(*Curve)->TryGetArrayField(TEXT("keys"), Keys))
		{
			return false;   // not a float curve (vector/colour curves, other data interfaces)
		}
		Out.Type = EVfxTweakableType::Curve;
		Out.CurveSettingsJson = Json;
		Out.Keys.Reset();
		for (const TSharedPtr<FJsonValue>& Key : *Keys)
		{
			const TSharedPtr<FJsonObject>* KeyObject = nullptr;
			if (Key.IsValid() && Key->TryGetObject(KeyObject))
			{
				FVfxCurveKey Read;
				(*KeyObject)->TryGetNumberField(TEXT("time"), Read.Time);
				(*KeyObject)->TryGetNumberField(TEXT("value"), Read.Value);
				Out.Keys.Add(Read);
			}
		}
		return true;
	}

	/** The curve settings as read, with the keys replaced (smooth automatic tangents). */
	void WriteCurve(const FVfxTweakable& In, FNiagaraExt_StackInputValue& Out)
	{
		TSharedPtr<FJsonObject> Root;
		if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(In.CurveSettingsJson), Root) || !Root.IsValid())
		{
			Root = MakeShared<FJsonObject>();
		}
		const TSharedPtr<FJsonObject>* ExistingCurve = nullptr;
		const TSharedPtr<FJsonObject> Curve = Root->TryGetObjectField(TEXT("Curve"), ExistingCurve) ? *ExistingCurve : MakeShared<FJsonObject>();
		TArray<FVfxCurveKey> Sorted = In.Keys;
		Sorted.Sort([](const FVfxCurveKey& A, const FVfxCurveKey& B) { return A.Time < B.Time; });
		TArray<TSharedPtr<FJsonValue>> Keys;
		for (const FVfxCurveKey& Key : Sorted)
		{
			TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
			Object->SetStringField(TEXT("interpMode"), TEXT("RCIM_Cubic"));
			Object->SetStringField(TEXT("tangentMode"), TEXT("RCTM_Auto"));
			Object->SetNumberField(TEXT("time"), Key.Time);
			Object->SetNumberField(TEXT("value"), Key.Value);
			Keys.Add(MakeShared<FJsonValueObject>(Object));
		}
		Curve->SetArrayField(TEXT("keys"), Keys);
		Root->SetObjectField(TEXT("Curve"), Curve);
		FNiagaraExt_StackInputData_DataInterface Data;
		const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Data.PropertyValues);
		FJsonSerializer::Serialize(Root.ToSharedRef(), Writer);
		Out.InitializeAs<FNiagaraExt_StackInputData_DataInterface>(Data);
	}

	/** Every editable value and float curve nested in a dynamic input (e.g. Scale Factor > Value > FloatCurve). */
	void CollectNested(const FNiagaraExt_DynamicInputChain& Node, const FVfxTweakable& Base, TArray<FName> Path, TArray<FVfxTweakable>& Out)
	{
		for (const FNiagaraExt_DynamicInputChainRef& ChildRef : Node.Inputs)
		{
			const FNiagaraExt_DynamicInputChain& Child = ChildRef.Get();
			if (!Child.bIsVisible || !Child.bIsEditable || Child.bIsStaticSwitch)
			{
				continue;
			}
			TArray<FName> ChildPath = Path;
			ChildPath.Add(Child.Name);
			FVfxTweakable Tweakable = Base;
			Tweakable.SubPath = ChildPath;
			if (ReadValue(Child.Value, Tweakable) || ReadCurve(Child.Value, Tweakable))
			{
				Out.Add(MoveTemp(Tweakable));
			}
			CollectNested(Child, Base, ChildPath, Out);
		}
	}

	/** The value as the struct its input expects (same type as ReadValue found). */
	void WriteValue(const FVfxTweakable& In, FNiagaraExt_StackInputValue& Out)
	{
		const FVector4d& V = In.Value;
		switch (In.Type)
		{
		case EVfxTweakableType::Float: { FNiagaraFloat F; F.Value = static_cast<float>(V.X); Out.InitializeAs<FNiagaraFloat>(F); break; }
		case EVfxTweakableType::Int: { FNiagaraInt32 I; I.Value = FMath::RoundToInt32(V.X); Out.InitializeAs<FNiagaraInt32>(I); break; }
		case EVfxTweakableType::Bool: { FNiagaraBool B(V.X > 0.5); Out.InitializeAs<FNiagaraBool>(B); break; }
		case EVfxTweakableType::Vector2: { const FVector2f Vec(static_cast<float>(V.X), static_cast<float>(V.Y)); Out.InitializeAs(TVariantStructure<FVector2f>::Get(), reinterpret_cast<const uint8*>(&Vec)); break; }
		case EVfxTweakableType::Vector3: { const FVector3f Vec(static_cast<float>(V.X), static_cast<float>(V.Y), static_cast<float>(V.Z)); Out.InitializeAs(TVariantStructure<FVector3f>::Get(), reinterpret_cast<const uint8*>(&Vec)); break; }
		case EVfxTweakableType::Vector4: { const FVector4f Vec(static_cast<float>(V.X), static_cast<float>(V.Y), static_cast<float>(V.Z), static_cast<float>(V.W)); Out.InitializeAs(TVariantStructure<FVector4f>::Get(), reinterpret_cast<const uint8*>(&Vec)); break; }
		case EVfxTweakableType::Color: { const FLinearColor Col(static_cast<float>(V.X), static_cast<float>(V.Y), static_cast<float>(V.Z), static_cast<float>(V.W)); Out.InitializeAs(TBaseStructure<FLinearColor>::Get(), reinterpret_cast<const uint8*>(&Col)); break; }
		case EVfxTweakableType::Curve: WriteCurve(In, Out); break;
		}
	}

	void AppendErrors(const FNiagaraExternalEditContext& Context, TArray<FText>* OutErrors)
	{
		if (OutErrors)
		{
			OutErrors->Append(Context.Errors);
		}
	}
}

int32 FVfxTweakable::NumComponents() const
{
	switch (Type)
	{
	case EVfxTweakableType::Vector2: return 2;
	case EVfxTweakableType::Vector3: return 3;
	case EVfxTweakableType::Vector4:
	case EVfxTweakableType::Color: return 4;
	default: return 1;
	}
}

FString FVfxTweakable::GetInputLabel() const
{
	FString Label = Input.ToString();
	for (const FName& Sub : SubPath)
	{
		Label += TEXT(" > ") + Sub.ToString();
	}
	return Label;
}

FString FVfxTweakable::GetLabel() const
{
	return FString::Printf(TEXT("%s / %s / %s"), *Emitter.ToString(), *Module.ToString(), *GetInputLabel());
}

double FVfxTweakable::EvaluateCurve(double Time) const
{
	if (Keys.Num() == 0)
	{
		return 0.0;
	}
	if (Time <= Keys[0].Time)
	{
		return Keys[0].Value;
	}
	for (int32 Index = 1; Index < Keys.Num(); ++Index)
	{
		if (Time <= Keys[Index].Time)
		{
			const FVfxCurveKey& A = Keys[Index - 1];
			const FVfxCurveKey& B = Keys[Index];
			const double Span = FMath::Max(B.Time - A.Time, UE_SMALL_NUMBER);
			return FMath::Lerp(A.Value, B.Value, (Time - A.Time) / Span);
		}
	}
	return Keys.Last().Value;
}

TArray<FAssetData> FVfxTweakerModel::FindEffects(const TArray<FString>& Folders)
{
	TArray<FAssetData> Found;
	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	for (const FString& Folder : Folders)
	{
		if (Folder.IsEmpty())
		{
			continue;
		}
		Registry.ScanPathsSynchronous({ Folder }, false);
		FARFilter Filter;
		Filter.PackagePaths.Add(FName(*Folder));
		Filter.bRecursivePaths = true;
		Filter.ClassPaths.Add(UNiagaraSystem::StaticClass()->GetClassPathName());
		Registry.GetAssets(Filter, Found);
	}
	Found.Sort([](const FAssetData& A, const FAssetData& B) { return A.AssetName.LexicalLess(B.AssetName); });
	return Found;
}

TArray<FVfxTweakable> FVfxTweakerModel::CollectTweakables(UNiagaraSystem* System, TArray<FText>* OutErrors)
{
	using namespace VfxTweakerPrivate;
	TArray<FVfxTweakable> Out;
	if (!System)
	{
		return Out;
	}
	FNiagaraExternalEditContext Context(System);
	FNiagaraExt_SystemSummary Summary;
	UNiagaraExternalEditUtilities::GetSystemSummary(System, Summary, Context);
	for (const FNiagaraExt_EmitterSummary& Emitter : Summary.Emitters)
	{
		for (const FName& Script : ScriptNames)
		{
			const FNiagaraExt_StackItemReference ScriptRef(System, Emitter.EmitterName, Script);
			FNiagaraExt_ScriptStackTopology Topology;
			UNiagaraExternalEditUtilities::GetScriptStackTopology(ScriptRef, Topology, Context);
			TArray<FNiagaraExt_ModuleInputValues> Values;
			UNiagaraExternalEditUtilities::GetScriptStackInputValues(ScriptRef, Values, Context);
			for (int32 ModuleIndex = 0; ModuleIndex < Topology.Modules.Num() && ModuleIndex < Values.Num(); ++ModuleIndex)
			{
				const FNiagaraExt_ModuleTopology& Module = Topology.Modules[ModuleIndex];
				const FNiagaraExt_ModuleInputValues& ModuleValues = Values[ModuleIndex];
				if (!Module.Enabled)
				{
					continue;
				}
				// Topology and values mirror each other (same names, same order).
				for (int32 InputIndex = 0; InputIndex < Module.Inputs.Num() && InputIndex < ModuleValues.Inputs.Num(); ++InputIndex)
				{
					const FNiagaraExt_StackInputTopology& Input = Module.Inputs[InputIndex];
					if (!Input.bIsVisible || !Input.bIsEditable || Input.bIsStaticSwitch)
					{
						continue;
					}
					FVfxTweakable Tweakable;
					Tweakable.Emitter = Emitter.EmitterName;
					Tweakable.Script = Script;
					Tweakable.Module = Module.ModuleName;
					Tweakable.Input = Input.Name;
					if (Input.bIsDynamic)
					{
						// A dynamic input (e.g. a curve over the particle's life): list what is inside it.
						FNiagaraExt_StackItemReference InputRef(System, Emitter.EmitterName, Script, Module.ModuleName);
						InputRef.InputNameStack.Add(Input.Name);
						FNiagaraExt_DynamicInputChainRef Chain;
						UNiagaraExternalEditUtilities::GetDynamicInputChain(InputRef, Chain, Context);
						CollectNested(Chain.Get(), Tweakable, {}, Out);
					}
					else if (ReadValue(ModuleValues.Inputs[InputIndex].Value, Tweakable) || ReadCurve(ModuleValues.Inputs[InputIndex].Value, Tweakable))
					{
						Out.Add(MoveTemp(Tweakable));
					}
				}
			}
		}
	}
	AppendErrors(Context, OutErrors);
	return Out;
}

bool FVfxTweakerModel::ApplyTweakable(UNiagaraSystem* System, const FVfxTweakable& Tweakable, TArray<FText>* OutErrors)
{
	using namespace VfxTweakerPrivate;
	if (!System)
	{
		return false;
	}
	FNiagaraExt_StackItemReference InputRef(System, Tweakable.Emitter, Tweakable.Script, Tweakable.Module);
	InputRef.InputNameStack.Add(Tweakable.Input);
	InputRef.InputNameStack.Append(Tweakable.SubPath);
	FNiagaraExternalEditContext Context(InputRef);
	FNiagaraExt_StackInputValue Value;
	WriteValue(Tweakable, Value);
	UNiagaraExternalEditUtilities::SetStackInputData(InputRef, Value, Context);
	AppendErrors(Context, OutErrors);
	if (Context.HasErrors())
	{
		return false;
	}
	System->MarkPackageDirty();
	return true;
}
