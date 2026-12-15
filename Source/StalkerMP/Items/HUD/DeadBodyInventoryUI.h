#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DeadBodyInventoryUI.generated.h"

class UInventoryBackpackWidget;
class UInventorySlotWidget;

UCLASS()
class STALKERMP_API UDeadBodyInventoryUI : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
	UInventoryBackpackWidget* GetInventoryBackpackWidget();

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
	UInventorySlotWidget* GetArmorInventorySlotWidget();

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
	UInventorySlotWidget* GetWeapon1InventorySlotWidget();

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
	UInventorySlotWidget* GetWeapon2InventorySlotWidget();
};
