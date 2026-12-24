// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

#include "StalkerMP/UI/HideableWidget.h"

#include "GameUI.generated.h"

class ABasePlayerController;
class UCanvasPanel;
class UMinimapWidget;
class UMapWidget;

/**
 * 
 */
UCLASS()
class STALKERMP_API UGameUI : public UHideableWidget
{
	GENERATED_BODY()



// ------------------------------------------------------------------------- Properties --------------------------------------------------------------------------

private:

	UPROPERTY()
		FTimerHandle KilledPlayerVisibleTimerHandler;

	UPROPERTY()
		TObjectPtr<UMinimapWidget> MinimapWidget;

	UPROPERTY()
		TObjectPtr<UMapWidget> MapWidget;

	UPROPERTY(Transient)
		TObjectPtr<UCanvasPanel> CachedRootCanvas;


protected:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		int KilledPlayerVisibilityTime = 5;



// ------------------------------------------------------------------------- Functions --------------------------------------------------------------------------

protected:

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
		UCanvasPanel* GetRootCanvas();

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
		void OnPlayerDiedBP(const FString &PlayerName, const FString &KillerName, bool KilledByMe, bool MeDied);

	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
		void HideDiedPlayer();


public:

	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UFUNCTION(BlueprintCallable)
		void SetPlayerController(ABasePlayerController* ThePlayerController);

	UFUNCTION()
		void MapZoomIn();

	UFUNCTION()
		void MapZoomOut();

	UFUNCTION()
		bool IsMapVisible();

	UFUNCTION()
		void ShowMap();

	UFUNCTION()
		void HideMap();

	UFUNCTION()
		void OnPlayerDied(FString PlayerName, FString KilledName, bool KilledByMe, bool MeDied);


};
