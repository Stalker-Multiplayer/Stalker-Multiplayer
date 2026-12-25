#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DevToolsComponent.generated.h"

class SDevToolsPanel;

// Created by the server on the owning controller only for local development sessions.
UCLASS()
class STALKERMP_API UDevToolsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	static void GrantTo(APlayerController* Player);
	void BindInput(UInputComponent* Input);
	bool IsMenuVisible() const;
	void HideMenu();

	UFUNCTION(Server, Reliable)
	void Server_Respawn(FTransform Camera, bool bSpectator);

	UFUNCTION(Server, Reliable)
	void Server_ChangeTime(FTimecode Time, int32 Seconds, bool bRelative);

	UFUNCTION(Server, Reliable)
	void Server_SetAllowedWeathers(const TArray<FString>& Types);

	UFUNCTION(Server, Reliable)
	void Server_OverrideWeather(const FString& Type, FTimecode Start, FTimecode FullStart, FTimecode FullEnd, FTimecode End, bool bSpecial);

	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "DevTools")
	void Server_TriggerBlowout();

	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "DevTools")
	void Server_AdvanceBlowoutPhase();

	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "DevTools")
	void Server_SpawnTestActor(const FString& BlueprintAssetPath, float ForwardDistance = 250.f);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "DevTools")
	FString GetWorldEventStatusText() const;

private:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	void ToggleMenu();
	static bool CanUse(APlayerController* Player);
	class AWeatherActor* GetAuthorizedWeather() const;

	TSharedPtr<SDevToolsPanel> Menu;

	TWeakObjectPtr<UInputComponent> BoundInput;
	bool bDevToolsContextAdded = false;
};
