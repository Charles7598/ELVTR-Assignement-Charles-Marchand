#include "AimingComponent.h"
#include "AimingConfig.h"
#include "AimTargetable.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogAiming, Log, All);

UAimingComponent::UAimingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UAimingComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!Config)
	{
		UE_LOG(LogAiming, Warning, TEXT("%s: AimingComponent has no Config asset."), *GetNameSafe(GetOwner()));
		return;
	}
	ResolverIndex = Config->Resolvers.IsValidIndex(Config->DefaultResolverIndex) ? Config->DefaultResolverIndex : 0;
}

UAimResolver* UAimingComponent::GetActiveResolver() const
{
	if (!Config || !Config->Resolvers.IsValidIndex(ResolverIndex))
	{
		return nullptr;
	}
	return Config->Resolvers[ResolverIndex];
}

FText UAimingComponent::GetActiveResolverName() const
{
	const UAimResolver* Resolver = GetActiveResolver();
	return Resolver ? Resolver->DisplayName : FText::FromString(TEXT("None"));
}

void UAimingComponent::SetResolverIndex(int32 NewIndex)
{
	if (!Config || !Config->Resolvers.IsValidIndex(NewIndex))
	{
		return;
	}
	ResolverIndex = NewIndex;
	UE_LOG(LogAiming, Log, TEXT("Aim resolver: %s"), *GetActiveResolverName().ToString());
	OnResolverChanged.Broadcast(ResolverIndex, GetActiveResolverName());
}

void UAimingComponent::CycleResolver()
{
	if (!Config || Config->Resolvers.Num() == 0)
	{
		return;
	}
	SetResolverIndex((ResolverIndex + 1) % Config->Resolvers.Num());
}

void UAimingComponent::GetView(FVector& OutLocation, FVector& OutDirection) const
{
	const AActor* Owner = GetOwner();
	if (!Owner)
	{
		OutLocation = FVector::ZeroVector;
		OutDirection = FVector::ForwardVector;
		return;
	}

	FRotator ViewRotation = Owner->GetActorRotation();
	OutLocation = Owner->GetActorLocation();
	float FieldOfView = Config ? Config->FallbackFieldOfView : 90.f;
	float AspectRatio = Config ? Config->FallbackAspectRatio : 16.f / 9.f;
	const FVector2D Screen = GetCrosshairScreenPosition();

	if (const APawn* Pawn = Cast<APawn>(Owner))
	{
		if (const AController* Controller = Pawn->GetController())
		{
			Controller->GetPlayerViewPoint(OutLocation, ViewRotation);
			if (const APlayerController* PC = Cast<APlayerController>(Controller))
			{
				// Exact path: deproject the crosshair point through the real viewport and camera.
				int32 SizeX = 0;
				int32 SizeY = 0;
				PC->GetViewportSize(SizeX, SizeY);
				FVector NearPoint;
				FVector RayDirection;
				if (PC->IsLocalController() && SizeX > 0 && SizeY > 0
					&& PC->DeprojectScreenPositionToWorld(Screen.X * SizeX, Screen.Y * SizeY, NearPoint, RayDirection)
					&& !RayDirection.IsNearlyZero())
				{
					OutDirection = RayDirection.GetSafeNormal();
					return;
				}
				if (PC->PlayerCameraManager)
				{
					FieldOfView = PC->PlayerCameraManager->GetFOVAngle();
				}
			}
		}
		else
		{
			Pawn->GetActorEyesViewPoint(OutLocation, ViewRotation);
		}
	}
	OutDirection = ComputeScreenRayDirection(ViewRotation, FieldOfView, AspectRatio, Screen);
}

void UAimingComponent::GetCrosshairRay(FVector& OutViewLocation, FVector& OutDirection) const
{
	GetView(OutViewLocation, OutDirection);
}

FVector UAimingComponent::ComputeScreenRayDirection(const FRotator& ViewRotation, float HorizontalFOVDegrees, float AspectRatio, const FVector2D& NormalizedScreenPosition)
{
	const FRotationMatrix View(ViewRotation);
	const FVector Forward = View.GetUnitAxis(EAxis::X);
	const FVector Right = View.GetUnitAxis(EAxis::Y);
	const FVector Up = View.GetUnitAxis(EAxis::Z);
	const float TanHalfFOV = FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(HorizontalFOVDegrees, 1.f, 170.f) * 0.5f));
	const float SafeAspect = AspectRatio > KINDA_SMALL_NUMBER ? AspectRatio : 1.f;
	const float NdcX = 2.f * static_cast<float>(NormalizedScreenPosition.X) - 1.f;
	const float NdcY = 1.f - 2.f * static_cast<float>(NormalizedScreenPosition.Y);
	return (Forward + Right * (NdcX * TanHalfFOV) + Up * (NdcY * TanHalfFOV / SafeAspect)).GetSafeNormal();
}

FVector2D UAimingComponent::GetCrosshairScreenPosition() const
{
	if (bHasCrosshairOverride)
	{
		return CrosshairOverride;
	}
	return Config ? Config->CrosshairScreenPosition : FVector2D(0.5, 0.5);
}

void UAimingComponent::SetCrosshairScreenPosition(FVector2D NormalizedScreenPosition)
{
	CrosshairOverride = FVector2D(FMath::Clamp(NormalizedScreenPosition.X, 0.0, 1.0), FMath::Clamp(NormalizedScreenPosition.Y, 0.0, 1.0));
	bHasCrosshairOverride = true;
	OnCrosshairScreenPositionChanged.Broadcast(CrosshairOverride);
}

