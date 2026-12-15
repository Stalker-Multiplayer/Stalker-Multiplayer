// Fill out your copyright notice in the Description page of Project Settings.


#include "BRBlowoutActor.h"

#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "StalkerMP/DataClasses/BaseLevelDataActor.h"
#include "StalkerMP/GameModes/BaseGameState.h"
#include "StalkerMP/GameModes/BR/Actors/BRSafeZoneActor.h"
#include "StalkerMP/DamageTypes/ZoneDamageType.h"
#include "StalkerMP/Levels/WeatherActor.h"
#include "StalkerMP/StalkerMPGameInstance.h"
#include "StalkerMP/SMPFunctions.h"

#include "Kismet/KismetMathLibrary.h"
#include "TimerManager.h"
#include "Components/BoxComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "Engine/DamageEvents.h"
#include "EngineUtils.h"

const FString ABRBlowoutActor::BLOWOUT_STAGE_AMOUNT_SETTING_KEY = "BR_{Map}_BlowoutStageAmount";
const FString ABRBlowoutActor::BLOWOUT_STAGE_WAIT_TIME_SETTING_KEY = "BR_{Map}_BlowoutStage{StageNum}_WaitTime";
const FString ABRBlowoutActor::BLOWOUT_STAGE_WARNING_TIME_SETTING_KEY = "BR_{Map}_BlowoutStage{StageNum}_WarningTime";
const FString ABRBlowoutActor::BLOWOUT_STAGE_DURATION_SETTING_KEY = "BR_{Map}_BlowoutStage{StageNum}_Duration";
const FString ABRBlowoutActor::BLOWOUT_STAGE_DAMAGE_SETTING_KEY = "BR_{Map}_BlowoutStage{StageNum}_Damage";
const FString ABRBlowoutActor::BLOWOUT_STAGE_SAFECOUNT_SETTING_KEY = "BR_{Map}_BlowoutStage{StageNum}_SafeCount";
const FString ABRBlowoutActor::BLOWOUT_STAGE_SAFESIZESTART_SETTING_KEY = "BR_{Map}_BlowoutStage{StageNum}_SafeSizeStart";
const FString ABRBlowoutActor::BLOWOUT_STAGE_SAFESIZEEND_SETTING_KEY = "BR_{Map}_BlowoutStage{StageNum}_SafeSizeEnd";

ABRBlowoutActor::ABRBlowoutActor()
{
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.bAllowTickOnDedicatedServer = false;
	bReplicates = true;
	SetNetCullDistanceSquared(40000000000.0f);

	SpawnBox = CreateDefaultSubobject<UBoxComponent>(TEXT("SpawnBox"));
	SpawnBox->SetMobility(EComponentMobility::Static);
	SpawnBox->SetBoxExtent(FVector(45000, 45000, 5000), false);
	SpawnBox->SetCollisionProfileName(TEXT("NoCollision"));
	SpawnBox->CanCharacterStepUpOn = ECB_No;
	SpawnBox->SetGenerateOverlapEvents(false);
	SpawnBox->SetEnableGravity(false);
	SpawnBox->bApplyImpulseOnDamage = false;
	SpawnBox->SetCanEverAffectNavigation(false);
	SpawnBox->SetAreaClassOverride(nullptr);

#if WITH_EDITORONLY_DATA
	SpawnBox->bVisualizeComponent = true;
#endif
}

void ABRBlowoutActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ABRBlowoutActor, IsEnabled);
	DOREPLIFETIME(ABRBlowoutActor, OutsideSafetyLevel);
}

