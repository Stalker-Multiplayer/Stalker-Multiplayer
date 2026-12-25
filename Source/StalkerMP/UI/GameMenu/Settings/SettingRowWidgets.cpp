#include "SettingRowWidgets.h"

#include "SettingItems.h"

#include "AnalogSlider.h"
#include "CommonRotator.h"
#include "CommonTextBlock.h"
#include "Components/EditableTextBox.h"
#include "Components/InputKeySelector.h"
#include "Templates/UnrealTemplate.h"

// ------------------------------------------------------------------------- UStalkerSettingsButton --------------------------------------------------------------------------

void UStalkerSettingsButton::NativePreConstruct()
{
	Super::NativePreConstruct();
	if (Text_ButtonLabel && !DefaultLabel.IsEmpty())
	{
		Text_ButtonLabel->SetText(DefaultLabel);
	}
}

void UStalkerSettingsButton::NativeOnCurrentTextStyleChanged()
{
	Super::NativeOnCurrentTextStyleChanged();
	if (Text_ButtonLabel)
	{
		Text_ButtonLabel->SetStyle(GetCurrentTextStyleClass());
	}
}

void UStalkerSettingsButton::SetButtonText(const FText& InText)
{
	DefaultLabel = InText;
	if (Text_ButtonLabel)
	{
		Text_ButtonLabel->SetText(InText);
	}
}

// ------------------------------------------------------------------------- USettingRowWidgetBase --------------------------------------------------------------------------

void USettingRowWidgetBase::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	if (BoundItem && ValueChangedHandle.IsValid())
	{
		BoundItem->OnValueChanged.Remove(ValueChangedHandle);
		ValueChangedHandle.Reset();
	}

	BoundItem = Cast<USettingItemBase>(ListItemObject);
	if (BoundItem)
	{
		ValueChangedHandle = BoundItem->OnValueChanged.AddWeakLambda(this, [this]()
		{
			TGuardValue<bool> RefreshGuard(bIsRefreshing, true);
			RefreshFromItem();
		});
	}

	TGuardValue<bool> RefreshGuard(bIsRefreshing, true);
	RefreshFromItem();
}

void USettingRowWidgetBase::NativeOnEntryReleased()
{
	if (BoundItem && ValueChangedHandle.IsValid())
	{
		BoundItem->OnValueChanged.Remove(ValueChangedHandle);
		ValueChangedHandle.Reset();
	}
	BoundItem = nullptr;
	IUserObjectListEntry::NativeOnEntryReleased();
}

void USettingRowWidgetBase::RefreshFromItem()
{
	if (!BoundItem)
	{
		return;
	}

	if (Text_Label)
	{
		Text_Label->SetText(BoundItem->DisplayName);
	}
	SetIsEnabled(BoundItem->IsSettingEnabled());
	SetToolTipText(BoundItem->Description);
}

// ------------------------------------------------------------------------- USettingRowDiscreteWidget --------------------------------------------------------------------------

void USettingRowDiscreteWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (Rotator_Value)
	{
		Rotator_Value->OnRotatedEvent.AddUObject(this, &USettingRowDiscreteWidget::HandleRotatorChanged);
	}
	if (Button_Prev)
	{
		Button_Prev->OnClicked().AddUObject(this, &USettingRowDiscreteWidget::HandlePrevClicked);
	}
	if (Button_Next)
	{
		Button_Next->OnClicked().AddUObject(this, &USettingRowDiscreteWidget::HandleNextClicked);
	}
}

void USettingRowDiscreteWidget::RefreshFromItem()
{
	Super::RefreshFromItem();

	USettingItemDiscrete* Item = Cast<USettingItemDiscrete>(BoundItem);
	if (!Item || !Rotator_Value)
	{
		return;
	}

	TArray<FText> Options;
	Item->GetOptions(Options);
	Rotator_Value->PopulateTextLabels(Options);

	if (Options.Num() > 0)
	{
		const int32 Index = FMath::Clamp(Item->GetSelectedIndex(), 0, Options.Num() - 1);
		Rotator_Value->SetSelectedItem(Index);
	}
}

