#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "BaseGameState.generated.h"

UCLASS()
class STALKERMP_API ABaseGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	void SetJoinedPlayersCount(int NewCount);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, ReplicatedUsing = OnRep_JoinedPlayersCount)
	int JoinedPlayersCount = 0;

	UFUNCTION()
	void OnRep_JoinedPlayersCount();
};
