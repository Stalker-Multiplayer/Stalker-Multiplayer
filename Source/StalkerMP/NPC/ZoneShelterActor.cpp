#include "ZoneShelterActor.h"

#include "Components/SceneComponent.h"
#include "StalkerMP/NPC/ZoneNPCCharacter.h"

AZoneShelterActor::AZoneShelterActor()
{
	PrimaryActorTick.bCanEverTick = false;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	SlotOffsets.Add(FVector(120.f, 0.f, 0.f));
	SlotOffsets.Add(FVector(-120.f, 0.f, 0.f));
}

bool AZoneShelterActor::IsOccupantValid(const AActor* Occupant)
{
	if (!IsValid(Occupant))
	{
		return false;
	}

	if (const AZoneNPCCharacter* NPC = Cast<AZoneNPCCharacter>(Occupant))
	{
		return !NPC->IsDead();
	}

	return true;
}

void AZoneShelterActor::SyncSlotOccupants()
{
	if (SlotOccupants.Num() != SlotOffsets.Num())
	{
		SlotOccupants.SetNum(SlotOffsets.Num());
	}
}

void AZoneShelterActor::CleanupInvalidOccupants()
{
	SyncSlotOccupants();
	for (TWeakObjectPtr<AActor>& OccupantPtr : SlotOccupants)
	{
		if (!IsOccupantValid(OccupantPtr.Get()))
		{
			OccupantPtr.Reset();
		}
	}
}

bool AZoneShelterActor::TryReserveSlot(AActor* Occupant, int32& OutSlotIndex, FVector& OutWorldLocation)
{
	OutSlotIndex = INDEX_NONE;
	OutWorldLocation = FVector::ZeroVector;

	if (!HasAuthority() || !IsOccupantValid(Occupant))
	{
		return false;
	}

	CleanupInvalidOccupants();

	for (int32 Idx = 0; Idx < SlotOccupants.Num(); ++Idx)
	{
		if (SlotOccupants[Idx].Get() == Occupant)
		{
			OutSlotIndex = Idx;
			OutWorldLocation = GetSlotWorldLocation(Idx);
			return true;
		}
	}

	for (int32 Idx = 0; Idx < SlotOccupants.Num(); ++Idx)
	{
		if (!SlotOccupants[Idx].IsValid())
		{
			SlotOccupants[Idx] = Occupant;
			OutSlotIndex = Idx;
			OutWorldLocation = GetSlotWorldLocation(Idx);
			return true;
		}
	}

	return false;
}

void AZoneShelterActor::ReleaseSlot(const AActor* Occupant)
{
	if (!HasAuthority() || !Occupant)
	{
		return;
	}

	SyncSlotOccupants();
	for (TWeakObjectPtr<AActor>& OccupantPtr : SlotOccupants)
	{
		if (OccupantPtr.Get() == Occupant)
		{
			OccupantPtr.Reset();
		}
	}
}

bool AZoneShelterActor::HasReservedSlot(const AActor* Occupant) const
{
	if (!IsOccupantValid(Occupant))
	{
		return false;
	}

	const int32 Count = FMath::Min(SlotOccupants.Num(), SlotOffsets.Num());
	for (int32 Idx = 0; Idx < Count; ++Idx)
	{
		if (SlotOccupants[Idx].Get() == Occupant)
		{
			return true;
		}
	}

	return false;
}

int32 AZoneShelterActor::GetOccupiedSlotCount() const
{
	int32 Occupied = 0;
	const int32 Count = FMath::Min(SlotOccupants.Num(), SlotOffsets.Num());
	for (int32 Idx = 0; Idx < Count; ++Idx)
	{
		if (IsOccupantValid(SlotOccupants[Idx].Get()))
		{
			++Occupied;
		}
	}

	return Occupied;
}

FVector AZoneShelterActor::GetSlotWorldLocation(int32 SlotIndex) const
{
	if (!SlotOffsets.IsValidIndex(SlotIndex))
	{
		return GetActorLocation();
	}

	return GetActorTransform().TransformPosition(SlotOffsets[SlotIndex]);
}
