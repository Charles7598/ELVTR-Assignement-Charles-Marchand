#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "DTGameMode.generated.h"

/**
 * Dark Touch game mode: Dark Touch controller and placeholder HUD. The Blueprint subclass sets the pawn class.
 */
UCLASS()
class DARKTOUCH_API ADTGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ADTGameMode();

	virtual void StartPlay() override;

	/** The nav mesh is generated at runtime (no tiles saved with the map). PIE copies the editor's nav mesh, which can
	 *  be stale or empty, so the enemies would find no path: when on, the whole nav mesh is rebuilt once at start
	 *  (the Graybox room takes about 0.01 s). Turn off for big levels whose nav mesh is baked. */
	UPROPERTY(EditAnywhere, Category = "Navigation")
	bool bBuildNavigationAtStart = true;

private:
	void BuildNavigationAtStart() const;
};