void UAimingComponent::ClearCrosshairScreenPositionOverride()
{
	bHasCrosshairOverride = false;
	OnCrosshairScreenPositionChanged.Broadcast(GetCrosshairScreenPosition());
}

FVector UAimingComponent::GetAimOrigin() const
{
	const AActor* Owner = GetOwner();
	if (!Owner)
	{
		return FVector::ZeroVector;
	}
	if (Config && !Config->OriginSocketName.IsNone())
	{
		TInlineComponentArray<USceneComponent*> SceneComponents(Owner);
		for (const USceneComponent* Comp : SceneComponents)
		{
			if (Comp && Comp->DoesSocketExist(Config->OriginSocketName))
			{
				return Comp->GetSocketLocation(Config->OriginSocketName);
			}
		}
	}
	return Owner->GetActorLocation();
}

void UAimingComponent::GatherCandidates(const FAimQuery& Query, const UAimResolver& Resolver, TArray<FAimCandidate>& OutCandidates) const
{
	const float Radius = Resolver.GetCandidateSearchRadius();
	const float Distance = Resolver.GetCandidateSearchDistance();
	UWorld* World = GetWorld();
	if (!World || Radius <= 0.f || Distance <= 0.f)
	{
		return;
	}

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjectParams.AddObjectTypesToQuery(ECC_PhysicsBody);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(AimSoftTargetSweep), false, GetOwner());

	TArray<FHitResult> Hits;
	World->SweepMultiByObjectType(Hits, Query.ViewOrigin, Query.ViewOrigin + Query.ViewDirection * Distance, FQuat::Identity, ObjectParams, FCollisionShape::MakeSphere(Radius), Params);

	TSet<AActor*> Seen;
	for (const FHitResult& Hit : Hits)
	{
		AActor* Actor = Hit.GetActor();
		if (!Actor || Seen.Contains(Actor))
		{
			continue;
		}
		Seen.Add(Actor);
		const IAimTargetable* Targetable = Cast<IAimTargetable>(Actor);
		if (!Targetable || !Targetable->IsAimTargetable())
		{
			continue;
		}
		const FVector Point = Targetable->GetAimTargetPoint();

		// Line of sight: no world geometry between the camera and the target point.
		FCollisionQueryParams LosParams(SCENE_QUERY_STAT(AimSoftTargetLOS), false, GetOwner());
		LosParams.AddIgnoredActor(Actor);
		if (World->LineTraceTestByObjectType(Query.ViewOrigin, Point, FCollisionObjectQueryParams(ECC_WorldStatic), LosParams))
		{
			continue;
		}

		FAimCandidate& Candidate = OutCandidates.AddDefaulted_GetRef();
		Candidate.Actor = Actor;
		Candidate.Point = Point;
	}
}

FAimResult UAimingComponent::ComputeAim() const
{
	FAimQuery Query;
	GetView(Query.ViewOrigin, Query.ViewDirection);

	const float TraceDistance = Config ? Config->TraceDistance : 100000.f;
	const FVector End = Query.ViewOrigin + Query.ViewDirection * TraceDistance;
	Query.TracePoint = End;

	// Start the ray level with the character, so nothing between the camera and the character blocks it.
	FVector Start = Query.ViewOrigin;
	if (const AActor* Owner = GetOwner())
	{
		const float Along = FVector::DotProduct(Owner->GetActorLocation() - Query.ViewOrigin, Query.ViewDirection);
		Start = Query.ViewOrigin + Query.ViewDirection * FMath::Max(0.f, Along);
	}

	if (UWorld* World = GetWorld())
	{
		FCollisionObjectQueryParams ObjectParams;
		if (Config)
		{
			for (const TEnumAsByte<ECollisionChannel>& Channel : Config->TraceObjectTypes)
			{
				ObjectParams.AddObjectTypesToQuery(Channel);
			}
		}
		else
		{
			ObjectParams = FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllObjects);
		}
		FCollisionQueryParams Params(SCENE_QUERY_STAT(AimCrosshairTrace), false, GetOwner());
		FHitResult Hit;
		if (World->LineTraceSingleByObjectType(Hit, Start, End, ObjectParams, Params))
		{
			Query.TracePoint = Hit.ImpactPoint;
			Query.TraceActor = Hit.GetActor();
		}
	}

	const UAimResolver* Resolver = GetActiveResolver();
	if (!Resolver)
	{
		FAimResult Raw;
		Raw.AimPoint = Query.TracePoint;
		Raw.Target = Query.TraceActor;
		return Raw;
	}

	TArray<FAimCandidate> Candidates;
	GatherCandidates(Query, *Resolver, Candidates);
	return Resolver->Resolve(Query, Candidates);
}

FVector UAimingComponent::GetAimDirectionFromOrigin() const
{
	return GetAimDirectionFrom(GetAimOrigin());
}

FVector UAimingComponent::GetAimDirectionFrom(const FVector& Origin) const
{
	const FAimResult Aim = ComputeAim();
	FVector Dir = (Aim.AimPoint - Origin).GetSafeNormal();
	if (Dir.IsNearlyZero())
	{
		FVector ViewLocation;
		GetView(ViewLocation, Dir);
	}
	return Dir;
}
