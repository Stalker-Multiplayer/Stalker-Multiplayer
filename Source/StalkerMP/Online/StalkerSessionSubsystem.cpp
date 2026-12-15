#include "StalkerSessionSubsystem.h"

#include "StalkerMP/DataClasses/ServerData.h"
#include "StalkerMP/StalkerMP.h"
#include "StalkerMP/StalkerMPGameInstance.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemNames.h"
#include "OnlineSubsystemUtils.h"

bool UStalkerSessionSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return Outer->IsA<UStalkerMPGameInstance>();
}

void UStalkerSessionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (GEngine && !GetGameInstance()->IsDedicatedServerInstance())
	{
		NetworkFailureHandle = GEngine->OnNetworkFailure().AddUObject(this, &UStalkerSessionSubsystem::HandleNetworkFailure);
	}
}

void UStalkerSessionSubsystem::Deinitialize()
{
	if (GEngine)
	{
		GEngine->OnNetworkFailure().Remove(NetworkFailureHandle);
	}
	if (Sessions.IsValid())
	{
		Sessions->ClearOnCreateSessionCompleteDelegate_Handle(CreateHandle);
		Sessions->ClearOnUpdateSessionCompleteDelegate_Handle(UpdateHandle);
		Sessions->ClearOnFindSessionsCompleteDelegate_Handle(FindHandle);
		Sessions->ClearOnCancelFindSessionsCompleteDelegate_Handle(CancelHandle);
		if (Search.IsValid() && Search->SearchState == EOnlineAsyncTaskState::InProgress)
		{
			Sessions->CancelFindSessions();
		}
		DisconnectFromServer();
		Sessions.Reset();
	}
	Search.Reset();
	Super::Deinitialize();
}

bool UStalkerSessionSubsystem::ResolveSessions()
{
	// Resolve lazily. During subsystem initialization the PIE world can still be missing.
	if (!Sessions.IsValid())
	{
		UWorld* World = GetGameInstance()->GetWorld();
		if (IOnlineSubsystem* OnlineSub = World ? Online::GetSubsystem(World) : nullptr)
		{
			Sessions = OnlineSub->GetSessionInterface();
			bLAN = OnlineSub->GetSubsystemName() == NULL_SUBSYSTEM;
		}
	}
	return Sessions.IsValid();
}

void UStalkerSessionSubsystem::HandleNetworkFailure(UWorld* World, UNetDriver* Driver,
	ENetworkFailure::Type FailureType, const FString& Error)
{
	UWorld* LocalWorld = GetGameInstance()->GetWorld();
	const FWorldContext* Pending = Driver && GEngine ? GEngine->GetWorldContextFromPendingNetGameNetDriver(Driver) : nullptr;
	const bool bConnecting = Pending && Pending->World() == LocalWorld;
	const bool bPlaying = LocalWorld && World == LocalWorld && (!Driver || Driver == LocalWorld->GetNetDriver());
	if (LocalWorld && (bConnecting || bPlaying))
	{
		DisconnectFromServer();
		OnNetworkFailure.Broadcast(FailureType, Error);
	}
}

void UStalkerSessionSubsystem::PublishServer(const FString& GameMode, const FString& MapName)
{
	if (!ResolveSessions())
	{
		UE_LOG(LogStalkerNetwork, Warning, TEXT("Cannot advertise %s without an online session interface"), *MapName);
		return;
	}
	if (CreateHandle.IsValid() || UpdateHandle.IsValid())
	{
		UE_LOG(LogStalkerNetwork, Warning, TEXT("Session publication already in progress for %s"), *MapName);
		return;
	}

	const auto* Existing = Sessions->GetSessionSettings(NAME_GameSession);
	FOnlineSessionSettings Settings = Existing ? *Existing : FOnlineSessionSettings();
	UStalkerMPGameInstance* Instance = CastChecked<UStalkerMPGameInstance>(GetGameInstance());
	Settings.bIsDedicated = Instance->IsDedicatedServerInstance();
	Settings.NumPublicConnections = Instance->GetServerMaxPlayers();
	Settings.bShouldAdvertise = true;
	Settings.bAllowJoinInProgress = true;
	Settings.bIsLANMatch = bLAN;
	Settings.bUsesPresence = false;
	Settings.bAllowJoinViaPresence = false;

	const FString ServerName = Instance->GetStringSettingValue(ESettingsType::Server,
		UStalkerMPGameInstance::SERVER_NAME_SETTING_KEY, UStalkerMPGameInstance::DEFAULT_SERVER_NAME);
	const auto Visibility = EOnlineDataAdvertisementType::ViaOnlineService;
	Settings.Set<FString>(TEXT("SessionName"), FName(NAME_GameSession).ToString(), Visibility);
	Settings.Set<FString>(TEXT("ServerName"), ServerName, Visibility);
	Settings.Set<FString>(TEXT("GameMode"), GameMode, Visibility);
	Settings.Set<FString>(TEXT("MapName"), MapName, Visibility);
	Settings.Set<FString>(TEXT("GameVersion"), UStalkerMPGameInstance::GetGameVersion(), Visibility);

	if (Existing)
	{
		UpdateHandle = Sessions->AddOnUpdateSessionCompleteDelegate_Handle(
			FOnUpdateSessionCompleteDelegate::CreateUObject(this, &UStalkerSessionSubsystem::HandlePublishComplete));
		if (!Sessions->UpdateSession(NAME_GameSession, Settings) && UpdateHandle.IsValid())
		{
			HandlePublishComplete(NAME_GameSession, false);
		}
	}
	else
	{
		CreateHandle = Sessions->AddOnCreateSessionCompleteDelegate_Handle(
			FOnCreateSessionCompleteDelegate::CreateUObject(this, &UStalkerSessionSubsystem::HandlePublishComplete));
		if (!Sessions->CreateSession(0, NAME_GameSession, Settings) && CreateHandle.IsValid())
		{
			HandlePublishComplete(NAME_GameSession, false);
		}
	}
}

