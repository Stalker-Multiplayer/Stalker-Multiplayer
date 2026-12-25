// Fill out your copyright notice in the Description page of Project Settings.

#include "BRSpawnZonePOIActor.h"

#include "StalkerMP/Items/ItemSpawners/ItemSpawner.h"

#include "Components/BoxComponent.h"
#include "EngineUtils.h"

ABRSpawnZonePOIActor::ABRSpawnZonePOIActor()
{
	MatchBoxSize = false;
	RotateAccordingToBox = false;
}

void ABRSpawnZonePOIActor::BeginPlay()
{
	Super::BeginPlay();

	if (POIBox)
	{
		const FTransform WorldTransform = GetTransform();
		const FVector BoxExtent = POIBox->GetScaledBoxExtent();
		const FBox LocalPOIBox(-BoxExtent, BoxExtent);
		for (TActorIterator<AItemSpawner> ActorItr(GetWorld()); ActorItr; ++ActorItr)
		{
			AItemSpawner* ItemSpawner = *ActorItr;
			if (!IsValid(ItemSpawner))
			{
				continue;
			}

			if (LocalPOIBox.IsInsideOrOn(WorldTransform.InverseTransformPosition(ItemSpawner->GetActorLocation())))
			{
				TotalSpawners++;
				TotalItemsWeight += ItemSpawner->GetTotalItemsWeight();
			}
		}
	}

	FFormatNamedArguments Args;
	Args.Add("TotalSpawners", TotalSpawners);
	Args.Add("TotalItemsWeight", TotalItemsWeight);
	TooltipText = FText::Format(TooltipText, Args);
}
