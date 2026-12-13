// Fill out your copyright notice in the Description page of Project Settings.

#include "StalkerMPGameInstance.h"
#include "StalkerMP.h"
#include "Misc/Paths.h"
#include "DataClasses/ServerData.h"
#include "Public/Interfaces/OnlineSessionInterface.h"
#include "Public/OnlineSubsystem.h"
#include "Public/OnlineSessionSettings.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformFilemanager.h"
#include "Misc/FileHelper.h"
#include "Engine/LocalPlayer.h"
#include "Engine.h"
#include "Kismet/KismetMathLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "OnlineSubsystemNames.h"


const FString UStalkerMPGameInstance::SERVER_NAME_SETTING_KEY = "ServerName";
const FString UStalkerMPGameInstance::DEFAULT_SERVER_NAME = "A StalkerMP server";
const FString UStalkerMPGameInstance::MAX_PLAYERS_SETTING_KEY = "MaxPlayers";
const int UStalkerMPGameInstance::DEFAULT_MAX_PLAYERS = 20;

FOnFloatSettingValueUpdatedDelegate UStalkerMPGameInstance::OnFloatSettingValueUpdatedDelegate = FOnFloatSettingValueUpdatedDelegate();
FOnIntSettingValueUpdatedDelegate UStalkerMPGameInstance::OnIntSettingValueUpdatedDelegate = FOnIntSettingValueUpdatedDelegate();
FOnStringSettingValueUpdatedDelegate UStalkerMPGameInstance::OnStringSettingValueUpdatedDelegate = FOnStringSettingValueUpdatedDelegate();

void UStalkerMPGameInstance::Init()
{
	Super::Init();

	LoadAllSettings();

	if (!IsDedicatedServerInstance())
	{
		InitOnlineSubsystem();
	}
}

void UStalkerMPGameInstance::Shutdown()
{
	DestroyOnlineSubsystem();

	Super::Shutdown();
}




// ######################################################################### User Settings #########################################################################

void UStalkerMPGameInstance::LoadAllSettings()
{
#if !UE_BUILD_SHIPPING
	// Let local test processes use separate copies of the configuration.
	SaveDirectory = ParseLaunchOption("SettingsDir", SaveDirectory);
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

	Settings->Add(Key, Value);
	return true;
}



// ######################################################################### Online Subsystem #########################################################################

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

void UStalkerMPGameInstance::InitOnlineSubsystem()
{
	if (UEngine* Engine = GetEngine())
	{
		OnNetworkFailureDelegateHandle = Engine->OnNetworkFailure().AddUObject(this, &UStalkerMPGameInstance::OnNetworkFailure);
	}

	IOnlineSubsystem* OnlineSub = IOnlineSubsystem::Get();
	IOnlineSessionPtr SessionInt = OnlineSub ? OnlineSub->GetSessionInterface() : nullptr;
	if (!SessionInt.IsValid())
	{
		return;
	}

	OnFindSessionsCompleteDelegateHandle = SessionInt->AddOnFindSessionsCompleteDelegate_Handle(
		FOnFindSessionsCompleteDelegate::CreateUObject(this, &UStalkerMPGameInstance::OnFindSessionsComplete));
	OnCancelFindSessionsCompleteDelegateHandle = SessionInt->AddOnCancelFindSessionsCompleteDelegate_Handle(
		FOnCancelFindSessionsCompleteDelegate::CreateUObject(this, &UStalkerMPGameInstance::OnCancelFindSessionsComplete));

	TWeakObjectPtr<UStalkerMPGameInstance> WeakThis(this);
	FOnJoinSessionCompleteDelegate OnJoinSessionCompleteDelegate = FOnJoinSessionCompleteDelegate::CreateLambda([WeakThis](FName SessionName, EOnJoinSessionCompleteResult::Type ResultType)
	{
		if (!WeakThis.IsValid())
		{
			return;
		}

		FString TravelURL;
		EOnSessionJoinResult Result = EOnSessionJoinResult::UnknownError;
		switch (ResultType)
		{
		case EOnJoinSessionCompleteResult::Success:
		case EOnJoinSessionCompleteResult::AlreadyInSession:
		{
			WeakThis->ConnectedSessionName = SessionName.ToString();
			IOnlineSubsystem* Subsystem = IOnlineSubsystem::Get();
			IOnlineSessionPtr Sessions = Subsystem ? Subsystem->GetSessionInterface() : nullptr;
			ULocalPlayer* LocalPlayer = WeakThis->GetNumLocalPlayers() > 0 ? WeakThis->GetLocalPlayerByIndex(0) : nullptr;
			if (Sessions.IsValid() && LocalPlayer && WeakThis->GetWorld() && LocalPlayer->GetPlayerController(WeakThis->GetWorld())
				&& Sessions->GetResolvedConnectString(SessionName, TravelURL))
			{
				Result = EOnSessionJoinResult::Success;
			}
			break;
		}
		case EOnJoinSessionCompleteResult::SessionIsFull:
			Result = EOnSessionJoinResult::SessionIsFull;
			break;
		case EOnJoinSessionCompleteResult::SessionDoesNotExist:
			Result = EOnSessionJoinResult::SessionDoesNotExist;
			break;
		case EOnJoinSessionCompleteResult::CouldNotRetrieveAddress:
			Result = EOnSessionJoinResult::CouldNotRetrieveAddress;
			break;
		default:
			break;
		}
		WeakThis->TriggerOnSessionJoinCompleteDelegates(TravelURL, Result);
	});
	OnJoinSessionCompleteDelegateHandle = SessionInt->AddOnJoinSessionCompleteDelegate_Handle(OnJoinSessionCompleteDelegate);
}

