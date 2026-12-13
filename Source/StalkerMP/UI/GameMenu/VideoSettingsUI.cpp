// Fill out your copyright notice in the Description page of Project Settings.

#include "VideoSettingsUI.h"

#include "StalkerMP/Settings/VideoSettings.h"
#include "StalkerMP/StalkerMPGameInstance.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CheckBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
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

	OnFullscreenModeOptionsUpdated({ 0, 1, 2 });
	SetFullscreenMode(StalkerVideo::FullscreenMode.Read(*Settings));
	SetScreenResolution(StalkerVideo::ReadResolution(*Settings));
	ApplyScreenSettings();

	SetScreenPercentage(StalkerVideo::ScreenPercentage.Read(*Settings));
	SetBrightness(StalkerVideo::ReadBrightness(*Settings));
	SetFieldOfView(StalkerVideo::FieldOfView.Read(*Settings));

	FillQualityOptions();
	SetAntialiasingMethod(StalkerVideo::AntialiasingMethod.Read(*Settings));
	SetAntialiasingQuality(StalkerVideo::AntialiasingQuality.Read(*Settings));
	SetEffectsQuality(StalkerVideo::EffectsQuality.Read(*Settings));
	SetPostProcessQuality(StalkerVideo::PostProcessQuality.Read(*Settings));
	SetShadowQuality(StalkerVideo::ShadowQuality.Read(*Settings));
	SetTextureQuality(StalkerVideo::TextureQuality.Read(*Settings));
	SetAmbientOcclusion(StalkerVideo::AmbientOcclusion.Read(*Settings) > 0);
	SetBloom(StalkerVideo::Bloom.Read(*Settings) > 0);
	SetParallax(StalkerVideo::Parallax.Read(*Settings) != 0);
	SetFoliageDensity(StalkerVideo::FoliageDensity.Read(*Settings));
	SetFoliageDistance(StalkerVideo::FoliageDistance.Read(*Settings));
	SetShowFPS(StalkerVideo::ShowFPS.Read(*Settings) > 0);
	InitializeFrameRateSettings(Settings);
}

void UVideoSettingsUI::InitializeFrameRateSettings(UStalkerMPGameInstance* Settings)
{
	if (!FPSLimitComboBox)
	{
		if (!ensure(VerticalBox_65))
		{
			return;
		}

		FPSLimitComboBox = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass());
		for (int Limit : StalkerVideo::FPSLimitOptions)
		{
			FPSLimitComboBox->AddOption(Limit == 0
				? NSLOCTEXT("VideoSettings", "Unlimited", "Unlimited").ToString()
				: FString::FromInt(Limit));
		}
		FPSLimitComboBox->SetToolTipText(NSLOCTEXT("VideoSettings", "FPSLimitHint", "The main menu and lobby are capped at 60 FPS."));
		UHorizontalBox* LimitRow = AddSettingsRow(VerticalBox_65, NSLOCTEXT("VideoSettings", "FPSLimit", "FPS Limit"), 0.7f);
		AddSettingsColumn(LimitRow, FPSLimitComboBox, 0.3f, FMargin(0.f, 16.f, 16.f, 16.f));

		VSyncCheckBox = WidgetTree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass());
		UHorizontalBox* VSyncRow = AddSettingsRow(VerticalBox_65, NSLOCTEXT("VideoSettings", "VSync", "VSync"), 0.7f);
		VSyncRow->AddChildToHorizontalBox(VSyncCheckBox)->SetVerticalAlignment(VAlign_Center);

		FPSLimitComboBox->OnSelectionChanged.AddDynamic(this, &UVideoSettingsUI::OnFPSLimitChanged);
		VSyncCheckBox->OnCheckStateChanged.AddDynamic(this, &UVideoSettingsUI::OnVSyncChanged);
	}

	const int Limit = StalkerVideo::NormalizeFPSLimit(StalkerVideo::FPSLimit.Read(*Settings));
	const bool bVSync = StalkerVideo::VSync.Read(*Settings) == 1;
	FPSLimitComboBox->SetSelectedIndex(StalkerVideo::FPSLimitOptions.IndexOfByKey(Limit));
	VSyncCheckBox->SetIsChecked(bVSync);
	ApplyIntSetting(ESettingsType::Video, StalkerVideo::FPSLimit.Key, Limit);
	ApplyIntSetting(ESettingsType::Video, StalkerVideo::VSync.Key, bVSync ? 1 : 0);
}

void UVideoSettingsUI::OnFPSLimitChanged(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	const int Index = FPSLimitComboBox->FindOptionIndex(SelectedItem);
	if (!bIsInitializing && StalkerVideo::FPSLimitOptions.IsValidIndex(Index))
	{
		ApplyIntSetting(ESettingsType::Video, StalkerVideo::FPSLimit.Key, StalkerVideo::FPSLimitOptions[Index]);
	}
}

