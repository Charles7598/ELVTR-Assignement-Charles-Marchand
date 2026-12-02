#include "DTBeamFlash.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

ADTBeamFlash::ADTBeamFlash()
{
	PrimaryActorTick.bCanEverTick = true;
	Beam = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Beam"));
	Beam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Beam->SetCastShadow(false);
	RootComponent = Beam;
}

ADTBeamFlash* ADTBeamFlash::Show(UWorld* World, const FVector& Start, const FVector& End, UStaticMesh* Mesh, UMaterialInterface* InMaterial, float Width, float InDuration)
{
	const FVector Along = End - Start;
	const float Length = Along.Size();
	if (!World || !Mesh || Length < KINDA_SMALL_NUMBER)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FTransform Transform(FRotationMatrix::MakeFromZ(Along / Length).Rotator(), (Start + End) * 0.5f, FVector(Width / 100.f, Width / 100.f, Length / 100.f));
	ADTBeamFlash* Flash = World->SpawnActor<ADTBeamFlash>(ADTBeamFlash::StaticClass(), Transform, Params);
	if (!Flash || !Flash->Beam)
	{
		return nullptr;
	}
	Flash->SetActorScale3D(Transform.GetScale3D());
	Flash->Beam->SetStaticMesh(Mesh);
	if (InMaterial)
	{
		Flash->Material = UMaterialInstanceDynamic::Create(InMaterial, Flash);
		Flash->Beam->SetMaterial(0, Flash->Material);
	}
	Flash->Duration = InDuration;
	if (InDuration <= 0.f)
	{
		Flash->SetLifeSpan(KINDA_SMALL_NUMBER);
	}
	return Flash;
}

void ADTBeamFlash::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Elapsed += DeltaSeconds;
	const float Alpha = Duration > 0.f ? FMath::Clamp(Elapsed / Duration, 0.f, 1.f) : 1.f;
	if (Material)
	{
		Material->SetScalarParameterValue(TEXT("Opacity"), 1.f - Alpha);
	}
	if (Alpha >= 1.f)
	{
		Destroy();
	}
}