void ABRBlowoutActor::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		UStalkerMPGameInstance* Settings = GetGameInstance<UStalkerMPGameInstance>();
		const float Denominator = 1.0f - BlowoutPrepareScale * 2.0f;
		BlowoutPrepareScale = Denominator > 0.0f && !FMath::IsNearlyEqual(Denominator, 0.0f)
			? BlowoutPrepareScale / Denominator : 0.0f;

		FString LevelName = UGameplayStatics::GetCurrentLevelName(this);
		LevelName.RemoveFromStart("Level_");
		MaxBlowoutStage = Settings ? Settings->GetIntSettingValue(ESettingsType::Server,
			BLOWOUT_STAGE_AMOUNT_SETTING_KEY.Replace(TEXT("{Map}"), *LevelName), -1) : -1;
		if (MaxBlowoutStage > 0)
		{
			WAIT_WARNING_DURATION_DAMAGE.Empty();
			SAFECOUNT_SIZESTART_SIZEEND.Empty();

			for (int i = 1; i <= MaxBlowoutStage; i++)
			{
				FVector4 ZoneStage;
				ZoneStage.X = Settings->GetIntSettingValue(ESettingsType::Server,
					BLOWOUT_STAGE_WAIT_TIME_SETTING_KEY.Replace(TEXT("{Map}"), *LevelName).Replace(TEXT("{StageNum}"), *FString::FromInt(i)), 200);
				ZoneStage.Y = Settings->GetIntSettingValue(ESettingsType::Server,
					BLOWOUT_STAGE_WARNING_TIME_SETTING_KEY.Replace(TEXT("{Map}"), *LevelName).Replace(TEXT("{StageNum}"), *FString::FromInt(i)), 120);
				ZoneStage.Z = Settings->GetIntSettingValue(ESettingsType::Server,
					BLOWOUT_STAGE_DURATION_SETTING_KEY.Replace(TEXT("{Map}"), *LevelName).Replace(TEXT("{StageNum}"), *FString::FromInt(i)), 50);
				ZoneStage.W = Settings->GetIntSettingValue(ESettingsType::Server,
					BLOWOUT_STAGE_DAMAGE_SETTING_KEY.Replace(TEXT("{Map}"), *LevelName).Replace(TEXT("{StageNum}"), *FString::FromInt(i)), 1);

				WAIT_WARNING_DURATION_DAMAGE.Add(ZoneStage);
				SecondsTillTheEnd += ZoneStage.X + ZoneStage.Y + ZoneStage.Z;

				FVector SafeZoneStage;
				SafeZoneStage.X = Settings->GetIntSettingValue(ESettingsType::Server,
					BLOWOUT_STAGE_SAFECOUNT_SETTING_KEY.Replace(TEXT("{Map}"), *LevelName).Replace(TEXT("{StageNum}"), *FString::FromInt(i)), 2);
				SafeZoneStage.Y = Settings->GetIntSettingValue(ESettingsType::Server,
					BLOWOUT_STAGE_SAFESIZESTART_SETTING_KEY.Replace(TEXT("{Map}"), *LevelName).Replace(TEXT("{StageNum}"), *FString::FromInt(i)), 150);
				SafeZoneStage.Z = Settings->GetIntSettingValue(ESettingsType::Server,
					BLOWOUT_STAGE_SAFESIZEEND_SETTING_KEY.Replace(TEXT("{Map}"), *LevelName).Replace(TEXT("{StageNum}"), *FString::FromInt(i)), 50);

				SAFECOUNT_SIZESTART_SIZEEND.Add(SafeZoneStage);
			}
		}
		else
		{
			MaxBlowoutStage = FMath::Min(WAIT_WARNING_DURATION_DAMAGE.Num(), SAFECOUNT_SIZESTART_SIZEEND.Num());

			for (int i = 0; i < MaxBlowoutStage; i++)
			{
				SecondsTillTheEnd += WAIT_WARNING_DURATION_DAMAGE[i].X + WAIT_WARNING_DURATION_DAMAGE[i].Y + WAIT_WARNING_DURATION_DAMAGE[i].Z;
			}
		}
	}
}

void ABRBlowoutActor::EndPlay(const EEndPlayReason::Type Reason)
{
	Stop();
	Super::EndPlay(Reason);
}

