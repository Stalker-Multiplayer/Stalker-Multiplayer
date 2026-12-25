// Fill out your copyright notice in the Description page of Project Settings.

#include "BasePlayerController.h"
#include "StalkerMP/DevTools/DevToolsComponent.h"

#include "StalkerMP/GameModes/BaseGameState.h"
#include "StalkerMP/UI/GameMenu/GameMenuUI.h"
#include "StalkerMP/UI/GameMenu/SettingsUI.h"
#include "StalkerMP/UI/GameUI.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "StalkerMP/Pawns/Spectator/Spectator.h"
#include "StalkerMP/Pawns/ZoomableCameraManager.h"
#include "StalkerMP/StalkerMPGameInstance.h"
#include "StalkerMP/Online/StalkerSessionSubsystem.h"
#include "StalkerMP/Settings/StalkerGameUserSettings.h"
#include "StalkerMP/Input/StalkerInputConfig.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "UserSettings/EnhancedInputUserSettings.h"

#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Components/InputComponent.h"
#include "GameFramework/PlayerState.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/CommonUIActionRouterBase.h"
#include "UnrealClient.h"


void ABasePlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalController())
	{
		InitializeEnhancedInput();
		ApplyInputConfig(IsMenuOrLobby());

		if (UStalkerMPGameInstance* Instance = GetGameInstance<UStalkerMPGameInstance>())
		{
			if (UStalkerSessionSubsystem* Sessions = Instance->GetSubsystem<UStalkerSessionSubsystem>())
			{
				Sessions->OnNetworkFailure.AddUObject(this, &ABasePlayerController::OnNetworkFailure);
			}
		}

		if (MasterSoundMix)
		{
			UGameplayStatics::PushSoundMixModifier(this, MasterSoundMix);
			bSoundMixActive = true;
		}

		if (UStalkerGameUserSettings* UserSettings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
		{
			UserSettings->OnVideoSettingsApplied.AddUObject(this, &ABasePlayerController::OnVideoSettingsApplied);
			UserSettings->OnPlayerSettingsChanged.AddUObject(this, &ABasePlayerController::OnPlayerSettingsChanged);
			OnPlayerSettingsChanged(*UserSettings);
			UserSettings->SetMenuOrLobbyFPSCapActive(IsMenuOrLobby());
			UserSettings->ApplyAllSettings(GetWorld(), true, false);
		}

		GameMenuUI = GameMenuUIClass ? CreateWidget<UGameMenuUI>(this, GameMenuUIClass) : nullptr;
		if (GameMenuUI)
		{
			GameMenuUI->SetPlayerController(this);
			GameMenuUI->AddToViewport(GAME_MENU_ZORDER);
			GameMenuUI->SetVisibility(ESlateVisibility::Collapsed);
		}

		SettingsUI = SettingsUIClass ? CreateWidget<USettingsUI>(this, SettingsUIClass) : nullptr;
		if (SettingsUI)
		{
			SettingsUI->SetPlayerController(this);
			SettingsUI->AddToViewport(SETTINGS_ZORDER);
			SettingsUI->SetVisibility(ESlateVisibility::Collapsed);
		}

		if (BaseGameUIClass)
		{
			GetWorld()->GameStateSetEvent.AddUObject(this, &ABasePlayerController::BindGameState);
			BindGameState(GetWorld()->GetGameState());
		}
	}

	if (GetNetMode() != NM_DedicatedServer)
	{
		bPresentationEnabled = true;
		OnPossessedPawnChanged.AddUniqueDynamic(this, &ABasePlayerController::HandlePossessedPawnChanged);
		RefreshPawnPresentation();
	}

}

void ABasePlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorld()->GameStateSetEvent.RemoveAll(this);
	BindGameState(nullptr);
	bPresentationEnabled = false;
	OnPossessedPawnChanged.RemoveDynamic(this, &ABasePlayerController::HandlePossessedPawnChanged);
	RefreshPawnPresentation();

	if (bSoundMixActive)
	{
		UGameplayStatics::PopSoundMixModifier(this, MasterSoundMix);
		bSoundMixActive = false;
	}
	if (IsLocalController())
	{
		RemoveAllInputMappingContexts();
		if (UStalkerGameUserSettings* UserSettings = UStalkerGameUserSettings::GetStalkerGameUserSettings())
		{
			UserSettings->OnVideoSettingsApplied.RemoveAll(this);
			UserSettings->OnPlayerSettingsChanged.RemoveAll(this);
		}
		if (UStalkerMPGameInstance* Instance = GetGameInstance<UStalkerMPGameInstance>())
		{
			if (UStalkerSessionSubsystem* Sessions = Instance->GetSubsystem<UStalkerSessionSubsystem>())
			{
				Sessions->OnNetworkFailure.RemoveAll(this);
			}
		}
	}


	if (GameMenuUI)
	{
		GameMenuUI->RemoveFromParent();
		GameMenuUI = nullptr;
	}

	if (SettingsUI)
	{
		SettingsUI->RemoveFromParent();
		SettingsUI = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

void ABasePlayerController::ReceivedPlayer()
{
	Super::ReceivedPlayer();
	InitializeEnhancedInput();
	RefreshPawnPresentation();
}

void ABasePlayerController::AcknowledgePossession(APawn* P)
{
	Super::AcknowledgePossession(P);
	RefreshInputMappingContexts();
}

void ABasePlayerController::OnRep_Pawn()
{
	Super::OnRep_Pawn();
	RefreshInputMappingContexts();
}

void ABasePlayerController::HandlePossessedPawnChanged(APawn* PreviousPawn, APawn* NewPawn)
{
	// Always reconcile current state. A late notification is not an instruction to rebind an old pawn.
	RefreshInputMappingContexts();
	RefreshPawnPresentation();
}

void ABasePlayerController::RefreshPawnPresentation()
{
	APlayerCharacter* Desired = bPresentationEnabled && IsLocalController() && GetLocalPlayer()
		? Cast<APlayerCharacter>(GetPawn()) : nullptr;
	if (!IsValid(Desired) || Desired->GetController() != this || !Desired->bReadyForPresentation)
	{
		Desired = nullptr;
	}

	if (PresentedCharacter.Get() == Desired && !PresentedCharacter.IsStale())
	{
		return;
	}

	if (APlayerCharacter* Previous = PresentedCharacter.Get();
		Previous && (!Previous->PresentationController.IsValid() || Previous->PresentationController.Get() == this))
	{
		Previous->DetachLocalPresentation();
	}
	PresentedCharacter = Desired;
	if (AZoomableCameraManager* Camera = Cast<AZoomableCameraManager>(PlayerCameraManager))
	{
		Camera->SetZoomScale(1.f);
	}
	if (Desired)
	{
		Desired->AttachLocalPresentation(this);
	}
	if (bPresentationEnabled)
	{
		UpdateMouseControl();
	}
}

// Called to bind functionality to input
void ABasePlayerController::InitInputSystem()
{
	Super::InitInputSystem();
	InitializeEnhancedInput();
}

const UStalkerInputConfig* ABasePlayerController::GetInputConfig() const
{
	return UStalkerInputConfig::Get();
}

UEnhancedInputUserSettings* ABasePlayerController::GetEnhancedInputUserSettings() const
{
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	if (!LocalPlayer)
	{
		return nullptr;
	}
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
	{
		return Subsystem->GetUserSettings();
	}
	return nullptr;
}

void ABasePlayerController::InitializeEnhancedInput()
{
	if (!IsLocalController())
	{
		return;
	}

	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	const UStalkerInputConfig* InputConfig = GetInputConfig();
	if (!LocalPlayer || !InputConfig)
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
	if (!Subsystem)
	{
		return;
	}

	if (UEnhancedInputUserSettings* InputUserSettings = Subsystem->GetUserSettings())
	{
		InputConfig->RegisterUserSettingsContexts(*InputUserSettings);

		UStalkerMPGameInstance* LegacySettings = GetGameInstance<UStalkerMPGameInstance>();
		UStalkerGameUserSettings* GameSettings = UStalkerGameUserSettings::GetStalkerGameUserSettings();
		if (LegacySettings && GameSettings && !GameSettings->HasMigratedLegacyControlsCfg())
		{
			const bool bSaveToDisk = !LegacySettings->IsUsingCustomSettingsDir();
			UStalkerInputConfig::ImportLegacyControlsCfg(*InputUserSettings, *LegacySettings, bSaveToDisk);
			GameSettings->MarkLegacyControlsCfgMigrated(bSaveToDisk);
		}
	}

	if (InputConfig->IMC_Core && !Subsystem->HasMappingContext(InputConfig->IMC_Core))
	{
		Subsystem->AddMappingContext(InputConfig->IMC_Core, UStalkerInputConfig::PriorityCore);
	}

	RefreshInputMappingContexts();
}

void ABasePlayerController::RefreshInputMappingContexts()
{
	if (!IsLocalController())
	{
		return;
	}

	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	const UStalkerInputConfig* InputConfig = GetInputConfig();
	if (!LocalPlayer || !InputConfig)
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
	if (!Subsystem)
	{
		return;
	}

	auto SyncContext = [Subsystem](const UInputMappingContext* Context, bool bShouldBeActive, int32 Priority)
	{
		if (!Context)
		{
			return;
		}
		const bool bIsActive = Subsystem->HasMappingContext(Context);
		if (bShouldBeActive && !bIsActive)
		{
			Subsystem->AddMappingContext(Context, Priority);
		}
		else if (!bShouldBeActive && bIsActive)
		{
			Subsystem->RemoveMappingContext(Context);
		}
	};

	APawn* CurrentPawn = GetPawn();
	const bool bIsCharacter = IsValid(Cast<APlayerCharacter>(CurrentPawn));
	const bool bIsSpectator = IsValid(Cast<ASpectator>(CurrentPawn));
	const bool bHasMovementPawn = bIsCharacter || bIsSpectator;

	SyncContext(InputConfig->IMC_Movement, bHasMovementPawn, UStalkerInputConfig::PriorityMovement);
	SyncContext(InputConfig->IMC_Character, bIsCharacter, UStalkerInputConfig::PriorityPawn);
	SyncContext(InputConfig->IMC_Spectator, bIsSpectator, UStalkerInputConfig::PriorityPawn);
}

void ABasePlayerController::RemoveAllInputMappingContexts()
{
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	const UStalkerInputConfig* InputConfig = GetInputConfig();
	if (!LocalPlayer || !InputConfig)
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
	{
		const UInputMappingContext* Contexts[] = {
			InputConfig->IMC_Core,
			InputConfig->IMC_Movement,
			InputConfig->IMC_Character,
			InputConfig->IMC_Spectator
		};
		for (const UInputMappingContext* Context : Contexts)
		{
			if (Context && Subsystem->HasMappingContext(Context))
			{
				Subsystem->RemoveMappingContext(Context);
			}
		}
	}
}

void ABasePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (IsLocalController())
	{
		const UStalkerInputConfig* InputConfig = GetInputConfig();
		if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent))
		{
			if (InputConfig)
			{
				if (InputConfig->IA_Menu)
				{
					EnhancedInput->BindAction(InputConfig->IA_Menu, ETriggerEvent::Started, this, &ABasePlayerController::OnMenuButtonPressed);
				}
				if (InputConfig->IA_MouseWheelUp)
				{
					EnhancedInput->BindAction(InputConfig->IA_MouseWheelUp, ETriggerEvent::Started, this, &ABasePlayerController::OnMouseWheelUp);
				}
				if (InputConfig->IA_MouseWheelDown)
				{
					EnhancedInput->BindAction(InputConfig->IA_MouseWheelDown, ETriggerEvent::Started, this, &ABasePlayerController::OnMouseWheelDown);
				}
				if (InputConfig->IA_ToggleMap)
				{
					EnhancedInput->BindAction(InputConfig->IA_ToggleMap, ETriggerEvent::Started, this, &ABasePlayerController::ToggleMapUI);
				}
			}
		}
		if (UDevToolsComponent* Tools = FindComponentByClass<UDevToolsComponent>())
		{
			Tools->BindInput(InputComponent);
		}
	}
}

