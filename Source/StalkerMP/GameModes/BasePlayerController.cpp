// Fill out your copyright notice in the Description page of Project Settings.

#include "BasePlayerController.h"

#include "StalkerMP/GameModes/BaseGameState.h"
#include "StalkerMP/DataClasses/BaseLevelDataActor.h"
#include "StalkerMP/UI/GameMenu/GameMenuUI.h"
#include "StalkerMP/UI/GameMenu/SettingsUI.h"
#include "StalkerMP/UI/GameUI.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "StalkerMP/StalkerMPGameInstance.h"
#include "StalkerMP/Settings/VideoSettings.h"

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


// Sound
const FString ABasePlayerController::MASTER_VOLUME_SETTING_KEY = "MasterVolume";
const float ABasePlayerController::DEFAULT_MASTER_VOLUME = 1;
const FString ABasePlayerController::GAME_VOLUME_SETTING_KEY = "GameVolume";
const float ABasePlayerController::DEFAULT_GAME_VOLUME = 1;
const FString ABasePlayerController::MUSIC_VOLUME_SETTING_KEY = "MusicVolume";
const float ABasePlayerController::DEFAULT_MUSIC_VOLUME = 1;

// HUD
const FString ABasePlayerController::CROSSHAIR_LINES_GAP_SETTING_KEY = "CrosshairLinesGap";
const float ABasePlayerController::DEFAULT_CROSSHAIR_LINES_GAP = 0;
const FString ABasePlayerController::CROSSHAIR_LINES_LENGTH_SETTING_KEY = "CrosshairLinesLength";
const float ABasePlayerController::DEFAULT_CROSSHAIR_LINES_LENGTH = 10;
const FString ABasePlayerController::CROSSHAIR_LINES_THICKNESS_SETTING_KEY = "CrosshairLinesThickness";
const float ABasePlayerController::DEFAULT_CROSSHAIR_LINES_THICKNESS = 2;
const FString ABasePlayerController::CROSSHAIR_INACCURACY_SCALE_SETTING_KEY = "CrosshairInaccuracyScale";
const float ABasePlayerController::DEFAULT_CROSSHAIR_INACCURACY_SCALE = 1;
const FString ABasePlayerController::MINIMAP_SIZE_SETTING_KEY = "MinimapSize";
const int ABasePlayerController::DEFAULT_MINIMAP_SIZE = 250;
const FString ABasePlayerController::MINIMAP_ZOOM_SETTING_KEY = "MinimapZoom";
const float ABasePlayerController::DEFAULT_MINIMAP_ZOOM = 8;
const FString ABasePlayerController::MINIMAP_ICONS_SCALE_SETTING_KEY = "MinimapIconsScale";
const float ABasePlayerController::DEFAULT_MINIMAP_ICONS_SIZE = 1;
const FString ABasePlayerController::MAP_ICONS_SCALE_SETTING_KEY = "MapIconsScale";
const float ABasePlayerController::DEFAULT_MAP_ICONS_SIZE = 1;
const FString ABasePlayerController::HIDE_UI_SETTING_KEY = "HideUI";
const float ABasePlayerController::DEFAULT_HIDE_UI = 0;

// Sensitivity
const FString ABasePlayerController::HORIZONTAL_SENSITIVITY_SETTING_KEY = "HorizontalSensitivity";
const float ABasePlayerController::DEFAULT_HORIZONTAL_SENSITIVITY = 1;
const FString ABasePlayerController::VERTICAL_SENSITIVITY_SETTING_KEY = "VerticalSensitivity";
const float ABasePlayerController::DEFAULT_VERTICAL_SENSITIVITY = 1;

// Movement
const FName ABasePlayerController::ACTION_MOVE_FORWARD = "MoveForward";
const FName ABasePlayerController::ACTION_MOVE_BACKWARD = "MoveBackward";
const FName ABasePlayerController::ACTION_STRAFE_LEFT = "StrafeLeft";
const FName ABasePlayerController::ACTION_STRAFE_RIGHT = "StrafeRight";
const FName ABasePlayerController::ACTION_TURN_RIGHT = "TurnRight";
const FName ABasePlayerController::ACTION_LOOK_UP = "LookUp";
const FName ABasePlayerController::ACTION_SPRINT = "Sprint";
const FName ABasePlayerController::ACTION_WALK = "Walk";
const FName ABasePlayerController::ACTION_JUMP = "Jump";
const FName ABasePlayerController::ACTION_CROUCH = "Crouch";

