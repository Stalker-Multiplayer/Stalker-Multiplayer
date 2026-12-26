// Fill out your copyright notice in the Description page of Project Settings.

#include "BaseGameState.h"

#include "StalkerMP/StalkerMP.h"
#include "StalkerMP/DataClasses/BaseLevelDataActor.h"
#include "StalkerMP/WorldEvents/ZoneBlowoutComponent.h"
#include "Engine/LevelStreaming.h"
#include "Materials/MaterialInterface.h"
#include "Kismet/GameplayStatics.h"

#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"


ABaseGameState::ABaseGameState()
{
	BlowoutComponent = CreateDefaultSubobject<UZoneBlowoutComponent>(TEXT("BlowoutComponent"));
}

void ABaseGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABaseGameState, ReadyGameplayLayer, Params);
}

void ABaseGameState::AddPlayerState(APlayerState* PlayerState)
{
	const int32 Previous = PlayerArray.Num();
	Super::AddPlayerState(PlayerState);
	if (PlayerArray.Num() != Previous)
	{
		LogPlayerCount();
	}
}

void ABaseGameState::RemovePlayerState(APlayerState* PlayerState)
{
	const int32 Previous = PlayerArray.Num();
	Super::RemovePlayerState(PlayerState);
	if (PlayerArray.Num() != Previous)
	{
		LogPlayerCount();
	}
}

void ABaseGameState::LogPlayerCount() const
{
	UE_LOG(LogStalkerNetwork, Log, TEXT("%s players=%d"), HasAuthority() ? TEXT("Authority") : TEXT("Replicated"), PlayerArray.Num());
}

void ABaseGameState::SetReadyGameplayLayer(FName Layer)
{
	if (!HasAuthority() || Layer.IsNone() || IsWorldReady())
	{
		return;
	}
	ReadyGameplayLayer = Layer;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABaseGameState, ReadyGameplayLayer, this);
	ForceNetUpdate();
	if (GetNetMode() != NM_DedicatedServer)
	{
		OnRep_ReadyGameplayLayer();
	}
}

ABaseLevelDataActor* ABaseGameState::GetMapData() const
{
	return MapData.Get();
}

void ABaseGameState::OnRep_ReadyGameplayLayer()
{
	UnbindLayer();
	LocalGameplayLayer = UGameplayStatics::GetStreamingLevel(this, ReadyGameplayLayer);
	if (!LocalGameplayLayer)
	{
		UE_LOG(LogStalkerNetwork, Error, TEXT("Missing local gameplay layer %s"), *ReadyGameplayLayer.ToString());
		return;
	}
	LocalGameplayLayer->OnLevelShown.AddUniqueDynamic(this, &ABaseGameState::OnLayerShown);
	LocalGameplayLayer->OnLevelHidden.AddUniqueDynamic(this, &ABaseGameState::OnLayerHidden);
	if (LocalGameplayLayer->IsLevelVisible())
	{
		OnLayerShown();
	}
}

void ABaseGameState::OnLayerShown()
{
	MapData = ABaseLevelDataActor::FindInLayer(LocalGameplayLayer);
	if (MapData.IsValid() && IsValid(MapData->MapMaterial) && MapData->MapCmPerPixel > 0.f
		&& MapData->MapTextureSize.X > 0.f && MapData->MapTextureSize.Y > 0.f)
	{
		UE_LOG(LogStalkerNetwork, Log, TEXT("Local map ready layer=%s data=%s material=%s"),
			*ReadyGameplayLayer.ToString(), *MapData->GetName(), *MapData->MapMaterial->GetName());
	}
	else
	{
		MapData.Reset();
		UE_LOG(LogStalkerNetwork, Error, TEXT("Missing or invalid map data in %s"), *ReadyGameplayLayer.ToString());
	}
	OnMapDataChanged.Broadcast();
}

void ABaseGameState::OnLayerHidden()
{
	MapData.Reset();
	OnMapDataChanged.Broadcast();
}

void ABaseGameState::UnbindLayer()
{
	if (LocalGameplayLayer)
	{
		LocalGameplayLayer->OnLevelShown.RemoveDynamic(this, &ABaseGameState::OnLayerShown);
		LocalGameplayLayer->OnLevelHidden.RemoveDynamic(this, &ABaseGameState::OnLayerHidden);
		LocalGameplayLayer = nullptr;
		MapData.Reset();
	}
}

void ABaseGameState::EndPlay(const EEndPlayReason::Type Reason)
{
	UnbindLayer();
	Super::EndPlay(Reason);
}
