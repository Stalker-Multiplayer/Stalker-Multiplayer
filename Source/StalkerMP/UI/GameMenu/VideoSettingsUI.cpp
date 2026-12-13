// Fill out your copyright notice in the Description page of Project Settings.

#include "VideoSettingsUI.h"

#include "StalkerMP/GameModes/BasePlayerController.h"
#include "StalkerMP/StalkerMPGameInstance.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CheckBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Templates/UnrealTemplate.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/GameUserSettings.h"


// ------------------------------------------------------------------------- Screen Settings --------------------------------------------------------------------------

void UVideoSettingsUI::NativeConstruct()
{
	TGuardValue<bool> Initializing(bIsInitializing, true);
	Super::NativeConstruct();

	UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
	if (!Settings)
	{
		return;
	}

	GameUserSettings = GEngine ? GEngine->GetGameUserSettings() : nullptr;

	TArray<int> FullscreenOptions;
	FullscreenOptions.Add(0);
	FullscreenOptions.Add(1);
	FullscreenOptions.Add(2);
	OnFullscreenModeOptionsUpdated(FullscreenOptions);

	SetFullscreenMode(Settings->GetIntSettingValue(
		ESettingsType::Video,
		ABasePlayerController::FULLSCREEN_MODE_SETTING_KEY,
		ABasePlayerController::DEFAULT_FULLSCREEN_MODE));

	FString ResolutionString = Settings->GetStringSettingValue(
		ESettingsType::Video,
		ABasePlayerController::SCREEN_RESOLUTION_SETTING_KEY,
		ABasePlayerController::DEFAULT_SCREEN_RESOLUTION);

	FIntPoint Resolution;
	if (ResolutionString.Equals(ABasePlayerController::DEFAULT_SCREEN_RESOLUTION))
	{
		Resolution = FIntPoint(1024, 768);
	}
	else
	{
		FString Width;
		FString Height;
		ResolutionString.Split("x", &Width, &Height);
		Resolution = FIntPoint(FCString::Atoi(*Width), FCString::Atoi(*Height));
	}
	SetScreenResolution(Resolution);

	ApplyScreenSettings();

	SetScreenPercentage(Settings->GetIntSettingValue(
		ESettingsType::Video,
		ABasePlayerController::SCREEN_PERCENTAGE_SETTING_KEY,
		ABasePlayerController::DEFAULT_SCREEN_PERCENTAGE));

	SetBrightness(Settings->GetFloatSettingValue(
		ESettingsType::Video,
		ABasePlayerController::BRIGHTNESS_SETTING_KEY,
		ABasePlayerController::DEFAULT_BRIGHTNESS));

	SetFieldOfView(Settings->GetIntSettingValue(
		ESettingsType::Video,
		ABasePlayerController::FIELD_OF_VIEW_SETTING_KEY,
		ABasePlayerController::DEFAULT_FIELD_OF_VIEW));

	FillQualityOptions();

	SetAntialiasingMethod(Settings->GetIntSettingValue(
		ESettingsType::Video,
		ABasePlayerController::ANTIALIASING_METHOD_SETTING_KEY,
		ABasePlayerController::DEFAULT_ANTIALIASING_METHOD));

	SetAntialiasingQuality(Settings->GetIntSettingValue(
		ESettingsType::Video,
		ABasePlayerController::ANTIALIASING_QUALITY_SETTING_KEY,
		ABasePlayerController::DEFAULT_ANTIALIASING_QUALITY));

	SetEffectsQuality(Settings->GetIntSettingValue(
		ESettingsType::Video,
		ABasePlayerController::EFFECTS_QUALITY_SETTING_KEY,
		ABasePlayerController::DEFAULT_EFFECTS_QUALITY));

	SetPostProcessQuality(Settings->GetIntSettingValue(
		ESettingsType::Video,
		ABasePlayerController::POST_PROCESS_QUALITY_SETTING_KEY,
		ABasePlayerController::DEFAULT_POST_PROCESS_QUALITY));

	SetShadowQuality(Settings->GetIntSettingValue(
		ESettingsType::Video,
		ABasePlayerController::SHADOW_QUALITY_SETTING_KEY,
		ABasePlayerController::DEFAULT_SHADOW_QUALITY));

	SetTextureQuality(Settings->GetIntSettingValue(
		ESettingsType::Video,
		ABasePlayerController::TEXTURE_QUALITY_SETTING_KEY,
		ABasePlayerController::DEFAULT_TEXTURE_QUALITY));

	SetAmbientOcclusion(Settings->GetIntSettingValue(
		ESettingsType::Video,
		ABasePlayerController::AMBIENT_OCCLUSION_SETTING_KEY,
		ABasePlayerController::DEFAULT_AMBIENT_OCCLUSION) > 0);

	SetBloom(Settings->GetIntSettingValue(
		ESettingsType::Video,
		ABasePlayerController::BLOOM_SETTING_KEY,
		ABasePlayerController::DEFAULT_BLOOM) > 0);

	SetParallax((bool) Settings->GetIntSettingValue(
		ESettingsType::Video,
		ABasePlayerController::PARALLAX_SETTING_KEY,
		ABasePlayerController::DEFAULT_PARALLAX));

	SetFoliageDensity(Settings->GetIntSettingValue(
		ESettingsType::Video,
		ABasePlayerController::FOLIAGE_DENSITY_SETTING_KEY,
		ABasePlayerController::DEFAULT_FOLIAGE_DENSITY));

	SetFoliageDistance(Settings->GetIntSettingValue(
		ESettingsType::Video,
		ABasePlayerController::FOLIAGE_DISTANCE_SETTING_KEY,
		ABasePlayerController::DEFAULT_FOLIAGE_DISTANCE));

	SetShowFPS(Settings->GetIntSettingValue(
		ESettingsType::Video,
		ABasePlayerController::SHOW_FPS_SETTING_KEY,
		ABasePlayerController::DEFAULT_SHOW_FPS) > 0);

	InitializeFrameRateSettings(Settings);
}