// Firing
const FName ABasePlayerController::ACTION_FIRE_PRIMARY = "FirePrimary";
const FName ABasePlayerController::ACTION_FIRE_SECONDARY = "FireSecondary";
const FName ABasePlayerController::ACTION_RELOAD = "Reload";
const FName ABasePlayerController::ACTION_SWITCH_FIRE_MODE = "SwitchFireMode";

// Inventory
const FName ABasePlayerController::ACTION_TOGGLE_INVENTORY = "ToggleInventory";
const FName ABasePlayerController::ACTION_PICK_WEAPON_1 = "PickWeapon1";
const FName ABasePlayerController::ACTION_PICK_WEAPON_2 = "PickWeapon2";
const FName ABasePlayerController::ACTION_PICK_WEAPON_3 = "PickWeapon3";
const FName ABasePlayerController::ACTION_USE_BANDAGE = "UseBandage";
const FName ABasePlayerController::ACTION_USE_FIRST_AID_KIT = "UseFirstAidKit";

// Misc
const FName ABasePlayerController::ACTION_ACTION = "Action";
const FName ABasePlayerController::ACTION_TOGGLE_MAP = "ToggleMap";
const FName ABasePlayerController::ACTION_TOGGLE_FLASHLIGHT = "ToggleFlashlight";
const FName ABasePlayerController::ACTION_MENU = "Menu";
const FName ABasePlayerController::ACTION_MOUSE_WHEEL_UP = "MouseWheelUp";
const FName ABasePlayerController::ACTION_MOUSE_WHEEL_DOWN = "MouseWheelDown";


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
			UStalkerMPGameInstance::FOnNetworkFailureDelegate OnNetworkFailureDelegate = UStalkerMPGameInstance::FOnNetworkFailureDelegate::CreateUObject(this, &ABasePlayerController::OnNetworkFailure);
			OnNetworkFailureDelegateHandle = Instance->AddOnNetworkFailureDelegate_Handle(OnNetworkFailureDelegate);

			OnFloatSettingUpdated(HORIZONTAL_SENSITIVITY_SETTING_KEY, Instance->GetFloatSettingValue(ESettingsType::Controls, HORIZONTAL_SENSITIVITY_SETTING_KEY, DEFAULT_HORIZONTAL_SENSITIVITY));
			OnFloatSettingUpdated(VERTICAL_SENSITIVITY_SETTING_KEY, Instance->GetFloatSettingValue(ESettingsType::Controls, VERTICAL_SENSITIVITY_SETTING_KEY, DEFAULT_VERTICAL_SENSITIVITY));

			OnFloatSettingUpdated(MASTER_VOLUME_SETTING_KEY, Instance->GetFloatSettingValue(ESettingsType::Sound, MASTER_VOLUME_SETTING_KEY, DEFAULT_MASTER_VOLUME));
			OnFloatSettingUpdated(GAME_VOLUME_SETTING_KEY, Instance->GetFloatSettingValue(ESettingsType::Sound, GAME_VOLUME_SETTING_KEY, DEFAULT_GAME_VOLUME));
			OnFloatSettingUpdated(MUSIC_VOLUME_SETTING_KEY, Instance->GetFloatSettingValue(ESettingsType::Sound, MUSIC_VOLUME_SETTING_KEY, DEFAULT_MUSIC_VOLUME));

			OnIntSettingUpdated(StalkerVideo::ScreenPercentage.Key, StalkerVideo::ScreenPercentage.Read(*Instance));
			OnFloatSettingUpdated(StalkerVideo::BrightnessKey, StalkerVideo::ReadBrightness(*Instance));
			for (const FVideoIntSetting& Setting : StalkerVideo::AdvancedSettings)
			{
				OnIntSettingUpdated(Setting.Key, Setting.Read(*Instance));
			}
		}

		OnFloatSettingValueUpdatedDelegate.BindUFunction(this, "OnFloatSettingUpdated");
		UStalkerMPGameInstance::OnFloatSettingValueUpdatedDelegate.AddUnique(OnFloatSettingValueUpdatedDelegate);
		OnIntSettingValueUpdatedDelegate.BindUFunction(this, "OnIntSettingUpdated");
		UStalkerMPGameInstance::OnIntSettingValueUpdatedDelegate.AddUnique(OnIntSettingValueUpdatedDelegate);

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

		CustomGameStartingUI = CustomGameStartingUIClass ? CreateWidget<UUserWidget>(this, CustomGameStartingUIClass) : nullptr;
		if (CustomGameStartingUI)
		{
			CustomGameStartingUI->AddToViewport(CUSTOM_GAME_STARTING_UI_ZORDER);
			CustomGameStartingUI->SetVisibility(ESlateVisibility::Visible);
		}

		CustomGameUI = CustomGameUIClass ? CreateWidget<UUserWidget>(this, CustomGameUIClass) : nullptr;
		if (CustomGameUI)
		{
			CustomGameUI->AddToViewport(CUSTOM_GAME_UI_ZORDER);
			CustomGameUI->SetVisibility(ESlateVisibility::Collapsed);
		}

		CustomGameEndedUI = CustomGameEndedUIClass ? CreateWidget<UUserWidget>(this, CustomGameEndedUIClass) : nullptr;
		if (CustomGameEndedUI)
		{
			CustomGameEndedUI->AddToViewport(CUSTOM_GAME_UI_ZORDER);
			CustomGameEndedUI->SetVisibility(ESlateVisibility::Collapsed);
		}

		TArray<AActor*> FoundActors;
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), ABaseLevelDataActor::StaticClass(), FoundActors);

		if (FoundActors.Num() > 0)
		{
			OnGamemodeLevelLoaded();
		}
		else
		{
			OnGamemodeLevelLoadedDelegate.BindUFunction(this, "OnGamemodeLevelLoaded");
			ABaseLevelDataActor::GamemodeLevelLoadedDelegate.AddUnique(OnGamemodeLevelLoadedDelegate);
		}

		if (ABaseGameState* BaseGameState = GetWorld()->GetGameState<ABaseGameState>())
		{
			BaseGameState->AddLocalPlayer(this);
		}
	}

	if (HasAuthority())
	{
		OnPlayerCharacterDiedDelegate.BindUFunction(this, "OnPlayerCharacterDied");
		APlayerCharacter::OnPlayerCharacterDiedDelegate.AddUnique(OnPlayerCharacterDiedDelegate);
	}
}

void ABasePlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsLocalController())
	{
		if (ABaseGameState* BaseGameState = GetWorld()->GetGameState<ABaseGameState>())
		{
			BaseGameState->RemoveLocalPlayer(this);
		}

		if (UStalkerMPGameInstance* Instance = GetGameInstance<UStalkerMPGameInstance>())
		{
			Instance->ClearOnNetworkFailureDelegate_Handle(OnNetworkFailureDelegateHandle);
			if (EndPlayReason == EEndPlayReason::Quit)
			{
				Instance->DisconnectFromServer();
			}
		}

		UStalkerMPGameInstance::OnFloatSettingValueUpdatedDelegate.Remove(OnFloatSettingValueUpdatedDelegate);
		UStalkerMPGameInstance::OnIntSettingValueUpdatedDelegate.Remove(OnIntSettingValueUpdatedDelegate);
		ABaseLevelDataActor::GamemodeLevelLoadedDelegate.Remove(OnGamemodeLevelLoadedDelegate);
	}

	if (HasAuthority())
	{
		APlayerCharacter::OnPlayerCharacterDiedDelegate.Remove(OnPlayerCharacterDiedDelegate);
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

	if (IsValid(BaseGameUI))
	{
		BaseGameUI->RemoveFromParent();
		BaseGameUI = nullptr;
	}

	if (CustomGameStartingUI)
	{
		CustomGameStartingUI->RemoveFromParent();
		CustomGameStartingUI = nullptr;
	}
	if (CustomGameUI)
	{
		CustomGameUI->RemoveFromParent();
		CustomGameUI = nullptr;
	}
	if (CustomGameEndedUI)
	{
		CustomGameEndedUI->RemoveFromParent();
		CustomGameEndedUI = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

// Called to bind functionality to input
void ABasePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (IsLocalController())
	{
		InputComponent->BindAction(ABasePlayerController::ACTION_MENU, IE_Pressed, this, &ABasePlayerController::OnMenuButtonPressed);
		InputComponent->BindAction(ABasePlayerController::ACTION_MOUSE_WHEEL_UP, IE_Pressed, this, &ABasePlayerController::OnMouseWheelUp);
		InputComponent->BindAction(ABasePlayerController::ACTION_MOUSE_WHEEL_DOWN, IE_Pressed, this, &ABasePlayerController::OnMouseWheelDown);
		InputComponent->BindAction(ABasePlayerController::ACTION_TOGGLE_MAP, IE_Pressed, this, &ABasePlayerController::ToggleMapUI);
	}
}

void ABasePlayerController::OnGamemodeLevelLoaded()
{
	ABaseLevelDataActor::GamemodeLevelLoadedDelegate.Remove(OnGamemodeLevelLoadedDelegate);

	if (BaseGameUIClass.Get())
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
	if (UStalkerMPGameInstance* Instance = GetGameInstance<UStalkerMPGameInstance>())
	{
		Instance->DisconnectFromServer();
	}

	UGameplayStatics::OpenLevel(GetWorld(), "MainMenu");
}

void ABasePlayerController::OnMatchStateUpdated(EMatchState NewMatchState)
{
	if (CustomGameUI)
	{
		CustomGameUI->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (CustomGameStartingUI)
	{
		CustomGameStartingUI->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (CustomGameEndedUI)
	{
		CustomGameEndedUI->SetVisibility(ESlateVisibility::Collapsed);
	}

	switch (NewMatchState)
	{
	case EMatchState::InLobby:
	case EMatchState::Starting:
		if (CustomGameStartingUI)
		{
			CustomGameStartingUI->SetVisibility(ESlateVisibility::Visible);
		}
		break;
	case EMatchState::Ongoing:
		if (CustomGameUI)
		{
			CustomGameUI->SetVisibility(ESlateVisibility::Visible);
		}
		break;
	case EMatchState::Ended:
		if (CustomGameEndedUI)
		{
			CustomGameEndedUI->SetVisibility(ESlateVisibility::Visible);
		}
		break;
	}
}

void ABasePlayerController::OnPlayerCharacterDied(APlayerCharacter* PlayerCharacter, AController* Controller, AController* InstigatedBy, AActor* DamageCauser, ADeadBodyBackpack* DeadBodyBackpack)
{
	if (!PlayerCharacter || (InstigatedBy != this && Controller != this))
	{
		return;
	}

	FString KillerName;
	if (InstigatedBy && InstigatedBy->PlayerState)
	{
		KillerName = InstigatedBy->PlayerState->GetPlayerName();
	}

	Client_OnPlayerDied(PlayerCharacter->GetPlayerName(), KillerName, InstigatedBy == this, Controller == this);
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
	if (Key.Equals(MASTER_VOLUME_SETTING_KEY))
	{
		UGameplayStatics::SetSoundMixClassOverride(GetWorld(), MasterSoundMix, MasterSoundClass, Value, 1, 0, true);
		UGameplayStatics::PushSoundMixModifier(GetWorld(), MasterSoundMix);
	}
	else if (Key.Equals(GAME_VOLUME_SETTING_KEY))
	{
		UGameplayStatics::SetSoundMixClassOverride(GetWorld(), MasterSoundMix, GameSoundClass, Value, 1, 0, true);
		UGameplayStatics::PushSoundMixModifier(GetWorld(), MasterSoundMix);
	}
	else if (Key.Equals(MUSIC_VOLUME_SETTING_KEY))
	{
		UGameplayStatics::SetSoundMixClassOverride(GetWorld(), MasterSoundMix, MusicSoundClass, Value, 1, 0, true);
		UGameplayStatics::PushSoundMixModifier(GetWorld(), MasterSoundMix);
	}
	else if (Key.Equals(HORIZONTAL_SENSITIVITY_SETTING_KEY))
	{
		SetHorizontalSensitivity(Value);
	}
	else if (Key.Equals(VERTICAL_SENSITIVITY_SETTING_KEY))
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
			ConsoleCommand(FString::Printf(TEXT("%s %d"), Setting.ConsoleVariable, Value));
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
	bool CustomUIVisible = false;
	if (APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(GetPawn())) {
		CustomUIVisible = PlayerCharacter->IsCustomUIVisible();
	}

	return IsGameMenuVisible()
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
	if (UStalkerMPGameInstance* Instance = GetGameInstance<UStalkerMPGameInstance>())
	{
		Instance->DisconnectFromServer();
	}

	UGameplayStatics::OpenLevel(GetWorld(), "MainMenu");
}

void ABasePlayerController::QuitToDesktop()
{
	if (!IsLocalController())
	{
		return;
	}
	if (UStalkerMPGameInstance* Instance = GetGameInstance<UStalkerMPGameInstance>())
	{
		Instance->DisconnectFromServer();
	}

	UKismetSystemLibrary::QuitGame(GetWorld(), nullptr, EQuitPreference::Quit, false);
}


