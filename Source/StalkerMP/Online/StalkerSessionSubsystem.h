#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnlineSessionSettings.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "StalkerSessionSubsystem.generated.h"

class UNetDriver;
class UServerData;

// One online session per game instance. Travel replaces the world, not the session.
UCLASS()
class STALKERMP_API UStalkerSessionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	void PublishServer(const FString& GameMode, const FString& MapName);
	void FindServers();
	void CancelFindServers();
	void JoinServer(const FString& SessionId);
	void DisconnectFromServer();

	DECLARE_MULTICAST_DELEGATE_OneParam(FOnSessionsFound, const TArray<UServerData*>&);
	DECLARE_MULTICAST_DELEGATE_OneParam(FOnSessionFindCanceled, bool);
	DECLARE_MULTICAST_DELEGATE_TwoParams(FOnSessionJoinComplete, const FString&, EOnJoinSessionCompleteResult::Type);
	DECLARE_MULTICAST_DELEGATE_TwoParams(FOnNetworkFailure, ENetworkFailure::Type, FString);

	FOnSessionsFound OnSessionsFound;
	FOnSessionFindCanceled OnSessionFindCanceled;
	FOnSessionJoinComplete OnSessionJoinComplete;
	FOnNetworkFailure OnNetworkFailure;

private:
	bool ResolveSessions();
	void HandleNetworkFailure(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type FailureType, const FString& Error);
	void HandlePublishComplete(FName SessionName, bool bSuccessful);
	void HandleFindComplete(bool bSuccessful);
	void HandleCancelComplete(bool bSuccessful);
	void HandleDestroyComplete(FName SessionName, bool bSuccessful);
	void StartJoin();
	void HandleJoinComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);

	IOnlineSessionPtr Sessions;
	TSharedPtr<FOnlineSessionSearch> Search;
	TOptional<FOnlineSessionSearchResult> PendingJoin;
	FDelegateHandle NetworkFailureHandle;
	FDelegateHandle CreateHandle;
	FDelegateHandle UpdateHandle;
	FDelegateHandle FindHandle;
	FDelegateHandle CancelHandle;
	FDelegateHandle DestroyHandle;
	FDelegateHandle JoinHandle;
	bool bLAN = false;
};