void USettingRowDiscreteWidget::HandleRotatorChanged(int32 Value, bool bUserInitiated)
{
	if (bIsRefreshing || !bUserInitiated)
	{
		return;
	}
	if (USettingItemDiscrete* Item = Cast<USettingItemDiscrete>(BoundItem))
	{
		Item->SetSelectedIndex(Value);
	}
}

void USettingRowDiscreteWidget::HandlePrevClicked()
{
	if (bIsRefreshing || !Rotator_Value)
	{
		return;
	}
	Rotator_Value->ShiftTextLeft();
	if (USettingItemDiscrete* Item = Cast<USettingItemDiscrete>(BoundItem))
	{
		Item->SetSelectedIndex(Rotator_Value->GetSelectedIndex());
	}
}

void USettingRowDiscreteWidget::HandleNextClicked()
{
	if (bIsRefreshing || !Rotator_Value)
	{
		return;
	}
	Rotator_Value->ShiftTextRight();
	if (USettingItemDiscrete* Item = Cast<USettingItemDiscrete>(BoundItem))
	{
		Item->SetSelectedIndex(Rotator_Value->GetSelectedIndex());
	}
}

// ------------------------------------------------------------------------- USettingRowScalarWidget --------------------------------------------------------------------------

void USettingRowScalarWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (Slider_Value)
	{
		Slider_Value->OnValueChanged.AddDynamic(this, &USettingRowScalarWidget::HandleSliderValueChanged);
	}
	if (Input_Value)
	{
		Input_Value->OnTextCommitted.AddDynamic(this, &USettingRowScalarWidget::HandleTextCommitted);
	}
}

void USettingRowScalarWidget::RefreshFromItem()
{
	Super::RefreshFromItem();

	USettingItemScalar* Item = Cast<USettingItemScalar>(BoundItem);
	if (!Item)
	{
		return;
	}

	const float Value = Item->GetValue();
	if (Slider_Value)
	{
		const float Range = Item->MaxValue - Item->MinValue;
		Slider_Value->SetStepSize(Range > KINDA_SMALL_NUMBER && Item->StepSize > KINDA_SMALL_NUMBER
			? Item->StepSize / Range
			: 0.01f);
		Slider_Value->SetValue(Item->GetNormalizedValue());
	}
	if (Input_Value)
	{
		Input_Value->SetText(Item->FormatValue(Value));
	}
}

void USettingRowScalarWidget::HandleSliderValueChanged(float NormalizedValue)
{
	if (bIsRefreshing)
	{
		return;
	}
	if (USettingItemScalar* Item = Cast<USettingItemScalar>(BoundItem))
	{
		const float NewValue = Item->DenormalizeValue(NormalizedValue);
		Item->SetValue(NewValue);
		if (Input_Value)
		{
			TGuardValue<bool> RefreshGuard(bIsRefreshing, true);
			Input_Value->SetText(Item->FormatValue(Item->GetValue()));
		}
	}
}

void USettingRowScalarWidget::HandleTextCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (bIsRefreshing)
	{
		return;
	}
	USettingItemScalar* Item = Cast<USettingItemScalar>(BoundItem);
	if (!Item)
	{
		return;
	}

	FString Cleaned = Text.ToString().TrimStartAndEnd();
	Cleaned.ReplaceInline(TEXT(","), TEXT("."));
	if (!Item->UnitSuffix.IsEmpty())
	{
		Cleaned.ReplaceInline(*Item->UnitSuffix.ToString(), TEXT(""));
		Cleaned.TrimStartAndEndInline();
	}

	if (Cleaned.IsNumeric())
	{
		Item->SetValue(FCString::Atof(*Cleaned));
	}

	TGuardValue<bool> RefreshGuard(bIsRefreshing, true);
	RefreshFromItem();
}

// ------------------------------------------------------------------------- USettingRowToggleWidget --------------------------------------------------------------------------

void USettingRowToggleWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (Button_Toggle)
	{
		Button_Toggle->OnClicked().AddUObject(this, &USettingRowToggleWidget::HandleToggleClicked);
	}
}

