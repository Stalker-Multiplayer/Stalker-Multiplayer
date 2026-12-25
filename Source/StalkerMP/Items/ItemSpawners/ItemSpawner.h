// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ItemSpawner.generated.h"

class ABaseItem;
class AItemSpawnRegion;

class UBoxComponent;

USTRUCT(BlueprintType)
struct FSpawnableItemData
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		TSubclassOf<class ABaseItem> ItemClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		int ItemWeight = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		int SpawnChance = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		bool Unique = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		TArray<TSubclassOf<class ABaseItem>> RequiredSatteliteItems;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		TArray<TSubclassOf<class ABaseItem>> OptionalSatelliteItems;

};

USTRUCT(BlueprintType)
struct FRequiredItemToSpawnList
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere)
		TArray<FSpawnableItemData> ItemsList;

};

UCLASS()
class STALKERMP_API AItemSpawner : public AActor
{
	GENERATED_BODY()

public:
	AItemSpawner();
	int32 SpawnItems(const TArray<AItemSpawnRegion*>& Regions);
	int32 GetTotalItemsWeight() const { return TotalItemsWeight; }

private:
	// Rebuilt for each SpawnItems call, including items spawned by other regions.
	TSet<TSubclassOf<ABaseItem>> SpawnedItemClasses;


protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
		TObjectPtr<UBoxComponent> SpawnBox;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		TArray<FRequiredItemToSpawnList> RequiredItemsToSpawn;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		TArray<FSpawnableItemData> OptionalItemsToSpawn;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		int TotalItemsWeight = 0;

private:
	ABaseItem* SpawnItem(AItemSpawnRegion* ItemSpawnRegion, FSpawnableItemData SpawnableItemData);
	ABaseItem* SpawnItemByClass(AItemSpawnRegion* ItemSpawnRegion, TSubclassOf<ABaseItem> ItemClass);
};
