#include "GeneralSettingsUI.h"

#include "StalkerMP/Settings/StalkerGameUserSettings.h"

#define LOCTEXT_NAMESPACE "GeneralSettings"

void UGeneralSettingsUI::BuildSettingItems()
{
	// Crosshair
	AddHeader(LOCTEXT("HeaderCrosshair", "Crosshair"));

	AddScalar(
		LOCTEXT("CrosshairGap", "Crosshair Lines Gap"),
		LOCTEXT("CrosshairGapDesc", "Center spacing between crosshair lines."),
		0.0f, 30.0f, 0.5f, false, FText::GetEmpty(),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? Settings->GetCrosshairLinesGap() : 0.0f;
		},
		[](float Value)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetCrosshairLinesGap(Value);
				Settings->ApplyPlayerSettings(true);
			}
		});

	AddScalar(
		LOCTEXT("CrosshairLength", "Crosshair Lines Length"),
		LOCTEXT("CrosshairLengthDesc", "Length of each crosshair line."),
		0.0f, 40.0f, 0.5f, false, FText::GetEmpty(),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? Settings->GetCrosshairLinesLength() : 10.0f;
		},
		[](float Value)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetCrosshairLinesLength(Value);
				Settings->ApplyPlayerSettings(true);
			}
		});

	AddScalar(
		LOCTEXT("CrosshairThickness", "Crosshair Lines Thickness"),
		LOCTEXT("CrosshairThicknessDesc", "Thickness of crosshair lines."),
		0.5f, 10.0f, 0.5f, false, FText::GetEmpty(),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? Settings->GetCrosshairLinesThickness() : 2.0f;
		},
		[](float Value)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetCrosshairLinesThickness(Value);
				Settings->ApplyPlayerSettings(true);
			}
		});

	AddScalar(
		LOCTEXT("CrosshairInaccuracy", "Crosshair Inaccuracy Scale"),
		LOCTEXT("CrosshairInaccuracyDesc", "How much weapon spread expands the dynamic crosshair."),
		0.0f, 3.0f, 0.1f, false, FText::GetEmpty(),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? Settings->GetCrosshairInaccuracyScale() : 1.0f;
		},
		[](float Value)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetCrosshairInaccuracyScale(Value);
				Settings->ApplyPlayerSettings(true);
			}
		});

	// Map and Minimap
	AddHeader(LOCTEXT("HeaderMap", "Map & Minimap"));

	AddScalar(
		LOCTEXT("MinimapSize", "Minimap Size"),
		LOCTEXT("MinimapSizeDesc", "Size of the minimap HUD widget in pixels."),
		100.0f, 500.0f, 10.0f, true, LOCTEXT("UnitPx", " px"),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return static_cast<float>(Settings ? Settings->GetMinimapSize() : 250);
		},
		[](float Value)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetMinimapSize(FMath::RoundToInt(Value));
				Settings->ApplyPlayerSettings(true);
			}
		});

	AddScalar(
		LOCTEXT("MinimapZoom", "Minimap Zoom"),
		LOCTEXT("MinimapZoomDesc", "Zoom level of the minimap."),
		1.0f, 20.0f, 0.5f, false, FText::GetEmpty(),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? Settings->GetMinimapZoom() : 8.0f;
		},
		[](float Value)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetMinimapZoom(Value);
				Settings->ApplyPlayerSettings(true);
			}
		});

	AddScalar(
		LOCTEXT("MinimapIconsScale", "Minimap Icons Scale"),
		LOCTEXT("MinimapIconsScaleDesc", "Scale of markers displayed on the minimap."),
		0.5f, 3.0f, 0.1f, false, FText::GetEmpty(),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? Settings->GetMinimapIconsScale() : 1.0f;
		},
		[](float Value)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetMinimapIconsScale(Value);
				Settings->ApplyPlayerSettings(true);
			}
		});

	AddScalar(
		LOCTEXT("MapIconsScale", "Map Icons Scale"),
		LOCTEXT("MapIconsScaleDesc", "Scale of markers displayed on the full-screen PDA map."),
		0.5f, 3.0f, 0.1f, false, FText::GetEmpty(),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? Settings->GetMapIconsScale() : 1.0f;
		},
		[](float Value)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetMapIconsScale(Value);
				Settings->ApplyPlayerSettings(true);
			}
		});

	// Interface
	AddHeader(LOCTEXT("HeaderInterface", "Interface"));

	AddToggle(
		LOCTEXT("HideUI", "Hide HUD"),
		LOCTEXT("HideUIDesc", "Hides gameplay HUD elements for immersion or screenshots."),
		[]()
		{
			UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
			return Settings ? Settings->GetHideUI() : false;
		},
		[](bool bHidden)
		{
			if (UStalkerGameUserSettings* Settings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
			{
				Settings->SetHideUI(bHidden);
				Settings->ApplyPlayerSettings(true);
			}
		});
}

#undef LOCTEXT_NAMESPACE
