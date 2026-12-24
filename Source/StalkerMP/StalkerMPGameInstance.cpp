#include "StalkerMPGameInstance.h"

#include "StalkerMP.h"
#include "Settings/StalkerGameUserSettings.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

const FString UStalkerMPGameInstance::SERVER_NAME_SETTING_KEY = "ServerName";
const FString UStalkerMPGameInstance::DEFAULT_SERVER_NAME = "A StalkerMP server";
const FString UStalkerMPGameInstance::MAX_PLAYERS_SETTING_KEY = "MaxPlayers";
const int UStalkerMPGameInstance::DEFAULT_MAX_PLAYERS = 20;

void UStalkerMPGameInstance::Init()
{
	Super::Init();
	LoadAllSettings();

	if (!IsDedicatedServerInstance())
	{
		if (UStalkerGameUserSettings* UserSettings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
		{
			UserSettings->LoadSettings();
			UserSettings->ImportLegacyVideoSettings(*this, bUsingCustomSettingsDir);
			UserSettings->ImportLegacyPlayerSettings(*this, bUsingCustomSettingsDir);
		}
	}
}

void UStalkerMPGameInstance::LoadAllSettings()
{
#if !UE_BUILD_SHIPPING
	// Let local test processes use separate copies of the configuration.
	const FString OverrideDir = ParseLaunchOption("SettingsDir", FString());
	if (!OverrideDir.IsEmpty())
	{
		SaveDirectory = OverrideDir;
		bUsingCustomSettingsDir = true;
	}
#endif
	UE_LOG(LogStalkerSettings, Log, TEXT("Settings directory: %s"), *FPaths::ConvertRelativePathToFull(SaveDirectory));
	LoadSettings(ESettingsType::General);
	LoadSettings(ESettingsType::Video);
	LoadSettings(ESettingsType::Sound);
	LoadSettings(ESettingsType::Controls);

	if (IsDedicatedServerInstance())
	{
		ServerSettingsFileName = ParseLaunchOption("ServerConfig", ServerSettingsFileName);
		LoadSettings(ESettingsType::Server);
	}
}

FString UStalkerMPGameInstance::ParseLaunchOption(FString Key, FString Fallback)
{
	FString Value;
	return FParse::Value(FCommandLine::Get(), *(FString(TEXT("-")) + Key + TEXT("=")), Value) ? Value : Fallback;
}

TMap<FString, FString>* UStalkerMPGameInstance::GetSettingsMap(ESettingsType SettingsType, FString* OutFileName)
{
	switch (SettingsType)
	{
	case ESettingsType::General:
		if (OutFileName)
		{
			*OutFileName = GeneralSettingsFileName;
		}
		return &Map_GeneralSettings;
	case ESettingsType::Video:
		if (OutFileName)
		{
			*OutFileName = VideoSettingsFileName;
		}
		return &Map_VideoSettings;
	case ESettingsType::Sound:
		if (OutFileName)
		{
			*OutFileName = SoundSettingsFileName;
		}
		return &Map_SoundSettings;
	case ESettingsType::Controls:
		if (OutFileName)
		{
			*OutFileName = ControlsSettingsFileName;
		}
		return &Map_ControlsSettings;
	case ESettingsType::Server:
		if (OutFileName)
		{
			*OutFileName = ServerSettingsFileName;
		}
		return &Map_ServerSettings;
	default:
		return nullptr;
	}
}

const TMap<FString, FString>* UStalkerMPGameInstance::GetSettingsMap(ESettingsType SettingsType) const
{
	switch (SettingsType)
	{
	case ESettingsType::General: return &Map_GeneralSettings;
	case ESettingsType::Video: return &Map_VideoSettings;
	case ESettingsType::Sound: return &Map_SoundSettings;
	case ESettingsType::Controls: return &Map_ControlsSettings;
	case ESettingsType::Server: return &Map_ServerSettings;
	default: return nullptr;
	}
}

bool UStalkerMPGameInstance::HasSetting(ESettingsType SettingsType, const FString& Key) const
{
	const TMap<FString, FString>* Settings = GetSettingsMap(SettingsType);
	return Settings && Settings->Contains(Key);
}

bool UStalkerMPGameInstance::HasAnySettings(ESettingsType SettingsType) const
{
	const TMap<FString, FString>* Settings = GetSettingsMap(SettingsType);
	return Settings && Settings->Num() > 0;
}

void UStalkerMPGameInstance::LoadSettings(ESettingsType SettingsType)
{
	FString FileName;
	TMap<FString, FString>* Settings = GetSettingsMap(SettingsType, &FileName);
	if (!Settings || !FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*SaveDirectory))
	{
		UE_LOG(LogStalkerSettings, Warning, TEXT("Cannot initialize settings for %s"), *FileName);
		return;
	}

	Settings->Empty();
	TArray<FString> LoadedSettings;
	const FString Path = FPaths::ConvertRelativePathToFull(SaveDirectory / FileName);
	if (!FFileHelper::LoadFileToStringArray(LoadedSettings, *Path))
	{
		if (SettingsType == ESettingsType::Server)
		{
			UE_LOG(LogStalkerSettings, Warning, TEXT("Cannot read server config %s, using defaults"), *Path);
		}
		else
		{
			UE_LOG(LogStalkerSettings, Verbose, TEXT("Using defaults for %s"), *Path);
		}
		return;
	}
	UE_LOG(LogStalkerSettings, Log, TEXT("Loaded %s"), *Path);

	for (const FString& Line : LoadedSettings)
	{
		FString Setting;
		if (!Line.Split(TEXT("#"), &Setting, nullptr))
		{
			Setting = Line;
		}
		Setting.TrimStartAndEndInline();

		FString Key;
		FString Value;
		if (Setting.IsEmpty() || !Setting.Split(TEXT("="), &Key, &Value))
		{
			continue;
		}

		Key.TrimStartAndEndInline();
		Value.TrimStartAndEndInline();
		if (!Key.IsEmpty())
		{
			PutStringSettingValue(SettingsType, Key, Value);
		}
	}
}

