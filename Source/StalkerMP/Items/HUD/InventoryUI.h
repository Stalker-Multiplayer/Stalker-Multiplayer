#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventoryUI.generated.h"

class ABaseItem;
class ADeadBodyBackpack;
class UCanvasPanel;
class UDeadBodyInventoryUI;
class UInventoryBackpackWidget;
class UInventoryComponent;
class UInventorySlotWidget;
class UItemWidget;
class UPickableItemsWidget;
class USphereComponent;
struct FInventoryContents;

UCLASS()
class STALKERMP_API UInventoryUI : public UUserWidget
{
	GENERATED_BODY()

public:
	static constexpr int32 CELL_SIZE_PIXELS = 80;
	void SetInventoryComponent(UInventoryComponent* Inventory, USphereComponent* Sphere);
	void SetDeadBodyBackpack(ADeadBodyBackpack* Container);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual bool NativeOnDrop(const FGeometry& Geometry, const FDragDropEvent& Event, UDragDropOperation* Operation) override;

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
	UCanvasPanel* GetCanvasPanel();

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
	UPickableItemsWidget* GetPickableItemsWidget();

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
	UInventoryBackpackWidget* GetInventoryBackpackWidget();

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
	UInventorySlotWidget* GetArmorInventorySlotWidget();

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
	UInventorySlotWidget* GetWeapon1InventorySlotWidget();

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
	UInventorySlotWidget* GetWeapon2InventorySlotWidget();

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
	UDeadBodyInventoryUI* GetDeadBodyInventoryUI();

private:
	UPROPERTY()
	TObjectPtr<UInventoryComponent> InventoryComponent;

	UPROPERTY()
	TObjectPtr<USphereComponent> PickupSphere;

	UPROPERTY()
	TObjectPtr<ADeadBodyBackpack> DeadBodyBackpack;

	// Each local view owns its widgets, even if several players inspect the same container.
	UPROPERTY(Transient)
	TMap<TObjectPtr<ABaseItem>, TObjectPtr<UItemWidget>> ItemWidgets;

	void RefreshItems();
	void UnbindContainer();

	UFUNCTION()
	void OnPickupBegin(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* Component,
		int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep);

	UFUNCTION()
	void OnPickupEnd(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* Component, int32 BodyIndex);

	UFUNCTION()
	void OnItemEndPlay(AActor* Actor, EEndPlayReason::Type Reason);

	UFUNCTION()
	void OnContainerEndPlay(AActor* Actor, EEndPlayReason::Type Reason);
};
