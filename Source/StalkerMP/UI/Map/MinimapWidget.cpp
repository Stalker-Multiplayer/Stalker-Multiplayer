// Fill out your copyright notice in the Description page of Project Settings.

#include "MinimapWidget.h"
#include "StalkerMP/Settings/PlayerSettings.h"

#include "StalkerMP/DataClasses/BaseLevelDataActor.h"
#include "StalkerMP/GameModes/BaseGameState.h"
#include "Engine/World.h"
#include "StalkerMP/GameModes/BasePlayerController.h"
#include "StalkerMP/StalkerMPGameInstance.h"

#include "Components/Image.h"
#include "Components/CanvasPanelSlot.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"


void UMinimapWidget::NativeConstruct()
{
	Super::NativeConstruct();

	UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
	if (!Settings || !GetWorld())
	{
		return;
	}

	const ABaseGameState* State = GetWorld()->GetGameState<ABaseGameState>();
	if (const ABaseLevelDataActor* LevelDataActor = State ? State->GetMapData() : nullptr)
	{
		SetMaterial(LevelDataActor->MapMaterial);

		CmPerPixel = LevelDataActor->MapCmPerPixel;
		TextureSize = LevelDataActor->MapTextureSize;
		TextureOffset = LevelDataActor->MapTextureOffset;

		Size = StalkerSettings::ReadMinimapSize(*Settings);
		SetSize(Size);

		Zoom = StalkerSettings::MinimapZoom.Read(*Settings);
		SetZoom(Zoom);

		SetIconsScale(StalkerSettings::MinimapIconsScale.Read(*Settings));
	}

	Settings->OnFloatSettingValueUpdatedDelegate.AddUObject(this, &UMinimapWidget::OnFloatSettingUpdated);
}

void UMinimapWidget::NativeDestruct()
{
	if (UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>())
	{
		Settings->OnFloatSettingValueUpdatedDelegate.RemoveAll(this);
	}
	Super::NativeDestruct();
}

void UMinimapWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (IsValid(PlayerController) && IsValid(PlayerController->GetPawn()))
	{
		FVector PlayerPawnLocation = PlayerController->GetPawn()->GetActorLocation();

		if (UImage* MinimapImage = GetMinimapImage())
		{
			MinimapImage->SetRenderTranslation(WorldPosToMinimapOffset(PlayerPawnLocation.X, PlayerPawnLocation.Y));
		}
		if (UImage* LookDirectionImage = GetPlayerLookDirectionImage())
		{
			LookDirectionImage->SetRenderTransformAngle(PlayerController->GetControlRotation().Yaw + 90);
		}
	}
}

FVector2D UMinimapWidget::WorldPosToMinimapOffset(float PosX, float PosY)
{
	if (CmPerPixel <= 0 || TextureSize.X <= 0 || TextureSize.Y <= 0)
	{
		return FVector2D::ZeroVector;
	}

	return ((FVector2D(PosX, PosY)) * Zoom * Size
		/ CmPerPixel
		+ TextureOffset * Zoom * Size)
		/ TextureSize
		* -1;
}

void UMinimapWidget::SetMaterial(UMaterialInterface* MaterialInterface)
{
	if (UImage* MinimapImage = GetMinimapImage())
	{
		MinimapImage->SetBrushFromMaterial(MaterialInterface);
	}
}

void UMinimapWidget::SetSize(float TheSize)
{
	Size = TheSize;
	UCanvasPanelSlot* CanvasPanelSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(this);
	if (CanvasPanelSlot)
	{
		CanvasPanelSlot->SetSize(FVector2D(Size, Size));
	}
}

void UMinimapWidget::SetZoom(float TheZoom)
{
	Zoom = TheZoom;
	if (UImage* MinimapImage = GetMinimapImage())
	{
		MinimapImage->SetRenderScale(FVector2D(Zoom, Zoom));
	}
}

void UMinimapWidget::SetIconsScale(float TheScale)
{
	FVector2D ScaleVector = FVector2D(TheScale, TheScale);
	if (UImage* PlayerImage = GetPlayerImage())
	{
		PlayerImage->SetRenderScale(ScaleVector);
	}
	if (UImage* LookDirectionImage = GetPlayerLookDirectionImage())
	{
		LookDirectionImage->SetRenderScale(ScaleVector);
	}
}

void UMinimapWidget::OnFloatSettingUpdated(FString Key, float Value)
{
	if (Key.Equals(StalkerSettings::MinimapZoom.Key))
	{
		Zoom = Value;
		SetZoom(Zoom);
	}
	else if (Key.Equals(StalkerSettings::MinimapIconsScale.Key))
	{
		SetIconsScale(Value);
	}
}

void UMinimapWidget::OnIntSettingUpdated(FString Key, int Value)
{
	Super::OnIntSettingUpdated(Key, Value);

	if (Key.Equals(StalkerSettings::MinimapSizeKey))
	{
		Size = Value;
		SetSize(Size);
	}
}
