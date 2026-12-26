#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InventoryContents.h"
#include "DeadBodyBackpack.generated.h"

class UBoxComponent;
class UInventoryComponent;
class UStaticMeshComponent;

UCLASS()
class STALKERMP_API ADeadBodyBackpack : public AActor
{
	GENERATED_BODY()

public:
	ADeadBodyBackpack();
	virtual void PostInitProperties() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	const FInventoryContents& GetContents() const { return CachedContents; }
	FIntPoint GetBackpackSize() const { return BackpackSize; }

	DECLARE_MULTICAST_DELEGATE(FOnContentsChanged);
	FOnContentsChanged OnContentsChanged;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UStaticMeshComponent> StaticMeshComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UBoxComponent> ActionCollision;

private:
	friend class UInventoryComponent;

	// Top-level FastArray property so UE NetDeltaSerialize replicates per-item deltas.
	UPROPERTY(Replicated)
	FBackpackEntryList BackpackItems;

	UPROPERTY(ReplicatedUsing = OnRep_Equipment)
	TObjectPtr<AArmorItem> Armor;

	UPROPERTY(ReplicatedUsing = OnRep_Equipment)
	TObjectPtr<ABaseWeaponItem> Weapon1;

	UPROPERTY(ReplicatedUsing = OnRep_Equipment)
	TObjectPtr<ABaseWeaponItem> Weapon2;

	UPROPERTY(ReplicatedUsing = OnRep_Equipment)
	FIntPoint BackpackSize = FIntPoint::ZeroValue;

	// Non-replicated snapshot kept in sync with BackpackItems and equipment slots for read-only consumers.
	FInventoryContents CachedContents;

	UFUNCTION()
	void OnRep_Equipment();

	void HandleBackpackFastArrayChanged();
	void SyncCachedContents();
	void SetBackpackSize(FIntPoint NewSize);
	void ApplyContents(const FInventoryContents& Next);
	bool RemoveItem(ABaseItem* Item);

	UFUNCTION()
	void OnItemDestroyed(AActor* Actor);

	void NotifyChanged();
};
