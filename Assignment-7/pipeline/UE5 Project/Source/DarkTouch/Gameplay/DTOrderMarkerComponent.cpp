#include "DTOrderMarkerComponent.h"
#include "DTCombatLibrary.h"
#include "DTEnemyCharacter.h"
#include "DTOrderMarker.h"
#include "DTOrderMarkerStyle.h"
#include "DTProjectile.h"
#include "DTRankStyle.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace DTOrderMarkersLocal
{
	/** A Move marker belongs to the soldiers still holding within this distance of its place, in cm. */
	constexpr float SamePlaceTolerance = 50.f;
}

UDTOrderMarkerComponent::UDTOrderMarkerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.2f; // Only checks whether orders still hold; the markers animate themselves.
}

ADTOrderMarker* UDTOrderMarkerComponent::SpawnMarker(int32 Kind, const FVector& Location, const FLinearColor& Color)
{
	UWorld* World = GetWorld();
	if (!World || !Style)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.Owner = GetOwner();
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADTOrderMarker* Marker = World->SpawnActor<ADTOrderMarker>(ADTOrderMarker::StaticClass(), Location, FRotator::ZeroRotator, Params);
	if (Marker)
	{
		Marker->Init(Style, static_cast<EDTOrderMarkerKind>(Kind), Color);
	}
	return Marker;
}

void UDTOrderMarkerComponent::UpdateAim(int32 Group, const FVector& Ground, const FVector& Hand, bool bValid)
{
	if (Group == INDEX_NONE || !Style)
	{
		if (AimMarker)
		{
			AimMarker->Destroy();
			AimMarker = nullptr;
		}
		return;
	}
	if (!AimMarker)
	{
		AimMarker = SpawnMarker(static_cast<int32>(EDTOrderMarkerKind::Aim), Ground, Style->GetGroupColor(Group));
	}
	if (AimMarker)
	{
		AimMarker->SetColor(Style->GetGroupColor(Group));
		AimMarker->SetAim(Ground, Hand, bValid);
	}
}

void UDTOrderMarkerComponent::ShowOrder(int32 Group, EArmyOrder Order, AActor* Target, const FVector& Place)
{
	if (!Style || Group < 0 || Order == EArmyOrder::None)
	{
		return;
	}
	if (GroupMarkers.Num() <= Group)
	{
		GroupMarkers.SetNum(Group + 1);
		GroupOrders.SetNum(Group + 1);
		GroupPlaces.SetNum(Group + 1);
	}
	// A new order replaces the group's marker.
	if (ADTOrderMarker* Old = GroupMarkers[Group])
	{
		Old->FadeOut();
	}
	GroupMarkers[Group] = nullptr;
	GroupOrders[Group] = Order;
	GroupPlaces[Group] = Place;
	const FLinearColor Color = Style->GetGroupColor(Group);
	AActor* Owner = GetOwner();
	ADTOrderMarker* Marker = nullptr;
	switch (Order)
	{
	case EArmyOrder::Move:
		Marker = SpawnMarker(static_cast<int32>(EDTOrderMarkerKind::Move), Place, Color);
		GroupMarkers[Group] = Marker;
		break;
	case EArmyOrder::Attack:
		Marker = SpawnMarker(static_cast<int32>(EDTOrderMarkerKind::Attack), Target ? Target->GetActorLocation() : Place, Color);
		if (Marker)
		{
			Marker->SetTarget(Target);
		}
		GroupMarkers[Group] = Marker;
		break;
	case EArmyOrder::Protect:
	default:
		// A pulse at the hero's feet that goes by itself; nothing stays.
		Marker = SpawnMarker(static_cast<int32>(EDTOrderMarkerKind::Protect), Owner ? Owner->GetActorLocation() : Place, Color);
		if (Marker)
		{
			Marker->SetTarget(Owner);
		}
		break;
	}
	PlayOrderSound(Order, Marker ? Marker->GetActorLocation() : Place);
}