void ABRBlowoutActor::SetEnabled(bool Enabled)
{
	if (!HasAuthority())
	{
		return;
	}

	if (!Enabled)
	{
		Stop();
	}
	IsEnabled = Enabled;
	if (GetNetMode() != NM_DedicatedServer)
	{
		OnRep_IsEnabled();
	}
}

void ABRBlowoutActor::OnRep_IsEnabled()
{
	SetActorTickEnabled(IsEnabled != 0);
	SetHidden(IsEnabled == 0);
	MarkComponentsRenderStateDirty();
}

void ABRBlowoutActor::Reset()
{
	Stop();
}

void ABRBlowoutActor::Start(FTimecode MatchStartTime, FTimecode WeatherTimePass)
{
	if (!HasAuthority() || IsEnabled == 0)
	{
		return;
	}
	Stop();
	WeatherActor = Cast<AWeatherActor>(UGameplayStatics::GetActorOfClass(this, AWeatherActor::StaticClass()));
	if (!IsValid(WeatherActor) || SecondsTillTheEnd <= 0)
	{
		StartNextBlowoutStage();
		return;
	}

	TArray<FVector4> TimeScales;
	float Time = 0;
	for (int i = 0; i < MaxBlowoutStage; i++)
	{
		FVector4 ZoneStage = WAIT_WARNING_DURATION_DAMAGE[i];
		float BlowoutPrepareOffset = ZoneStage.Z * BlowoutPrepareScale;

		FVector4 TimeScale;

		if (i > 0)
		{
			Time -= WAIT_WARNING_DURATION_DAMAGE[i - 1].Y;
		}
		Time += ZoneStage.X;
		TimeScale.X = Time;
		Time += (ZoneStage.Y - BlowoutPrepareOffset);
		TimeScale.Y = Time;
		Time += (ZoneStage.Z + BlowoutPrepareOffset * 2);
		TimeScale.Z = Time;
		Time += (ZoneStage.Y - BlowoutPrepareOffset);
		TimeScale.W = Time;

		TimeScales.Add(TimeScale);
	}

	float TimepassScale = 1.0 * USMPFunctions::TimecodeToSeconds(WeatherTimePass) / SecondsTillTheEnd;
	int MatchStartSeconds = USMPFunctions::TimecodeToSeconds(MatchStartTime);
	for (int i = 0; i < TimeScales.Num(); i++)
	{
		FVector4 TimeScale = TimeScales[i];

		FTimecode StartTime = USMPFunctions::SecondsToTimecode(MatchStartSeconds + TimeScale.X * TimepassScale);
		FTimecode StartFullTime = USMPFunctions::SecondsToTimecode(MatchStartSeconds + TimeScale.Y * TimepassScale);
		FTimecode EndFullTime = USMPFunctions::SecondsToTimecode(MatchStartSeconds + TimeScale.Z * TimepassScale);
		FTimecode EndTime = USMPFunctions::SecondsToTimecode(MatchStartSeconds + TimeScale.W * TimepassScale);

		if (StartFullTime.Hours >= 6 && StartFullTime.Hours < 18)
		{
			WeatherActor->OverrideWeatherSpecial(BlowoutDayWeatherName, StartTime, StartFullTime, EndFullTime, EndTime);
		}
		else
		{
			WeatherActor->OverrideWeatherSpecial(BlowoutNightWeatherName, StartTime, StartFullTime, EndFullTime, EndTime);
		}
	}

	StartNextBlowoutStage();
}

void ABRBlowoutActor::Stop()
{
	if (GetWorld())
	{
		GetWorldTimerManager().ClearTimer(BlowoutTimerHandle);
		GetWorldTimerManager().ClearTimer(DamageTimerHandle);
	}
	OutsideSafetyLevel = 1.f;
	CurrentBlowoutDamage = 0.f;
	CurrentBlowoutStage = -1;
}

