// Fill out your copyright notice in the Description page of Project Settings.

#include "GeneralSettingsUI.h"
#include "StalkerMP/Settings/PlayerSettings.h"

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

	SetCrosshairLinesGap(StalkerSettings::CrosshairLinesGap.Read(*Settings));
	SetCrosshairLinesLength(StalkerSettings::CrosshairLinesLength.Read(*Settings));
	SetCrosshairLinesThickness(StalkerSettings::CrosshairLinesThickness.Read(*Settings));
	SetCrosshairInaccuracyScale(StalkerSettings::CrosshairInaccuracyScale.Read(*Settings));


	// Map and Minimap

	SetMinimapSize(StalkerSettings::ReadMinimapSize(*Settings));
	SetMinimapZoom(StalkerSettings::MinimapZoom.Read(*Settings));
	SetMinimapIconsScale(StalkerSettings::MinimapIconsScale.Read(*Settings));
	SetMapIconsScale(StalkerSettings::MapIconsScale.Read(*Settings));


	// Other

	SetHideUI(StalkerSettings::IsUIHidden(*Settings));
}



// ------------------------------------------------------------------------- Crosshair --------------------------------------------------------------------------

void UGeneralSettingsUI::SetCrosshairLinesGap(float Gap)
{
	Gap = StalkerSettings::CrosshairLinesGap.Normalize(Gap);
	OnCrosshairLinesGapUpdated(Gap);

	ApplyFloatSetting(StalkerSettings::CrosshairLinesGap.Group, StalkerSettings::CrosshairLinesGap.Key, Gap);
}

void UGeneralSettingsUI::SetCrosshairLinesLength(float Length)
{
	Length = StalkerSettings::CrosshairLinesLength.Normalize(Length);
	OnCrosshairLinesLengthUpdated(Length);

	ApplyFloatSetting(StalkerSettings::CrosshairLinesLength.Group, StalkerSettings::CrosshairLinesLength.Key, Length);
}

void UGeneralSettingsUI::SetCrosshairLinesThickness(float Thickness)
{
	Thickness = StalkerSettings::CrosshairLinesThickness.Normalize(Thickness);
	OnCrosshairLinesThicknessUpdated(Thickness);

	ApplyFloatSetting(StalkerSettings::CrosshairLinesThickness.Group, StalkerSettings::CrosshairLinesThickness.Key, Thickness);
}

void UGeneralSettingsUI::SetCrosshairInaccuracyScale(float Scale)
{
	Scale = StalkerSettings::CrosshairInaccuracyScale.Normalize(Scale);
	OnCrosshairInaccuracyScaleUpdated(Scale);

	ApplyFloatSetting(StalkerSettings::CrosshairInaccuracyScale.Group, StalkerSettings::CrosshairInaccuracyScale.Key, Scale);
}



// ------------------------------------------------------------------------- Map and Minimap --------------------------------------------------------------------------

void UGeneralSettingsUI::SetMinimapSize(int Size)
{
	Size = FMath::Max(Size, 0);
	OnMinimapSizeUpdated(Size);

	ApplyIntSetting(ESettingsType::General, StalkerSettings::MinimapSizeKey, Size);
}

void UGeneralSettingsUI::SetMinimapZoom(float Zoom)
{
	Zoom = StalkerSettings::MinimapZoom.Normalize(Zoom);
	OnMinimapZoomUpdated(Zoom);

	ApplyFloatSetting(StalkerSettings::MinimapZoom.Group, StalkerSettings::MinimapZoom.Key, Zoom);
}

void UGeneralSettingsUI::SetMinimapIconsScale(float Scale)
{
	Scale = StalkerSettings::MinimapIconsScale.Normalize(Scale);
	OnMinimapIconsScaleUpdated(Scale);

	ApplyFloatSetting(StalkerSettings::MinimapIconsScale.Group, StalkerSettings::MinimapIconsScale.Key, Scale);
}

void UGeneralSettingsUI::SetMapIconsScale(float Scale)
{
	Scale = StalkerSettings::MapIconsScale.Normalize(Scale);
	OnMapIconsScaleUpdated(Scale);

	ApplyFloatSetting(StalkerSettings::MapIconsScale.Group, StalkerSettings::MapIconsScale.Key, Scale);
}

void UGeneralSettingsUI::SetHideUI(bool HideUI)
{
	OnHideUIUpdated(HideUI);

	ApplyIntSetting(ESettingsType::General, StalkerSettings::HideUIKey, HideUI ? 1 : 0);
}
