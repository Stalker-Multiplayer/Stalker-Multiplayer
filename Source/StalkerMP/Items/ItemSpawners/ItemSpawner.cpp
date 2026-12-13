// Fill out your copyright notice in the Description page of Project Settings.

#include "ItemSpawner.h"

#include "StalkerMP/Items/ItemSpawners/ItemSpawnRegion.h"
#include "StalkerMP/Items/BaseItem.h"

#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "Kismet/KismetMathLibrary.h"
#include "EngineUtils.h"


// Sets default values
AItemSpawner::AItemSpawner()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	//bNetLoadOnClient = false;
	SetActorHiddenInGame(true);

	SpawnBox = CreateDefaultSubobject<UBoxComponent>(TEXT("SpawnBox"));
	SpawnBox->SetMobility(EComponentMobility::Static);
	SpawnBox->SetBoxExtent(FVector(64, 64, 32), false);
	SpawnBox->SetCollisionProfileName(TEXT("NoCollision"));
	SpawnBox->CanCharacterStepUpOn = ECB_No;
	SpawnBox->SetGenerateOverlapEvents(false);
	SpawnBox->SetCanEverAffectNavigation(false);
	SpawnBox->SetEnableGravity(false);
	SpawnBox->bApplyImpulseOnDamage = false;
	SpawnBox->SetCanEverAffectNavigation(false);
	SpawnBox->SetAreaClassOverride(nullptr);

#if WITH_EDITORONLY_DATA
	SpawnBox->bVisualizeComponent = true;
#endif

	RootComponent = SpawnBox;
}

// Called when the game starts or when spawned
void AItemSpawner::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		// Getting all ItemSpawnerRegions inside this ItemSpawner
		for (TActorIterator<AItemSpawnRegion> ActorItr(GetWorld()); ActorItr; ++ActorItr)
		{
			AItemSpawnRegion* ItemSpawnRegion = *ActorItr;

			if (UKismetMathLibrary::IsPointInBoxWithTransform(ItemSpawnRegion->GetActorLocation(), GetTransform(), SpawnBox->GetUnscaledBoxExtent()))
			{
				ItemSpawnRegionsInside.Add(ItemSpawnRegion);
			}
		}
	}
}

int32 AItemSpawner::SpawnItems()
{
	if (!HasAuthority() || ItemSpawnRegionsInside.Num() == 0)
	{
		return 0;
	}

	int ItemsWeightLeft = TotalItemsWeight;
	TArray<AItemSpawnRegion*> EmptyItemSpawnRegions = ItemSpawnRegionsInside;
	EmptyItemSpawnRegions.RemoveAll([](AItemSpawnRegion* Region) { return !IsValid(Region); });
	const int32 AvailableRegions = EmptyItemSpawnRegions.Num();

	// Look up existing unique items once, even if an entry occurs in several lists.
	SpawnedItemClasses.Reset();
	TSet<TSubclassOf<ABaseItem>> CheckedClasses;
	auto CheckUniqueClasses = [&](const TArray<FSpawnableItemData>& Items)
	{
		for (const FSpawnableItemData& Item : Items)
		{
			if (Item.Unique && Item.ItemClass && !CheckedClasses.Contains(Item.ItemClass))
			{
				CheckedClasses.Add(Item.ItemClass);
				TActorIterator<ABaseItem> ExistingItem(GetWorld(), Item.ItemClass);
				if (ExistingItem)
				{
					SpawnedItemClasses.Add(Item.ItemClass);
				}
			}
		}
	};
	for (const FRequiredItemToSpawnList& RequiredList : RequiredItemsToSpawn)
	{
		CheckUniqueClasses(RequiredList.ItemsList);
	}
	CheckUniqueClasses(OptionalItemsToSpawn);

	auto SpawnFromList = [&](const TArray<FSpawnableItemData>& Items, bool Required)
	{
		if (EmptyItemSpawnRegions.Num() == 0)
		{
			return false;
		}

		TArray<const FSpawnableItemData*> Candidates;
		int TotalItemsSpawnChance = 0;
		for (const FSpawnableItemData& Item : Items)
		{
			if (!Item.ItemClass || Item.SpawnChance <= 0 || Item.ItemWeight < 0
				|| (!Required && Item.ItemWeight > ItemsWeightLeft)
				|| (Item.Unique && SpawnedItemClasses.Contains(Item.ItemClass))
				|| Item.SpawnChance > MAX_int32 - TotalItemsSpawnChance)
			{
				continue;
			}
			Candidates.Add(&Item);
			TotalItemsSpawnChance += Item.SpawnChance;
		}

		// Each attempt consumes a region or eliminates a failed candidate.
		while (TotalItemsSpawnChance > 0)
		{
			int Roll = FMath::RandHelper(TotalItemsSpawnChance);
			int Index = 0;
			while (Roll >= Candidates[Index]->SpawnChance)
			{
				Roll -= Candidates[Index++]->SpawnChance;
			}

			const FSpawnableItemData& Selected = *Candidates[Index];
			const int RegionIndex = FMath::RandHelper(EmptyItemSpawnRegions.Num());
			if (SpawnItem(EmptyItemSpawnRegions[RegionIndex], Selected))
			{
				ItemsWeightLeft = FMath::Max(0, ItemsWeightLeft) - Selected.ItemWeight;
				EmptyItemSpawnRegions.RemoveAtSwap(RegionIndex);
				return true;
			}

			TotalItemsSpawnChance -= Selected.SpawnChance;
			Candidates.RemoveAtSwap(Index);
		}
		return false;
	};

	for (const FRequiredItemToSpawnList& RequiredList : RequiredItemsToSpawn)
	{
		if (EmptyItemSpawnRegions.Num() == 0)
		{
			break;
		}
		SpawnFromList(RequiredList.ItemsList, true);
	}

	while (EmptyItemSpawnRegions.Num() > 0 && ItemsWeightLeft > 0)
	{
		if (!SpawnFromList(OptionalItemsToSpawn, false))
		{
			break;
		}
	}
	SpawnedItemClasses.Reset();
	return AvailableRegions - EmptyItemSpawnRegions.Num();
}