void UDTOrderMarkerComponent::PlayOrderSound(EArmyOrder Order, const FVector& Location) const
{
	if (!Style)
	{
		return;
	}
	const TArray<TObjectPtr<USoundBase>>& Sounds = Order == EArmyOrder::Move ? Style->MoveSounds
		: (Order == EArmyOrder::Attack ? Style->AttackSounds : Style->ProtectSounds);
	if (USoundBase* Sound = ADTProjectile::PickRandomSound(Sounds))
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, Location, Style->Volume);
	}
}

void UDTOrderMarkerComponent::SetAimedCorpse(ADTEnemyCharacter* Corpse)
{
	if (CorpseMarker && CorpseMarker->GetTarget() == Corpse && !CorpseMarker->IsFadingOut())
	{
		return;
	}
	if (CorpseMarker)
	{
		CorpseMarker->FadeOut();
		CorpseMarker = nullptr;
	}
	if (!Corpse || !Style)
	{
		return;
	}
	// The ring takes the corpse's rank colour.
	const FLinearColor RankColor = Corpse->RankStyle ? Corpse->RankStyle->GetLook(Corpse->Rank).AuraColor : FLinearColor::White;
	CorpseMarker = SpawnMarker(static_cast<int32>(EDTOrderMarkerKind::Corpse), Corpse->GetActorLocation(), RankColor);
	if (CorpseMarker)
	{
		CorpseMarker->SetTarget(Corpse);
	}
}

ADTOrderMarker* UDTOrderMarkerComponent::GetGroupMarker(int32 Group) const
{
	return GroupMarkers.IsValidIndex(Group) ? GroupMarkers[Group].Get() : nullptr;
}

void UDTOrderMarkerComponent::CheckOrders()
{
	const UArmyComponent* Army = GetOwner() ? GetOwner()->FindComponentByClass<UArmyComponent>() : nullptr;
	for (int32 Group = 0; Group < GroupMarkers.Num(); ++Group)
	{
		ADTOrderMarker* Marker = GroupMarkers[Group];
		if (!Marker)
		{
			continue;
		}
		if (!IsValid(Marker) || Marker->IsFadingOut())
		{
			GroupMarkers[Group] = nullptr;
			continue;
		}
		// The marker stays while at least one soldier of the group still follows this very order.
		bool bHolds = false;
		const AActor* MarkerTarget = Marker->GetTarget();
		if (Army && (GroupOrders[Group] != EArmyOrder::Attack || UDTCombatLibrary::IsAlive(MarkerTarget)))
		{
			for (const AActor* Member : Army->GetGroupMembers(Group))
			{
				const FArmyMemberOrder MemberOrder = Army->GetOrderOf(Member);
				if (MemberOrder.Order != GroupOrders[Group])
				{
					continue;
				}
				if ((GroupOrders[Group] == EArmyOrder::Attack && MemberOrder.Target.Get() == MarkerTarget)
					|| (GroupOrders[Group] == EArmyOrder::Move && FVector::Dist(MemberOrder.Location, GroupPlaces[Group]) <= DTOrderMarkersLocal::SamePlaceTolerance))
				{
					bHolds = true;
					break;
				}
			}
		}
		if (!bHolds)
		{
			Marker->FadeOut();
			GroupMarkers[Group] = nullptr;
		}
	}
	// The aimed corpse may have risen or been eaten.
	if (CorpseMarker && !IsValid(CorpseMarker))
	{
		CorpseMarker = nullptr;
	}
	if (AimMarker && !IsValid(AimMarker))
	{
		AimMarker = nullptr;
	}
}

void UDTOrderMarkerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	CheckOrders();
}

void UDTOrderMarkerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (ADTOrderMarker* Marker : TArray<ADTOrderMarker*>{ AimMarker.Get(), CorpseMarker.Get() })
	{
		if (IsValid(Marker))
		{
			Marker->Destroy();
		}
	}
	for (ADTOrderMarker* Marker : GroupMarkers)
	{
		if (IsValid(Marker))
		{
			Marker->Destroy();
		}
	}
	Super::EndPlay(EndPlayReason);
}
