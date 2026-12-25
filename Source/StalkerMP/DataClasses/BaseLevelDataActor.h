// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BaseLevelDataActor.generated.h"

class USphereComponent;
class ULevelStreaming;

UCLASS()
class STALKERMP_API ABaseLevelDataActor : public AActor
{
	GENERATED_BODY()

public:
	ABaseLevelDataActor();

	// Both server and client resolve the map against the same visible gameplay layer.
	static ABaseLevelDataActor* FindInLayer(const ULevelStreaming* Layer);

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
		TObjectPtr<USphereComponent> EmptySphere;


public:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD")
		TObjectPtr<UMaterialInterface> MapMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD")
		float MapCmPerPixel = 100;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD")
		float MapDefaultZoom = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD")
		FVector2D MapTextureSize = FVector2D(128, 128);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD")
		FVector2D MapTextureOffset = FVector2D(0, 0);


};
