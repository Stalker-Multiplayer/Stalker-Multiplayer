#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ZoneGeigerComponent.generated.h"

class USoundBase;

/**
 * Local-player Geiger counter audio feedback driven by GAS radiation state and accumulated Radiation.
 * Never ticks or plays audio on dedicated servers or non-locally controlled proxies.
 */
UCLASS(ClassGroup = (Zone), meta = (BlueprintSpawnableComponent))
class STALKERMP_API UZoneGeigerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UZoneGeigerComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Geiger")
	TArray<TObjectPtr<USoundBase>> GeigerClickSounds;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Geiger", meta = (ClampMin = "0.02"))
	float MinClickInterval = 0.08f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Geiger", meta = (ClampMin = "0.1"))
	float MaxClickInterval = 0.65f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Geiger", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float BaseVolume = 0.6f;

private:
	float TimeUntilNextClick = 0.f;
};
