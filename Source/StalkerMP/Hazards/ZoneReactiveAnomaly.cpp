#include "ZoneReactiveAnomaly.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Perception/AISense_Hearing.h"
#include "Sound/SoundBase.h"
#include "StalkerMP/GameplayTags/ZoneGameplayTags.h"
#include "StalkerMP/Hazards/ZoneHazardEffects.h"

AZoneReactiveAnomaly::AZoneReactiveAnomaly()
{
	HazardEffectClass = UZoneElectroDischargeEffect::StaticClass();
	DamagePerTick = 35.f;

	AmbientAudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("AmbientAudio"));
	AmbientAudioComponent->SetupAttachment(RootComponent);
	AmbientAudioComponent->bAutoActivate = false;

	AnomalyLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("AnomalyLight"));
	AnomalyLight->SetupAttachment(RootComponent);
	AnomalyLight->SetLightColor(FLinearColor(0.35f, 0.78f, 1.0f));
	AnomalyLight->SetAttenuationRadius(450.f);
	AnomalyLight->SetIntensity(IdleLightIntensity);
	AnomalyLight->SetCastShadows(false);
}

void AZoneReactiveAnomaly::BeginPlay()
{
	Super::BeginPlay();

	if (!IsRunningDedicatedServer())
	{
		if (AmbientAudioComponent && AmbientSound)
		{
			AmbientAudioComponent->SetSound(AmbientSound);
		}
		UpdateAmbientAudio();
		UpdateVisualState();
	}
}

void AZoneReactiveAnomaly::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AZoneReactiveAnomaly, AnomalyState);
}

void AZoneReactiveAnomaly::OnHazardActivated()
{
	SetAnomalyState(EZoneAnomalyState::Ready);
	UpdateAmbientAudio();
	UpdateVisualState();
	TryTriggerFromOverlappingActors();
}

void AZoneReactiveAnomaly::OnHazardDeactivated()
{
	ClearTimers();
	SetAnomalyState(EZoneAnomalyState::Ready);
	UpdateAmbientAudio();
	UpdateVisualState();
}

void AZoneReactiveAnomaly::HandleActorEnteredHazard(AActor* Actor)
{
	if (!HasAuthority() || !bHazardActive || AnomalyState != EZoneAnomalyState::Ready)
	{
		return;
	}

	if (CanActorTriggerAnomaly(Actor))
	{
		TriggerAnomaly();
	}
}

void AZoneReactiveAnomaly::HandleActorExitedHazard(AActor* Actor)
{
	// Reactive anomalies discharge on a timer rather than tracking continuous overlap handles.
}

void AZoneReactiveAnomaly::OnRep_AnomalyState()
{
	UpdateAmbientAudio();
	UpdateVisualState();
	OnAnomalyStateChanged(AnomalyState);
}

void AZoneReactiveAnomaly::Multicast_OnAnomalyDischarged_Implementation()
{
	if (!IsRunningDedicatedServer())
	{
		if (DischargeSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, DischargeSound, GetActorLocation());
		}
		if (AnomalyLight)
		{
			AnomalyLight->SetVisibility(true);
			AnomalyLight->SetIntensity(DischargeLightIntensity);
			if (UWorld* World = GetWorld())
			{
				World->GetTimerManager().SetTimer(
					FlashTimerHandle,
					this,
					&AZoneReactiveAnomaly::EndDischargeFlash,
					DischargeFlashDuration,
					false);
			}
		}
	}
	OnAnomalyDischarged();
}

bool AZoneReactiveAnomaly::CanActorTriggerAnomaly(const AActor* Actor) const
{
	if (!IsValid(Actor) || Actor == this)
	{
		return false;
	}

	if (UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Actor) != nullptr)
	{
		return true;
	}

	if (const UPrimitiveComponent* RootPrim = Cast<UPrimitiveComponent>(Actor->GetRootComponent()))
	{
		return RootPrim->Mobility == EComponentMobility::Movable
			&& (RootPrim->IsSimulatingPhysics() || RootPrim->GetCollisionObjectType() == ECC_PhysicsBody);
	}

	return false;
}

void AZoneReactiveAnomaly::TryTriggerFromOverlappingActors()
{
	if (!HasAuthority() || !bHazardActive || AnomalyState != EZoneAnomalyState::Ready || !HazardBounds)
	{
		return;
	}

	TArray<AActor*> OverlappingActors;
	HazardBounds->GetOverlappingActors(OverlappingActors);
	for (AActor* Actor : OverlappingActors)
	{
		if (CanActorTriggerAnomaly(Actor))
		{
			TriggerAnomaly();
			return;
		}
	}
}

