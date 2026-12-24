// Fill out your copyright notice in the Description page of Project Settings.

#include "MapPOIWidget.h"

#include "StalkerMP/UI/Map/MapPOIActor.h"
#include "StalkerMP/UI/TooltipWidget.h"

#include "Components/Image.h"
#include "GameFramework/PlayerController.h"

void UMapPOIWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (!CachedImageWidget)
	{
		CachedImageWidget = GetImageWidget();
	}
}

void UMapPOIWidget::NativeDestruct()
{
	CachedImageWidget = nullptr;
	Super::NativeDestruct();
}

UImage* UMapPOIWidget::GetCachedImageWidget()
{
	if (!CachedImageWidget)
	{
		CachedImageWidget = GetImageWidget();
	}
	return CachedImageWidget.Get();
}

void UMapPOIWidget::SetPOIActor(AMapPOIActor* TheMapPOIActor)
{
	MapPOIActor = TheMapPOIActor;

	UImage* Image = GetCachedImageWidget();
	if (!IsValid(MapPOIActor) || !MapPOIActor->TooltipWidgetClass.Get() || !Image || !GetOwningPlayer())
	{
		return;
	}
	if (UTooltipWidget* TooltipWidget = CreateWidget<UTooltipWidget>(GetOwningPlayer(), MapPOIActor->TooltipWidgetClass.Get()))
	{
		TooltipWidget->SetTexts(MapPOIActor->TooltipTitle, MapPOIActor->TooltipText);
		Image->SetToolTip(TooltipWidget);
	}
}

FVector UMapPOIWidget::GetPOILocation()
{
	return IsValid(MapPOIActor) ? MapPOIActor->GetActorLocation() : FVector::ZeroVector;
}

float UMapPOIWidget::GetPOIRotationYaw()
{
	if (IsValid(MapPOIActor) && MapPOIActor->RotateAccordingToBox)
	{
		return MapPOIActor->GetActorRotation().Yaw;
	}
	else
	{
		return 0;
	}
}

FVector UMapPOIWidget::GetPOISize()
{
	return IsValid(MapPOIActor) ? MapPOIActor->GetScaledBoxSize() : FVector::ZeroVector;
}
