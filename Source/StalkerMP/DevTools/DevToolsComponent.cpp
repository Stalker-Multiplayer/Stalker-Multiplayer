#include "DevToolsComponent.h"

#include "DevToolsPanel.h"
#include "StalkerMP/GameModes/BaseGameMode.h"
#include "StalkerMP/GameModes/BaseGameState.h"
#include "StalkerMP/GameModes/BasePlayerController.h"
#include "StalkerMP/Input/StalkerInputConfig.h"
#include "StalkerMP/Levels/WeatherActor.h"
#include "StalkerMP/WorldEvents/ZoneBlowoutComponent.h"
#include "StalkerMP/WorldEvents/ZoneYardActor.h"
#include "StalkerMP/StalkerMP.h"
#include "Components/InputComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"

bool UDevToolsComponent::CanUse(APlayerController* Player)
{
#if UE_BUILD_SHIPPING
	return false;
#else
	return IsValid(Player) && Player->HasAuthority() && Player->GetNetMode() == NM_DedicatedServer
		&& FParse::Param(FCommandLine::Get(), TEXT("DevTools"))
		&& Player->GetPlayerNetworkAddress() == TEXT("127.0.0.1");
#endif
}

void UDevToolsComponent::GrantTo(APlayerController* Player)
{
	if (CanUse(Player) && !Player->FindComponentByClass<UDevToolsComponent>())
	{
		UDevToolsComponent* Tools = NewObject<UDevToolsComponent>(Player);
		Tools->SetIsReplicated(true);
		Tools->RegisterComponent();
		UE_LOG(LogStalkerPlayer, Log, TEXT("DevTools granted to %s"), *Player->GetName());
	}
}

void UDevToolsComponent::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_Client)
	{
		BindInput(GetOwner()->InputComponent);
	}
}

void UDevToolsComponent::BindInput(UInputComponent* Input)
{
	if (!Input || BoundInput.Get() == Input)
	{
		return;
	}

	const UStalkerInputConfig* InputConfig = UStalkerInputConfig::Get();
	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(Input);
	if (!InputConfig || !EnhancedInput || !InputConfig->IA_ToggleDevTools)
	{
		return;
	}

	if (APlayerController* PC = Cast<APlayerController>(GetOwner()))
	{
		if (ULocalPlayer* LocalPlayer = PC->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
			{
				if (InputConfig->IMC_DevTools && !Subsystem->HasMappingContext(InputConfig->IMC_DevTools))
				{
					Subsystem->AddMappingContext(InputConfig->IMC_DevTools, UStalkerInputConfig::PriorityDevTools);
					bDevToolsContextAdded = true;
				}
			}
		}
	}

	BoundInput = Input;
	EnhancedInput->BindAction(InputConfig->IA_ToggleDevTools, ETriggerEvent::Started, this, &UDevToolsComponent::ToggleMenu);
	UE_LOG(LogStalkerPlayer, Log, TEXT("DevTools ready on P"));
}

void UDevToolsComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (bDevToolsContextAdded)
	{
		if (APlayerController* PC = Cast<APlayerController>(GetOwner()))
		{
			if (ULocalPlayer* LocalPlayer = PC->GetLocalPlayer())
			{
				if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
				{
					if (const UStalkerInputConfig* InputConfig = UStalkerInputConfig::Get(); InputConfig && InputConfig->IMC_DevTools)
					{
						Subsystem->RemoveMappingContext(InputConfig->IMC_DevTools);
					}
				}
			}
		}
		bDevToolsContextAdded = false;
	}

	if (Menu)
	{
		if (GEngine && GEngine->GameViewport)
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(Menu.ToSharedRef());
		}
		Menu.Reset();
	}
	Super::EndPlay(Reason);
}

bool UDevToolsComponent::IsMenuVisible() const
{
	return Menu.IsValid() && Menu->GetVisibility() == EVisibility::Visible;
}

