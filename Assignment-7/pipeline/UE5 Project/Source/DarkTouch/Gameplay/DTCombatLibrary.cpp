#include "DTCombatLibrary.h"
#include "AimingComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DTEnemyCharacter.h"
#include "DTPlayerCharacter.h"
#include "ArmyComponent.h"
#include "DTPowerOfBelowComponent.h"
#include "EngineUtils.h"
#include "DTPlayerCombatComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "GenericTeamAgentInterface.h"
#include "HealthComponent.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	FGenericTeamId GetTeamOf(const AActor* Actor)
	{
		if (const IGenericTeamAgentInterface* Agent = Cast<const IGenericTeamAgentInterface>(Actor))
		{
			return Agent->GetGenericTeamId();
		}
		if (const APawn* Pawn = Cast<const APawn>(Actor))
		{
			if (const IGenericTeamAgentInterface* ControllerAgent = Cast<const IGenericTeamAgentInterface>(Pawn->GetController()))
			{
				return ControllerAgent->GetGenericTeamId();
			}
		}
		return FGenericTeamId::NoTeam;
	}
}

USkeletalMeshComponent* UDTCombatLibrary::FindVisibleBody(const AActor* Actor)
{
	USkeletalMeshComponent* Best = nullptr;
	if (!Actor)
	{
		return nullptr;
	}
	TInlineComponentArray<USkeletalMeshComponent*> Meshes(Actor);
	for (USkeletalMeshComponent* Mesh : Meshes)
	{
		if (Mesh && Mesh->GetSkinnedAsset() && Mesh->IsVisible() && !Mesh->bHiddenInGame
			&& (!Best || Mesh->GetNumBones() > Best->GetNumBones()))
		{
			Best = Mesh;
		}
	}
	return Best;
}

USkinnedMeshComponent* UDTCombatLibrary::FindVisibleSkin(const AActor* Actor)
{
	USkinnedMeshComponent* Best = nullptr;
	if (!Actor)
	{
		return nullptr;
	}
	TInlineComponentArray<USkinnedMeshComponent*> Meshes(Actor);
	for (USkinnedMeshComponent* Mesh : Meshes)
	{
		if (Mesh && Mesh->GetSkinnedAsset() && Mesh->IsVisible() && !Mesh->bHiddenInGame
			&& (!Best || Mesh->GetNumBones() > Best->GetNumBones()))
		{
			Best = Mesh;
		}
	}
	return Best;
}

bool UDTCombatLibrary::DealSpellDamage(AActor* Caster, AActor* Target, float Damage, const USpellDefinition* Spell, AActor* DamageCauser, bool bLaterTick)
{
	// A spell never hurts the caster's side (its soldiers stand in the line of fire).
	if (!Target || !IsAlive(Target) || (Caster && !IsHostile(Caster, Target)))
	{
		return false;
	}
	const APawn* CasterPawn = Cast<APawn>(Caster);
	AController* InstigatorController = CasterPawn ? CasterPawn->GetController() : nullptr;
	// Rage from Below: the spenders hit harder while Power of Below is on.
	const float Dealt = Damage * UDTPowerOfBelowComponent::GetSpellDamageScale(Caster, Spell);
	UGameplayStatics::ApplyDamage(Target, Dealt, InstigatorController, DamageCauser ? DamageCauser : Caster, UDamageType::StaticClass());
	if (UDTPlayerCombatComponent* Combat = Caster ? Caster->FindComponentByClass<UDTPlayerCombatComponent>() : nullptr)
	{
		Combat->NotifySpellHit(Spell, Target, bLaterTick);
	}
	return true;
}

bool UDTCombatLibrary::IsHostile(const AActor* Viewer, const AActor* Other)
{
	if (!Viewer || !Other || Viewer == Other)
	{
		return false;
	}
	const FGenericTeamId SelfTeam = GetTeamOf(Viewer);
	const FGenericTeamId OtherTeam = GetTeamOf(Other);
	if (SelfTeam == FGenericTeamId::NoTeam || OtherTeam == FGenericTeamId::NoTeam)
	{
		return true;
	}
	return SelfTeam != OtherTeam;
}

bool UDTCombatLibrary::IsAlive(const AActor* Actor)
{
	const UHealthComponent* Health = Actor ? Actor->FindComponentByClass<UHealthComponent>() : nullptr;
	return Health && !Health->IsDead();
}