void AZoneReactiveAnomaly::TriggerAnomaly()
{
	if (!HasAuthority() || !bHazardActive || AnomalyState != EZoneAnomalyState::Ready)
	{
		return;
	}

	SetAnomalyState(EZoneAnomalyState::Triggered);

	if (TriggerDelay <= KINDA_SMALL_NUMBER || !GetWorld())
	{
		Discharge();
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(
		TriggerTimerHandle,
		this,
		&AZoneReactiveAnomaly::Discharge,
		TriggerDelay,
		false);
}

void AZoneReactiveAnomaly::Discharge()
{
	if (!HasAuthority() || !bHazardActive)
	{
		return;
	}

	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(TriggerTimerHandle);
	}

	SetAnomalyState(EZoneAnomalyState::Cooldown);
	Multicast_OnAnomalyDischarged();
	if (UWorld* World = GetWorld())
	{
		UAISense_Hearing::ReportNoiseEvent(World, GetActorLocation(), 1.0f, this, 1800.f, TEXT("AnomalyDischarge"));
	}

	if (HazardBounds)
	{
		TArray<AActor*> OverlappingActors;
		HazardBounds->GetOverlappingActors(OverlappingActors);
		const FVector Origin = GetActorLocation();

		for (AActor* Actor : OverlappingActors)
		{
			if (!IsValid(Actor) || Actor == this)
			{
				continue;
			}

			if (HazardEffectClass)
			{
				if (UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Actor);
					IsValid(TargetASC))
				{
					FGameplayEffectContextHandle Context = TargetASC->MakeEffectContext();
					Context.AddSourceObject(this);
					Context.AddInstigator(nullptr, this);

					const FGameplayEffectSpecHandle Spec = TargetASC->MakeOutgoingSpec(HazardEffectClass, 1.f, Context);
					if (Spec.IsValid())
					{
						Spec.Data->SetSetByCallerMagnitude(ZoneGameplayTags::Data_Damage, DamagePerTick);
						TargetASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
					}
				}
			}

			if (ImpulseStrength > 0.f)
			{
				FVector Outward = (Actor->GetActorLocation() - Origin).GetSafeNormal2D();
				if (Outward.IsNearlyZero())
				{
					Outward = FVector::ForwardVector;
				}
				const FVector ImpulseDir = (Outward + FVector(0.f, 0.f, 0.5f)).GetSafeNormal();

				if (ACharacter* Character = Cast<ACharacter>(Actor))
				{
					Character->LaunchCharacter(ImpulseDir * ImpulseStrength, false, false);
				}
				else if (UPrimitiveComponent* RootPrim = Cast<UPrimitiveComponent>(Actor->GetRootComponent());
					IsValid(RootPrim) && RootPrim->IsSimulatingPhysics())
				{
					RootPrim->AddImpulse(ImpulseDir * ImpulseStrength, NAME_None, true);
				}
			}
		}
	}

	if (GetWorld() && CooldownDuration > KINDA_SMALL_NUMBER)
	{
		GetWorld()->GetTimerManager().SetTimer(
			CooldownTimerHandle,
			this,
			&AZoneReactiveAnomaly::ResetToReady,
			CooldownDuration,
			false);
	}
	else
	{
		ResetToReady();
	}
}

void AZoneReactiveAnomaly::ResetToReady()
{
	if (!HasAuthority())
	{
		return;
	}

	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(CooldownTimerHandle);
	}

	SetAnomalyState(EZoneAnomalyState::Ready);
	if (bHazardActive)
	{
		TryTriggerFromOverlappingActors();
	}
}

void AZoneReactiveAnomaly::SetAnomalyState(EZoneAnomalyState NewState)
{
	if (AnomalyState == NewState)
	{
		return;
	}

	AnomalyState = NewState;
	UpdateAmbientAudio();
	UpdateVisualState();
	OnAnomalyStateChanged(AnomalyState);
	ForceNetUpdate();
}

void AZoneReactiveAnomaly::UpdateVisualState()
{
	if (IsRunningDedicatedServer() || !AnomalyLight)
	{
		return;
	}
	if (UWorld* World = GetWorld(); World && World->GetTimerManager().IsTimerActive(FlashTimerHandle))
	{
		return;
	}

	if (!bHazardActive || AnomalyState == EZoneAnomalyState::Cooldown)
	{
		AnomalyLight->SetVisibility(false);
	}
	else if (AnomalyState == EZoneAnomalyState::Triggered)
	{
		AnomalyLight->SetVisibility(true);
		AnomalyLight->SetIntensity(IdleLightIntensity * 4.0f);
	}
	else
	{
		AnomalyLight->SetVisibility(true);
		AnomalyLight->SetIntensity(IdleLightIntensity);
	}
}

void AZoneReactiveAnomaly::EndDischargeFlash()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FlashTimerHandle);
	}
	UpdateVisualState();
}

void AZoneReactiveAnomaly::UpdateAmbientAudio()
{
	if (IsRunningDedicatedServer() || !AmbientAudioComponent || !AmbientSound)
	{
		return;
	}

	const bool bShouldPlay = bHazardActive && AnomalyState == EZoneAnomalyState::Ready;
	if (bShouldPlay)
	{
		if (!AmbientAudioComponent->IsPlaying())
		{
			AmbientAudioComponent->Play();
		}
	}
	else if (AmbientAudioComponent->IsPlaying())
	{
		AmbientAudioComponent->Stop();
	}
}

void AZoneReactiveAnomaly::ClearTimers()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TriggerTimerHandle);
		World->GetTimerManager().ClearTimer(CooldownTimerHandle);
		World->GetTimerManager().ClearTimer(FlashTimerHandle);
	}
}
