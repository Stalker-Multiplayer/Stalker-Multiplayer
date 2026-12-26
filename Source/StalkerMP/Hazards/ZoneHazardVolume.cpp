#include "ZoneHazardVolume.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Components/BoxComponent.h"
#include "GameplayEffect.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "StalkerMP/GameplayTags/ZoneGameplayTags.h"
#include "StalkerMP/Hazards/ZoneHazardEffects.h"
#include "StalkerMP/Hazards/ZoneHazardNavigation.h"

AZoneHazardVolume::AZoneHazardVolume()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	HazardBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("HazardBounds"));
	HazardBounds->SetBoxExtent(FVector(200.f, 200.f, 150.f));
	HazardBounds->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	HazardBounds->SetCollisionResponseToAllChannels(ECR_Ignore);
	HazardBounds->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	HazardBounds->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	HazardBounds->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Overlap);
	HazardBounds->SetGenerateOverlapEvents(true);
	HazardBounds->SetCanEverAffectNavigation(false);
	SetRootComponent(HazardBounds);

	HazardEffectClass = UZoneRadiationEffect::StaticClass();
}

void AZoneHazardVolume::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(AZoneHazardVolume, bHazardActive, Params);
}

void AZoneHazardVolume::BeginPlay()
{
	Super::BeginPlay();

	if (HazardBounds)
	{
		HazardBounds->SetCanEverAffectNavigation(bAffectNavigation);
		if (bAffectNavigation)
		{
			HazardBounds->SetAreaClassOverride(UZoneHazardNavArea::StaticClass());
		}
	}

	if (HasAuthority() && HazardBounds)
	{
		HazardBounds->OnComponentBeginOverlap.AddDynamic(this, &AZoneHazardVolume::HandleBeginOverlap);
		HazardBounds->OnComponentEndOverlap.AddDynamic(this, &AZoneHazardVolume::HandleEndOverlap);
		if (bHazardActive)
		{
			OnHazardActivated();
		}
	}

	OnHazardActiveChanged(bHazardActive);
}

void AZoneHazardVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HasAuthority())
	{
		if (HazardBounds)
		{
			HazardBounds->OnComponentBeginOverlap.RemoveDynamic(this, &AZoneHazardVolume::HandleBeginOverlap);
			HazardBounds->OnComponentEndOverlap.RemoveDynamic(this, &AZoneHazardVolume::HandleEndOverlap);
		}
		OnHazardDeactivated();
	}

	Super::EndPlay(EndPlayReason);
}

void AZoneHazardVolume::SetHazardActive(bool bNewActive)
{
	if (!HasAuthority() || bHazardActive == bNewActive)
	{
		return;
	}

	bHazardActive = bNewActive;
	MARK_PROPERTY_DIRTY_FROM_NAME(AZoneHazardVolume, bHazardActive, this);
	if (bHazardActive)
	{
		OnHazardActivated();
	}
	else
	{
		OnHazardDeactivated();
	}

	OnHazardActiveChanged(bHazardActive);
	ForceNetUpdate();
}

void AZoneHazardVolume::OnRep_HazardActive()
{
	OnHazardActiveChanged(bHazardActive);
}

void AZoneHazardVolume::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (HasAuthority() && bHazardActive)
	{
		HandleActorEnteredHazard(OtherActor);
	}
}

void AZoneHazardVolume::HandleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (!HasAuthority() || !OtherActor || OtherActor == this)
	{
		return;
	}

	if (HazardBounds && HazardBounds->IsOverlappingActor(OtherActor))
	{
		return;
	}

	HandleActorExitedHazard(OtherActor);
}

void AZoneHazardVolume::OnHazardActivated()
{
	ApplyHazardToOverlappingActors();
}

void AZoneHazardVolume::OnHazardDeactivated()
{
	RemoveAllActiveEffects();
}

void AZoneHazardVolume::HandleActorEnteredHazard(AActor* Actor)
{
	ApplyHazardToActor(Actor);
}

void AZoneHazardVolume::HandleActorExitedHazard(AActor* Actor)
{
	RemoveHazardFromActor(Actor);
}

void AZoneHazardVolume::ApplyHazardToOverlappingActors()
{
	if (!HasAuthority() || !bHazardActive || !HazardBounds)
	{
		return;
	}

	TArray<AActor*> OverlappingActors;
	HazardBounds->GetOverlappingActors(OverlappingActors);
	for (AActor* Actor : OverlappingActors)
	{
		ApplyHazardToActor(Actor);
	}
}

void AZoneHazardVolume::ApplyHazardToActor(AActor* Actor)
{
	if (!HasAuthority() || !bHazardActive || !HazardEffectClass || !IsValid(Actor) || Actor == this)
	{
		return;
	}

	UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Actor);
	if (!IsValid(TargetASC))
	{
		return;
	}

	if (const FActiveGameplayEffectHandle* Existing = ActiveEffects.Find(TargetASC))
	{
		if (Existing->IsValid() && TargetASC->GetActiveGameplayEffect(*Existing) != nullptr)
		{
			return;
		}
		ActiveEffects.Remove(TargetASC);
	}

	FGameplayEffectContextHandle Context = TargetASC->MakeEffectContext();
	Context.AddSourceObject(this);
	Context.AddInstigator(nullptr, this);

	const FGameplayEffectSpecHandle Spec = TargetASC->MakeOutgoingSpec(HazardEffectClass, 1.f, Context);
	if (!Spec.IsValid())
	{
		return;
	}

	Spec.Data->SetSetByCallerMagnitude(ZoneGameplayTags::Data_Damage, DamagePerTick);
	if (TickPeriod > 0.f)
	{
		Spec.Data->Period = TickPeriod;
	}

	const FActiveGameplayEffectHandle Handle = TargetASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
	if (Handle.IsValid())
	{
		ActiveEffects.Add(TargetASC, Handle);
	}
}

void AZoneHazardVolume::RemoveHazardFromActor(AActor* Actor)
{
	if (!HasAuthority() || !Actor)
	{
		return;
	}

	UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Actor);
	if (!TargetASC)
	{
		return;
	}

	FActiveGameplayEffectHandle Handle;
	if (ActiveEffects.RemoveAndCopyValue(TargetASC, Handle) && Handle.IsValid())
	{
		TargetASC->RemoveActiveGameplayEffect(Handle);
	}
}

void AZoneHazardVolume::RemoveAllActiveEffects()
{
	for (const TPair<TWeakObjectPtr<UAbilitySystemComponent>, FActiveGameplayEffectHandle>& Entry : ActiveEffects)
	{
		if (UAbilitySystemComponent* TargetASC = Entry.Key.Get(); IsValid(TargetASC) && Entry.Value.IsValid())
		{
			TargetASC->RemoveActiveGameplayEffect(Entry.Value);
		}
	}
	ActiveEffects.Empty();
}