void UStalkerMPGameInstance::SaveSettings(ESettingsType SettingsType)
{
	FString FileName;
	const TMap<FString, FString>* Settings = GetSettingsMap(SettingsType, &FileName);
	if (!Settings || !FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*SaveDirectory))
	{
		UE_LOG(LogStalkerSettings, Warning, TEXT("Cannot prepare to save %s"), *FileName);
		return;
	}

	TArray<FString> LinesToSave;
	for (const TPair<FString, FString>& Pair : *Settings)
	{
		if (!Pair.Key.IsEmpty() && !Pair.Value.IsEmpty())
		{
			LinesToSave.Add(Pair.Key + "=" + Pair.Value);
		}
	}

	const FString Path = FPaths::ConvertRelativePathToFull(SaveDirectory / FileName);
	if (!FFileHelper::SaveStringArrayToFile(LinesToSave, *Path))
	{
		UE_LOG(LogStalkerSettings, Warning, TEXT("Failed to save %s"), *Path);
	}
}

float UStalkerMPGameInstance::GetFloatSettingValue(ESettingsType SettingsType, FString Key, float Fallback)
{
	FString Value = GetStringSettingValue(SettingsType, Key, "");
	if (Value.IsNumeric())
	{
		return FCString::Atof(*Value);
	}
	else
	{
		return Fallback;
	}
}

int UStalkerMPGameInstance::GetIntSettingValue(ESettingsType SettingsType, FString Key, int Fallback)
{
	FString Value = GetStringSettingValue(SettingsType, Key, "");
	if (Value.IsNumeric())
	{
		return FCString::Atoi(*Value);
	}
	else
	{
		return Fallback;
	}
}

FString UStalkerMPGameInstance::GetStringSettingValue(ESettingsType SettingsType, FString Key, FString Fallback)
{
	const TMap<FString, FString>* Settings = GetSettingsMap(SettingsType);
	const FString* Value = Settings ? Settings->Find(Key) : nullptr;
	return Value ? *Value : Fallback;
}

void UStalkerMPGameInstance::RemoveSetting(ESettingsType SettingsType, FString Key)
{
	if (TMap<FString, FString>* Settings = GetSettingsMap(SettingsType))
	{
		Settings->Remove(Key);
	}
}

void UStalkerMPGameInstance::PutFloatSettingValue(ESettingsType SettingsType, FString Key, float Value)
{
	if (PutSettingValue(SettingsType, Key, FString::SanitizeFloat(Value)))
	{
		OnFloatSettingValueUpdatedDelegate.Broadcast(Key, Value);
	}
}

void UStalkerMPGameInstance::PutIntSettingValue(ESettingsType SettingsType, FString Key, int Value)
{
	if (PutSettingValue(SettingsType, Key, FString::FromInt(Value)))
	{
		OnIntSettingValueUpdatedDelegate.Broadcast(Key, Value);
	}
}

void UStalkerMPGameInstance::PutStringSettingValue(ESettingsType SettingsType, FString Key, FString Value)
{
	if (PutSettingValue(SettingsType, Key, Value))
	{
		OnStringSettingValueUpdatedDelegate.Broadcast(Key, Value);
	}
}

bool UStalkerMPGameInstance::PutSettingValue(ESettingsType SettingsType, FString Key, FString Value)
{
	TMap<FString, FString>* Settings = GetSettingsMap(SettingsType);
	if (!Settings)
	{
		return false;
	}

	if (const FString* Current = Settings->Find(Key); Current && Current->Equals(Value, ESearchCase::CaseSensitive))
	{
		return false;
	}
	Settings->Add(MoveTemp(Key), MoveTemp(Value));
	return true;
}

FString UStalkerMPGameInstance::GetGameVersion()
{
	FString ProjectVersion;
	GConfig->GetString(
		TEXT("/Script/EngineSettings.GeneralProjectSettings"),
		TEXT("ProjectVersion"),
		ProjectVersion,
		GGameIni
	);
	return ProjectVersion;
}

int32 UStalkerMPGameInstance::GetServerMaxPlayers()
{
	return GetIntSettingValue(ESettingsType::Server, MAX_PLAYERS_SETTING_KEY, DEFAULT_MAX_PLAYERS);
}