void UVideoSettingsUI::OnVSyncChanged(bool bChecked)
{
	if (!bIsInitializing)
	{
		ApplyIntSetting(ESettingsType::Video, StalkerVideo::VSync.Key, bChecked ? 1 : 0);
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
		Settings->PutIntSettingValue(ESettingsType::Video, StalkerVideo::FullscreenMode.Key, CurrentWindowMode);
		Settings->PutStringSettingValue(ESettingsType::Video, StalkerVideo::ScreenResolutionKey,
			FString::FromInt(CurrentResolution.X) + TEXT("x") + FString::FromInt(CurrentResolution.Y));
		if (!bIsInitializing)
		{
			Settings->SaveSettings(ESettingsType::Video);
		}
	}
}




// ------------------------------------------------------------------------- Advanced Settings --------------------------------------------------------------------------

void UVideoSettingsUI::SetScreenPercentage(int ScreenPercentage)
{
	ScreenPercentage = FMath::Clamp(ScreenPercentage, 50, 100);
	OnScreenPercentageUpdated(ScreenPercentage);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::ScreenPercentage.Key, ScreenPercentage);
}

void UVideoSettingsUI::SetBrightness(float Brightness)
{
	Brightness = FMath::Clamp(Brightness, 0.5f, 5.0f);
	OnBrightnessUpdated(Brightness);

	ApplyFloatSetting(ESettingsType::Video, StalkerVideo::BrightnessKey, Brightness);
}

void UVideoSettingsUI::SetFieldOfView(int FieldOfView)
{
	FieldOfView = FMath::Clamp(FieldOfView, 60, 120);
	OnFieldOfViewUpdated(FieldOfView);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::FieldOfView.Key, FieldOfView);
}

void UVideoSettingsUI::SetAntialiasingMethod(int AntialiasingMethod)
{
	AntialiasingMethod = FMath::Clamp(AntialiasingMethod, 0, 2);
	OnAntialiasingMethodUpdated(AntialiasingMethod);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::AntialiasingMethod.Key, AntialiasingMethod);
}

void UVideoSettingsUI::SetAntialiasingQuality(int AntialiasingQuality)
{
	AntialiasingQuality = FMath::Clamp(AntialiasingQuality, 1, 4);
	OnAntialiasingQualityUpdated(AntialiasingQuality);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::AntialiasingQuality.Key, AntialiasingQuality);
}

void UVideoSettingsUI::SetEffectsQuality(int EffectsQuality)
{
	EffectsQuality = FMath::Clamp(EffectsQuality, 0, 4);
	OnEffectsQualityUpdated(EffectsQuality);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::EffectsQuality.Key, EffectsQuality);
}

void UVideoSettingsUI::SetPostProcessQuality(int PostProcessQuality)
{
	PostProcessQuality = FMath::Clamp(PostProcessQuality, 0, 4);
	OnPostProcessQualityUpdated(PostProcessQuality);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::PostProcessQuality.Key, PostProcessQuality);
}

void UVideoSettingsUI::SetShadowQuality(int ShadowQuality)
{
	ShadowQuality = FMath::Clamp(ShadowQuality, 0, 4);
	OnShadowQualityUpdated(ShadowQuality);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::ShadowQuality.Key, ShadowQuality);
}

void UVideoSettingsUI::SetTextureQuality(int TextureQuality)
{
	TextureQuality = FMath::Clamp(TextureQuality, 0, 4);
	OnTextureQualityUpdated(TextureQuality);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::TextureQuality.Key, TextureQuality);
}

void UVideoSettingsUI::SetAmbientOcclusion(bool AmbientOcclusion)
{
	OnAmbientOcclusionUpdated(AmbientOcclusion);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::AmbientOcclusion.Key, AmbientOcclusion);
}

void UVideoSettingsUI::SetBloom(bool Bloom)
{
	OnBloomUpdated(Bloom);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::Bloom.Key, Bloom);
}

void UVideoSettingsUI::SetParallax(bool Parallax)
{
	OnParallaxUpdated(Parallax);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::Parallax.Key, Parallax);
}

void UVideoSettingsUI::SetFoliageDensity(int FoliageDensity)
{
	FoliageDensity = FMath::Clamp(FoliageDensity, 0, 4);
	OnFoliageDensityUpdated(FoliageDensity);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::FoliageDensity.Key, FoliageDensity);
}

void UVideoSettingsUI::SetFoliageDistance(int FoliageDistance)
{
	FoliageDistance = FMath::Clamp(FoliageDistance, 0, 4);
	OnFoliageDistanceUpdated(FoliageDistance);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::FoliageDistance.Key, FoliageDistance);
}

void UVideoSettingsUI::SetShowFPS(bool ShowFPS)
{
	OnShowFPSUpdated(ShowFPS);

	ApplyIntSetting(ESettingsType::Video, StalkerVideo::ShowFPS.Key, ShowFPS ? 1 : 0);
}
