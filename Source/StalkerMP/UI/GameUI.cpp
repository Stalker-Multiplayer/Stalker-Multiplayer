// Fill out your copyright notice in the Description page of Project Settings.

#include "GameUI.h"

#include "StalkerMP/GameModes/BasePlayerController.h"
#include "StalkerMP/UI/Map/MinimapWidget.h"
#include "StalkerMP/UI/Map/MapWidget.h"

#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UGameUI::NativeConstruct()
{
	Super::NativeConstruct();

	CachedRootCanvas = GetRootCanvas();
}

void UGameUI::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(KilledPlayerVisibleTimerHandler);
	}

	CachedRootCanvas = nullptr;

	Super::NativeDestruct();
}

void UGameUI::SetPlayerController(ABasePlayerController* ThePlayerController)
{
	if (!CachedRootCanvas)
	{
		CachedRootCanvas = GetRootCanvas();
	}
	UCanvasPanel* Canvas = CachedRootCanvas.Get();
	if (!IsValid(ThePlayerController) || !Canvas)
	{
		return;
	}

	if (ThePlayerController->MinimapWidgetClass.Get())
	{
		MinimapWidget = CreateWidget<UMinimapWidget>(this, ThePlayerController->MinimapWidgetClass);
		if (MinimapWidget)
		{
			MinimapWidget->SetPlayerController(ThePlayerController);
			if (UCanvasPanelSlot* MinimapSlot = Canvas->AddChildToCanvas(MinimapWidget))
			{
				MinimapSlot->SetPosition(FVector2D(32, 32));
			}
		}
	}

	if (ThePlayerController->MapWidgetClass.Get())
	{
		MapWidget = CreateWidget<UMapWidget>(this, ThePlayerController->MapWidgetClass);
		if (MapWidget)
		{
			MapWidget->SetPlayerController(ThePlayerController);
			if (UCanvasPanelSlot* MapSlot = Canvas->AddChildToCanvas(MapWidget))
			{
				MapSlot->SetAlignment(FVector2D(0.5, 0.5));
				MapSlot->SetAnchors(FAnchors(0.5, 0.5, 0.5, 0.5));
			}
		}
	}

	HideMap();
}

void UGameUI::MapZoomIn()
{
	if (MapWidget)
	{
		MapWidget->ZoomIn();
	}
}

void UGameUI::MapZoomOut()
{
	if (MapWidget)
	{
		MapWidget->ZoomOut();
	}
}

bool UGameUI::IsMapVisible()
{
	if (MapWidget)
	{
		return MapWidget->GetVisibility() == ESlateVisibility::Visible;
	}
	else
	{
		return false;
	}
}

void UGameUI::ShowMap()
{
	if (MinimapWidget)
	{
		MinimapWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (MapWidget)
	{
		MapWidget->SetVisibility(ESlateVisibility::Visible);
	}
}

void UGameUI::HideMap()
{
	if (MinimapWidget)
	{
		MinimapWidget->SetVisibility(ESlateVisibility::Visible);
	}
	if (MapWidget)
	{
		MapWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UGameUI::OnPlayerDied(FString PlayerName, FString KillerName, bool KilledByMe, bool MeDied)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(KilledPlayerVisibleTimerHandler, this, &UGameUI::HideDiedPlayer, KilledPlayerVisibilityTime, false);
	}
	OnPlayerDiedBP(PlayerName, KillerName, KilledByMe, MeDied);
}
