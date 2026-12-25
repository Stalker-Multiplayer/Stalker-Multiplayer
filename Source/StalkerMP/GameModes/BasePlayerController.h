// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

#include "StalkerMP/DataClasses/GlobalEnums.h"

#include "GameFramework/PlayerController.h"
#include "BasePlayerController.generated.h"

class ABaseGameState;
class AGameStateBase;
class APlayerCharacter;
class UUserWidget;
class UGameMenuUI;
class USettingsUI;
class UGameUI;
class UMinimapWidget;
class UMapWidget;
class USoundClass;
class USoundMix;
class UMaterialParameterCollection;
class UStalkerGameUserSettings;
class UStalkerInputConfig;
class UEnhancedInputUserSettings;

/**
 * 
 */
UCLASS()
class STALKERMP_API ABasePlayerController : public APlayerController
{
	GENERATED_BODY()
	
	


// ------------------------------------------------------------------------- Constants --------------------------------------------------------------------------

private:

	static const int GAME_MENU_ZORDER = 51;
	static const int SETTINGS_ZORDER = 52;

	static const int BASE_GAME_UI_ZORDER = 3;


public:

	static const int PLAYER_CHARACTER_UI_ZORDER = 0;
	static const int PLAYER_CHARACTER_INVENTORY_ZORDER = 4;


// ------------------------------------------------------------------------- Function Overrides --------------------------------------------------------------------------

public:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void ReceivedPlayer() override;
	virtual void InitInputSystem() override;
	virtual void SetupInputComponent() override;
	virtual void AcknowledgePossession(APawn* P) override;
	virtual void OnRep_Pawn() override;

	const UStalkerInputConfig* GetInputConfig() const;
	UEnhancedInputUserSettings* GetEnhancedInputUserSettings() const;
	void RefreshInputMappingContexts();

	// Either side of the replicated PC/Pawn link can become ready first.
	void RefreshPawnPresentation();
	void NotifyPlayerDeath(APlayerCharacter& Victim, AController* InstigatedBy);


// ------------------------------------------------------------------------- Properties --------------------------------------------------------------------------

private:

	UFUNCTION()
	void HandlePossessedPawnChanged(APawn* PreviousPawn, APawn* NewPawn);

	void InitializeEnhancedInput();
	void RemoveAllInputMappingContexts();

	TWeakObjectPtr<APlayerCharacter> PresentedCharacter;
	bool bPresentationEnabled = false;

	TWeakObjectPtr<ABaseGameState> ObservedGameState;


	UPROPERTY()
		float HorizontalSensitivity = 1.0;

	UPROPERTY()
		float VerticalSensitivity = 1.0;


protected:

	// HUD

	UPROPERTY()
		TObjectPtr<UGameMenuUI> GameMenuUI;

	UPROPERTY()
		TObjectPtr<USettingsUI> SettingsUI;

	UPROPERTY()
		TObjectPtr<UGameUI> BaseGameUI;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HUD")
		TSubclassOf<UGameMenuUI> GameMenuUIClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HUD")
		TSubclassOf<USettingsUI> SettingsUIClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HUD")
		TSubclassOf<UGameUI> BaseGameUIClass;

	bool bSoundMixActive = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TObjectPtr<USoundMix> MasterSoundMix;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TObjectPtr<USoundClass> MasterSoundClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TObjectPtr<USoundClass> GameSoundClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TObjectPtr<USoundClass> MusicSoundClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TObjectPtr<UMaterialParameterCollection> MaterialParameterCollection;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FName UseParallaxParameterName = FName(TEXT("UseParallax"));


public:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HUD")
		TSubclassOf<UMinimapWidget> MinimapWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HUD")
		TSubclassOf<UMapWidget> MapWidgetClass;


// ------------------------------------------------------------------------- Functions --------------------------------------------------------------------------

protected:

	// Game

	void BindGameState(AGameStateBase* State);
	void RefreshGameUI();

	UFUNCTION()
		virtual void OnNetworkFailure(ENetworkFailure::Type FailureType, FString ErrorString);

	UFUNCTION(Client, Reliable)
		void Client_OnPlayerDied(const FString &PlayerName, const FString &KillerName, bool KilledByMe, bool MeDied);


	// Settings

	virtual bool IsMenuOrLobby() const { return false; }

	void OnPlayerSettingsChanged(const UStalkerGameUserSettings& PlayerSettings);

	void OnVideoSettingsApplied(const UStalkerGameUserSettings& VideoSettings);


	// General

	void ApplyInputConfig(bool bUIActive);

	UFUNCTION()
		virtual void OnMenuButtonPressed();

	UFUNCTION()
		virtual void OnMouseWheelUp();

	UFUNCTION()
		virtual void OnMouseWheelDown();


public:

	// Settings

	UFUNCTION()
		void SetHorizontalSensitivity(float Sensitivity) { HorizontalSensitivity = Sensitivity; }

	UFUNCTION()
		float GetHorizontalSensitivity() { return HorizontalSensitivity; }

	UFUNCTION()
		void SetVerticalSensitivity(float Sensitivity) { VerticalSensitivity = Sensitivity; }

	UFUNCTION()
		float GetVerticalSensitivity() { return VerticalSensitivity; }


	// General

	UFUNCTION()
		virtual void UpdateMouseControl();

	UFUNCTION()
		void SetMouseVisible(bool Visible);

	UFUNCTION()
		virtual bool IsAnyMenuVisible();

	UFUNCTION()
		bool IsGameMenuVisible();

	UFUNCTION()
		virtual void HideAllUI(bool HideCustom);

	UFUNCTION()
		void ShowGameMenuUI(bool Show);

	UFUNCTION()
		void ShowSettingsUI(bool Show);

	UFUNCTION()
		void ToggleMapUI();

	UFUNCTION()
		void ShowGameUI(bool Show);

	UFUNCTION()
		void ExitToMainMenu();

	UFUNCTION()
		void QuitToDesktop();

	
};