void ABRBlowoutActor::StartNextBlowoutStage()
{
	// End the old stage before testing for the next one, including the final stage.
	GetWorldTimerManager().ClearTimer(DamageTimerHandle);
	OutsideSafetyLevel = 1.f;
	CurrentBlowoutDamage = 0.f;
	if (IsEnabled == 0 || ++CurrentBlowoutStage >= MaxBlowoutStage)
	{
		Stop();
		return;
	}

	const float NextBlowoutDelay = WAIT_WARNING_DURATION_DAMAGE[CurrentBlowoutStage].X;
	GetWorld()->GetTimerManager().SetTimer(BlowoutTimerHandle, this, &ABRBlowoutActor::WarnAboutBlowout, FMath::Max(NextBlowoutDelay, 0.01f), false);
}

void ABRBlowoutActor::WarnAboutBlowout()
{
	OutsideSafetyLevel = 0.5;

	const FVector SafeZone = SAFECOUNT_SIZESTART_SIZEEND[CurrentBlowoutStage];
	const FVector SpawnExtent = SpawnBox->GetUnscaledBoxExtent() - FVector(SafeZone.Y, SafeZone.Y, 0);
	// Bound total work even if the configured count is huge or the area is saturated.
	constexpr int MaxAttempts = 100;
	TArray<FVector> SpawnedZones;
	const int WarningDuration = FMath::Max(1, FMath::RoundToInt(WAIT_WARNING_DURATION_DAMAGE[CurrentBlowoutStage].Y));
	const int DamageDuration = FMath::Max(1, FMath::RoundToInt(WAIT_WARNING_DURATION_DAMAGE[CurrentBlowoutStage].Z));
	for (int Attempt = 0; Attempt < MaxAttempts && SpawnedZones.Num() < SafeZone.X && SafeZone.Y > 0.0f; ++Attempt)
	{
		FVector SpawnLocation = UKismetMathLibrary::RandomPointInBoundingBox(GetActorLocation(), SpawnExtent);
		if (NewSafeZoneOverlapsOld(SpawnLocation, SafeZone.Y, SpawnedZones))
		{
			continue;
		}
		SpawnLocation.Z = GetActorLocation().Z + SpawnBox->GetUnscaledBoxExtent().Z;
		LinetraceZ(SpawnLocation, GetActorLocation().Z - SpawnBox->GetUnscaledBoxExtent().Z);

		FTransform SpawnTransform;
		SpawnTransform.SetLocation(SpawnLocation);

		FActorSpawnParameters SpawnInfo = FActorSpawnParameters();
		SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		ABRSafeZoneActor* SafeZoneActor = GetWorld()->SpawnActor<ABRSafeZoneActor>(SafeZoneActorClass, SpawnTransform, SpawnInfo);
		if (!IsValid(SafeZoneActor))
		{
			break;
		}
		SafeZoneActor->SetParams(SafeZone.Y, SafeZone.Z, WarningDuration, DamageDuration, true);

		SpawnedZones.Add(FVector(SpawnLocation.X, SpawnLocation.Y, SafeZone.Y));
	}

	GetWorld()->GetTimerManager().SetTimer(BlowoutTimerHandle, this, &ABRBlowoutActor::StartDealingDamage, static_cast<float>(WarningDuration), false);
}

void ABRBlowoutActor::StartDealingDamage()
{
	OutsideSafetyLevel = 0;

	CurrentBlowoutDamage = WAIT_WARNING_DURATION_DAMAGE[CurrentBlowoutStage].W;
	GetWorld()->GetTimerManager().SetTimer(DamageTimerHandle, this, &ABRBlowoutActor::DamagePlayerOutside, 1.0, true);

	const int DamageDuration = FMath::Max(1, FMath::RoundToInt(WAIT_WARNING_DURATION_DAMAGE[CurrentBlowoutStage].Z));
	GetWorld()->GetTimerManager().SetTimer(BlowoutTimerHandle, this, &ABRBlowoutActor::StartNextBlowoutStage, static_cast<float>(DamageDuration), false);
}