void UStalkerMPGameInstance::DestroyOnlineSubsystem()
{
	if (UEngine* Engine = GetEngine())
	{
		Engine->OnNetworkFailure().Remove(OnNetworkFailureDelegateHandle);
	}

	IOnlineSubsystem* OnlineSub = IOnlineSubsystem::Get();
	IOnlineSessionPtr SessionInt = OnlineSub ? OnlineSub->GetSessionInterface() : nullptr;
	if (SessionInt.IsValid())
	{
		SessionInt->ClearOnFindSessionsCompleteDelegate_Handle(OnFindSessionsCompleteDelegateHandle);
		SessionInt->ClearOnCancelFindSessionsCompleteDelegate_Handle(OnCancelFindSessionsCompleteDelegateHandle);
		SessionInt->ClearOnJoinSessionCompleteDelegate_Handle(OnJoinSessionCompleteDelegateHandle);
		SessionInt->ClearOnDestroySessionCompleteDelegate_Handle(OnDestroySessionCompleteDelegateHandle);

		if (IsDedicatedServerInstance() && !TheSessionName.IsEmpty())
		{
			const FName SessionName(*TheSessionName);
			TheSessionName.Empty();
			if (SessionInt->GetSessionState(SessionName) != EOnlineSessionState::Destroying)
			{
				SessionInt->DestroySession(SessionName);
			}
		}
	}
}

void UStalkerMPGameInstance::CreateSession()
{
	IOnlineSubsystem* OnlineSub = IOnlineSubsystem::Get();
	IOnlineSessionPtr SessionInt = OnlineSub ? OnlineSub->GetSessionInterface() : nullptr;
	if (!SessionInt.IsValid())
	{
		return;
	}

	int MaxPlayers = GetIntSettingValue(ESettingsType::Server, MAX_PLAYERS_SETTING_KEY, DEFAULT_MAX_PLAYERS);
	FString ServerName = GetStringSettingValue(ESettingsType::Server, SERVER_NAME_SETTING_KEY, DEFAULT_SERVER_NAME);

	FOnlineSessionSettings Settings;
	Settings.bIsDedicated = IsDedicatedServerInstance();
	Settings.NumPublicConnections = MaxPlayers;
	Settings.bShouldAdvertise = true;
	Settings.bAllowJoinInProgress = true;
	Settings.bIsLANMatch = OnlineSub->GetSubsystemName() == NULL_SUBSYSTEM;
	Settings.bUsesPresence = false;
	Settings.bAllowJoinViaPresence = false;

	int RandomInt = UKismetMathLibrary::RandomInteger(8999999) + 1000000;
	TheSessionName = "Session" + FString::FromInt(RandomInt);
	Settings.Set<FString>(TEXT("SessionName"), TheSessionName, EOnlineDataAdvertisementType::Type::ViaOnlineService);
	Settings.Set<FString>(TEXT("ServerName"), ServerName, EOnlineDataAdvertisementType::Type::ViaOnlineService);
	Settings.Set<FString>(TEXT("GameMode"), CurrentGameMode, EOnlineDataAdvertisementType::Type::ViaOnlineService);
	Settings.Set<FString>(TEXT("MapName"), CurrentMapName, EOnlineDataAdvertisementType::Type::ViaOnlineService);
	Settings.Set<FString>(TEXT("GameVersion"), GetGameVersion(), EOnlineDataAdvertisementType::Type::ViaOnlineService);

	if (!SessionInt->CreateSession(0, FName(*TheSessionName), Settings))
	{
		TheSessionName.Empty();
	}
}

