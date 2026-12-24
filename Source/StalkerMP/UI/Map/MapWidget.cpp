// Fill out your copyright notice in the Description page of Project Settings.

#include "MapWidget.h"

#include "StalkerMP/DataClasses/BaseLevelDataActor.h"
#include "StalkerMP/GameModes/BaseGameState.h"
#include "StalkerMP/GameModes/BasePlayerController.h"
#include "StalkerMP/Settings/StalkerGameUserSettings.h"
#include "StalkerMP/UI/Map/MapPOIActor.h"
#include "StalkerMP/UI/Map/MapPOIWidget.h"

#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/OverlaySlot.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Engine/UserInterfaceSettings.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void UMapWidget::CacheWidgetReferences()
{
	if (!CachedPOIWidgetsOverlay)
	{
		CachedPOIWidgetsOverlay = GetPOIWidgetsOverlay();
	}
	if (!CachedMapImage)
	{
		CachedMapImage = GetMapImage();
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

void UMapWidget::NativeConstruct()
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
		SetMaterial(LevelDataActor->MapMaterial, LevelDataActor->MapTextureSize);

		CmPerPixel = LevelDataActor->MapCmPerPixel;
		TextureSize = LevelDataActor->MapTextureSize;
		TextureOffset = LevelDataActor->MapTextureOffset;
		SetZoom(LevelDataActor->MapDefaultZoom);

		if (UCanvasPanelSlot* CanvasPanelSlot = Cast<UCanvasPanelSlot>(Slot))
		{
			CanvasPanelSlot->SetSize(TextureSize);
		}
	}

	CreatePOIWidgetsTimerHandle = GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UMapWidget::CreatePOIWidgets);
}

void UMapWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CreatePOIWidgetsTimerHandle);
	}
	for (UMapPOIWidget* POIWidget : POIWidgets)
	{
		if (IsValid(POIWidget))
		{
			POIWidget->RemoveFromParent();
		}
	}
	POIWidgets.Reset();
	CachedPOIWidgetsOverlay = nullptr;
	CachedMapImage = nullptr;
	CachedPlayerImage = nullptr;
	CachedPlayerLookDirectionImage = nullptr;
	Super::NativeDestruct();
}

void UMapWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (IsValid(PlayerController) && IsValid(PlayerController->GetPawn()))
	{
		FVector PlayerPawnLocation = PlayerController->GetPawn()->GetActorLocation();
		FVector2D PlayerIconOffset = WorldCoordsToMapCoords(PlayerPawnLocation.X, PlayerPawnLocation.Y);

		if (IsValid(CachedPlayerImage))
		{
			CachedPlayerImage->SetRenderTranslation(PlayerIconOffset);
		}
		if (IsValid(CachedPlayerLookDirectionImage))
		{
			CachedPlayerLookDirectionImage->SetRenderTranslation(PlayerIconOffset);
			CachedPlayerLookDirectionImage->SetRenderTransformAngle(PlayerController->GetControlRotation().Yaw + 90);
		}

		for (UMapPOIWidget* POIWidget : POIWidgets)
		{
			if (!IsValid(POIWidget))
			{
				continue;
			}
			const FVector Location = POIWidget->GetPOILocation();
			POIWidget->SetRenderTranslation(WorldCoordsToMapCoords(Location.X, Location.Y));
			POIWidget->SetRenderScale(FVector2D(Zoom, Zoom));
			POIWidget->SetRenderTransformAngle(POIWidget->GetPOIRotationYaw());
		}
	}
}

FReply UMapWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton))
	{
		return FReply::Handled();
	}

	return FReply::Unhandled();
}

FReply UMapWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton) && GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport)
	{
		const FIntPoint ViewportSize = GEngine->GameViewport->Viewport->GetSizeXY();
		const float ViewportScale = GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(ViewportSize);
		if (ViewportScale > 0)
		{
			SetOffset(Offset + InMouseEvent.GetCursorDelta() / ViewportScale);
			return FReply::Handled();
		}
	}

	return FReply::Unhandled();
}

