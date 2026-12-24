#include "GameMenuUI.h"

#include "CommonTextBlock.h"
#include "Input/CommonUIInputTypes.h"
#include "InputCoreTypes.h"
#include "StalkerMP/GameModes/BasePlayerController.h"
#include "StalkerMP/StalkerMPGameInstance.h"
#include "StalkerMP/UI/GameMenu/Settings/SettingRowWidgets.h"

void UGameMenuUI::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	bIsBackHandler = true;
	SetIsFocusable(true);

	if (Button_Resume)
	{
		Button_Resume->OnClicked().AddUObject(this, &UGameMenuUI::Resume);
	}
	if (Button_Settings)
	{
		Button_Settings->OnClicked().AddUObject(this, &UGameMenuUI::OpenSettings);
	}
	if (Button_ExitToMainMenu)
	{
		Button_ExitToMainMenu->OnClicked().AddUObject(this, &UGameMenuUI::ExitToMainMenu);
	}
	if (Button_QuitToDesktop)
	{
		Button_QuitToDesktop->OnClicked().AddUObject(this, &UGameMenuUI::QuitToDesktop);
	}
}

void UGameMenuUI::NativeConstruct()
{
	Super::NativeConstruct();

	if (Text_GameVersion)
	{
		Text_GameVersion->SetText(FText::FromString(GetGameVersion()));
	}
}

TOptional<FUIInputConfig> UGameMenuUI::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::All, EMouseCaptureMode::NoCapture, false);
}

bool UGameMenuUI::NativeOnHandleBackAction()
{
	Resume();
	return true;
}

FReply UGameMenuUI::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape && !InKeyEvent.IsRepeat())
	{
		Resume();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FString UGameMenuUI::GetGameVersion()
{
	return UStalkerMPGameInstance::GetGameVersion();
}

void UGameMenuUI::Resume()
{
	if (IsValid(PlayerController))
	{
		PlayerController->ShowGameMenuUI(false);
	}
}

void UGameMenuUI::OpenSettings()
{
	if (IsValid(PlayerController))
	{
		PlayerController->ShowSettingsUI(true);
	}
}

void UGameMenuUI::ExitToMainMenu()
{
	if (IsValid(PlayerController))
	{
		PlayerController->ExitToMainMenu();
	}
}

void UGameMenuUI::QuitToDesktop()
{
	if (IsValid(PlayerController))
	{
		PlayerController->QuitToDesktop();
	}
}
