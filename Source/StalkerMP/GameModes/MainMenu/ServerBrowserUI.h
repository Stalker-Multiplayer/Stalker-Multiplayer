// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "ServerBrowserUI.generated.h"

class AMainMenuPlayerController;
class UServerData;

/**
 * 
 */
UCLASS()
class STALKERMP_API UServerBrowserUI : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void OnServersFound(const TArray<UServerData*>& Servers);
	void OnFindServersCanceled(bool Successful);
	void OnJoinSessionComplete(const FString& TravelURL, EOnJoinSessionCompleteResult::Type ResultType);

protected:

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
		void SetServersList(const TArray<UServerData*> &ServerArray);

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
		void ShowProgressMessage(bool Show, const FText &Message);

	UFUNCTION(BlueprintCallable)
		void CancelCurrentProgress();

	UFUNCTION(BlueprintCallable)
		void CloseServerBrowser();

	UFUNCTION(BlueprintCallable)
		void CloseErrorMessage();



public:

	UFUNCTION(BlueprintCallable)
		void RefreshList();

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
		void ShowErrorMessage(bool Show, const FText &Message);

	UFUNCTION(BlueprintCallable)
		void ConnectToServer(FName ServerAddress);

};
