// Fill out your copyright notice in the Description page of Project Settings.

#include "MinimapWidget.h"

#include "StalkerMP/DataClasses/BaseLevelDataActor.h"
#include "StalkerMP/GameModes/BaseGameState.h"
#include "Engine/World.h"
#include "StalkerMP/GameModes/BasePlayerController.h"
#include "StalkerMP/Settings/StalkerGameUserSettings.h"

#include "Components/Image.h"
#include "Components/CanvasPanelSlot.h"
#include "GameFramework/Pawn.h"

void UMinimapWidget::CacheWidgetReferences()
{
	if (!CachedMinimapImage)
	{
		CachedMinimapImage = GetMinimapImage();
	}
	if (!CachedPlayerImage)
	{
		CachedPlayerImage = GetPlayerImage();
	}
	if (!CachedPlayerLookDirectionImage)
	{
		CachedPlayerLookDirectionImage = GetPlayerLookDirectionImage();
	}
}

void UMinimapWidget::NativeConstruct()
{
	CacheWidgetReferences();

	Super::NativeConstruct();

	if (!GetWorld())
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
	}
}

void UMinimapWidget::NativeDestruct()
{
	CachedMinimapImage = nullptr;
	CachedPlayerImage = nullptr;
	CachedPlayerLookDirectionImage = nullptr;
	Super::NativeDestruct();
}

void UMinimapWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (IsValid(PlayerController) && IsValid(PlayerController->GetPawn()))
	{
		FVector PlayerPawnLocation = PlayerController->GetPawn()->GetActorLocation();

		if (IsValid(CachedMinimapImage))
		{
			CachedMinimapImage->SetRenderTranslation(WorldPosToMinimapOffset(PlayerPawnLocation.X, PlayerPawnLocation.Y));
		}
		if (IsValid(CachedPlayerLookDirectionImage))
		{
			CachedPlayerLookDirectionImage->SetRenderTransformAngle(PlayerController->GetControlRotation().Yaw + 90);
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
	if (IsValid(CachedMinimapImage))
	{
		CachedMinimapImage->SetBrushFromMaterial(MaterialInterface);
	}
}

void UMinimapWidget::SetSize(float TheSize)
{
	Size = TheSize;
	if (UCanvasPanelSlot* CanvasPanelSlot = Cast<UCanvasPanelSlot>(Slot))
	{
		CanvasPanelSlot->SetSize(FVector2D(Size, Size));
	}
}

void UMinimapWidget::SetZoom(float TheZoom)
{
	Zoom = TheZoom;
	if (IsValid(CachedMinimapImage))
	{
		CachedMinimapImage->SetRenderScale(FVector2D(Zoom, Zoom));
	}
}

void UMinimapWidget::SetIconsScale(float TheScale)
{
	FVector2D ScaleVector = FVector2D(TheScale, TheScale);
	if (IsValid(CachedPlayerImage))
	{
		CachedPlayerImage->SetRenderScale(ScaleVector);
	}
	if (IsValid(CachedPlayerLookDirectionImage))
	{
		CachedPlayerLookDirectionImage->SetRenderScale(ScaleVector);
	}
}

void UMinimapWidget::OnPlayerSettingsChanged(const UStalkerGameUserSettings& Settings)
{
	Super::OnPlayerSettingsChanged(Settings);

	SetSize(static_cast<float>(Settings.GetMinimapSize()));
	SetZoom(Settings.GetMinimapZoom());
	SetIconsScale(Settings.GetMinimapIconsScale());
}