void ABasePlayerController::BindGameState(AGameStateBase* State)
{
	if (ObservedGameState.IsValid())
	{
		ObservedGameState->OnMapDataChanged.RemoveAll(this);
	}
	ObservedGameState = Cast<ABaseGameState>(State);
	if (ObservedGameState.IsValid())
	{
		ObservedGameState->OnMapDataChanged.AddUObject(this, &ABasePlayerController::RefreshGameUI);
	}
	RefreshGameUI();
}

void ABasePlayerController::RefreshGameUI()
{
	if (!ObservedGameState.IsValid() || !ObservedGameState->GetMapData())
	{
		if (IsValid(BaseGameUI))
		{
			BaseGameUI->RemoveFromParent();
			BaseGameUI = nullptr;
		}
		return;
	}

	if (BaseGameUIClass && !IsValid(BaseGameUI))
	{
		BaseGameUI = CreateWidget<UGameUI>(this, BaseGameUIClass);
		if (BaseGameUI)
		{
			BaseGameUI->AddToViewport(BASE_GAME_UI_ZORDER);
			BaseGameUI->SetPlayerController(this);
		}
	}
}

void ABasePlayerController::OnNetworkFailure(ENetworkFailure::Type FailureType, FString ErrorString)
{
	UGameplayStatics::OpenLevel(GetWorld(), "MainMenu");
}