void UDTCombatLibrary::GatherEnemiesInRadius(const AActor* Caster, const FVector& Center, float Radius, TArray<AActor*>& OutEnemies)
{
	OutEnemies.Reset();
	UWorld* World = Caster ? Caster->GetWorld() : nullptr;
	if (!World || Radius <= 0.f)
	{
		return;
	}
	TArray<FOverlapResult> Overlaps;
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DTGatherEnemies), false, Caster);
	World->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, ObjectParams, FCollisionShape::MakeSphere(Radius), Params);
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Actor = Overlap.GetActor();
		if (Actor && !OutEnemies.Contains(Actor) && IsHostile(Caster, Actor) && IsAlive(Actor))
		{
			OutEnemies.Add(Actor);
		}
	}
}

bool UDTCombatLibrary::IsInCone(const FVector& Origin, const FVector& Direction, float Length, float HalfAngleDeg, float BaseWidth, float MaxHeight, const FVector& TargetLocation, float TargetRadius)
{
	const FVector Forward = FVector(Direction.X, Direction.Y, 0.f).GetSafeNormal();
	if (Forward.IsNearlyZero())
	{
		return false;
	}
	const FVector Offset = TargetLocation - Origin;
	if (FMath::Abs(Offset.Z) > MaxHeight)
	{
		return false;
	}
	const FVector Right = FVector::CrossProduct(FVector::UpVector, Forward);
	const float Along = FVector::DotProduct(Offset, Forward);
	const float Side = FMath::Abs(FVector::DotProduct(Offset, Right));
	if (Along < -TargetRadius)
	{
		return false; // Behind the caster.
	}
	// Rounded far edge: within Length of the origin (target size included).
	if (FVector2D(Offset.X, Offset.Y).Size() > Length + TargetRadius)
	{
		return false;
	}
	// Flat base of BaseWidth, sides opening by HalfAngleDeg.
	const float HalfWidthHere = BaseWidth * 0.5f + FMath::Max(0.f, Along) * FMath::Tan(FMath::DegreesToRadians(HalfAngleDeg));
	return Side <= HalfWidthHere + TargetRadius;
}

namespace
{
	/** Among the units that pass Filter within Range of the caster (measured to Where(unit)), the one closest to the
	 *  crosshair ray, if it lies within AimAngleDeg of the ray or within AimRadius cm of it. */
	template <class TUnit>
	TUnit* FindAimedUnit(const AActor* Caster, float Range, float AimAngleDeg, float AimRadius,
		TFunctionRef<bool(const TUnit&)> Filter, TFunctionRef<FVector(const TUnit&)> Where)
	{
		UWorld* World = Caster ? Caster->GetWorld() : nullptr;
		if (!World)
		{
			return nullptr;
		}
		FVector RayStart = FVector::ZeroVector;
		FVector RayDirection = FVector::ForwardVector;
		if (const UAimingComponent* Aiming = Caster->FindComponentByClass<UAimingComponent>())
		{
			Aiming->GetCrosshairRay(RayStart, RayDirection);
		}
		else
		{
			FRotator EyesRotation;
			Caster->GetActorEyesViewPoint(RayStart, EyesRotation);
			RayDirection = EyesRotation.Vector();
		}
		RayDirection = RayDirection.GetSafeNormal();
		const float CosLimit = FMath::Cos(FMath::DegreesToRadians(AimAngleDeg));
		TUnit* Best = nullptr;
		float BestScore = TNumericLimits<float>::Max();
		for (TActorIterator<TUnit> It(World); It; ++It)
		{
			TUnit* Unit = *It;
			if (!Unit || !Filter(*Unit))
			{
				continue;
			}
			const FVector Body = Where(*Unit);
			if (FVector::Dist(Caster->GetActorLocation(), Body) > Range)
			{
				continue;
			}
			const FVector ToBody = Body - RayStart;
			const float Along = FVector::DotProduct(ToBody, RayDirection);
			if (Along <= 0.f)
			{
				continue; // Behind the camera.
			}
			const float Off = (ToBody - RayDirection * Along).Size();
			const float Cos = FVector::DotProduct(ToBody.GetSafeNormal(), RayDirection);
			if (Off > AimRadius && Cos < CosLimit)
			{
				continue;
			}
			// Closest to the ray, in angle: a near unit and a far one under the crosshair compare fairly.
			const float Score = 1.f - Cos;
			if (Score < BestScore)
			{
				BestScore = Score;
				Best = Unit;
			}
		}
		return Best;
	}
}

