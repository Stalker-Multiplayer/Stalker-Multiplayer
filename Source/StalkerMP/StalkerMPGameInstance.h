#pragma once

#include "CoreMinimal.h"
#include "DataClasses/GlobalEnums.h"
#include "Engine/GameInstance.h"
#include "StalkerMPGameInstance.generated.h"

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnFloatSettingValueUpdatedDelegate, FString, float);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnIntSettingValueUpdatedDelegate, FString, int);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnStringSettingValueUpdatedDelegate, FString, FString);

UCLASS()
class STALKERMP_API UStalkerMPGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;

	static const FString SERVER_NAME_SETTING_KEY;
	static const FString DEFAULT_SERVER_NAME;
	static const FString MAX_PLAYERS_SETTING_KEY;
	static const int DEFAULT_MAX_PLAYERS;
	int32 GetServerMaxPlayers();

	static FString GetGameVersion();

	FOnFloatSettingValueUpdatedDelegate OnFloatSettingValueUpdatedDelegate;
	FOnIntSettingValueUpdatedDelegate OnIntSettingValueUpdatedDelegate;
	FOnStringSettingValueUpdatedDelegate OnStringSettingValueUpdatedDelegate;

private:

	UPROPERTY()
		TMap<FString, FString> Map_GeneralSettings;

	UPROPERTY()
		TMap<FString, FString> Map_VideoSettings;

	UPROPERTY()
		TMap<FString, FString> Map_SoundSettings;

	UPROPERTY()
		TMap<FString, FString> Map_ControlsSettings;

	UPROPERTY()
		TMap<FString, FString> Map_ServerSettings;

protected:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FString SaveDirectory = FString("../../Config");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FString GeneralSettingsFileName = FString("General.cfg");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FString VideoSettingsFileName = FString("Video.cfg");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FString SoundSettingsFileName = FString("Sound.cfg");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FString ControlsSettingsFileName = FString("Controls.cfg");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FString ServerSettingsFileName = FString("Server.cfg");

private:

	TMap<FString, FString>* GetSettingsMap(ESettingsType SettingsType, FString* OutFileName = nullptr);
	const TMap<FString, FString>* GetSettingsMap(ESettingsType SettingsType) const;

	void LoadAllSettings();

	void LoadSettings(ESettingsType SettingsType);

	bool PutSettingValue(ESettingsType SettingsType, FString Key, FString Value);

	FString ParseLaunchOption(FString Key, FString Fallback);

	bool bUsingCustomSettingsDir = false;

public:

	bool IsUsingCustomSettingsDir() const { return bUsingCustomSettingsDir; }
	bool HasSetting(ESettingsType SettingsType, const FString& Key) const;
	bool HasAnySettings(ESettingsType SettingsType) const;

	UFUNCTION(BlueprintCallable)
		void SaveSettings(ESettingsType SettingsType);

	UFUNCTION(BlueprintCallable, BlueprintPure)
		float GetFloatSettingValue(ESettingsType SettingsType, FString Key, float Fallback);

	UFUNCTION(BlueprintCallable, BlueprintPure)
		int GetIntSettingValue(ESettingsType SettingsType, FString Key, int Fallback);

	UFUNCTION(BlueprintCallable, BlueprintPure)
		FString GetStringSettingValue(ESettingsType SettingsType, FString Key, FString fallback);

	UFUNCTION(BlueprintCallable)
		void RemoveSetting(ESettingsType SettingsType, FString Key);

	UFUNCTION(BlueprintCallable)
		void PutFloatSettingValue(ESettingsType SettingsType, FString Key, float Value);

	UFUNCTION(BlueprintCallable)
		void PutIntSettingValue(ESettingsType SettingsType, FString Key, int Value);

	UFUNCTION(BlueprintCallable)
		void PutStringSettingValue(ESettingsType SettingsType, FString Key, FString Value);
};