void ABasePlayerController::NotifyPlayerDeath(APlayerCharacter& Victim, AController* InstigatedBy)
{
	if (!HasAuthority() || (InstigatedBy != this && Victim.GetController() != this))
	{
		return;
	}

	FString KillerName;
	if (InstigatedBy && InstigatedBy->PlayerState)
	{
		KillerName = InstigatedBy->PlayerState->GetPlayerName();
	}

	Client_OnPlayerDied(Victim.GetPlayerName(), KillerName, InstigatedBy == this, Victim.GetController() == this);
}

void ABasePlayerController::Client_OnPlayerDied_Implementation(const FString &PlayerName, const FString &KillerName, bool KilledByMe, bool MeDied)
{
	if (BaseGameUI)
	{
		if (KilledByMe || MeDied)
		{
			BaseGameUI->OnPlayerDied(PlayerName, KillerName, KilledByMe, MeDied);
		}
	}
}

void ABasePlayerController::OnPlayerSettingsChanged(const UStalkerGameUserSettings& PlayerSettings)
{
	UGameplayStatics::SetSoundMixClassOverride(GetWorld(), MasterSoundMix, MasterSoundClass, PlayerSettings.GetMasterVolume(), 1, 0, true);
	UGameplayStatics::SetSoundMixClassOverride(GetWorld(), MasterSoundMix, GameSoundClass, PlayerSettings.GetGameVolume(), 1, 0, true);
	UGameplayStatics::SetSoundMixClassOverride(GetWorld(), MasterSoundMix, MusicSoundClass, PlayerSettings.GetMusicVolume(), 1, 0, true);
	SetHorizontalSensitivity(PlayerSettings.GetHorizontalSensitivity());
	SetVerticalSensitivity(PlayerSettings.GetVerticalSensitivity());
}

void ABasePlayerController::OnVideoSettingsApplied(const UStalkerGameUserSettings& VideoSettings)
{
	if (MaterialParameterCollection)
	{
		UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), MaterialParameterCollection, UseParallaxParameterName,
			VideoSettings.GetParallaxEnabled() ? 1.0f : 0.0f);
	}

	if (GEngine && GEngine->GameViewport)
	{
		const bool bWantFPS = VideoSettings.GetShowFPSEnabled();
		if (GEngine->GameViewport->IsStatEnabled("FPS") != bWantFPS)
		{
			ConsoleCommand(TEXT("stat FPS"));
		}
	}
}

void ABasePlayerController::OnMenuButtonPressed()
{
	if (IsValid(SettingsUI) && SettingsUI->GetVisibility() == ESlateVisibility::Visible)
	{
		ShowSettingsUI(false);
		return;
	}

	if (IsAnyMenuVisible())
	{
		HideAllUI(true);
	}
	else
	{
		ShowGameMenuUI(true);
	}
}

void ABasePlayerController::OnMouseWheelUp()
{
	if (BaseGameUI && BaseGameUI->IsMapVisible())
	{
		BaseGameUI->MapZoomIn();
	}
}

void ABasePlayerController::OnMouseWheelDown()
{
	if (BaseGameUI && BaseGameUI->IsMapVisible())
	{
		BaseGameUI->MapZoomOut();
	}
}

bool ABasePlayerController::IsAnyMenuVisible()
{
	const UDevToolsComponent* Tools = FindComponentByClass<UDevToolsComponent>();
	bool CustomUIVisible = false;
	if (APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(GetPawn())) {
		CustomUIVisible = PlayerCharacter->IsCustomUIVisible();
	}

	return IsGameMenuVisible()
		|| (Tools && Tools->IsMenuVisible())
		|| (BaseGameUI && BaseGameUI->IsMapVisible())
		|| CustomUIVisible;
}

bool ABasePlayerController::IsGameMenuVisible()
{
	return (GameMenuUI && GameMenuUI->GetVisibility() == ESlateVisibility::Visible)
		|| (SettingsUI && SettingsUI->GetVisibility() == ESlateVisibility::Visible);
}

void ABasePlayerController::HideAllUI(bool HideCustom)
{
	if (UDevToolsComponent* Tools = FindComponentByClass<UDevToolsComponent>())
	{
		Tools->HideMenu();
	}
	ShowSettingsUI(false);
	ShowGameMenuUI(false);
	ShowGameUI(false);

	if (HideCustom) {
		if (APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(GetPawn())) {
			PlayerCharacter->HideCustomUI();
		}
	}
}