void UVideoSettingsUI::InitializeFrameRateSettings(UStalkerMPGameInstance* Settings)
{
	if (!FPSLimitComboBox)
	{
		// Append to the existing Advanced list in VideoSettingsUIBP, after Show FPS.
		UWidget* ShowFPS = GetWidgetFromName(TEXT("CheckBox_showFPS"));
		UPanelWidget* Row = ShowFPS ? ShowFPS->GetParent() : nullptr;
		UVerticalBox* List = Row ? Cast<UVerticalBox>(Row->GetParent()) : nullptr;
		if (!ensure(List))
		{
			return;
		}

		auto AddRow = [this, List](const FText& Caption, UWidget* Control)
		{
			UHorizontalBox* NewRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Label->SetText(Caption);
			UHorizontalBoxSlot* LabelSlot = NewRow->AddChildToHorizontalBox(Label);
			LabelSlot->SetPadding(FMargin(16.f));
			FSlateChildSize LabelSize(ESlateSizeRule::Fill);
			LabelSize.Value = 0.7f;
			LabelSlot->SetSize(LabelSize);
			UHorizontalBoxSlot* ControlSlot = NewRow->AddChildToHorizontalBox(Control);
			List->AddChildToVerticalBox(NewRow);
			return ControlSlot;
		};

		FPSLimitComboBox = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass());
		for (int Limit : ABasePlayerController::FPS_LIMIT_OPTIONS)
		{
			FPSLimitComboBox->AddOption(Limit == 0
				? NSLOCTEXT("VideoSettings", "Unlimited", "Unlimited").ToString()
				: FString::FromInt(Limit));
		}
		FPSLimitComboBox->SetToolTipText(NSLOCTEXT("VideoSettings", "FPSLimitHint", "The main menu and lobby are capped at 60 FPS."));
		UHorizontalBoxSlot* LimitSlot = AddRow(NSLOCTEXT("VideoSettings", "FPSLimit", "FPS Limit"), FPSLimitComboBox);
		FSlateChildSize LimitSize(ESlateSizeRule::Fill);
		LimitSize.Value = 0.3f;
		LimitSlot->SetSize(LimitSize);
		LimitSlot->SetPadding(FMargin(0.f, 16.f, 16.f, 16.f));

		VSyncCheckBox = WidgetTree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass());
		AddRow(NSLOCTEXT("VideoSettings", "VSync", "VSync"), VSyncCheckBox)->SetVerticalAlignment(VAlign_Center);

		FPSLimitComboBox->OnSelectionChanged.AddDynamic(this, &UVideoSettingsUI::OnFPSLimitChanged);
		VSyncCheckBox->OnCheckStateChanged.AddDynamic(this, &UVideoSettingsUI::OnVSyncChanged);
	}

	const int Limit = ABasePlayerController::NormalizeFPSLimit(Settings->GetIntSettingValue(
		ESettingsType::Video, ABasePlayerController::FPS_LIMIT_SETTING_KEY, ABasePlayerController::DEFAULT_FPS_LIMIT));
	const bool bVSync = Settings->GetIntSettingValue(
		ESettingsType::Video, ABasePlayerController::VSYNC_SETTING_KEY, ABasePlayerController::DEFAULT_VSYNC) == 1;
	FPSLimitComboBox->SetSelectedIndex(ABasePlayerController::FPS_LIMIT_OPTIONS.IndexOfByKey(Limit));
	VSyncCheckBox->SetIsChecked(bVSync);
	ApplyIntSetting(ESettingsType::Video, ABasePlayerController::FPS_LIMIT_SETTING_KEY, Limit);
	ApplyIntSetting(ESettingsType::Video, ABasePlayerController::VSYNC_SETTING_KEY, bVSync ? 1 : 0);
}

