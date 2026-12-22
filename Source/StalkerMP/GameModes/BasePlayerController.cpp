// Fill out your copyright notice in the Description page of Project Settings.

#include "BasePlayerController.h"
#include "StalkerMP/Settings/PlayerSettings.h"
#include "StalkerMP/DevTools/DevToolsComponent.h"

#include "StalkerMP/GameModes/BaseGameState.h"
#include "StalkerMP/UI/GameMenu/GameMenuUI.h"
#include "StalkerMP/UI/GameMenu/SettingsUI.h"
#include "StalkerMP/UI/GameUI.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "StalkerMP/Pawns/ZoomableCameraManager.h"
#include "StalkerMP/StalkerMPGameInstance.h"
#include "StalkerMP/Online/StalkerSessionSubsystem.h"
#include "StalkerMP/Settings/VideoSettings.h"
#include "StalkerMP/Input/ControlBinding.h"
#include "GameFramework/PlayerInput.h"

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
#include "UnrealClient.h"


void ABasePlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalController())
	{
		SetInputMode(FInputModeGameOnly());
		bShowMouseCursor = false;

		ConsoleCommand("ShowFlag.ScreenSpaceReflections 0");

		if (UStalkerMPGameInstance* Instance = GetGameInstance<UStalkerMPGameInstance>())
		{
			if (UStalkerSessionSubsystem* Sessions = Instance->GetSubsystem<UStalkerSessionSubsystem>())
			{
				Sessions->OnNetworkFailure.AddUObject(this, &ABasePlayerController::OnNetworkFailure);
			}

			Instance->OnFloatSettingValueUpdatedDelegate.AddUObject(this, &ABasePlayerController::OnFloatSettingUpdated);
			Instance->OnIntSettingValueUpdatedDelegate.AddUObject(this, &ABasePlayerController::OnIntSettingUpdated);

			OnFloatSettingUpdated(StalkerSettings::HorizontalSensitivity.Key, StalkerSettings::HorizontalSensitivity.Read(*Instance));
			OnFloatSettingUpdated(StalkerSettings::VerticalSensitivity.Key, StalkerSettings::VerticalSensitivity.Read(*Instance));

			OnFloatSettingUpdated(StalkerSettings::MasterVolume.Key, StalkerSettings::MasterVolume.Read(*Instance));
			OnFloatSettingUpdated(StalkerSettings::GameVolume.Key, StalkerSettings::GameVolume.Read(*Instance));
			OnFloatSettingUpdated(StalkerSettings::MusicVolume.Key, StalkerSettings::MusicVolume.Read(*Instance));

			if (MasterSoundMix)
			{
				UGameplayStatics::PushSoundMixModifier(this, MasterSoundMix);
				bSoundMixActive = true;
			}

			StalkerVideo::ApplyDisplayMode(GetWorld(), StalkerVideo::FullscreenMode.Read(*Instance), StalkerVideo::ReadResolution(*Instance), false);
			OnIntSettingUpdated(StalkerVideo::ScreenPercentage.Key, StalkerVideo::ScreenPercentage.Read(*Instance));
			OnFloatSettingUpdated(StalkerVideo::BrightnessKey, StalkerVideo::ReadBrightness(*Instance));
			for (const FVideoIntSetting& Setting : StalkerVideo::AdvancedSettings)
			{
				OnIntSettingUpdated(Setting.Key, Setting.Read(*Instance));
			}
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
		if (UStalkerMPGameInstance* Instance = GetGameInstance<UStalkerMPGameInstance>())
		{
			Instance->OnFloatSettingValueUpdatedDelegate.RemoveAll(this);
			Instance->OnIntSettingValueUpdatedDelegate.RemoveAll(this);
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
	RefreshPawnPresentation();
}

void ABasePlayerController::HandlePossessedPawnChanged(APawn* PreviousPawn, APawn* NewPawn)
{
	// Always reconcile current state. A late notification is not an instruction to rebind an old pawn.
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
	ApplyControlBindings();
}

void ABasePlayerController::ApplyControlBindings()
{
	UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
	if (PlayerInput && Settings)
	{
		FControlBinding::ApplyAll(*PlayerInput, *Settings);
	}
}

void ABasePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (IsLocalController())
	{
		InputComponent->BindAction(StalkerInput::Menu, IE_Pressed, this, &ABasePlayerController::OnMenuButtonPressed);
		InputComponent->BindAction(StalkerInput::MouseWheelUp, IE_Pressed, this, &ABasePlayerController::OnMouseWheelUp);
		InputComponent->BindAction(StalkerInput::MouseWheelDown, IE_Pressed, this, &ABasePlayerController::OnMouseWheelDown);
		InputComponent->BindAction(StalkerInput::ToggleMap, IE_Pressed, this, &ABasePlayerController::ToggleMapUI);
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

void ABasePlayerController::OnFloatSettingUpdated(FString Key, float Value)
{
	if (Key.Equals(StalkerSettings::MasterVolume.Key))
	{
		UGameplayStatics::SetSoundMixClassOverride(GetWorld(), MasterSoundMix, MasterSoundClass, Value, 1, 0, true);
	}
	else if (Key.Equals(StalkerSettings::GameVolume.Key))
	{
		UGameplayStatics::SetSoundMixClassOverride(GetWorld(), MasterSoundMix, GameSoundClass, Value, 1, 0, true);
	}
	else if (Key.Equals(StalkerSettings::MusicVolume.Key))
	{
		UGameplayStatics::SetSoundMixClassOverride(GetWorld(), MasterSoundMix, MusicSoundClass, Value, 1, 0, true);
	}
	else if (Key.Equals(StalkerSettings::HorizontalSensitivity.Key))
	{
		SetHorizontalSensitivity(Value);
	}
	else if (Key.Equals(StalkerSettings::VerticalSensitivity.Key))
	{
		SetVerticalSensitivity(Value);
	}
	else if (Key.Equals(StalkerVideo::BrightnessKey))
	{
		FString Command = FString::Printf(TEXT("r.gamma %f"), Value);
		ConsoleCommand(*Command);
	}
}

void ABasePlayerController::OnIntSettingUpdated(FString Key, int Value)
{
	if (Key.Equals(StalkerVideo::ScreenPercentage.Key))
	{
		ConsoleCommand(FString::Printf(TEXT("%s %d"), StalkerVideo::ScreenPercentage.ConsoleVariable, Value));
		return;
	}

	for (const FVideoIntSetting& Setting : StalkerVideo::AdvancedSettings)
	{
		if (Setting.ConsoleVariable && Key.Equals(Setting.Key))
		{
			const int ConsoleValue = (Key.Equals(StalkerVideo::AntialiasingMethod.Key) && Value == 2) ? 4 : Value;
			ConsoleCommand(FString::Printf(TEXT("%s %d"), Setting.ConsoleVariable, ConsoleValue));
			if (Key.Equals(StalkerVideo::EffectsQuality.Key))
			{
				const int QualityLevel = FMath::Clamp(ConsoleValue, 0, 4);
				ConsoleCommand(FString::Printf(TEXT("sg.GlobalIlluminationQuality %d"), QualityLevel));
				ConsoleCommand(FString::Printf(TEXT("sg.ReflectionQuality %d"), QualityLevel));
			}
			return;
		}
	}

	if (Key.Equals(StalkerVideo::Parallax.Key))
	{
		UKismetMaterialLibrary::SetScalarParameterValue(GetWorld(), MaterialParameterCollection, UseParallaxParameterName, Value);
	}
	else if (Key.Equals(StalkerVideo::FPSLimit.Key))
	{
		ConsoleCommand(FString::Printf(TEXT("t.MaxFPS %d"), StalkerVideo::EffectiveFPSLimit(Value, IsMenuOrLobby())));
	}
	else if (Key.Equals(StalkerVideo::VSync.Key))
	{
		ConsoleCommand(Value == 1 ? TEXT("r.VSync 1") : TEXT("r.VSync 0"));
	}
	else if (Key.Equals(StalkerVideo::ShowFPS.Key) && GEngine && GEngine->GameViewport)
	{
		if (GEngine->GameViewport->IsStatEnabled("FPS") != (Value > 0))
		{
			ConsoleCommand(TEXT("stat FPS"));
		}
	}
}

void ABasePlayerController::OnMenuButtonPressed()
{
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

void ABasePlayerController::SetMouseVisible(bool Visible)
{
	if (!IsLocalController() || bShowMouseCursor == Visible)
	{
		return;
	}

	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	if (!LocalPlayer || !LocalPlayer->ViewportClient || !LocalPlayer->ViewportClient->Viewport)
	{
		return;
	}

	FViewport* Viewport = LocalPlayer->ViewportClient->Viewport;
	if (Visible)
	{
		SetInputMode(FInputModeGameAndUI());
		Viewport->SetMouse(Viewport->GetSizeXY().X / 2, Viewport->GetSizeXY().Y / 2);
	}
	else
	{
		SetInputMode(FInputModeGameOnly());
	}
	bShowMouseCursor = Visible;
}

void ABasePlayerController::ShowGameMenuUI(bool Show)
{
	if (GameMenuUI)
	{
		GameMenuUI->SetVisibility(Show ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		UpdateMouseControl();
	}
}

void ABasePlayerController::ShowSettingsUI(bool Show)
{
	if (SettingsUI)
	{
		SettingsUI->SetVisibility(Show ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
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
