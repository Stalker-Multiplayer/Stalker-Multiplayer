// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BaseMenuUI.generated.h"

class ABasePlayerController;
class UHorizontalBox;
class UPanelWidget;
enum class ESettingsType : uint8;

/**
 * 
 */
UCLASS()
class STALKERMP_API UBaseMenuUI : public UUserWidget
{
	GENERATED_BODY()




// ------------------------------------------------------------------------- Properties --------------------------------------------------------------------------

protected:

	UPROPERTY()
		class ABasePlayerController* PlayerController;

	bool bIsInitializing = false;




// ------------------------------------------------------------------------- Functions --------------------------------------------------------------------------

protected:

	void ApplyIntSetting(ESettingsType Type, const FString& Key, int Value);
	void ApplyFloatSetting(ESettingsType Type, const FString& Key, float Value);

	UHorizontalBox* AddSettingsRow(UPanelWidget* List, const FText& Caption, float LabelWidth);
	static void AddSettingsColumn(UHorizontalBox* Row, UWidget* Widget, float Width, FMargin Padding);


public:

	UFUNCTION()
		virtual void SetPlayerController(ABasePlayerController* ThePlayerController) { PlayerController = ThePlayerController; }

};
