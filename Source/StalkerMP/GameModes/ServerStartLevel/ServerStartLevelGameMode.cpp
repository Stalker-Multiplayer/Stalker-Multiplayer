// Fill out your copyright notice in the Description page of Project Settings.


#include "ServerStartLevelGameMode.h"

#include "StalkerMP/StalkerMP.h"
#include "StalkerMP/StalkerMPGameInstance.h"

#include "Kismet/GameplayStatics.h"


const FString AServerStartLevelGameMode::GAMEMODE_SETTING_KEY = "GameMode";
const FString AServerStartLevelGameMode::MAPS_SETTING_KEY = "Maps";


// Called when the game starts or when spawned
void AServerStartLevelGameMode::BeginPlay()
{
	Super::BeginPlay();

	UStalkerMPGameInstance* Instance = GetGameInstance<UStalkerMPGameInstance>();
	if (!Instance)
	{
		return;
	}

	FString GameMode = Instance->GetStringSettingValue(ESettingsType::Server, GAMEMODE_SETTING_KEY, DefaultGameMode);
	GameMode.TrimStartAndEndInline();
	// Existing installations can still have Server.cfg from the retired Test mode.
	if (GameMode.Equals(TEXT("Test"), ESearchCase::IgnoreCase))
	{
		GameMode = TEXT("Zone");
	}

	const FString LevelsSetting = Instance->GetStringSettingValue(ESettingsType::Server, MAPS_SETTING_KEY, DefaultMaps);
	TArray<FString> Maps;
	LevelsSetting.ParseIntoArray(Maps, TEXT(","), true);
	TArray<FString> FallbackMaps;
	DefaultMaps.ParseIntoArray(FallbackMaps, TEXT(","), true);
	Maps.Append(FallbackMaps);

	FString StartingLevel;
	for (const FString& Map : Maps)
	{
		StartingLevel = Map.TrimStartAndEnd();
		if (!StartingLevel.IsEmpty())
		{
			break;
		}
	}
	if (StartingLevel.IsEmpty())
	{
		UE_LOG(LogStalkerGameMode, Error, TEXT("No starting map configured"));
		return;
	}

	FString Options;
	if (!GameMode.IsEmpty())
	{
		Options = "Game=/Game/GameModes/{GM}/Logic/{GM}GameModeBP.{GM}GameModeBP_C";
		Options = Options.Replace(TEXT("{GM}"), *GameMode);
	}

	UE_LOG(LogStalkerGameMode, Log, TEXT("Opening map=%s mode=%s"), *StartingLevel, *GameMode);
	UGameplayStatics::OpenLevel(this, FName(*StartingLevel), true, Options);
}
