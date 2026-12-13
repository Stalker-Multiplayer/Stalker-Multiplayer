// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

#include "Framework/Commands/InputChord.h"
#include "StalkerMP/DataClasses/GlobalEnums.h"
#include "StalkerMP/UI/GameMenu/BaseMenuUI.h"

#include "ControlsSettingsUI.generated.h"

class UInputKeySelector;
class UScrollBox;
class UStalkerMPGameInstance;
struct FControlBinding;

UCLASS()
class STALKERMP_API UControlsSettingsUI : public UBaseMenuUI
{
	GENERATED_BODY()

public:
	void NativeConstruct() override;

private:
	UPROPERTY(meta = (BindWidget))
	UScrollBox* ScrollBox_0;

	UPROPERTY(Transient)
	UInputKeySelector* FlashlightPrimary;

	UPROPERTY(Transient)
	UInputKeySelector* FlashlightSecondary;

	FInputChord FlashlightPrimaryKey;
	FInputChord FlashlightSecondaryKey;
	bool IsBusySettingKeys = false;

	void AddFlashlightRow();
	void SetKeyBinding(UStalkerMPGameInstance& Settings, const FControlBinding& Binding,
		FInputChord Primary, FInputChord Secondary);

	UFUNCTION()
	void OnFlashlightPrimarySelected(FInputChord SelectedKey);

	UFUNCTION()
	void OnFlashlightSecondarySelected(FInputChord SelectedKey);

protected:

	// Sensitivity

	UFUNCTION(BlueprintCallable)
		void SetHorizontalSensitivity(float Sensitivity);

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
		void OnHorizontalSensitivityUpdated(float NewSensitivity);

	UFUNCTION(BlueprintCallable)
		void SetVerticalSensitivity(float Sensitivity);

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
		void OnVerticalSensitivityUpdated(float NewSensitivity);


	// Key bindings

	UFUNCTION(BlueprintCallable)
		void UpdateKeyBinding(EPlayerAction PlayerAction, FInputChord InputChord_primary, FInputChord InputChord_secondary);

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
		void OnKeySet(EPlayerAction PlayerAction, FInputChord InputChord_primary, FInputChord InputChord_secondary);
};