void UDevToolsComponent::HideMenu()
{
	if (IsMenuVisible())
	{
		Menu->SetVisibility(EVisibility::Collapsed);
		CastChecked<ABasePlayerController>(GetOwner())->UpdateMouseControl();
	}
}

void UDevToolsComponent::ToggleMenu()
{
	if (IsMenuVisible())
	{
		HideMenu();
		return;
	}

	ABasePlayerController* PC = CastChecked<ABasePlayerController>(GetOwner());
	if (!Menu)
	{
		Menu = SNew(SDevToolsPanel).Tools(this);
		if (!Menu.IsValid() || !GEngine || !GEngine->GameViewport) { Menu.Reset(); return; }
		GEngine->GameViewport->AddViewportWidgetContent(Menu.ToSharedRef(), 25);
	}
	Menu->SetVisibility(EVisibility::Visible);
	PC->SetMouseVisible(true);
	FSlateApplication::Get().SetKeyboardFocus(Menu.ToSharedRef(), EFocusCause::SetDirectly);
	UE_LOG(LogStalkerPlayer, Log, TEXT("DevTools menu opened"));
}

void UDevToolsComponent::Server_Respawn_Implementation(FTransform Camera, bool bSpectator)
{
	ABasePlayerController* PC = Cast<ABasePlayerController>(GetOwner());
	ABaseGameMode* Mode = GetWorld()->GetAuthGameMode<ABaseGameMode>();
	if (!Mode || !CanUse(PC) || Camera.ContainsNaN()) { return; }

	// Only the server selects a pawn class. Keep the existing pawn if spawning fails.
	UClass* Class = bSpectator ? LoadClass<APawn>(nullptr, TEXT("/Game/Pawns/Spectator/SpectatorBP.SpectatorBP_C"))
		: Mode->GetDefaultPawnClassForController(PC);
	Mode->RespawnAsPawn(PC, Class, Camera, true, true);
}

AWeatherActor* UDevToolsComponent::GetAuthorizedWeather() const
{
	if (!CanUse(Cast<APlayerController>(GetOwner()))) { return nullptr; }
	return Cast<AWeatherActor>(UGameplayStatics::GetActorOfClass(this, AWeatherActor::StaticClass()));
}

void UDevToolsComponent::Server_ChangeTime_Implementation(FTimecode Time, int32 Seconds, bool bRelative)
{
	if (AWeatherActor* Weather = GetAuthorizedWeather())
	{
		Seconds = FMath::Clamp(Seconds, 0, 86400);
		if (bRelative) { Weather->AddTime(Time, Seconds); }
		else { Weather->SetTimeOfDay(Time, Seconds, false); }
	}
}

void UDevToolsComponent::Server_SetAllowedWeathers_Implementation(const TArray<FString>& Types)
{
	if (AWeatherActor* Weather = GetAuthorizedWeather())
	{
		Weather->SetAllowedWeathers(Types);
	}
}

void UDevToolsComponent::Server_OverrideWeather_Implementation(const FString& Type, FTimecode Start,
	FTimecode FullStart, FTimecode FullEnd, FTimecode End, bool bSpecial)
{
	AWeatherActor* Weather = GetAuthorizedWeather();
	if (!Weather) { return; }
	if (bSpecial && Weather->GetSpecialWeathersTypes().Contains(Type))
	{
		Weather->OverrideWeatherSpecial(Type, Start, FullStart, FullEnd, End);
	}
	else if (!bSpecial && Weather->GetNormalWeatherTypes().Contains(Type))
	{
		Weather->OverrideWeatherNormal({Type, Type}, Start, {FullStart, FullEnd}, End, true);
	}
}

void UDevToolsComponent::Server_TriggerBlowout_Implementation()
{
	if (!CanUse(Cast<APlayerController>(GetOwner()))) { return; }
	if (ABaseGameState* GameState = GetWorld()->GetGameState<ABaseGameState>())
	{
		if (UZoneBlowoutComponent* Blowout = GameState->GetBlowoutComponent())
		{
			Blowout->TriggerBlowoutNow();
		}
	}
}