void UStalkerMPGameInstance::UpdateSession(FString GameMode, FString MapName)
{
	CurrentGameMode = GameMode;
	CurrentMapName = MapName;
	if (TheSessionName.IsEmpty())
	{
		CreateSession();
		return;
	}

	IOnlineSubsystem* OnlineSub = IOnlineSubsystem::Get();
	IOnlineSessionPtr SessionInt = OnlineSub ? OnlineSub->GetSessionInterface() : nullptr;
	if (SessionInt.IsValid())
	{
		SessionInt->ClearOnDestroySessionCompleteDelegate_Handle(OnDestroySessionCompleteDelegateHandle);
		const FName SessionName(*TheSessionName);
		const EOnlineSessionState::Type State = SessionInt->GetSessionState(SessionName);
		if (State == EOnlineSessionState::NoSession)
		{
			CreateSession();
			return;
		}

		OnDestroySessionCompleteDelegateHandle = SessionInt->AddOnDestroySessionCompleteDelegate_Handle(
			FOnDestroySessionCompleteDelegate::CreateUObject(this, &UStalkerMPGameInstance::OnDestroySessionComplete));
		if (State != EOnlineSessionState::Destroying && !SessionInt->DestroySession(SessionName))
		{
			SessionInt->ClearOnDestroySessionCompleteDelegate_Handle(OnDestroySessionCompleteDelegateHandle);
		}
	}
}

void UStalkerMPGameInstance::OnDestroySessionComplete(FName SessionName, bool Successful)
{
	if (TheSessionName.IsEmpty() || SessionName != FName(*TheSessionName))
	{
		return;
	}

	IOnlineSubsystem* OnlineSub = IOnlineSubsystem::Get();
	IOnlineSessionPtr SessionInt = OnlineSub ? OnlineSub->GetSessionInterface() : nullptr;
	if (SessionInt.IsValid())
	{
		SessionInt->ClearOnDestroySessionCompleteDelegate_Handle(OnDestroySessionCompleteDelegateHandle);
	}
	if (Successful)
	{
		TheSessionName.Empty();
		CreateSession();
	}
}

void UStalkerMPGameInstance::FindServers()
{
	IOnlineSubsystem* OnlineSub = IOnlineSubsystem::Get();
	IOnlineSessionPtr SessionInt = OnlineSub ? OnlineSub->GetSessionInterface() : nullptr;
	if (!SessionInt.IsValid())
	{
		OnFindSessionsComplete(false);
		return;
	}

	OnlineSessionSearch = MakeShareable(new FOnlineSessionSearch());
	OnlineSessionSearch->bIsLanQuery = OnlineSub->GetSubsystemName() == NULL_SUBSYSTEM;
	OnlineSessionSearch->MaxSearchResults = 1000;

	SessionInt->FindSessions(0, OnlineSessionSearch.ToSharedRef());
}