void UStalkerSessionSubsystem::HandlePublishComplete(FName SessionName, bool bSuccessful)
{
	if (SessionName != NAME_GameSession)
	{
		return;
	}
	Sessions->ClearOnCreateSessionCompleteDelegate_Handle(CreateHandle);
	Sessions->ClearOnUpdateSessionCompleteDelegate_Handle(UpdateHandle);
	if (!bSuccessful)
	{
		UE_LOG(LogStalkerNetwork, Warning, TEXT("Failed to publish session %s"), *SessionName.ToString());
	}
}

void UStalkerSessionSubsystem::FindServers()
{
	if (FindHandle.IsValid() || CancelHandle.IsValid())
	{
		return;
	}
	if (!ResolveSessions())
	{
		OnSessionsFound.Broadcast(TArray<UServerData*>());
		return;
	}

	Search = MakeShared<FOnlineSessionSearch>();
	Search->bIsLanQuery = bLAN;
	Search->MaxSearchResults = 1000;
	FindHandle = Sessions->AddOnFindSessionsCompleteDelegate_Handle(
		FOnFindSessionsCompleteDelegate::CreateUObject(this, &UStalkerSessionSubsystem::HandleFindComplete));
	if (!Sessions->FindSessions(0, Search.ToSharedRef()) && FindHandle.IsValid())
	{
		HandleFindComplete(false);
	}
}

void UStalkerSessionSubsystem::HandleFindComplete(bool bSuccessful)
{
	Sessions->ClearOnFindSessionsCompleteDelegate_Handle(FindHandle);
	if (CancelHandle.IsValid())
	{
		HandleCancelComplete(true);
		return;
	}

	TArray<UServerData*> Servers;
	if (bSuccessful && Search.IsValid())
	{
		for (const FOnlineSessionSearchResult& Result : Search->SearchResults)
		{
			const FOnlineSessionSettings& Settings = Result.Session.SessionSettings;
			FString ServerName, GameMode, MapName, GameVersion;
			Settings.Get<FString>(TEXT("ServerName"), ServerName);
			Settings.Get<FString>(TEXT("GameMode"), GameMode);
			Settings.Get<FString>(TEXT("MapName"), MapName);
			Settings.Get<FString>(TEXT("GameVersion"), GameVersion);
			if (ServerName.IsEmpty() || GameMode.IsEmpty() || MapName.IsEmpty() || GameVersion.IsEmpty())
			{
				continue;
			}
			UServerData* Server = NewObject<UServerData>(this);
			Server->SetSessionId(Result.GetSessionIdStr());
			Server->SetServerName(ServerName);
			Server->SetPing(Result.PingInMs);
			Server->SetPlayersCount(Settings.NumPublicConnections - Result.Session.NumOpenPublicConnections);
			Server->SetMaxPlayersCount(Settings.NumPublicConnections);
			Server->SetGameMode(GameMode);
			Server->SetMapName(MapName);
			Server->SetGameVersion(GameVersion);
			Servers.Add(Server);
		}
	}
	OnSessionsFound.Broadcast(Servers);
}

