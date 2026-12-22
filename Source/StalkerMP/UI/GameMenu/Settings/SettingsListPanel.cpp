#include "SettingsListPanel.h"

#include "CommonTextBlock.h"
#include "StalkerMP/StalkerMPGameInstance.h"

// ------------------------------------------------------------------------- UStalkerSettingsListView --------------------------------------------------------------------------

UUserWidget& UStalkerSettingsListView::OnGenerateEntryWidgetInternal(UObject* Item, TSubclassOf<UUserWidget> DesiredEntryClass,
	const TSharedRef<STableViewBase>& OwnerTable)
{
	if (Item)
	{
		if (const TSubclassOf<UUserWidget>* MappedClass = EntryWidgetClassMap.Find(Item->GetClass()))
		{
			if (*MappedClass)
			{
				return GenerateTypedEntry<UUserWidget>(*MappedClass, OwnerTable);
			}
		}
	}
	return Super::OnGenerateEntryWidgetInternal(Item, DesiredEntryClass, OwnerTable);
}

// ------------------------------------------------------------------------- USettingsListPanel --------------------------------------------------------------------------

void USettingsListPanel::NativeConstruct()
{
	Super::NativeConstruct();

	if (!bItemsBuilt)
	{
		bItemsBuilt = true;
		SettingItems.Reset();
		BuildSettingItems();

		if (ListView_Settings)
		{
			ListView_Settings->OnItemIsHoveredChanged().AddUObject(this, &USettingsListPanel::HandleItemHovered);
			ListView_Settings->OnItemSelectionChanged().AddUObject(this, &USettingsListPanel::HandleItemSelectionChanged);

			TArray<UObject*> ListObjects;
			ListObjects.Reserve(SettingItems.Num());
			for (USettingItemBase* Item : SettingItems)
			{
				ListObjects.Add(Item);
			}
			ListView_Settings->SetListItems(ListObjects);
		}
	}

	SyncFromSettings();
}

void USettingsListPanel::NativeOnActivated()
{
	Super::NativeOnActivated();
	SyncFromSettings();
}

void USettingsListPanel::SyncFromSettings()
{
	RefreshAllItems();
}

void USettingsListPanel::RefreshAllItems()
{
	for (USettingItemBase* Item : SettingItems)
	{
		if (Item)
		{
			Item->NotifyValueChanged();
		}
	}
}

USettingItemHeader* USettingsListPanel::AddHeader(const FText& Title)
{
	USettingItemHeader* Item = NewObject<USettingItemHeader>(this);
	Item->DisplayName = Title;
	SettingItems.Add(Item);
	return Item;
}

USettingItemDiscrete* USettingsListPanel::AddDiscrete(const FText& Name, const FText& Description, TArray<FText> Options,
	TFunction<int32()> Getter, TFunction<void(int32)> Setter, TFunction<bool()> IsEnabledGetter)
{
	USettingItemDiscrete* Item = NewObject<USettingItemDiscrete>(this);
	Item->DisplayName = Name;
	Item->Description = Description;
	Item->StaticOptions = MoveTemp(Options);
	Item->Getter = MoveTemp(Getter);
	Item->Setter = MoveTemp(Setter);
	Item->IsEnabledGetter = MoveTemp(IsEnabledGetter);
	SettingItems.Add(Item);
	return Item;
}

USettingItemScalar* USettingsListPanel::AddScalar(const FText& Name, const FText& Description, float MinValue, float MaxValue,
	float StepSize, bool bIsInteger, const FText& UnitSuffix, TFunction<float()> Getter, TFunction<void(float)> Setter,
	TFunction<bool()> IsEnabledGetter)
{
	USettingItemScalar* Item = NewObject<USettingItemScalar>(this);
	Item->DisplayName = Name;
	Item->Description = Description;
	Item->MinValue = MinValue;
	Item->MaxValue = MaxValue;
	Item->StepSize = StepSize;
	Item->bIsInteger = bIsInteger;
	Item->UnitSuffix = UnitSuffix;
	Item->Getter = MoveTemp(Getter);
	Item->Setter = MoveTemp(Setter);
	Item->IsEnabledGetter = MoveTemp(IsEnabledGetter);
	SettingItems.Add(Item);
	return Item;
}

USettingItemToggle* USettingsListPanel::AddToggle(const FText& Name, const FText& Description,
	TFunction<bool()> Getter, TFunction<void(bool)> Setter, TFunction<bool()> IsEnabledGetter)
{
	USettingItemToggle* Item = NewObject<USettingItemToggle>(this);
	Item->DisplayName = Name;
	Item->Description = Description;
	Item->Getter = MoveTemp(Getter);
	Item->Setter = MoveTemp(Setter);
	Item->IsEnabledGetter = MoveTemp(IsEnabledGetter);
	SettingItems.Add(Item);
	return Item;
}

USettingItemKeybind* USettingsListPanel::AddKeybind(const FText& Name, const FText& Description, EPlayerAction Action,
	TFunction<FInputChord(bool)> Getter, TFunction<void(const FInputChord&, const FInputChord&)> Setter)
{
	USettingItemKeybind* Item = NewObject<USettingItemKeybind>(this);
	Item->DisplayName = Name;
	Item->Description = Description;
	Item->Action = Action;
	Item->Getter = MoveTemp(Getter);
	Item->Setter = MoveTemp(Setter);
	SettingItems.Add(Item);
	return Item;
}

USettingItemAction* USettingsListPanel::AddAction(const FText& Name, const FText& Description, const FText& ActionLabel,
	TFunction<void()> OnExecute, TFunction<bool()> IsEnabledGetter)
{
	USettingItemAction* Item = NewObject<USettingItemAction>(this);
	Item->DisplayName = Name;
	Item->Description = Description;
	Item->ActionLabel = ActionLabel;
	Item->OnExecute = MoveTemp(OnExecute);
	Item->IsEnabledGetter = MoveTemp(IsEnabledGetter);
	SettingItems.Add(Item);
	return Item;
}

void USettingsListPanel::ApplyIntSetting(ESettingsType Type, const FString& Key, int32 Value)
{
	if (UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>())
	{
		Settings->PutIntSettingValue(Type, Key, Value);
		Settings->SaveSettings(Type);
	}
}

void USettingsListPanel::ApplyFloatSetting(ESettingsType Type, const FString& Key, float Value)
{
	if (UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>())
	{
		Settings->PutFloatSettingValue(Type, Key, Value);
		Settings->SaveSettings(Type);
	}
}

void USettingsListPanel::HandleItemHovered(UObject* Item, bool bIsHovered)
{
	if (bIsHovered)
	{
		UpdateDescriptionPanel(Cast<USettingItemBase>(Item));
	}
}

void USettingsListPanel::HandleItemSelectionChanged(UObject* Item)
{
	UpdateDescriptionPanel(Cast<USettingItemBase>(Item));
}

void USettingsListPanel::UpdateDescriptionPanel(const USettingItemBase* Item)
{
	if (!Item || Item->IsA<USettingItemHeader>())
	{
		return;
	}
	if (Text_DescriptionTitle)
	{
		Text_DescriptionTitle->SetText(Item->DisplayName);
	}
	if (Text_DescriptionBody)
	{
		Text_DescriptionBody->SetText(Item->Description);
	}
}
