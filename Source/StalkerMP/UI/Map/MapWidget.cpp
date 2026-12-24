// Fill out your copyright notice in the Description page of Project Settings.

#include "MapWidget.h"
#include "StalkerMP/Settings/PlayerSettings.h"

#include "StalkerMP/DataClasses/BaseLevelDataActor.h"
#include "StalkerMP/GameModes/BaseGameState.h"
#include "StalkerMP/GameModes/BasePlayerController.h"
#include "StalkerMP/UI/Map/MapPOIActor.h"
#include "StalkerMP/UI/Map/MapPOIWidget.h"
#include "StalkerMP/StalkerMPGameInstance.h"

#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/OverlaySlot.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/UserInterfaceSettings.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void UMapWidget::NativeConstruct()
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
		SetMaterial(LevelDataActor->MapMaterial, LevelDataActor->MapTextureSize);

		CmPerPixel = LevelDataActor->MapCmPerPixel;
		TextureSize = LevelDataActor->MapTextureSize;
		TextureOffset = LevelDataActor->MapTextureOffset;
		SetZoom(LevelDataActor->MapDefaultZoom);

		UCanvasPanelSlot* CanvasPanelSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(this);
		if (CanvasPanelSlot)
		{
			CanvasPanelSlot->SetSize(TextureSize);
		}

		SetIconsScale(StalkerSettings::MapIconsScale.Read(*Settings));
	}

	GetWorld()->GetTimerManager().SetTimer(CreatePOIWidgetsTimerHandle, this, &UMapWidget::CreatePOIWidgets, 1, false, 0.0);

	Settings->OnFloatSettingValueUpdatedDelegate.AddUObject(this, &UMapWidget::OnFloatSettingUpdated);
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
	if (UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>())
	{
		Settings->OnFloatSettingValueUpdatedDelegate.RemoveAll(this);
	}
	Super::NativeDestruct();
}

void UMapWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (IsValid(PlayerController) && IsValid(PlayerController->GetPawn()))
	{
		FVector PlayerPawnLocation = PlayerController->GetPawn()->GetActorLocation();
		FVector2D PlayerIconOffset = WorldCoordsToMapCoords(PlayerPawnLocation.X, PlayerPawnLocation.Y);

		if (UImage* PlayerImage = GetPlayerImage())
		{
			PlayerImage->SetRenderTranslation(PlayerIconOffset);
		}
		if (UImage* LookDirectionImage = GetPlayerLookDirectionImage())
		{
			LookDirectionImage->SetRenderTranslation(PlayerIconOffset);
			LookDirectionImage->SetRenderTransformAngle(PlayerController->GetControlRotation().Yaw + 90);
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
		return UWidgetBlueprintLibrary::Handled().NativeReply;
	}

	return UWidgetBlueprintLibrary::Unhandled().NativeReply;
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
			return UWidgetBlueprintLibrary::Handled().NativeReply;
		}
	}

	return UWidgetBlueprintLibrary::Unhandled().NativeReply;
}

void UMapWidget::CreatePOIWidgets()
{
	UOverlay* Overlay = GetPOIWidgetsOverlay();
	if (!Overlay || !GetWorld() || Zoom <= 0)
	{
		return;
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AMapPOIActor::StaticClass(), FoundActors);

	for (AActor* Actor : FoundActors)
	{
		AMapPOIActor* MapPOIActor = Cast<AMapPOIActor>(Actor);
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
			if (UImage* Image = POIWidget->GetImageWidget())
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
	if (UImage* MapImage = GetMapImage())
	{
		MapImage->SetBrushFromMaterial(MaterialInterface);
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
	if (UImage* MapImage = GetMapImage())
	{
		MapImage->SetRenderScale(FVector2D(Zoom, Zoom));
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
	if (UImage* PlayerImage = GetPlayerImage())
	{
		PlayerImage->SetRenderScale(ScaleVector);
	}
	if (UImage* LookDirectionImage = GetPlayerLookDirectionImage())
	{
		LookDirectionImage->SetRenderScale(ScaleVector);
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

void UMapWidget::OnFloatSettingUpdated(FString Key, float Value)
{
	if (Key.Equals(StalkerSettings::MapIconsScale.Key))
	{
		SetIconsScale(Value);
	}
}
