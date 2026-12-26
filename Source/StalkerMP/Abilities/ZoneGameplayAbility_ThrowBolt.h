#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "ZoneGameplayAbility_ThrowBolt.generated.h"

/**
 * Server-authoritative GAS ability that spawns and launches an AZoneBoltActor from the player's view.
 * Triggered via Ability.ThrowBolt GameplayEvent with throw strength [0..1] in EventMagnitude.
 */
UCLASS()
class STALKERMP_API UZoneGameplayAbility_ThrowBolt : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UZoneGameplayAbility_ThrowBolt();

protected:
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

private:
	double LastBoltThrowTime = -100.0;
};