void UDevToolsComponent::Server_AdvanceBlowoutPhase_Implementation()
{
	if (!CanUse(Cast<APlayerController>(GetOwner()))) { return; }
	if (ABaseGameState* GameState = GetWorld()->GetGameState<ABaseGameState>())
	{
		if (UZoneBlowoutComponent* Blowout = GameState->GetBlowoutComponent())
		{
			Blowout->AdvancePhaseNow();
		}
	}
}

void UDevToolsComponent::Server_SpawnTestActor_Implementation(const FString& BlueprintAssetPath, float ForwardDistance)
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!CanUse(PC)) { return; }

	const bool bAllowedPrefix =
		BlueprintAssetPath.StartsWith(TEXT("/Game/Hazards/")) ||
		BlueprintAssetPath.StartsWith(TEXT("/Game/Items/")) ||
		BlueprintAssetPath.StartsWith(TEXT("/Game/NPC/"));
	if (!bAllowedPrefix)
	{
		UE_LOG(LogStalkerPlayer, Warning, TEXT("DevTools rejected spawn path: %s"), *BlueprintAssetPath);
		return;
	}

	const FString ClassPath = BlueprintAssetPath.EndsWith(TEXT("_C"))
		? BlueprintAssetPath
		: (BlueprintAssetPath + TEXT(".") + FPackageName::GetShortName(BlueprintAssetPath) + TEXT("_C"));

	UClass* SpawnClass = LoadClass<AActor>(nullptr, *ClassPath);
	if (!SpawnClass)
	{
		UE_LOG(LogStalkerPlayer, Warning, TEXT("DevTools failed to load class: %s"), *ClassPath);
		return;
	}

	APawn* Pawn = PC->GetPawn();
	if (!IsValid(Pawn)) { return; }

	const float ClampedDist = FMath::Clamp(ForwardDistance, 50.f, 2000.f);
	const FVector SpawnLoc = Pawn->GetActorLocation() + Pawn->GetActorForwardVector() * ClampedDist + FVector(0.f, 0.f, 30.f);
	const FRotator SpawnRot = Pawn->GetActorRotation();

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	AActor* Spawned = GetWorld()->SpawnActor<AActor>(SpawnClass, SpawnLoc, SpawnRot, Params);
	UE_LOG(LogStalkerPlayer, Log, TEXT("DevTools spawned %s -> %s"), *ClassPath, Spawned ? *Spawned->GetName() : TEXT("FAILED"));
}

FString UDevToolsComponent::GetWorldEventStatusText() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return TEXT("Blowout: unavailable");
	}

	FString Status;
	if (const ABaseGameState* GameState = World->GetGameState<ABaseGameState>())
	{
		if (const UZoneBlowoutComponent* Blowout = GameState->GetBlowoutComponent())
		{
			const FString PhaseName = StaticEnum<EZoneBlowoutPhase>()->GetNameStringByValue(static_cast<int64>(Blowout->GetCurrentPhase()));
			Status = FString::Printf(TEXT("Blowout: %s | Event: %d | Remaining: %.1fs"),
				*PhaseName, Blowout->GetEventNumber(), Blowout->GetRemainingPhaseTime());
		}
	}

	if (Status.IsEmpty())
	{
		Status = TEXT("Blowout: missing component");
	}

	if (const AZoneYardActor* Yard = Cast<AZoneYardActor>(UGameplayStatics::GetActorOfClass(this, AZoneYardActor::StaticClass())))
	{
		Status += FString::Printf(TEXT(" | Yard Variant: %d"), Yard->GetActiveVariantIndex());
	}
	else
	{
		Status += TEXT(" | Yard Variant: none");
	}

	return Status;
}
