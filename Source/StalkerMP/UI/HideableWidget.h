// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HideableWidget.generated.h"

class UStalkerGameUserSettings;

/**
 * 
 */
UCLASS()
class STALKERMP_API UHideableWidget : public UUserWidget
{
	GENERATED_BODY()


// ------------------------------------------------------------------------- Function Overrides --------------------------------------------------------------------------

public:

	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void SetVisibility(ESlateVisibility InVisibility) override;


// ------------------------------------------------------------------------- Properties --------------------------------------------------------------------------

private:


	UPROPERTY()
		bool IsHidden = false;

	UPROPERTY()
		ESlateVisibility ActualVisibility = ESlateVisibility::Visible;


// ------------------------------------------------------------------------- Functions --------------------------------------------------------------------------

private:

	UFUNCTION()
		void Hide();

	UFUNCTION()
		void Show();


protected:

	virtual void OnPlayerSettingsChanged(const UStalkerGameUserSettings& Settings);


};
