#include "ZoneGeigerComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "StalkerMP/GameplayTags/ZoneGameplayTags.h"
#include "StalkerMP/Health/ZoneHealthSet.h"

UZoneGeigerComponent::UZoneGeigerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.05f;
}

void UZoneGeigerComponent::BeginPlay()
{
	Super::BeginPlay();

	if (IsRunningDedicatedServer())
	{
		SetComponentTickEnabled(false);
	}
}

void UZoneGeigerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (IsRunningDedicatedServer() || GeigerClickSounds.IsEmpty())
	{
		return;
	}

	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!IsValid(OwnerPawn) || !OwnerPawn->IsLocallyControlled())
	{
		return;
	}

	bool bInRadiation = false;
	float RadPercent = 0.f;
	if (const UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(OwnerPawn))
	{
		if (ASC->GetNumericAttribute(UZoneHealthSet::GetHealthAttribute()) <= 0.f)
		{
			TimeUntilNextClick = 0.f;
			return;
		}
		bInRadiation = ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation);
		const float Rad = ASC->GetNumericAttribute(UZoneHealthSet::GetRadiationAttribute());
		RadPercent = FMath::Clamp(Rad / UZoneHealthSet::MaxRadiation, 0.f, 1.f);
	}

	if (!bInRadiation && RadPercent < 0.01f)
	{
		TimeUntilNextClick = 0.f;
		return;
	}

	TimeUntilNextClick -= DeltaTime;
	if (TimeUntilNextClick > 0.f)
	{
		return;
	}

	const float Intensity = bInRadiation
		? FMath::Clamp(FMath::Max(0.45f, RadPercent), 0.f, 1.f)
		: FMath::Clamp(RadPercent * 0.7f, 0.f, 1.f);

	const int32 SoundIdx = FMath::RandRange(0, GeigerClickSounds.Num() - 1);
	if (USoundBase* ClickSound = GeigerClickSounds[SoundIdx])
	{
		const float Volume = BaseVolume * FMath::Lerp(0.65f, 1.15f, Intensity);
		const float Pitch = FMath::FRandRange(0.94f, 1.06f);
		UGameplayStatics::PlaySound2D(this, ClickSound, Volume, Pitch);
	}

	const float BaseInterval = FMath::Lerp(MaxClickInterval, MinClickInterval, Intensity);
	TimeUntilNextClick = BaseInterval * FMath::FRandRange(0.65f, 1.35f);
}
