// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "BaseItem.generated.h"

class APlayerCharacter;
class ADeadBodyBackpack;
class UInventoryComponent;
class UInventoryUI;
class UItemWidget;
class UTooltipWidget;


UCLASS()
class STALKERMP_API ABaseItem : public AActor
{
	GENERATED_BODY()




// ------------------------------------------------------------------------- Function Overrides --------------------------------------------------------------------------

public:	
	// Sets default values for this actor's properties
	ABaseItem();
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;




// ------------------------------------------------------------------------- Properties --------------------------------------------------------------------------

private:

	UPROPERTY()
		UItemWidget* ItemWidget;

	TWeakObjectPtr<UInventoryUI> ItemWidgetOwner;


protected:

	UPROPERTY(BlueprintReadOnly, Replicated)
		UInventoryComponent* InventoryComponent;

	UPROPERTY(BlueprintReadOnly)
		UInventoryComponent* InventoryComponentForPickup;

	UPROPERTY(BlueprintReadOnly)
		ADeadBodyBackpack* DeadBodyBackpack;

	UPROPERTY(BlueprintReadOnly, Replicated)
		APlayerCharacter* PlayerCharacter;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FIntPoint InventorySize = FIntPoint(1, 1);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		bool CanBeUsed = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		float LongUseTime = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FText ItemName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (MultiLine = "true"))
		FText ItemDetails;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		UTexture2D* IconImageTexture;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TSubclassOf<UItemWidget> ItemWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		USoundBase* UseSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		USoundBase* AfterUseSound;


public:

	UPROPERTY(ReplicatedUsing = OnRep_CanBePickedUp)
		bool CanBePickedUp = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TSubclassOf<UTooltipWidget> TooltipWidgetClass;


// ------------------------------------------------------------------------- Functions --------------------------------------------------------------------------

private:

	// Dropping and picking up the same instance also invalidates a delayed use.
	uint32 InventoryRevision = 0;
	void FinishUse(TWeakObjectPtr<APlayerCharacter> OriginalUser, uint32 OriginalRevision);


protected:

	virtual void AddItemDetailArguments(FFormatNamedArguments& Args) const {}

	UFUNCTION()
		virtual void BeforeUse();

	UFUNCTION()
		virtual void AfterUse();


public:

	UFUNCTION()
		FText GetItemName() { return ItemName; }

	UFUNCTION()
		FText GetItemDetails() const;

	UFUNCTION()
		void SetInventoryComponent(UInventoryComponent* TheInventoryComponent);

	UFUNCTION()
		UInventoryComponent* GetInventoryComponent() { return InventoryComponent; }

	UFUNCTION()
		void SetInventoryComponentForPickup(UInventoryComponent* TheInventoryComponent) { InventoryComponentForPickup = TheInventoryComponent; }

	UFUNCTION()
		void SetDeadBodyBackpack(ADeadBodyBackpack* TheDeadBodyBackpack) { DeadBodyBackpack = TheDeadBodyBackpack; }

	UFUNCTION()
		ADeadBodyBackpack* GetDeadBodyBackpack() { return DeadBodyBackpack; }

	UFUNCTION()
		virtual void SetPlayerCharacter(APlayerCharacter* ThePlayerCharacter);

	UFUNCTION()
		virtual void OnPossess();

	UFUNCTION()
		void CreateItemWidget(UInventoryUI* InventoryUI);

	UFUNCTION()
		void RemoveItemWidget();

	bool HasWidgetFor(const UInventoryUI* UI) const;

	UFUNCTION()
		UTexture2D* GetIconImageTexture() { return IconImageTexture; }

	UFUNCTION()
		UItemWidget* GetItemWidget() { return ItemWidget; }

	UFUNCTION()
		FIntPoint GetInventorySize() { return InventorySize; }

	UFUNCTION()
		bool IsCanBeUsed() { return CanBeUsed; }

	UFUNCTION(Server, Reliable, WithValidation)
		void Server_Use();

	UFUNCTION()
		void Pickup();

	UFUNCTION(NetMulticast, Reliable)
		virtual void Multicast_SetPosition(FVector NewLocation, FRotator NewRotation);

	UFUNCTION()
		void SetPickable(bool IsPickable);

	bool GetCanBePickedUp() const { return CanBePickedUp; }

	UFUNCTION()
		virtual void OnRep_CanBePickedUp();

	UFUNCTION(BlueprintImplementableEvent)
		FTransform GetSpawnTransformOffset();
	
};
