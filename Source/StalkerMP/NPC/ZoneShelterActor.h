#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ZoneShelterActor.generated.h"

UCLASS(Blueprintable)
class STALKERMP_API AZoneShelterActor : public AActor
{
	GENERATED_BODY()

public:
	AZoneShelterActor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shelter", meta = (MakeEditWidget = true))
	TArray<FVector> SlotOffsets;

	// Server-only slot management.
	bool TryReserveSlot(AActor* Occupant, int32& OutSlotIndex, FVector& OutWorldLocation);
	void ReleaseSlot(const AActor* Occupant);
	bool HasReservedSlot(const AActor* Occupant) const;
	int32 GetOccupiedSlotCount() const;
	int32 GetTotalSlotCount() const { return SlotOffsets.Num(); }
	FVector GetSlotWorldLocation(int32 SlotIndex) const;

private:
	void SyncSlotOccupants();
	void CleanupInvalidOccupants();
	static bool IsOccupantValid(const AActor* Occupant);

	TArray<TWeakObjectPtr<AActor>> SlotOccupants;
};