void UVideoSettingsUI::OnFPSLimitChanged(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	const int Index = FPSLimitComboBox->FindOptionIndex(SelectedItem);
	if (!bIsInitializing && ABasePlayerController::FPS_LIMIT_OPTIONS.IsValidIndex(Index))
	{
		ApplyIntSetting(ESettingsType::Video, ABasePlayerController::FPS_LIMIT_SETTING_KEY, ABasePlayerController::FPS_LIMIT_OPTIONS[Index]);
	}
}

void UVideoSettingsUI::OnVSyncChanged(bool bChecked)
{
	if (!bIsInitializing)
	{
		ApplyIntSetting(ESettingsType::Video, ABasePlayerController::VSYNC_SETTING_KEY, bChecked ? 1 : 0);
	}
}

void UVideoSettingsUI::SetFullscreenMode(int WindowMode)
{
	OnFullscreenModeValueUpdated(WindowMode);
	UpdateScreenResolutionOptions(WindowMode);

	CurrentWindowMode = WindowMode;
}

void UVideoSettingsUI::UpdateScreenResolutionOptions(int CurrentFullscreenMode)
{
	TArray<FIntPoint> ResolutionOptions;
	switch (CurrentFullscreenMode)
	{
	case 0: // fullscreen
		UKismetSystemLibrary::GetSupportedFullscreenResolutions(ResolutionOptions);
		break;
	case 1: // windowed_fullscreen
		break;
	case 2: // windowed
		UKismetSystemLibrary::GetConvenientWindowedResolutions(ResolutionOptions);
		break;
	}
	OnScreenResolutionOptionsUpdated(ResolutionOptions);
}

void UVideoSettingsUI::SetScreenResolution(FIntPoint Resolution)
{
	CurrentResolution = Resolution;
}

void UVideoSettingsUI::ApplyScreenSettings()
{
	if (GameUserSettings && GetWorld() && !GetWorld()->IsPlayInEditor())
	{
		GameUserSettings->RequestResolutionChange(CurrentResolution.X, CurrentResolution.Y, EWindowMode::ConvertIntToWindowMode(CurrentWindowMode), true);
		GameUserSettings->ConfirmVideoMode();
		GameUserSettings->SetFullscreenMode(GameUserSettings->GetLastConfirmedFullscreenMode());
		if (!bIsInitializing)
		{
			GameUserSettings->SaveSettings();
		}
	}

	if (UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>())
	{
		Settings->PutIntSettingValue(ESettingsType::Video, ABasePlayerController::FULLSCREEN_MODE_SETTING_KEY, CurrentWindowMode);
		Settings->PutStringSettingValue(ESettingsType::Video, ABasePlayerController::SCREEN_RESOLUTION_SETTING_KEY,
			FString::FromInt(CurrentResolution.X) + TEXT("x") + FString::FromInt(CurrentResolution.Y));
		if (!bIsInitializing)
		{
			Settings->SaveSettings(ESettingsType::Video);
		}
	}
}




// ------------------------------------------------------------------------- Advanced Settings --------------------------------------------------------------------------

int UVideoSettingsUI::ClampIntValue(int Value, int Min, int Max)
{
	if (Value < Min)
	{
		Value = Min;
	}
	else if (Value > Max)
	{
		Value = Max;
	}

	return Value;
}

float UVideoSettingsUI::ClampFloatValue(float Value, float Min, float Max)
{
	if (Value < Min)
	{
		Value = Min;
	}
	else if (Value > Max)
	{
		Value = Max;
	}

	return Value;
}

void UVideoSettingsUI::SetScreenPercentage(int ScreenPercentage)
{
	ScreenPercentage = ClampIntValue(ScreenPercentage, 50, 100);
	OnScreenPercentageUpdated(ScreenPercentage);

	ApplyIntSetting(ESettingsType::Video, ABasePlayerController::SCREEN_PERCENTAGE_SETTING_KEY, ScreenPercentage);
}

void UVideoSettingsUI::SetBrightness(float Brightness)
{
	Brightness = ClampFloatValue(Brightness, 0.5f, 5.0f);
	OnBrightnessUpdated(Brightness);

	ApplyFloatSetting(ESettingsType::Video, ABasePlayerController::BRIGHTNESS_SETTING_KEY, Brightness);
}

