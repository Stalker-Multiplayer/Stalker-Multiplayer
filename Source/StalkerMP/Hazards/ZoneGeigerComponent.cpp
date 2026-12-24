#include "ZoneGeigerComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "GameFramework/Pawn.h"
#include "GameplayEffectTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "StalkerMP/GameplayTags/ZoneGameplayTags.h"
#include "StalkerMP/Health/ZoneHealthSet.h"

UZoneGeigerComponent::UZoneGeigerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickInterval = 0.05f;
}

void UZoneGeigerComponent::BeginPlay()
{
	Super::BeginPlay();

	if (IsRunningDedicatedServer() || GeigerClickSounds.IsEmpty())
	{
		SetComponentTickEnabled(false);
		return;
	}

	if (APawn* OwnerPawn = Cast<APawn>(GetOwner()))
	{
		OwnerPawn->ReceiveControllerChangedDelegate.AddUniqueDynamic(this, &UZoneGeigerComponent::HandleControllerChanged);
		RefreshControllerBinding();
	}
}

void UZoneGeigerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (APawn* OwnerPawn = Cast<APawn>(GetOwner()))
	{
		OwnerPawn->ReceiveControllerChangedDelegate.RemoveDynamic(this, &UZoneGeigerComponent::HandleControllerChanged);
	}
	UnbindAbilitySystemDelegates();
	SetComponentTickEnabled(false);

	Super::EndPlay(EndPlayReason);
}

void UZoneGeigerComponent::HandleControllerChanged(APawn* Pawn, AController* OldController, AController* NewController)
{
	RefreshControllerBinding();
}

void UZoneGeigerComponent::RefreshControllerBinding()
{
	if (IsRunningDedicatedServer() || GeigerClickSounds.IsEmpty())
	{
		UnbindAbilitySystemDelegates();
		TimeUntilNextClick = 0.f;
		SetComponentTickEnabled(false);
		return;
	}

	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!IsValid(OwnerPawn) || !OwnerPawn->IsLocallyControlled())
	{
		UnbindAbilitySystemDelegates();
		TimeUntilNextClick = 0.f;
		SetComponentTickEnabled(false);
		return;
	}

	UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(OwnerPawn);
	if (ASC != BoundASC.Get())
	{
		UnbindAbilitySystemDelegates();
		BindAbilitySystemDelegates(ASC);
	}

	RefreshTickState();
}

void UZoneGeigerComponent::BindAbilitySystemDelegates(UAbilitySystemComponent* ASC)
{
	if (!IsValid(ASC))
	{
		return;
	}

	BoundASC = ASC;
	RadiationTagEventHandle = ASC->RegisterGameplayTagEvent(
		ZoneGameplayTags::State_Hazard_Radiation,
		EGameplayTagEventType::NewOrRemoved).AddUObject(this, &UZoneGeigerComponent::HandleRadiationTagChanged);
	RadiationAttributeHandle = ASC->GetGameplayAttributeValueChangeDelegate(
		UZoneHealthSet::GetRadiationAttribute()).AddUObject(this, &UZoneGeigerComponent::HandleAttributeChanged);
	HealthAttributeHandle = ASC->GetGameplayAttributeValueChangeDelegate(
		UZoneHealthSet::GetHealthAttribute()).AddUObject(this, &UZoneGeigerComponent::HandleAttributeChanged);
}

void UZoneGeigerComponent::UnbindAbilitySystemDelegates()
{
	if (UAbilitySystemComponent* ASC = BoundASC.Get())
	{
		if (RadiationTagEventHandle.IsValid())
		{
			ASC->UnregisterGameplayTagEvent(RadiationTagEventHandle, ZoneGameplayTags::State_Hazard_Radiation, EGameplayTagEventType::NewOrRemoved);
		}
		if (RadiationAttributeHandle.IsValid())
		{
			ASC->GetGameplayAttributeValueChangeDelegate(UZoneHealthSet::GetRadiationAttribute()).Remove(RadiationAttributeHandle);
		}
		if (HealthAttributeHandle.IsValid())
		{
			ASC->GetGameplayAttributeValueChangeDelegate(UZoneHealthSet::GetHealthAttribute()).Remove(HealthAttributeHandle);
		}
	}

	BoundASC.Reset();
	RadiationTagEventHandle.Reset();
	RadiationAttributeHandle.Reset();
	HealthAttributeHandle.Reset();
}

void UZoneGeigerComponent::HandleRadiationTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	RefreshTickState();
}

void UZoneGeigerComponent::HandleAttributeChanged(const FOnAttributeChangeData& Data)
{
	RefreshTickState();
}

void UZoneGeigerComponent::RefreshTickState()
{
	bool bShouldTick = false;

	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!IsRunningDedicatedServer() && !GeigerClickSounds.IsEmpty() && IsValid(OwnerPawn) && OwnerPawn->IsLocallyControlled())
	{
		if (const UAbilitySystemComponent* ASC = BoundASC.Get())
		{
			if (ASC->GetNumericAttribute(UZoneHealthSet::GetHealthAttribute()) > 0.f)
			{
				const bool bInRadiation = ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation);
				const float Rad = ASC->GetNumericAttribute(UZoneHealthSet::GetRadiationAttribute());
				const float RadPercent = FMath::Clamp(Rad / UZoneHealthSet::MaxRadiation, 0.f, 1.f);
				bShouldTick = bInRadiation || RadPercent >= 0.01f;
			}
		}
	}

	if (!bShouldTick)
	{
		TimeUntilNextClick = 0.f;
	}
	SetComponentTickEnabled(bShouldTick);
}

void UZoneGeigerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (IsRunningDedicatedServer() || GeigerClickSounds.IsEmpty())
	{
		SetComponentTickEnabled(false);
		return;
	}

	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!IsValid(OwnerPawn) || !OwnerPawn->IsLocallyControlled())
	{
		TimeUntilNextClick = 0.f;
		SetComponentTickEnabled(false);
		return;
	}

	bool bInRadiation = false;
	float RadPercent = 0.f;
	if (const UAbilitySystemComponent* ASC = BoundASC.IsValid() ? BoundASC.Get() : UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(OwnerPawn))
	{
		if (ASC->GetNumericAttribute(UZoneHealthSet::GetHealthAttribute()) <= 0.f)
		{
			TimeUntilNextClick = 0.f;
			SetComponentTickEnabled(false);
			return;
		}
		bInRadiation = ASC->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation);
		const float Rad = ASC->GetNumericAttribute(UZoneHealthSet::GetRadiationAttribute());
		RadPercent = FMath::Clamp(Rad / UZoneHealthSet::MaxRadiation, 0.f, 1.f);
	}

	if (!bInRadiation && RadPercent < 0.01f)
	{
		TimeUntilNextClick = 0.f;
		SetComponentTickEnabled(false);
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
