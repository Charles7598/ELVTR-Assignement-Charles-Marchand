#include "DTGraspHands.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DTCombatLibrary.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"

DEFINE_LOG_CATEGORY_STATIC(LogDTGraspHands, Log, All);

ADTGraspHands::ADTGraspHands()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

ADTGraspHands* ADTGraspHands::ShowOn(AActor* Target, const FDTGraspHandsSettings& Settings, float Duration)
{
	UWorld* World = Target ? Target->GetWorld() : nullptr;
	if (!World || Duration <= 0.f)
	{
		return nullptr;
	}
	for (TActorIterator<ADTGraspHands> It(World); It; ++It)
	{
		if (It->GetTarget() == Target)
		{
			It->Extend(Duration);
			return *It;
		}
	}
	if (!Settings.ArmMesh)
	{
		UE_LOG(LogDTGraspHands, Warning, TEXT("No arm mesh set: no hands shown on %s."), *GetNameSafe(Target));
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADTGraspHands* Hands = World->SpawnActor<ADTGraspHands>(StaticClass(), FTransform::Identity, Params);
	if (Hands)
	{
		Hands->Setup(Target, Settings, Duration);
	}
	return Hands;
}

float ADTGraspHands::ComputeRise(float Age, float HoldEnd, float RiseTime, float SinkTime)
{
	if (Age <= 0.f)
	{
		return 0.f;
	}
	const float Out = FMath::Clamp(Age / FMath::Max(RiseTime, KINDA_SMALL_NUMBER), 0.f, 1.f);
	const float Eased = 1.f - FMath::Square(1.f - Out); // Bursts out, then slows.
	if (Age <= HoldEnd)
	{
		return Eased;
	}
	const float Gone = FMath::Clamp((Age - HoldEnd) / FMath::Max(SinkTime, KINDA_SMALL_NUMBER), 0.f, 1.f);
	return Eased * (1.f - Gone);
}

float ADTGraspHands::ComputeSizeFactor(float TargetHalfHeight, float ReferenceHalfHeight)
{
	return ReferenceHalfHeight > 0.f ? FMath::Max(TargetHalfHeight, 0.f) / ReferenceHalfHeight : 1.f;
}

void ADTGraspHands::Setup(AActor* InTarget, const FDTGraspHandsSettings& InSettings, float Duration)
{
	Target = InTarget;
	Settings = InSettings;
	HoldEnd = Duration;

	const float HalfHeight = InTarget->GetSimpleCollisionHalfHeight();
	SizeFactor = ComputeSizeFactor(HalfHeight, Settings.ReferenceHalfHeight);
	SetActorLocation(InTarget->GetActorLocation() - FVector(0.f, 0.f, HalfHeight));

	const int32 Pairs = FMath::Max(1, Settings.PairCount);
	const float FirstAngle = FMath::FRandRange(0.f, 360.f); // Not every mob held the same way.
	const float BetweenPairs = 360.f / Pairs;
	const float Distance = Settings.ArmDistance * SizeFactor;
	for (int32 Pair = 0; Pair < Pairs; ++Pair)
	{
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			UStaticMeshComponent* Arm = NewObject<UStaticMeshComponent>(this);
			if (!Arm)
			{
				continue;
			}
			Arm->SetStaticMesh(Settings.ArmMesh);
			if (Settings.ArmMaterial)
			{
				Arm->SetMaterial(0, Settings.ArmMaterial);
			}
			Arm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Arm->SetCastShadow(false);
			Arm->SetReceivesDecals(false);
			Arm->SetupAttachment(GetRootComponent());
			Arm->RegisterComponent();

			// The arm stands outside the mob and leans in, palm toward its legs (+X of the arm points at the centre).
			const float Angle = FirstAngle + Pair * BetweenPairs + Side * Settings.PairSpread * 0.5f;
			const FVector Around = FRotator(0.f, Angle, 0.f).Vector();
			const FRotator Facing(-Settings.ArmLean, Angle + 180.f, 0.f);
			ArmRestTransforms.Add(FTransform(Facing, Around * Distance, FVector(Settings.ArmScale * SizeFactor)));
			Arms.Add(Arm);
		}
	}
	PlaceArms();
	UE_LOG(LogDTGraspHands, Verbose, TEXT("Hands on %s: size %.2f, %d arms."), *GetNameSafe(InTarget), SizeFactor, Arms.Num());
}

void ADTGraspHands::Extend(float Duration)
{
	HoldEnd = FMath::Max(HoldEnd, Age + Duration);
}

float ADTGraspHands::GetArmRise(int32 Index) const
{
	return ComputeRise(Age - Index * Settings.ArmStagger, HoldEnd, Settings.RiseTime, Settings.SinkTime);
}

void ADTGraspHands::PlaceArms()
{
	const float Depth = Settings.BuriedDepth * SizeFactor;
	for (int32 Index = 0; Index < Arms.Num(); ++Index)
	{
		if (UStaticMeshComponent* Arm = Arms[Index])
		{
			FTransform Placed = ArmRestTransforms[Index];
			Placed.AddToTranslation(FVector(0.f, 0.f, -Depth * (1.f - GetArmRise(Index))));
			Arm->SetRelativeTransform(Placed);
		}
	}
}

void ADTGraspHands::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	// A target that dies is let go at once.
	if (!Target.IsValid() || !UDTCombatLibrary::IsAlive(Target.Get()))
	{
		HoldEnd = FMath::Min(HoldEnd, Age);
	}
	if (Age >= HoldEnd + Settings.SinkTime)
	{
		Destroy();
		return;
	}
	PlaceArms();
}
