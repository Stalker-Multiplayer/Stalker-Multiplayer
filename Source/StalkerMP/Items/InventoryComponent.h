#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "InventoryContents.h"
#include "InventoryComponent.generated.h"

class ABaseStackableItem;
class ADeadBodyBackpack;
class APlayerCharacter;
class USoundBase;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class STALKERMP_API UInventoryComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UInventoryComponent();
	virtual void BeginPlay() override;

	DECLARE_MULTICAST_DELEGATE(FOnContentsChanged);
	FOnContentsChanged OnContentsChanged;

	const FInventoryContents& GetContents() const { return Contents; }
	FIntPoint GetBackpackSize() const { return BackpackSize; }
	ABaseWeaponItem* GetWeapon1() const;
	ABaseWeaponItem* GetWeapon2() const;
	ABaseWeaponItem* GetWeapon3() const;

	bool OwnsItem(const ABaseItem* Item) const;
	bool CanPickupItem(ABaseItem* Item) const;

	// These are player requests. All destinations and quantities are checked on the server.
	UFUNCTION(Server, Reliable)
	void Server_PickupItem(ABaseItem* Item);

	UFUNCTION(Server, Reliable)
	void Server_MoveItem(ABaseItem* Item, ESlotType Slot, FIntPoint Position);

	UFUNCTION(Server, Reliable)
	void Server_DropItem(ABaseItem* Item);

	// Server-side gameplay only. A partial pickup leaves the remainder with its original holder.
	int32 TryPickup(ABaseItem* Item);
	void OnPossess();
	bool CanSelectWeapon(const ABaseWeaponItem* Item) const;
	void SelectWeapon(ABaseWeaponItem* Item);
	void OnItemUsed(ABaseItem* Item);
	void RemoveFromStacks(TSubclassOf<ABaseStackableItem> ItemClass, int32 Amount);
	void FillDeadBodyBackpack(ADeadBodyBackpack* Container);
	void DestroyAllItems();

	int32 Backpack_CountStackableItemsOfType(TSubclassOf<ABaseStackableItem> ItemType) const;
	void Backpack_GetStackableItemsOfType(TSubclassOf<ABaseStackableItem> ItemType, TArray<ABaseStackableItem*>& Result) const;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TSubclassOf<ABaseWeaponItem> WeaponSlot3ItemClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FIntPoint BackpackSize = FIntPoint(1, 1);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<USoundBase> PickupSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<USoundBase> DropSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<USoundBase> ItemMoveSound;

private:
	UPROPERTY(ReplicatedUsing = OnRep_Contents)
	FInventoryContents Contents;

	UPROPERTY(Replicated)
	TObjectPtr<ABaseWeaponItem> WeaponSlot3Item;

	UFUNCTION()
	void OnRep_Contents();

	UFUNCTION()
	void OnItemDestroyed(AActor* Actor);

	APlayerCharacter* GetCharacter() const;
	bool CanMoveItem(ABaseItem* Item) const;
	bool MoveItem(ABaseItem* Item, ESlotType Slot, FIntPoint Position);
	void RefreshEquipment(ABaseWeaponItem* Preferred = nullptr);
	void DropAtFeet(ABaseItem* Item);
	int32 MergeStack(ABaseStackableItem* Source, ABaseStackableItem* Target);
	void DestroyConsumedItem(ABaseItem* Item);
};