void UMapWidget::CreatePOIWidgets()
{
	UOverlay* Overlay = CachedPOIWidgetsOverlay.Get();
	if (!Overlay || !GetWorld() || Zoom <= 0)
	{
		return;
	}

	for (TActorIterator<AMapPOIActor> It(GetWorld()); It; ++It)
	{
		AMapPOIActor* MapPOIActor = *It;
		if (!IsValid(MapPOIActor) || !MapPOIActor->POIWidgetClass.Get())
		{
			continue;
		}

		UMapPOIWidget* POIWidget = CreateWidget<UMapPOIWidget>(this, MapPOIActor->POIWidgetClass.Get());
		if (!IsValid(POIWidget))
		{
			continue;
		}
		POIWidget->SetPOIActor(MapPOIActor);
		if (MapPOIActor->MatchBoxSize)
		{
			if (UImage* Image = POIWidget->GetCachedImageWidget())
			{
				const FVector Scale = MapPOIActor->GetActorScale3D();
				Image->SetDesiredSizeOverride(WorldCoordsToMapCoords(Scale.X, Scale.Y) / Zoom * 200);
			}
		}

		if (UOverlaySlot* OverlaySlot = Overlay->AddChildToOverlay(POIWidget))
		{
			OverlaySlot->SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
			OverlaySlot->SetVerticalAlignment(EVerticalAlignment::VAlign_Center);
			POIWidgets.Add(POIWidget);
		}
	}
}

void UMapWidget::SetMaterial(UMaterialInterface* MaterialInterface, FVector2D TheTextureSize)
{
	if (IsValid(CachedMapImage))
	{
		CachedMapImage->SetBrushFromMaterial(MaterialInterface);
	}
}

void UMapWidget::SetZoom(float TheZoom)
{
	if (TheZoom <= 0)
	{
		return;
	}
	const FVector2D NewOffset = Zoom > 0 ? Offset * TheZoom / Zoom : FVector2D::ZeroVector;
	Zoom = TheZoom;
	if (IsValid(CachedMapImage))
	{
		CachedMapImage->SetRenderScale(FVector2D(Zoom, Zoom));
	}
	SetOffset(NewOffset);
}

void UMapWidget::SetOffset(FVector2D TheOffset)
{
	FVector2D ScaledTextureSize = TextureSize * Zoom;
	if (TheOffset.X > ScaledTextureSize.X / 2)
	{
		TheOffset.X = ScaledTextureSize.X / 2;
	}
	if (TheOffset.Y > ScaledTextureSize.Y / 2)
	{
		TheOffset.Y = ScaledTextureSize.Y / 2;
	}
	if (TheOffset.X < ScaledTextureSize.X / -2)
	{
		TheOffset.X = ScaledTextureSize.X / -2;
	}
	if (TheOffset.Y < ScaledTextureSize.Y / -2)
	{
		TheOffset.Y = ScaledTextureSize.Y / -2;
	}
	Offset = TheOffset;

	SetRenderTranslation(Offset);
}

void UMapWidget::SetIconsScale(float TheScale)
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

void UMapWidget::ZoomIn()
{
	if (Zoom < 8)
	{
		SetZoom(Zoom * 1.5);
	}
}

void UMapWidget::ZoomOut()
{
	if (Zoom > 0.25)
	{
		SetZoom(Zoom / 1.5);
	}
}

FVector2D UMapWidget::WorldCoordsToMapCoords(float X, float Y)
{
	if (CmPerPixel <= 0 || TextureSize.X <= 0 || TextureSize.Y <= 0 || Zoom <= 0)
	{
		return FVector2D::ZeroVector;
	}

	return (FVector2D(X, Y)) * Zoom
		/ CmPerPixel
		+ TextureOffset * Zoom;
}

void UMapWidget::OnPlayerSettingsChanged(const UStalkerGameUserSettings& Settings)
{
	Super::OnPlayerSettingsChanged(Settings);
	SetIconsScale(Settings.GetMapIconsScale());
}
