// Fill out your copyright notice in the Description page of Project Settings.

#include "GeneralSettingsUI.h"

#include "StalkerMP/GameModes/BasePlayerController.h"
#include "StalkerMP/StalkerMPGameInstance.h"

#include "Templates/UnrealTemplate.h"


void UGeneralSettingsUI::NativeConstruct()
{
	TGuardValue<bool> Initializing(bIsInitializing, true);
	Super::NativeConstruct();

	UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
	if (!Settings)
	{
		return;
	}

	// Crosshair

	SetCrosshairLinesGap(Settings->GetFloatSettingValue(
		ESettingsType::General,
		ABasePlayerController::CROSSHAIR_LINES_GAP_SETTING_KEY,
		ABasePlayerController::DEFAULT_CROSSHAIR_LINES_GAP));
	SetCrosshairLinesLength(Settings->GetFloatSettingValue(
		ESettingsType::General,
		ABasePlayerController::CROSSHAIR_LINES_LENGTH_SETTING_KEY,
		ABasePlayerController::DEFAULT_CROSSHAIR_LINES_LENGTH));
	SetCrosshairLinesThickness(Settings->GetFloatSettingValue(
		ESettingsType::General,
		ABasePlayerController::CROSSHAIR_LINES_THICKNESS_SETTING_KEY,
		ABasePlayerController::DEFAULT_CROSSHAIR_LINES_THICKNESS));
	SetCrosshairInaccuracyScale(Settings->GetFloatSettingValue(
		ESettingsType::General,
		ABasePlayerController::CROSSHAIR_INACCURACY_SCALE_SETTING_KEY,
		ABasePlayerController::DEFAULT_CROSSHAIR_INACCURACY_SCALE));


	// Map and Minimap

	SetMinimapSize(Settings->GetIntSettingValue(
		ESettingsType::General,
		ABasePlayerController::MINIMAP_SIZE_SETTING_KEY,
		ABasePlayerController::DEFAULT_MINIMAP_SIZE));
	SetMinimapZoom(Settings->GetFloatSettingValue(
		ESettingsType::General,
		ABasePlayerController::MINIMAP_ZOOM_SETTING_KEY,
		ABasePlayerController::DEFAULT_MINIMAP_ZOOM));
	SetMinimapIconsScale(Settings->GetFloatSettingValue(
		ESettingsType::General,
		ABasePlayerController::MINIMAP_ICONS_SCALE_SETTING_KEY,
		ABasePlayerController::DEFAULT_MINIMAP_ICONS_SIZE));
	SetMapIconsScale(Settings->GetFloatSettingValue(
		ESettingsType::General,
		ABasePlayerController::MAP_ICONS_SCALE_SETTING_KEY,
		ABasePlayerController::DEFAULT_MAP_ICONS_SIZE));


	// Other

	SetHideUI((bool) Settings->GetIntSettingValue(
		ESettingsType::General,
		ABasePlayerController::HIDE_UI_SETTING_KEY,
		ABasePlayerController::DEFAULT_HIDE_UI));
}



// ------------------------------------------------------------------------- Crosshair --------------------------------------------------------------------------

float UGeneralSettingsUI::NormalizeCrosshairLinesGap(float Gap)
{
	if (Gap < 0)
	{
		Gap = 0;
	}

	return Gap;
}

void UGeneralSettingsUI::SetCrosshairLinesGap(float Gap)
{
	Gap = NormalizeCrosshairLinesGap(Gap);
	OnCrosshairLinesGapUpdated(Gap);

	ApplyFloatSetting(ESettingsType::General, ABasePlayerController::CROSSHAIR_LINES_GAP_SETTING_KEY, Gap);
}

float UGeneralSettingsUI::NormalizeCrosshairLinesLength(float Length)
{
	if (Length < 0)
	{
		Length = 0;
	}

	return Length;
}

