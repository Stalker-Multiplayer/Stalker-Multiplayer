// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

#include "StalkerMP/Levels/BaseWorldAmbientEffect.h"

#include "WorldAmbientThunder.generated.h"

class AWeatherActor;

class UAudioComponent;
class UDirectionalLightComponent;
class USoundBase;

/**
 * 
 */
UCLASS()
class STALKERMP_API AWorldAmbientThunder : public ABaseWorldAmbientEffect
{
	GENERATED_BODY()



// ------------------------------------------------------------------------- Function Overrides --------------------------------------------------------------------------

public:
	AWorldAmbientThunder();
	virtual void BeginPlay() override;
	virtual void Update(float NewWeatherLerp, float FadeTime) override;



// ------------------------------------------------------------------------- Properties --------------------------------------------------------------------------

private:

	FTimerHandle NextThunderTimerHandle;
	bool bFlashActive = false;

	UPROPERTY()
		FTimerHandle ThunderTimerHandle;

	UPROPERTY()
		TObjectPtr<AWeatherActor> WeatherActor;

	UPROPERTY()
		float SoundDelay = 0;

	UPROPERTY()
		float LastFogMaxOpacity = 1.0f;

	

protected:

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
		TObjectPtr<USceneComponent> DefaultComponent;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
		TObjectPtr<UAudioComponent> AudioComponent;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
		TObjectPtr<UDirectionalLightComponent> LightComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TArray<TObjectPtr<USoundBase>> ThunderSounds; // This has to be an array and not a SoundCue so that all clients would hear the same thunder sound

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		FRotator MinThunderRotation = FRotator(200, 20, 0);

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		FRotator MaxThunderRotation = FRotator(340, 110, 0);

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		float MinThunderDelay = 30;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		float MaxThunderDelay = 60;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		float MinSoundDelay = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		float MaxSoundDelay = 2;




// ------------------------------------------------------------------------- Functions --------------------------------------------------------------------------

private:

	void SetFlashActive(bool bActive);

	UFUNCTION()
		void SetupNextThunder();

	UFUNCTION()
		void ShowThunder();

	UFUNCTION(NetMulticast, Unreliable)
		void Multicast_ShowThunder(FRotator LightRotator, int ThunderSoundIndex, float NewSoundDelay);

	UFUNCTION()
		void ShowThunderLight1();

	UFUNCTION()
		void HideThunderLight1();

	UFUNCTION()
		void ShowThunderLight2();

	UFUNCTION()
		void HideThunderLight2();

	UFUNCTION()
		void PlayThunderSound();


};
