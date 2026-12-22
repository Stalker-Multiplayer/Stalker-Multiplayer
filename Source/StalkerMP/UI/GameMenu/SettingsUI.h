#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "SettingsUI.generated.h"

class ABasePlayerController;
class UCommonActivatableWidgetSwitcher;
class UControlsSettingsUI;
class UGeneralSettingsUI;
class USoundSettingsUI;
class UStalkerSettingsButton;
class UVideoSettingsUI;

UCLASS()
class STALKERMP_API USettingsUI : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;
	virtual bool NativeOnHandleBackAction() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	UFUNCTION(BlueprintCallable, Category = "Settings")
	void SetPlayerController(ABasePlayerController* ThePlayerController);

	UFUNCTION(BlueprintCallable, Category = "Settings")
	void ShowGeneralSettingsUI();

	UFUNCTION(BlueprintCallable, Category = "Settings")
	void ShowVideoSettingsUI();

	UFUNCTION(BlueprintCallable, Category = "Settings")
	void ShowSoundSettingsUI();

	UFUNCTION(BlueprintCallable, Category = "Settings")
	void ShowControlsSettingsUI();

	UFUNCTION(BlueprintCallable, Category = "Settings")
	void CloseSettings();

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UCommonActivatableWidgetSwitcher> Switcher_Tabs;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UStalkerSettingsButton> Button_General;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UStalkerSettingsButton> Button_Video;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UStalkerSettingsButton> Button_Sound;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UStalkerSettingsButton> Button_Controls;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UStalkerSettingsButton> Button_Close;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UGeneralSettingsUI> Panel_General;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UVideoSettingsUI> Panel_Video;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<USoundSettingsUI> Panel_Sound;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UControlsSettingsUI> Panel_Controls;

	UPROPERTY()
	TObjectPtr<ABasePlayerController> PlayerController;

private:
	void SelectTab(UCommonActivatableWidget* Panel, UStalkerSettingsButton* ActiveButton);
};
