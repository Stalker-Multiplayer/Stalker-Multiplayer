#include "GeneralSettingsUI.h"

#include "StalkerMP/Settings/PlayerSettings.h"
#include "StalkerMP/StalkerMPGameInstance.h"

#define LOCTEXT_NAMESPACE "GeneralSettings"

void UGeneralSettingsUI::BuildSettingItems()
{
	// Crosshair
	AddHeader(LOCTEXT("HeaderCrosshair", "Crosshair"));

	AddScalar(
		LOCTEXT("CrosshairGap", "Crosshair Lines Gap"),
		LOCTEXT("CrosshairGapDesc", "Center spacing between crosshair lines."),
		0.0f, 30.0f, 0.5f, false, FText::GetEmpty(),
		[this]()
		{
			UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
			return Settings ? StalkerSettings::CrosshairLinesGap.Read(*Settings) : StalkerSettings::CrosshairLinesGap.DefaultValue;
		},
		[this](float Value)
		{
			ApplyFloatSetting(StalkerSettings::CrosshairLinesGap.Group, StalkerSettings::CrosshairLinesGap.Key,
				StalkerSettings::CrosshairLinesGap.Normalize(Value));
		});

	AddScalar(
		LOCTEXT("CrosshairLength", "Crosshair Lines Length"),
		LOCTEXT("CrosshairLengthDesc", "Length of each crosshair line."),
		0.0f, 40.0f, 0.5f, false, FText::GetEmpty(),
		[this]()
		{
			UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
			return Settings ? StalkerSettings::CrosshairLinesLength.Read(*Settings) : StalkerSettings::CrosshairLinesLength.DefaultValue;
		},
		[this](float Value)
		{
			ApplyFloatSetting(StalkerSettings::CrosshairLinesLength.Group, StalkerSettings::CrosshairLinesLength.Key,
				StalkerSettings::CrosshairLinesLength.Normalize(Value));
		});

	AddScalar(
		LOCTEXT("CrosshairThickness", "Crosshair Lines Thickness"),
		LOCTEXT("CrosshairThicknessDesc", "Thickness of crosshair lines."),
		0.5f, 10.0f, 0.5f, false, FText::GetEmpty(),
		[this]()
		{
			UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
			return Settings ? StalkerSettings::CrosshairLinesThickness.Read(*Settings) : StalkerSettings::CrosshairLinesThickness.DefaultValue;
		},
		[this](float Value)
		{
			ApplyFloatSetting(StalkerSettings::CrosshairLinesThickness.Group, StalkerSettings::CrosshairLinesThickness.Key,
				StalkerSettings::CrosshairLinesThickness.Normalize(Value));
		});

	AddScalar(
		LOCTEXT("CrosshairInaccuracy", "Crosshair Inaccuracy Scale"),
		LOCTEXT("CrosshairInaccuracyDesc", "How much weapon spread expands the dynamic crosshair."),
		0.0f, 3.0f, 0.1f, false, FText::GetEmpty(),
		[this]()
		{
			UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
			return Settings ? StalkerSettings::CrosshairInaccuracyScale.Read(*Settings) : StalkerSettings::CrosshairInaccuracyScale.DefaultValue;
		},
		[this](float Value)
		{
			ApplyFloatSetting(StalkerSettings::CrosshairInaccuracyScale.Group, StalkerSettings::CrosshairInaccuracyScale.Key,
				StalkerSettings::CrosshairInaccuracyScale.Normalize(Value));
		});

	// Map and Minimap
	AddHeader(LOCTEXT("HeaderMap", "Map & Minimap"));

	AddScalar(
		LOCTEXT("MinimapSize", "Minimap Size"),
		LOCTEXT("MinimapSizeDesc", "Size of the minimap HUD widget in pixels."),
		100.0f, 500.0f, 10.0f, true, LOCTEXT("UnitPx", " px"),
		[this]()
		{
			UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
			return static_cast<float>(Settings ? StalkerSettings::ReadMinimapSize(*Settings) : 250);
		},
		[this](float Value)
		{
			ApplyIntSetting(ESettingsType::General, StalkerSettings::MinimapSizeKey, FMath::Max(FMath::RoundToInt(Value), 0));
		});

	AddScalar(
		LOCTEXT("MinimapZoom", "Minimap Zoom"),
		LOCTEXT("MinimapZoomDesc", "Zoom level of the minimap."),
		1.0f, 20.0f, 0.5f, false, FText::GetEmpty(),
		[this]()
		{
			UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
			return Settings ? StalkerSettings::MinimapZoom.Read(*Settings) : StalkerSettings::MinimapZoom.DefaultValue;
		},
		[this](float Value)
		{
			ApplyFloatSetting(StalkerSettings::MinimapZoom.Group, StalkerSettings::MinimapZoom.Key,
				StalkerSettings::MinimapZoom.Normalize(Value));
		});

	AddScalar(
		LOCTEXT("MinimapIconsScale", "Minimap Icons Scale"),
		LOCTEXT("MinimapIconsScaleDesc", "Scale of markers displayed on the minimap."),
		0.5f, 3.0f, 0.1f, false, FText::GetEmpty(),
		[this]()
		{
			UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
			return Settings ? StalkerSettings::MinimapIconsScale.Read(*Settings) : StalkerSettings::MinimapIconsScale.DefaultValue;
		},
		[this](float Value)
		{
			ApplyFloatSetting(StalkerSettings::MinimapIconsScale.Group, StalkerSettings::MinimapIconsScale.Key,
				StalkerSettings::MinimapIconsScale.Normalize(Value));
		});

	AddScalar(
		LOCTEXT("MapIconsScale", "Map Icons Scale"),
		LOCTEXT("MapIconsScaleDesc", "Scale of markers displayed on the full-screen PDA map."),
		0.5f, 3.0f, 0.1f, false, FText::GetEmpty(),
		[this]()
		{
			UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
			return Settings ? StalkerSettings::MapIconsScale.Read(*Settings) : StalkerSettings::MapIconsScale.DefaultValue;
		},
		[this](float Value)
		{
			ApplyFloatSetting(StalkerSettings::MapIconsScale.Group, StalkerSettings::MapIconsScale.Key,
				StalkerSettings::MapIconsScale.Normalize(Value));
		});

	// Interface
	AddHeader(LOCTEXT("HeaderInterface", "Interface"));

	AddToggle(
		LOCTEXT("HideUI", "Hide HUD"),
		LOCTEXT("HideUIDesc", "Hides gameplay HUD elements for immersion or screenshots."),
		[this]()
		{
			UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
			return Settings ? StalkerSettings::IsUIHidden(*Settings) : false;
		},
		[this](bool bHidden)
		{
			ApplyIntSetting(ESettingsType::General, StalkerSettings::HideUIKey, bHidden ? 1 : 0);
		});
}

#undef LOCTEXT_NAMESPACE
