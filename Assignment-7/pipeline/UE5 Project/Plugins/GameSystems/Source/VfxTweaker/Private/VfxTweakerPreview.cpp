#include "VfxTweakerPreview.h"
#include "VfxTweakerSettings.h"

#include "Animation/AnimSequence.h"
#include "Animation/SkeletalMeshActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "LevelEditorViewport.h"
#include "NiagaraActor.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

namespace VfxTweakerPreviewPrivate
{
	UWorld* EditorWorld()
	{
		return GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	}

	/** The preview actors are temporary: the level must not ask to be saved because of them. */
	void KeepLevelClean(UWorld* World, bool bWasDirty)
	{
		if (World && World->PersistentLevel && !bWasDirty)
		{
			World->PersistentLevel->GetOutermost()->SetDirtyFlag(false);
		}
	}
}

void FVfxTweakerPreview::Show(UNiagaraSystem* System, bool bOnCharacter)
{
	using namespace VfxTweakerPreviewPrivate;
	Clear();
	const UVfxTweakerSettings* Settings = GetDefault<UVfxTweakerSettings>();
	UWorld* World = EditorWorld();
	if (!System || !Settings || !GEditor)
	{
		return;
	}

	// Open the lab (the usual save prompt appears if the current level has unsaved changes).
	const FString LabPackage = Settings->LabMap.GetLongPackageName();
	if (!LabPackage.IsEmpty() && (!World || World->GetOutermost()->GetName() != LabPackage))
	{
		if (!FEditorFileUtils::SaveDirtyPackages(true, true, false))
		{
			return;   // the designer cancelled
		}
		FEditorFileUtils::LoadMap(LabPackage, false, true);
		World = EditorWorld();
	}
	if (!World || !World->PersistentLevel)
	{
		return;
	}
	const bool bWasDirty = World->PersistentLevel->GetOutermost()->IsDirty();

	FActorSpawnParameters Params;
	Params.ObjectFlags |= RF_Transient;
	Params.bTemporaryEditorActor = true;
	Params.bHideFromSceneOutliner = true;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	USceneComponent* AttachTo = nullptr;
	USkeletalMesh* Mesh = bOnCharacter ? Settings->PreviewMesh.LoadSynchronous() : nullptr;
	if (Mesh)
	{
		ASkeletalMeshActor* Character = World->SpawnActor<ASkeletalMeshActor>(Settings->PreviewLocation, FRotator::ZeroRotator, Params);
		if (Character && Character->GetSkeletalMeshComponent())
		{
			USkeletalMeshComponent* MeshComponent = Character->GetSkeletalMeshComponent();
			MeshComponent->SetSkeletalMeshAsset(Mesh);
			if (UAnimSequence* Anim = Settings->PreviewAnimation.LoadSynchronous())
			{
				MeshComponent->SetUpdateAnimationInEditor(true);
				MeshComponent->PlayAnimation(Anim, true);
			}
			CharacterActor = Character;
			AttachTo = MeshComponent;
		}
	}

	ANiagaraActor* Effect = World->SpawnActor<ANiagaraActor>(Settings->PreviewLocation + FVector(0.f, 0.f, Mesh ? 0.f : 100.f), FRotator::ZeroRotator, Params);
	if (Effect && Effect->GetNiagaraComponent())
	{
		UNiagaraComponent* NiagaraComponent = Effect->GetNiagaraComponent();
		if (AttachTo)
		{
			// A system that samples a skeletal mesh uses its attach parent.
			NiagaraComponent->AttachToComponent(AttachTo, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		}
		NiagaraComponent->SetAsset(System);
		NiagaraComponent->Activate(true);
		EffectActor = Effect;
		Component = NiagaraComponent;
	}
	KeepLevelClean(World, bWasDirty);
	// Framed a moment later: loading the lab restores its own viewport camera after this returns.
	bFramePending = true;
}

void FVfxTweakerPreview::Restart()
{
	if (UNiagaraComponent* NiagaraComponent = Component.Get())
	{
		NiagaraComponent->ResetSystem();
	}
}

void FVfxTweakerPreview::KeepLooping()
{
	if (bFramePending)
	{
		bFramePending = false;
		FrameCamera();
	}
	UNiagaraComponent* NiagaraComponent = Component.Get();
	if (NiagaraComponent && NiagaraComponent->GetAsset() && !NiagaraComponent->IsActive())
	{
		NiagaraComponent->Activate(true);
	}
}

void FVfxTweakerPreview::Clear()
{
	UWorld* World = VfxTweakerPreviewPrivate::EditorWorld();
	const bool bWasDirty = World && World->PersistentLevel && World->PersistentLevel->GetOutermost()->IsDirty();
	for (TWeakObjectPtr<AActor>* Actor : { &EffectActor, &CharacterActor })
	{
		if (AActor* Existing = Actor->Get())
		{
			Existing->Destroy();
		}
		Actor->Reset();
	}
	Component.Reset();
	VfxTweakerPreviewPrivate::KeepLevelClean(World, bWasDirty);
}

void FVfxTweakerPreview::FrameCamera() const
{
	const UVfxTweakerSettings* Settings = GetDefault<UVfxTweakerSettings>();
	if (!GEditor || !Settings)
	{
		return;
	}
	const FVector Target = Settings->PreviewLocation + FVector(0.f, 0.f, 130.f);
	const FVector Eye = Settings->PreviewLocation + Settings->CameraOffset;
	for (FLevelEditorViewportClient* Client : GEditor->GetLevelViewportClients())
	{
		if (Client && Client->IsPerspective())
		{
			Client->SetRealtime(true);   // the effect only plays in a realtime viewport
			Client->SetGameView(true);   // no light icons, bounds or gizmos over the effect
			Client->SetViewLocation(Eye);
			Client->SetViewRotation((Target - Eye).Rotation());
			Client->Invalidate();
		}
	}
}
