#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "StalkerCharacterMovementComponent.generated.h"

// Keep movement requests in the same saved move as the acceleration they affect.
UCLASS()
class STALKERMP_API UStalkerCharacterMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;
	virtual bool ClientUpdatePositionAfterServerUpdate() override;
	virtual float GetMaxSpeed() const override;

	uint8 GetRequestedFlags() const;

private:
	void ApplyRequestedFlags(uint8 Flags);
};
