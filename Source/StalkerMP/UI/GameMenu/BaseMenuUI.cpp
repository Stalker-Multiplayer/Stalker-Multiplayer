// Fill out your copyright notice in the Description page of Project Settings.

#include "BaseMenuUI.h"

#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "StalkerMP/StalkerMPGameInstance.h"

UHorizontalBox* UBaseMenuUI::AddSettingsRow(UPanelWidget* List, const FText& Caption, float LabelWidth)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Label->SetText(Caption);
	AddSettingsColumn(Row, Label, LabelWidth, FMargin(16.f));
	List->AddChild(Row);
	return Row;
}

void UBaseMenuUI::AddSettingsColumn(UHorizontalBox* Row, UWidget* Widget, float Width, FMargin Padding)
{
	UHorizontalBoxSlot* SlotInRow = Row->AddChildToHorizontalBox(Widget);
	FSlateChildSize Size(ESlateSizeRule::Fill);
	Size.Value = Width;
	SlotInRow->SetSize(Size);
	SlotInRow->SetPadding(Padding);
}

// Populating a panel must leave both the live settings and the saved config alone.
void UBaseMenuUI::ApplyIntSetting(ESettingsType Type, const FString& Key, int Value)
{
	if (bIsInitializing)
	{
		return;
	}
	if (UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>())
	{
		Settings->PutIntSettingValue(Type, Key, Value);
		Settings->SaveSettings(Type);
	}
}

void UBaseMenuUI::ApplyFloatSetting(ESettingsType Type, const FString& Key, float Value)
{
	if (bIsInitializing)
	{
		return;
	}
	if (UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>())
	{
		Settings->PutFloatSettingValue(Type, Key, Value);
		Settings->SaveSettings(Type);
	}
}