ADTEnemyCharacter* UDTCombatLibrary::FindAimedCorpse(const AActor* Caster, float Range, float AimAngleDeg, float AimRadius)
{
	return FindAimedUnit<ADTEnemyCharacter>(Caster, Range, AimAngleDeg, AimRadius,
		[](const ADTEnemyCharacter& Unit) { return Unit.CanBeTakenAsCorpse(); },
		[](const ADTEnemyCharacter& Unit) { return Unit.GetCorpseLocation(); });
}

ADTEnemyCharacter* UDTCombatLibrary::FindAimedSoldier(const AActor* Caster, float Range, float AimAngleDeg, float AimRadius)
{
	return FindAimedUnit<ADTEnemyCharacter>(Caster, Range, AimAngleDeg, AimRadius,
		[Caster](const ADTEnemyCharacter& Unit) { return IsStandingSoldierOf(&Unit, Caster); },
		[](const ADTEnemyCharacter& Unit) { return Unit.GetActorLocation(); });
}

AActor* UDTCombatLibrary::FindAimedEnemy(const AActor* Caster, float Range, float AimAngleDeg, float AimRadius)
{
	return FindAimedUnit<APawn>(Caster, Range, AimAngleDeg, AimRadius,
		[Caster](const APawn& Unit) { return &Unit != Caster && IsAlive(&Unit) && IsHostile(Caster, &Unit) && !Unit.IsHidden(); },
		[](const APawn& Unit) { return Unit.GetActorLocation(); });
}

bool UDTCombatLibrary::IsStandingSoldierOf(const ADTEnemyCharacter* Unit, const AActor* Commander)
{
	return Unit && Commander && Unit->GetCommander() == Commander && !Unit->IsDead() && !Unit->IsBeingRaised() && !Unit->IsHidden();
}

FVector UDTCombatLibrary::FindGroundBelow(const UWorld* World, const FVector& Point, const AActor* Ignore)
{
	if (!World)
	{
		return Point;
	}
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DTFindGround), false, Ignore);
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	const FVector Start = Point + FVector(0.f, 0.f, 200.f);
	const FVector End = Point - FVector(0.f, 0.f, 5000.f);
	if (World->LineTraceSingleByObjectType(Hit, Start, End, ObjectParams, Params))
	{
		return Hit.ImpactPoint;
	}
	return Point;
}

bool UDTCombatLibrary::HasVariant(const AActor* Caster, FName VariantId)
{
	const ADTPlayerCharacter* Player = Cast<ADTPlayerCharacter>(Caster);
	return Player && Player->HasVariant(VariantId);
}

TArray<ADTEnemyCharacter*> UDTCombatLibrary::GatherSoldiersInRadius(const AActor* Caster, const FVector& Center, float Radius)
{
	TArray<ADTEnemyCharacter*> Soldiers;
	const UArmyComponent* Army = UArmyComponent::FindArmy(Caster);
	if (!Army)
	{
		return Soldiers;
	}
	for (AActor* Member : Army->GetMembers())
	{
		ADTEnemyCharacter* Soldier = Cast<ADTEnemyCharacter>(Member);
		if (IsStandingSoldierOf(Soldier, Caster) && FVector::Dist(Soldier->GetActorLocation(), Center) <= Radius)
		{
			Soldiers.Add(Soldier);
		}
	}
	return Soldiers;
}

AActor* UDTCombatLibrary::FindNearestEnemy(const AActor* Caster, const FVector& Center, float Radius, const AActor* Except)
{
	TArray<AActor*> Enemies;
	GatherEnemiesInRadius(Caster, Center, Radius, Enemies);
	AActor* Best = nullptr;
	double BestDistance = TNumericLimits<double>::Max();
	for (AActor* Enemy : Enemies)
	{
		const double Distance = FVector::DistSquared(Enemy->GetActorLocation(), Center);
		if (Enemy != Except && Distance < BestDistance)
		{
			Best = Enemy;
			BestDistance = Distance;
		}
	}
	return Best;
}