void USettingRowToggleWidget::RefreshFromItem()
{
	Super::RefreshFromItem();

	USettingItemToggle* Item = Cast<USettingItemToggle>(BoundItem);
	if (!Item || !Button_Toggle)
	{
		return;
	}

	Button_Toggle->SetButtonText(Item->GetValue() ? Item->OnText : Item->OffText);
}

void USettingRowToggleWidget::HandleToggleClicked()
{
	if (bIsRefreshing)
	{
		return;
	}
	if (USettingItemToggle* Item = Cast<USettingItemToggle>(BoundItem))
	{
		Item->SetValue(!Item->GetValue());
		TGuardValue<bool> RefreshGuard(bIsRefreshing, true);
		RefreshFromItem();
	}
}

// ------------------------------------------------------------------------- USettingRowKeybindWidget --------------------------------------------------------------------------

void USettingRowKeybindWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (KeySelector_Primary)
	{
		KeySelector_Primary->SetAllowModifierKeys(false);
		KeySelector_Primary->SetNoKeySpecifiedText(FText::GetEmpty());
		KeySelector_Primary->OnKeySelected.AddDynamic(this, &USettingRowKeybindWidget::HandlePrimaryKeySelected);
	}
	if (KeySelector_Secondary)
	{
		KeySelector_Secondary->SetAllowModifierKeys(false);
		KeySelector_Secondary->SetNoKeySpecifiedText(FText::GetEmpty());
		KeySelector_Secondary->OnKeySelected.AddDynamic(this, &USettingRowKeybindWidget::HandleSecondaryKeySelected);
	}
}

void USettingRowKeybindWidget::RefreshFromItem()
{
	Super::RefreshFromItem();

	USettingItemKeybind* Item = Cast<USettingItemKeybind>(BoundItem);
	if (!Item)
	{
		return;
	}

	CachedPrimary = Item->GetKey(false);
	CachedSecondary = Item->GetKey(true);
	if (KeySelector_Primary)
	{
		KeySelector_Primary->SetSelectedKey(CachedPrimary);
	}
	if (KeySelector_Secondary)
	{
		KeySelector_Secondary->SetSelectedKey(CachedSecondary);
	}
}

void USettingRowKeybindWidget::HandlePrimaryKeySelected(FInputChord SelectedKey)
{
	if (bIsRefreshing)
	{
		return;
	}
	if (USettingItemKeybind* Item = Cast<USettingItemKeybind>(BoundItem))
	{
		// Selecting the already-bound chord clears it.
		const FInputChord NewPrimary = (SelectedKey == CachedPrimary) ? FInputChord() : SelectedKey;
		Item->SetKeys(NewPrimary, CachedSecondary);
		TGuardValue<bool> RefreshGuard(bIsRefreshing, true);
		RefreshFromItem();
	}
}

void USettingRowKeybindWidget::HandleSecondaryKeySelected(FInputChord SelectedKey)
{
	if (bIsRefreshing)
	{
		return;
	}
	if (USettingItemKeybind* Item = Cast<USettingItemKeybind>(BoundItem))
	{
		const FInputChord NewSecondary = (SelectedKey == CachedSecondary) ? FInputChord() : SelectedKey;
		Item->SetKeys(CachedPrimary, NewSecondary);
		TGuardValue<bool> RefreshGuard(bIsRefreshing, true);
		RefreshFromItem();
	}
}

// ------------------------------------------------------------------------- USettingRowActionWidget --------------------------------------------------------------------------

void USettingRowActionWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (Button_Action)
	{
		Button_Action->OnClicked().AddUObject(this, &USettingRowActionWidget::HandleActionClicked);
	}
}

void USettingRowActionWidget::RefreshFromItem()
{
	Super::RefreshFromItem();

	USettingItemAction* Item = Cast<USettingItemAction>(BoundItem);
	if (!Item || !Button_Action)
	{
		return;
	}

	Button_Action->SetButtonText(Item->GetActionLabel());
}

void USettingRowActionWidget::HandleActionClicked()
{
	if (bIsRefreshing)
	{
		return;
	}
	if (USettingItemAction* Item = Cast<USettingItemAction>(BoundItem))
	{
		Item->Execute();
	}
}
