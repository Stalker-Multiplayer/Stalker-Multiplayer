// Fill out your copyright notice in the Description page of Project Settings.

#include "TooltipWidget.h"

#include "Components/TextBlock.h"


void UTooltipWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (!CachedTooltipTitleBox)
	{
		CachedTooltipTitleBox = GetTooltipTitleBox();
	}
	if (!CachedTooltipDetailsBox)
	{
		CachedTooltipDetailsBox = GetTooltipDetailsBox();
	}
}

void UTooltipWidget::NativeDestruct()
{
	CachedTooltipTitleBox = nullptr;
	CachedTooltipDetailsBox = nullptr;
	Super::NativeDestruct();
}

void UTooltipWidget::SetTexts(FText Title, FText Details)
{
	if (!CachedTooltipTitleBox)
	{
		CachedTooltipTitleBox = GetTooltipTitleBox();
	}
	if (!CachedTooltipDetailsBox)
	{
		CachedTooltipDetailsBox = GetTooltipDetailsBox();
	}

	if (IsValid(CachedTooltipTitleBox))
	{
		CachedTooltipTitleBox->SetText(Title);
	}
	if (IsValid(CachedTooltipDetailsBox))
	{
		CachedTooltipDetailsBox->SetText(Details);
	}
}