void UStalkerSessionSubsystem::CancelFindServers()
{
	if (CancelHandle.IsValid())
	{
		return;
	}
	if (!FindHandle.IsValid())
	{
		OnSessionFindCanceled.Broadcast(false);
		return;
	}
	CancelHandle = Sessions->AddOnCancelFindSessionsCompleteDelegate_Handle(
		FOnCancelFindSessionsCompleteDelegate::CreateUObject(this, &UStalkerSessionSubsystem::HandleCancelComplete));
	if (!Sessions->CancelFindSessions() && CancelHandle.IsValid())
	{
		HandleCancelComplete(false);
	}
}

void UStalkerSessionSubsystem::HandleCancelComplete(bool bSuccessful)
{
	Sessions->ClearOnCancelFindSessionsCompleteDelegate_Handle(CancelHandle);
	if (bSuccessful)
	{
		Sessions->ClearOnFindSessionsCompleteDelegate_Handle(FindHandle);
		Search.Reset();
	}
	OnSessionFindCanceled.Broadcast(bSuccessful);
}

void UStalkerSessionSubsystem::JoinServer(const FString& SessionId)
{
	if (PendingJoin.IsSet())
	{
		return;
	}
	const FOnlineSessionSearchResult* Result = Search.IsValid() ? Search->SearchResults.FindByPredicate(
		[&SessionId](const FOnlineSessionSearchResult& Entry) { return Entry.GetSessionIdStr() == SessionId; }) : nullptr;
	if (!Result || !Sessions.IsValid())
	{
		OnSessionJoinComplete.Broadcast(FString(), EOnJoinSessionCompleteResult::SessionDoesNotExist);
		return;
	}

	PendingJoin = *Result;
	const EOnlineSessionState::Type State = Sessions->GetSessionState(NAME_GameSession);
	if (State == EOnlineSessionState::NoSession)
	{
		StartJoin();
		return;
	}
	// A previous connection owns the same local game session until destruction completes.
	DestroyHandle = Sessions->AddOnDestroySessionCompleteDelegate_Handle(
		FOnDestroySessionCompleteDelegate::CreateUObject(this, &UStalkerSessionSubsystem::HandleDestroyComplete));
	if (State != EOnlineSessionState::Destroying && !Sessions->DestroySession(NAME_GameSession) && DestroyHandle.IsValid())
	{
		HandleDestroyComplete(NAME_GameSession, false);
	}
}

void UStalkerSessionSubsystem::HandleDestroyComplete(FName SessionName, bool bSuccessful)
{
	if (SessionName != NAME_GameSession)
	{
		return;
	}
	Sessions->ClearOnDestroySessionCompleteDelegate_Handle(DestroyHandle);
	if (bSuccessful)
	{
		StartJoin();
	}
	else
	{
		PendingJoin.Reset();
		OnSessionJoinComplete.Broadcast(FString(), EOnJoinSessionCompleteResult::UnknownError);
	}
}

void UStalkerSessionSubsystem::StartJoin()
{
	JoinHandle = Sessions->AddOnJoinSessionCompleteDelegate_Handle(
		FOnJoinSessionCompleteDelegate::CreateUObject(this, &UStalkerSessionSubsystem::HandleJoinComplete));
	if (!Sessions->JoinSession(0, NAME_GameSession, PendingJoin.GetValue()) && JoinHandle.IsValid())
	{
		HandleJoinComplete(NAME_GameSession, EOnJoinSessionCompleteResult::UnknownError);
	}
}

void UStalkerSessionSubsystem::HandleJoinComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
	if (SessionName != NAME_GameSession)
	{
		return;
	}
	Sessions->ClearOnJoinSessionCompleteDelegate_Handle(JoinHandle);
	PendingJoin.Reset();
	FString URL;
	if (Result == EOnJoinSessionCompleteResult::Success || Result == EOnJoinSessionCompleteResult::AlreadyInSession)
	{
		if (!Sessions->GetResolvedConnectString(SessionName, URL) || URL.IsEmpty())
		{
			Result = EOnJoinSessionCompleteResult::CouldNotRetrieveAddress;
			DisconnectFromServer();
		}
	}
	OnSessionJoinComplete.Broadcast(URL, Result);
}

void UStalkerSessionSubsystem::DisconnectFromServer()
{
	if (!Sessions.IsValid())
	{
		return;
	}
	PendingJoin.Reset();
	Sessions->ClearOnJoinSessionCompleteDelegate_Handle(JoinHandle);
	Sessions->ClearOnDestroySessionCompleteDelegate_Handle(DestroyHandle);
	const EOnlineSessionState::Type State = Sessions->GetSessionState(NAME_GameSession);
	if (State != EOnlineSessionState::NoSession && State != EOnlineSessionState::Destroying)
	{
		Sessions->DestroySession(NAME_GameSession);
	}
}
