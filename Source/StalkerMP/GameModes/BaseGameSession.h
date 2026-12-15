#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameSession.h"
#include "BaseGameSession.generated.h"

UCLASS()
class STALKERMP_API ABaseGameSession : public AGameSession
{
	GENERATED_BODY()

public:
	virtual void RegisterServer() override;
};
