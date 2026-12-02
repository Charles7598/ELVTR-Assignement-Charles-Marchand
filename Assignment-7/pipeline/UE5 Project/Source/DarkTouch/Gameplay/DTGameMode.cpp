#include "DTGameMode.h"
#include "DTHUD.h"
#include "DTPlayerController.h"
#include "NavigationSystem.h"
#include "NavMesh/RecastNavMesh.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTGameMode, Log, All);

ADTGameMode::ADTGameMode()
{
	PlayerControllerClass = ADTPlayerController::StaticClass();
	HUDClass = ADTHUD::StaticClass();
}

void ADTGameMode::StartPlay()
{
	Super::StartPlay();
	if (bBuildNavigationAtStart)
	{
		BuildNavigationAtStart();
	}
}

void ADTGameMode::BuildNavigationAtStart() const
{
	UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!NavSystem)
	{
		return; // A level without navigation: nothing to build.
	}
	const ARecastNavMesh* NavMesh = Cast<ARecastNavMesh>(NavSystem->GetDefaultNavDataInstance(FNavigationSystem::DontCreate));
	if (!NavMesh)
	{
		UE_LOG(LogDTGameMode, Warning, TEXT("No RecastNavMesh in the level: enemies will walk straight at their target. Add a NavMeshBoundsVolume."));
		return;
	}
	const int32 TilesBefore = NavMesh->GetNavMeshTilesCount();
	const double Start = FPlatformTime::Seconds();
	NavSystem->Build();
	UE_LOG(LogDTGameMode, Log, TEXT("Nav mesh built at start: %d tiles (had %d) in %.3f s."),
		NavMesh->GetNavMeshTilesCount(), TilesBefore, FPlatformTime::Seconds() - Start);
}
