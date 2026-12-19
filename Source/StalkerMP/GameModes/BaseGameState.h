#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "BaseGameState.generated.h"

class ABaseLevelDataActor;
class ULevelStreaming;
class UZoneBlowoutComponent;

UCLASS()
class STALKERMP_API ABaseGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	ABaseGameState();

	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	virtual void AddPlayerState(APlayerState* PlayerState) override;
	virtual void RemovePlayerState(APlayerState* PlayerState) override;

	void SetReadyGameplayLayer(FName Layer);
	bool IsWorldReady() const { return !ReadyGameplayLayer.IsNone(); }

	UZoneBlowoutComponent* GetBlowoutComponent() const { return BlowoutComponent; }

	// The server may be ready before this client has shown the streamed level.
	ABaseLevelDataActor* GetMapData() const;
	DECLARE_MULTICAST_DELEGATE(FOnMapDataChanged);
	FOnMapDataChanged OnMapDataChanged;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WorldEvents")
	TObjectPtr<UZoneBlowoutComponent> BlowoutComponent;

private:
	UPROPERTY(ReplicatedUsing = OnRep_ReadyGameplayLayer)
	FName ReadyGameplayLayer;

	UPROPERTY()
	TObjectPtr<ULevelStreaming> LocalGameplayLayer;

	TWeakObjectPtr<ABaseLevelDataActor> MapData;

	UFUNCTION()
	void OnRep_ReadyGameplayLayer();

	UFUNCTION()
	void OnLayerShown();

	UFUNCTION()
	void OnLayerHidden();

	void UnbindLayer();
	void LogPlayerCount() const;
};
