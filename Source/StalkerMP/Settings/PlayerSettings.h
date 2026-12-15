#pragma once

#include "CoreMinimal.h"
#include "StalkerMP/DataClasses/GlobalEnums.h"

class UStalkerMPGameInstance;

struct FPlayerFloatSetting
{
	ESettingsType Group;
	const TCHAR* Key;
	float DefaultValue;

	float Normalize(float Value) const;
	float Read(UStalkerMPGameInstance& Settings) const;
};

namespace StalkerSettings
{
	constexpr FPlayerFloatSetting MasterVolume{ ESettingsType::Sound, TEXT("MasterVolume"), 1.f };
	constexpr FPlayerFloatSetting GameVolume{ ESettingsType::Sound, TEXT("GameVolume"), 1.f };
	constexpr FPlayerFloatSetting MusicVolume{ ESettingsType::Sound, TEXT("MusicVolume"), 1.f };
	constexpr FPlayerFloatSetting CrosshairLinesGap{ ESettingsType::General, TEXT("CrosshairLinesGap"), 0.f };
	constexpr FPlayerFloatSetting CrosshairLinesLength{ ESettingsType::General, TEXT("CrosshairLinesLength"), 10.f };
	constexpr FPlayerFloatSetting CrosshairLinesThickness{ ESettingsType::General, TEXT("CrosshairLinesThickness"), 2.f };
	constexpr FPlayerFloatSetting CrosshairInaccuracyScale{ ESettingsType::General, TEXT("CrosshairInaccuracyScale"), 1.f };
	constexpr FPlayerFloatSetting MinimapZoom{ ESettingsType::General, TEXT("MinimapZoom"), 8.f };
	constexpr FPlayerFloatSetting MinimapIconsScale{ ESettingsType::General, TEXT("MinimapIconsScale"), 1.f };
	constexpr FPlayerFloatSetting MapIconsScale{ ESettingsType::General, TEXT("MapIconsScale"), 1.f };
	constexpr FPlayerFloatSetting HorizontalSensitivity{ ESettingsType::Controls, TEXT("HorizontalSensitivity"), 1.f };
	constexpr FPlayerFloatSetting VerticalSensitivity{ ESettingsType::Controls, TEXT("VerticalSensitivity"), 1.f };

	constexpr const TCHAR* MinimapSizeKey = TEXT("MinimapSize");
	constexpr const TCHAR* HideUIKey = TEXT("HideUI");
	int32 ReadMinimapSize(UStalkerMPGameInstance& Settings);
	bool IsUIHidden(UStalkerMPGameInstance& Settings);
}