ABaseItem* AItemSpawner::SpawnItem(AItemSpawnRegion* ItemSpawnRegion, FSpawnableItemData SpawnableItemData)
{
	ABaseItem* MainItem = SpawnItemByClass(ItemSpawnRegion, SpawnableItemData.ItemClass);
	if (!MainItem)
	{
		return nullptr;
	}

	for (TSubclassOf<class ABaseItem> RequiredSatteliteItem : SpawnableItemData.RequiredSatteliteItems)
	{
		SpawnItemByClass(ItemSpawnRegion, RequiredSatteliteItem);
	}

	for (TSubclassOf<class ABaseItem> OptionalSatelliteItem : SpawnableItemData.OptionalSatelliteItems)
	{
		if (UKismetMathLibrary::RandomBool())
		{
			SpawnItemByClass(ItemSpawnRegion, OptionalSatelliteItem);
		}
	}

	return MainItem;
}

ABaseItem* AItemSpawner::SpawnItemByClass(AItemSpawnRegion* ItemSpawnRegion, TSubclassOf<class ABaseItem> ItemClass)
{
	if (!IsValid(ItemSpawnRegion) || !ItemClass)
	{
		return nullptr;
	}

	FTransform SpawnTransform = FTransform();
	SpawnTransform.SetLocation(ItemSpawnRegion->GetSpawnLocation());
	FRotator SpawnRegionRotation = ItemSpawnRegion->GetActorRotation();
	if (!ItemSpawnRegion->IsSpawnedItemsFollowRotation())
	{
		SpawnRegionRotation.Yaw = UKismetMathLibrary::RandomInteger(360);
	}
	SpawnTransform.SetRotation(SpawnRegionRotation.Quaternion());

	FActorSpawnParameters SpawnInfo = FActorSpawnParameters();
	SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ABaseItem* SpawnedItem = GetWorld()->SpawnActor<ABaseItem>(ItemClass, SpawnTransform, SpawnInfo);

	if (!IsValid(SpawnedItem))
	{
		return nullptr;
	}

	// A subclass (including a satellite) also satisfies a unique base class entry.
	for (UClass* Class = SpawnedItem->GetClass(); Class && Class->IsChildOf(ABaseItem::StaticClass()); Class = Class->GetSuperClass())
	{
		SpawnedItemClasses.Add(Class);
	}

	// Adjusting the spawned item location and rotation
	SpawnedItem->AddActorLocalTransform(SpawnedItem->GetSpawnTransformOffset());

	return SpawnedItem;
}
