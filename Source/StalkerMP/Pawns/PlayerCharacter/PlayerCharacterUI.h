// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

#include "StalkerMP/UI/HideableWidget.h"

#include "PlayerCharacterUI.generated.h"

class APlayerCharacter;
class UCrosshairWidget;
class UProgressBar;

UCLASS()
class STALKERMP_API UPlayerCharacterUI : public UHideableWidget
{
	GENERATED_BODY()

private:
	UPROPERTY()
	TObjectPtr<APlayerCharacter> PlayerCharacter;

protected:
	UPROPERTY(BlueprintReadOnly, Category = "Status", meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> ProgressBar_LongAction;

	UFUNCTION(BlueprintPure, Category = "Status")
	float GetHealthPercent();

	UFUNCTION(BlueprintPure, Category = "Status")
	float GetHealth();

	UFUNCTION(BlueprintPure, Category = "Status")
	float GetRadiation();

	UFUNCTION(BlueprintPure, Category = "Status")
	float GetRadiationPercent();

	UFUNCTION(BlueprintPure, Category = "Status")
	float GetPainStrength();

	UFUNCTION(BlueprintPure, Category = "Status")
	int GetCurrentFireMode();

	UFUNCTION(BlueprintPure, Category = "Status")
	int GetCurrentAmmo();

	UFUNCTION(BlueprintPure, Category = "Status")
	int GetAmmoInInventory();

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
	UCrosshairWidget* GetCrosshairWidget();

public:
	void ShowItemUse(float Duration, float Elapsed);

	UFUNCTION()
	void SetPlayerCharacter(APlayerCharacter* ThePlayerCharacter);

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
	void SetIsDoingLongAction(float LongActionTime, bool TheIsDoingLongAction);
};
