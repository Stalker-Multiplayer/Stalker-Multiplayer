#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "GameMenuUI.generated.h"

class ABasePlayerController;
class UCommonTextBlock;
class UStalkerSettingsButton;

UCLASS()
class STALKERMP_API UGameMenuUI : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;
	virtual bool NativeOnHandleBackAction() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	UFUNCTION(BlueprintCallable, Category = "GameMenu")
	void SetPlayerController(ABasePlayerController* ThePlayerController) { PlayerController = ThePlayerController; }

protected:
	UFUNCTION(BlueprintPure, Category = "GameMenu")
	FString GetGameVersion();

	UFUNCTION(BlueprintCallable, Category = "GameMenu")
	void Resume();

	UFUNCTION(BlueprintCallable, Category = "GameMenu")
	void OpenSettings();

	UFUNCTION(BlueprintCallable, Category = "GameMenu")
	void ExitToMainMenu();

	UFUNCTION(BlueprintCallable, Category = "GameMenu")
	void QuitToDesktop();

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UStalkerSettingsButton> Button_Resume;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UStalkerSettingsButton> Button_Settings;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UStalkerSettingsButton> Button_ExitToMainMenu;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UStalkerSettingsButton> Button_QuitToDesktop;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> Text_GameVersion;

	UPROPERTY()
	TObjectPtr<ABasePlayerController> PlayerController;
};
