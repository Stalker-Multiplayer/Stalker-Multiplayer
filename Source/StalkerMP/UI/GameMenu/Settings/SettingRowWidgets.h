#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "CommonButtonBase.h"
#include "CommonUserWidget.h"
#include "Framework/Commands/InputChord.h"
#include "SettingRowWidgets.generated.h"

class UAnalogSlider;
class UCommonRotator;
class UCommonTextBlock;
class UEditableTextBox;
class UInputKeySelector;
class USettingItemAction;
class USettingItemBase;
class USettingItemDiscrete;
class USettingItemHeader;
class USettingItemKeybind;
class USettingItemScalar;
class USettingItemToggle;

/**
 * Reusable CommonUI button with a styled CommonTextBlock label.
 * Easily styled globally via CommonButtonStyle / CommonTextStyle data assets.
 */
UCLASS(Abstract, Blueprintable)
class STALKERMP_API UStalkerSettingsButton : public UCommonButtonBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Settings")
	void SetButtonText(const FText& InText);

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeOnCurrentTextStyleChanged() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings")
	FText DefaultLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> Text_ButtonLabel;
};

/**
 * Base class for all data-driven rows in UStalkerSettingsListView.
 * Guarantees that populating or recycling a row never writes back to player settings.
 */
UCLASS(Abstract, Blueprintable)
class STALKERMP_API USettingRowWidgetBase : public UCommonUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()

protected:
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	virtual void NativeOnEntryReleased() override;
	virtual void RefreshFromItem();

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> Text_Label;

	UPROPERTY(Transient)
	TObjectPtr<USettingItemBase> BoundItem;

	bool bIsRefreshing = false;

private:
	FDelegateHandle ValueChangedHandle;
};

UCLASS(Abstract, Blueprintable)
class STALKERMP_API USettingRowHeaderWidget : public USettingRowWidgetBase
{
	GENERATED_BODY()
};

UCLASS(Abstract, Blueprintable)
class STALKERMP_API USettingRowDiscreteWidget : public USettingRowWidgetBase
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void RefreshFromItem() override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UCommonRotator> Rotator_Value;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UCommonButtonBase> Button_Prev;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UCommonButtonBase> Button_Next;

private:
	void HandleRotatorChanged(int32 Value, bool bUserInitiated);
	void HandlePrevClicked();
	void HandleNextClicked();
};

UCLASS(Abstract, Blueprintable)
class STALKERMP_API USettingRowScalarWidget : public USettingRowWidgetBase
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void RefreshFromItem() override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UAnalogSlider> Slider_Value;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UEditableTextBox> Input_Value;

private:
	UFUNCTION()
	void HandleSliderValueChanged(float NormalizedValue);

	UFUNCTION()
	void HandleTextCommitted(const FText& Text, ETextCommit::Type CommitMethod);
};

UCLASS(Abstract, Blueprintable)
class STALKERMP_API USettingRowToggleWidget : public USettingRowWidgetBase
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void RefreshFromItem() override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UStalkerSettingsButton> Button_Toggle;

private:
	void HandleToggleClicked();
};

UCLASS(Abstract, Blueprintable)
class STALKERMP_API USettingRowKeybindWidget : public USettingRowWidgetBase
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void RefreshFromItem() override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UInputKeySelector> KeySelector_Primary;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UInputKeySelector> KeySelector_Secondary;

private:
	FInputChord CachedPrimary;
	FInputChord CachedSecondary;

	UFUNCTION()
	void HandlePrimaryKeySelected(FInputChord SelectedKey);

	UFUNCTION()
	void HandleSecondaryKeySelected(FInputChord SelectedKey);
};

UCLASS(Abstract, Blueprintable)
class STALKERMP_API USettingRowActionWidget : public USettingRowWidgetBase
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void RefreshFromItem() override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UStalkerSettingsButton> Button_Action;

private:
	void HandleActionClicked();
};