void UStalkerMPGameInstance::OnFindSessionsComplete(bool Successful)
{
	if (Successful)
	{
		TArray<UServerData*> ServerDatas;

		if (OnlineSessionSearch.IsValid())
		{
			for (const FOnlineSessionSearchResult& SearchResult : OnlineSessionSearch->SearchResults)
			{
				FString ServerName;
				SearchResult.Session.SessionSettings.Get<FString>(TEXT("ServerName"), ServerName);
				FString GameMode;
				SearchResult.Session.SessionSettings.Get<FString>(TEXT("GameMode"), GameMode);
				FString MapName;
				SearchResult.Session.SessionSettings.Get<FString>(TEXT("MapName"), MapName);
				FString GameVersion;
				SearchResult.Session.SessionSettings.Get<FString>(TEXT("GameVersion"), GameVersion);

				if (!ServerName.IsEmpty() && !GameMode.IsEmpty() && !MapName.IsEmpty() && !GameVersion.IsEmpty())
				{
					UServerData* ServerData = NewObject<UServerData>();
					ServerData->SetSessionId(SearchResult.GetSessionIdStr());
					ServerData->SetServerName(ServerName);
					ServerData->SetPing(SearchResult.PingInMs);
					ServerData->SetPlayersCount(SearchResult.Session.SessionSettings.NumPublicConnections - SearchResult.Session.NumOpenPublicConnections);
					ServerData->SetMaxPlayersCount(SearchResult.Session.SessionSettings.NumPublicConnections);
					ServerData->SetGameMode(GameMode);
					ServerData->SetMapName(MapName);
					ServerData->SetGameVersion(GameVersion);

					ServerDatas.Add(ServerData);
				}
			}
		}

		TriggerOnSessionsFoundDelegates(ServerDatas);
	}
	else
	{
		TArray<UServerData*> ServerDatas;

		TriggerOnSessionsFoundDelegates(ServerDatas);
	}
}

void UStalkerMPGameInstance::OnCancelFindSessionsComplete(bool Successful)
{
	TriggerOnSessionFindCanceledDelegates(Successful);
}

/*void UStalkerMPGameInstance::OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type ResultType)
{
	//TriggerOnJoinServerCompleteDelegates(SessionName, ResultType);
}*/

void UStalkerMPGameInstance::OnNetworkFailure(UWorld * World, UNetDriver * NetDriver, ENetworkFailure::Type FailureType, const FString & ErrorString)
{
	TriggerOnNetworkFailureDelegates(FailureType, ErrorString);
}

void UStalkerMPGameInstance::JoinServer(FString SessionId)
{
	IOnlineSubsystem* OnlineSub = IOnlineSubsystem::Get();
	IOnlineSessionPtr SessionInt = OnlineSub ? OnlineSub->GetSessionInterface() : nullptr;
	if (!SessionInt.IsValid() || !OnlineSessionSearch.IsValid())
	{
		TriggerOnSessionJoinCompleteDelegates("", EOnSessionJoinResult::UnknownError);
		return;
	}

	for (const FOnlineSessionSearchResult& SearchResult : OnlineSessionSearch->SearchResults)
	{
		if (SearchResult.GetSessionIdStr().Equals(SessionId))
		{
			FString SessionName;
			if (!SearchResult.Session.SessionSettings.Get<FString>(TEXT("SessionName"), SessionName) || SessionName.IsEmpty())
			{
				break;
			}

			if (!ConnectedSessionName.IsEmpty())
			{
				DisconnectFromServer();
			}
			SessionInt->JoinSession(0, FName(*SessionName), SearchResult);
			return;
		}
	}
	TriggerOnSessionJoinCompleteDelegates("", EOnSessionJoinResult::SessionDoesNotExist);
}

void UStalkerMPGameInstance::CancelFindServers()
{
	IOnlineSubsystem* OnlineSub = IOnlineSubsystem::Get();
	IOnlineSessionPtr SessionInt = OnlineSub ? OnlineSub->GetSessionInterface() : nullptr;
	if (SessionInt.IsValid())
	{
		SessionInt->CancelFindSessions();
	}
	else
	{
		OnCancelFindSessionsComplete(false);
	}
}

void UStalkerMPGameInstance::DisconnectFromServer()
{
	IOnlineSubsystem* OnlineSub = IOnlineSubsystem::Get();
	IOnlineSessionPtr SessionInt = OnlineSub ? OnlineSub->GetSessionInterface() : nullptr;
	if (SessionInt.IsValid())
	{
		if (!ConnectedSessionName.IsEmpty())
		{
			SessionInt->DestroySession(FName(*ConnectedSessionName));
		}
		if (!TheSessionName.IsEmpty())
		{
			SessionInt->ClearOnDestroySessionCompleteDelegate_Handle(OnDestroySessionCompleteDelegateHandle);
			OnDestroySessionCompleteDelegateHandle.Reset();
			SessionInt->DestroySession(FName(*TheSessionName));
		}
	}

	ConnectedSessionName.Empty();
	TheSessionName.Empty();
}