void UVideoSettingsUI::SetFieldOfView(int FieldOfView)
{
	FieldOfView = ClampIntValue(FieldOfView, 60, 120);
	OnFieldOfViewUpdated(FieldOfView);

	ApplyIntSetting(ESettingsType::Video, ABasePlayerController::FIELD_OF_VIEW_SETTING_KEY, FieldOfView);
}

void UVideoSettingsUI::SetAntialiasingMethod(int AntialiasingMethod)
{
	AntialiasingMethod = ClampIntValue(AntialiasingMethod, 0, 2);
	OnAntialiasingMethodUpdated(AntialiasingMethod);

	ApplyIntSetting(ESettingsType::Video, ABasePlayerController::ANTIALIASING_METHOD_SETTING_KEY, AntialiasingMethod);
}

void UVideoSettingsUI::SetAntialiasingQuality(int AntialiasingQuality)
{
	AntialiasingQuality = ClampIntValue(AntialiasingQuality, 1, 4);
	OnAntialiasingQualityUpdated(AntialiasingQuality);

	ApplyIntSetting(ESettingsType::Video, ABasePlayerController::ANTIALIASING_QUALITY_SETTING_KEY, AntialiasingQuality);
}

void UVideoSettingsUI::SetEffectsQuality(int EffectsQuality)
{
	EffectsQuality = ClampIntValue(EffectsQuality, 0, 4);
	OnEffectsQualityUpdated(EffectsQuality);

	ApplyIntSetting(ESettingsType::Video, ABasePlayerController::EFFECTS_QUALITY_SETTING_KEY, EffectsQuality);
}

void UVideoSettingsUI::SetPostProcessQuality(int PostProcessQuality)
{
	PostProcessQuality = ClampIntValue(PostProcessQuality, 0, 4);
	OnPostProcessQualityUpdated(PostProcessQuality);

	ApplyIntSetting(ESettingsType::Video, ABasePlayerController::POST_PROCESS_QUALITY_SETTING_KEY, PostProcessQuality);
}

void UVideoSettingsUI::SetShadowQuality(int ShadowQuality)
{
	ShadowQuality = ClampIntValue(ShadowQuality, 0, 4);
	OnShadowQualityUpdated(ShadowQuality);

	ApplyIntSetting(ESettingsType::Video, ABasePlayerController::SHADOW_QUALITY_SETTING_KEY, ShadowQuality);
}

void UVideoSettingsUI::SetTextureQuality(int TextureQuality)
{
	TextureQuality = ClampIntValue(TextureQuality, 0, 4);
	OnTextureQualityUpdated(TextureQuality);

	ApplyIntSetting(ESettingsType::Video, ABasePlayerController::TEXTURE_QUALITY_SETTING_KEY, TextureQuality);
}

void UVideoSettingsUI::SetAmbientOcclusion(bool AmbientOcclusion)
{
	OnAmbientOcclusionUpdated(AmbientOcclusion);

	ApplyIntSetting(ESettingsType::Video, ABasePlayerController::AMBIENT_OCCLUSION_SETTING_KEY, AmbientOcclusion);
}

void UVideoSettingsUI::SetBloom(bool Bloom)
{
	OnBloomUpdated(Bloom);

	ApplyIntSetting(ESettingsType::Video, ABasePlayerController::BLOOM_SETTING_KEY, Bloom);
}

void UVideoSettingsUI::SetParallax(bool Parallax)
{
	OnParallaxUpdated(Parallax);

	ApplyIntSetting(ESettingsType::Video, ABasePlayerController::PARALLAX_SETTING_KEY, Parallax);
}

void UVideoSettingsUI::SetFoliageDensity(int FoliageDensity)
{
	FoliageDensity = ClampIntValue(FoliageDensity, 0, 4);
	OnFoliageDensityUpdated(FoliageDensity);

	ApplyIntSetting(ESettingsType::Video, ABasePlayerController::FOLIAGE_DENSITY_SETTING_KEY, FoliageDensity);
}

void UVideoSettingsUI::SetFoliageDistance(int FoliageDistance)
{
	FoliageDistance = ClampIntValue(FoliageDistance, 0, 4);
	OnFoliageDistanceUpdated(FoliageDistance);

	ApplyIntSetting(ESettingsType::Video, ABasePlayerController::FOLIAGE_DISTANCE_SETTING_KEY, FoliageDistance);
}

void UVideoSettingsUI::SetShowFPS(bool ShowFPS)
{
	OnShowFPSUpdated(ShowFPS);

	ApplyIntSetting(ESettingsType::Video, ABasePlayerController::SHOW_FPS_SETTING_KEY, ShowFPS ? 1 : 0);
}