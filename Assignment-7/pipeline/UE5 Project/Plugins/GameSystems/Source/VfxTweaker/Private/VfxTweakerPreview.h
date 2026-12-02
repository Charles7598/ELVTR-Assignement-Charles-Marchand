#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"

class AActor;
class UNiagaraComponent;
class UNiagaraSystem;

/**
 * The effect playing in the editor level: optionally on a preview character (PreviewMesh), restarted when it ends so it
 * loops. Its actors are temporary editor actors: never saved, and the level is not marked dirty by them.
 */
class FVfxTweakerPreview
{
public:
	~FVfxTweakerPreview() { Clear(); }

	/** Opens the lab map (asks to save the current level if needed), then plays System there. */
	void Show(UNiagaraSystem* System, bool bOnCharacter);
	void Restart();
	void Clear();
	/** Called regularly: restarts a finished effect so it loops. */
	void KeepLooping();

	UNiagaraComponent* GetComponent() const { return Component.Get(); }

private:
	void FrameCamera() const;

	TWeakObjectPtr<AActor> CharacterActor;
	TWeakObjectPtr<AActor> EffectActor;
	TWeakObjectPtr<UNiagaraComponent> Component;
	bool bFramePending = false;
};
