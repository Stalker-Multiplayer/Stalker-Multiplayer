// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BaseItem.generated.h"

class APlayerCharacter;
class UInventoryComponent;
class UItemWidget;
class USoundBase;
class UTexture2D;
class UTooltipWidget;

UCLASS()
class STALKERMP_API ABaseItem : public AActor
{
	GENERATED_BODY()

public:
	ABaseItem();
	virtual void OnRep_Owner() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

protected:
	// Local caches of AActor::Owner. The inventory is a default subobject of the pawn.
	UPROPERTY(BlueprintReadOnly, Transient)
	TObjectPtr<UInventoryComponent> InventoryComponent = nullptr;

	UPROPERTY(BlueprintReadOnly, Transient)
	TObjectPtr<APlayerCharacter> PlayerCharacter = nullptr;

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
		TObjectPtr<UTexture2D> IconImageTexture;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TSubclassOf<UItemWidget> ItemWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TObjectPtr<USoundBase> UseSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TObjectPtr<USoundBase> AfterUseSound;


public:

	UPROPERTY(ReplicatedUsing = OnRep_CanBePickedUp)
		bool CanBePickedUp = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TSubclassOf<UTooltipWidget> TooltipWidgetClass;


private:
	friend class UInventoryComponent;
	friend class UZoneGameplayAbility_UseConsumable;

	uint32 InventoryRevision = 0;
	void SetHolder(AActor* NewOwner);
	void RefreshHolder();
	void FinishUse(TWeakObjectPtr<APlayerCharacter> OriginalUser, uint32 OriginalRevision);

protected:
	virtual void AddItemDetailArguments(FFormatNamedArguments& Args) const {}
	virtual void AfterUse();
	virtual void SetPlayerCharacter(APlayerCharacter* ThePlayerCharacter);

public:
	virtual void OnPossess() {}
	FText GetItemName() const { return ItemName; }
	FText GetItemDetails() const;
	TSubclassOf<UItemWidget> GetItemWidgetClass() const { return ItemWidgetClass; }
	UTexture2D* GetIconImageTexture() const { return IconImageTexture; }
	FIntPoint GetInventorySize() const { return InventorySize; }
	UInventoryComponent* GetInventoryComponent() const { return InventoryComponent; }
	uint32 GetInventoryRevision() const { return InventoryRevision; }
	float GetLongUseTime() const { return LongUseTime; }
	USoundBase* GetUseSound() const { return UseSound; }
	USoundBase* GetAfterUseSound() const { return AfterUseSound; }
	bool IsCanBeUsed() const { return CanBeUsed; }
	bool GetCanBePickedUp() const { return CanBePickedUp; }

	UFUNCTION(Server, Reliable)
	void Server_Use();

	UFUNCTION()
	virtual void OnRep_CanBePickedUp();

	UFUNCTION(BlueprintImplementableEvent)
	FTransform GetSpawnTransformOffset();
};