void ABasePlayerController::UpdateMouseControl()
{
	if (IsAnyMenuVisible())
	{
		SetMouseVisible(true);
	}
	else
	{
		SetMouseVisible(false);
	}
}

void ABasePlayerController::ApplyInputConfig(bool bUIActive)
{
	if (!IsLocalController())
	{
		return;
	}

	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	UCommonUIActionRouterBase* ActionRouter = LocalPlayer
		? ULocalPlayer::GetSubsystem<UCommonUIActionRouterBase>(LocalPlayer)
		: nullptr;

	if (bUIActive)
	{
		if (ActionRouter)
		{
			ActionRouter->SetActiveUIInputConfig(FUIInputConfig(ECommonInputMode::All, EMouseCaptureMode::NoCapture, false));
		}
		else
		{
			SetInputMode(FInputModeGameAndUI());
		}
	}
	else
	{
		if (ActionRouter)
		{
			ActionRouter->SetActiveUIInputConfig(FUIInputConfig(ECommonInputMode::Game, EMouseCaptureMode::CapturePermanently));
		}
		else
		{
			SetInputMode(FInputModeGameOnly());
		}

		if (FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().SetAllUserFocusToGameViewport();
		}
	}

	SetShowMouseCursor(bUIActive);
}

void ABasePlayerController::SetMouseVisible(bool Visible)
{
	if (!IsLocalController())
	{
		return;
	}

	const bool bChanged = (bShowMouseCursor != Visible);
	ApplyInputConfig(Visible);

	if (Visible && bChanged)
	{
		if (ULocalPlayer* LocalPlayer = GetLocalPlayer())
		{
			if (LocalPlayer->ViewportClient && LocalPlayer->ViewportClient->Viewport)
			{
				FViewport* Viewport = LocalPlayer->ViewportClient->Viewport;
				Viewport->SetMouse(Viewport->GetSizeXY().X / 2, Viewport->GetSizeXY().Y / 2);
			}
		}
	}
}

void ABasePlayerController::ShowGameMenuUI(bool Show)
{
	if (IsValid(GameMenuUI))
	{
		GameMenuUI->SetVisibility(Show ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (Show)
		{
			GameMenuUI->ActivateWidget();
		}
		else
		{
			GameMenuUI->DeactivateWidget();
		}
		UpdateMouseControl();
	}
}

void ABasePlayerController::ShowSettingsUI(bool Show)
{
	if (IsValid(SettingsUI))
	{
		SettingsUI->SetVisibility(Show ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (Show)
		{
			SettingsUI->ActivateWidget();
		}
		else
		{
			SettingsUI->DeactivateWidget();
			if (IsValid(GameMenuUI) && GameMenuUI->GetVisibility() == ESlateVisibility::Visible)
			{
				GameMenuUI->SetFocus();
			}
		}
		UpdateMouseControl();
	}
}

void ABasePlayerController::ToggleMapUI()
{
	if (BaseGameUI)
	{
		if (!BaseGameUI->IsMapVisible() && !IsGameMenuVisible())
		{
			ShowGameUI(true);
		}
		else
		{
			ShowGameUI(false);
		}
	}
}

void ABasePlayerController::ShowGameUI(bool Show)
{
	if (BaseGameUI)
	{
		if (Show)
		{
			if (APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(GetPawn())) {
				PlayerCharacter->HideCustomUI();
			}
			BaseGameUI->ShowMap();
		}
		else
		{
			BaseGameUI->HideMap();
		}
		UpdateMouseControl();
	}
}

void ABasePlayerController::ExitToMainMenu()
{
	if (!IsLocalController())
	{
		return;
	}
	if (UStalkerSessionSubsystem* Sessions = UGameInstance::GetSubsystem<UStalkerSessionSubsystem>(GetGameInstance()))
	{
		Sessions->DisconnectFromServer();
	}

	UGameplayStatics::OpenLevel(GetWorld(), "MainMenu");
}

void ABasePlayerController::QuitToDesktop()
{
	if (!IsLocalController())
	{
		return;
	}
	if (UStalkerSessionSubsystem* Sessions = UGameInstance::GetSubsystem<UStalkerSessionSubsystem>(GetGameInstance()))
	{
		Sessions->DisconnectFromServer();
	}

	UKismetSystemLibrary::QuitGame(GetWorld(), nullptr, EQuitPreference::Quit, false);
}