void UGeneralSettingsUI::SetCrosshairLinesLength(float Length)
{
	Length = NormalizeCrosshairLinesLength(Length);
	OnCrosshairLinesLengthUpdated(Length);

	ApplyFloatSetting(ESettingsType::General, ABasePlayerController::CROSSHAIR_LINES_LENGTH_SETTING_KEY, Length);
}

float UGeneralSettingsUI::NormalizeCrosshairLinesThickness(float Thickness)
{
	if (Thickness < 0)
	{
		Thickness = 0;
	}

	return Thickness;
}

void UGeneralSettingsUI::SetCrosshairLinesThickness(float Thickness)
{
	Thickness = NormalizeCrosshairLinesThickness(Thickness);
	OnCrosshairLinesThicknessUpdated(Thickness);

	ApplyFloatSetting(ESettingsType::General, ABasePlayerController::CROSSHAIR_LINES_THICKNESS_SETTING_KEY, Thickness);
}

float UGeneralSettingsUI::NormalizeCrosshairInaccuracyScale(float Scale)
{
	if (Scale < 0)
	{
		Scale = 0;
	}

	return Scale;
}

void UGeneralSettingsUI::SetCrosshairInaccuracyScale(float Scale)
{
	Scale = NormalizeCrosshairInaccuracyScale(Scale);
	OnCrosshairInaccuracyScaleUpdated(Scale);

	ApplyFloatSetting(ESettingsType::General, ABasePlayerController::CROSSHAIR_INACCURACY_SCALE_SETTING_KEY, Scale);
}



// ------------------------------------------------------------------------- Map and Minimap --------------------------------------------------------------------------

int UGeneralSettingsUI::NormalizeMinimapSize(int Size)
{
	if (Size < 0)
	{
		Size = 0;
	}

	return Size;
}

void UGeneralSettingsUI::SetMinimapSize(int Size)
{
	Size = NormalizeMinimapSize(Size);
	OnMinimapSizeUpdated(Size);

	ApplyIntSetting(ESettingsType::General, ABasePlayerController::MINIMAP_SIZE_SETTING_KEY, Size);
}

float UGeneralSettingsUI::NormalizeMinimapZoom(float Zoom)
{
	if (Zoom < 0)
	{
		Zoom = 0;
	}

	return Zoom;
}

void UGeneralSettingsUI::SetMinimapZoom(float Zoom)
{
	Zoom = NormalizeMinimapZoom(Zoom);
	OnMinimapZoomUpdated(Zoom);

	ApplyFloatSetting(ESettingsType::General, ABasePlayerController::MINIMAP_ZOOM_SETTING_KEY, Zoom);
}

float UGeneralSettingsUI::NormalizeMinimapIconsScale(float Scale)
{
	if (Scale < 0)
	{
		Scale = 0;
	}

	return Scale;
}

void UGeneralSettingsUI::SetMinimapIconsScale(float Scale)
{
	Scale = NormalizeMinimapIconsScale(Scale);
	OnMinimapIconsScaleUpdated(Scale);

	ApplyFloatSetting(ESettingsType::General, ABasePlayerController::MINIMAP_ICONS_SCALE_SETTING_KEY, Scale);
}

float UGeneralSettingsUI::NormalizeMapIconsScale(float Scale)
{
	if (Scale < 0)
	{
		Scale = 0;
	}

	return Scale;
}

void UGeneralSettingsUI::SetMapIconsScale(float Scale)
{
	Scale = NormalizeMapIconsScale(Scale);
	OnMapIconsScaleUpdated(Scale);

	ApplyFloatSetting(ESettingsType::General, ABasePlayerController::MAP_ICONS_SCALE_SETTING_KEY, Scale);
}

void UGeneralSettingsUI::SetHideUI(bool HideUI)
{
	OnHideUIUpdated(HideUI);

	ApplyIntSetting(ESettingsType::General, ABasePlayerController::HIDE_UI_SETTING_KEY, HideUI ? 1 : 0);
}
