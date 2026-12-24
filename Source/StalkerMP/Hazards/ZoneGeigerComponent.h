#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "ZoneGeigerComponent.generated.h"

class AController;
class APawn;
class UAbilitySystemComponent;
class USoundBase;
struct FOnAttributeChangeData;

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
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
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
	UFUNCTION()
	void HandleControllerChanged(APawn* Pawn, AController* OldController, AController* NewController);

	void RefreshControllerBinding();
	void BindAbilitySystemDelegates(UAbilitySystemComponent* ASC);
	void UnbindAbilitySystemDelegates();
	void HandleRadiationTagChanged(const FGameplayTag Tag, int32 NewCount);
	void HandleAttributeChanged(const FOnAttributeChangeData& Data);
	void RefreshTickState();

	TWeakObjectPtr<UAbilitySystemComponent> BoundASC;
	FDelegateHandle RadiationTagEventHandle;
	FDelegateHandle RadiationAttributeHandle;
	FDelegateHandle HealthAttributeHandle;
	float TimeUntilNextClick = 0.f;
};