bool ABRBlowoutActor::NewSafeZoneOverlapsOld(FVector NewLocation, float Size, TArray<FVector> &SpawnedZones)
{
	for (FVector SpawnedZone : SpawnedZones)
	{
		if (FVector::Dist2D(NewLocation, FVector(SpawnedZone.X, SpawnedZone.Y, 0)) < (Size + SpawnedZone.Z) * 100)
		{
			return true;
		}
	}

	return false;
}

void ABRBlowoutActor::LinetraceZ(FVector &SpawnLocation, float BottomZ)
{
	FVector Start = SpawnLocation;
	FVector End = FVector(SpawnLocation.X, SpawnLocation.Y, BottomZ);

	FCollisionQueryParams CollisionQueryParams = FCollisionQueryParams();
	FCollisionResponseParams CollisionResponseParams = FCollisionResponseParams();

	FHitResult HitResult;

	if (GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, ECollisionChannel::ECC_WorldStatic, CollisionQueryParams, CollisionResponseParams))
	{
		SpawnLocation.Z = HitResult.Location.Z;
	}
	else
	{
		SpawnLocation.Z = GetActorLocation().Z;
	}
}

void ABRBlowoutActor::DamagePlayerOutside()
{
	if (!HasAuthority() || IsEnabled == 0 || CurrentBlowoutStage < 0 || CurrentBlowoutStage >= MaxBlowoutStage)
	{
		return;
	}
	for (TActorIterator<APlayerCharacter> PlayerItr(GetWorld()); PlayerItr; ++PlayerItr)
	{
		APlayerCharacter* PlayerCharacter = *PlayerItr;

		bool InsideSafeZone = false;
		for (TActorIterator<ABRSafeZoneActor> SafeZoneItr(GetWorld()); SafeZoneItr; ++SafeZoneItr)
		{
			if (FVector::Dist(SafeZoneItr->GetActorLocation(), PlayerCharacter->GetActorLocation()) < SafeZoneItr->GetActorScale3D().X * 50)
			{
				InsideSafeZone = true;
				break;
			}
		}

		if (!InsideSafeZone && !PlayerCharacter->GetIsDead())
		{
			PlayerCharacter->TakeDamage(CurrentBlowoutDamage, FDamageEvent(UZoneDamageType::StaticClass()), nullptr, nullptr);
		}
	}
}

int ABRBlowoutActor::GetTimeTillTheEnd()
{
	return SecondsTillTheEnd;
}

void ABRBlowoutActor::GetSafeZonesCoords(TArray<FVector> &SafeZonesCoords)
{
	SafeZonesCoords.Reset();
	const ABaseGameState* State = GetWorld()->GetGameState<ABaseGameState>();
	const ABaseLevelDataActor* Data = State ? State->GetMapData() : nullptr;
	if (!Data) { return; }
	const FVector2D TextureSize = Data->MapTextureSize;
	const float CmPerPixel = Data->MapCmPerPixel;
	if (TextureSize.X <= 0.0f || TextureSize.Y <= 0.0f || CmPerPixel <= 0.0f)
	{
		return;
	}

	for (TActorIterator<ABRSafeZoneActor> ActorItr(GetWorld()); ActorItr; ++ActorItr)
	{
		SafeZonesCoords.Add(FVector((*ActorItr)->GetActorLocation().X / TextureSize.X / CmPerPixel + 0.5,
			(*ActorItr)->GetActorLocation().Y / TextureSize.Y / CmPerPixel + 0.5,
			(*ActorItr)->GetActorScale3D().X * 100 / TextureSize.X / CmPerPixel));
	}
}

float ABRBlowoutActor::GetOutsideSafetyLevel()
{
	return OutsideSafetyLevel;
}
