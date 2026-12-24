#include "ZoneNPCCharacter.h"

#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Perception/AISense_Damage.h"
#include "Sound/SoundBase.h"
#include "StalkerMP/Health/HealthComponent.h"
#include "StalkerMP/Health/ZoneHealthSet.h"
#include "StalkerMP/NPC/ZoneNPCController.h"

AZoneNPCCharacter::AZoneNPCCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	bReplicates = true;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AZoneNPCController::StaticClass();

	AbilitySystem = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystem"));
	AbilitySystem->SetIsReplicated(true);
	AbilitySystem->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);

	HealthSet = CreateDefaultSubobject<UZoneHealthSet>(TEXT("HealthSet"));
	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
}

void AZoneNPCCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AZoneNPCCharacter, bIsDead);
}

void AZoneNPCCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	if (HasAuthority() && GetWorld() && GetWorld()->IsGameWorld())
	{
		AbilitySystem->InitAbilityActorInfo(this, this);
		HealthComponent->OnOutOfHealth.BindUObject(this, &AZoneNPCCharacter::Die);
		HealthComponent->OnDamageApplied.AddUObject(this, &AZoneNPCCharacter::HandleDamageApplied);
		HealthComponent->InitializeHealth(*AbilitySystem, *HealthSet, InitialMaxHealth);

		if (!InitialTags.IsEmpty())
		{
			AbilitySystem->AddLooseGameplayTags(InitialTags);
		}
	}
}

void AZoneNPCCharacter::BeginPlay()
{
	Super::BeginPlay();
}

void AZoneNPCCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

float AZoneNPCCharacter::GetHealth() const
{
	if (bIsDead || !HealthSet)
	{
		return 0.f;
	}

	return HealthSet->GetHealth();
}

float AZoneNPCCharacter::GetRadiation() const
{
	return bIsDead || !HealthSet ? 0.f : HealthSet->GetRadiation();
}

float AZoneNPCCharacter::GetRadiationResistance() const
{
	return bIsDead || !HealthSet ? 0.f : HealthSet->GetRadiationResistance();
}

void AZoneNPCCharacter::HandleDamageApplied(float ActualDamage, AActor* DamageCauser, AController* InstigatedBy, FGameplayTag DamageTypeTag)
{
	if (HasAuthority() && !bIsDead && ActualDamage > 0.f)
	{
		AActor* InstigatorActor = InstigatedBy ? static_cast<AActor*>(InstigatedBy->GetPawn()) : nullptr;
		if (!InstigatorActor)
		{
			InstigatorActor = DamageCauser;
		}
		UAISense_Damage::ReportDamageEvent(
			GetWorld(),
			this,
			InstigatorActor,
			ActualDamage,
			InstigatorActor ? InstigatorActor->GetActorLocation() : GetActorLocation(),
			GetActorLocation());
		Multicast_PlayHurtSound();
	}
}

void AZoneNPCCharacter::Multicast_PlayHurtSound_Implementation()
{
	if (!IsRunningDedicatedServer() && HurtSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, HurtSound, GetActorLocation());
	}
}

void AZoneNPCCharacter::Die(AController* InstigatedBy, AActor* DamageCauser)
{
	if (!HasAuthority() || bIsDead)
	{
		return;
	}

	bIsDead = true;
	ApplyDeathState();
	OnNPCDead.Broadcast(this);
	ForceNetUpdate();
}

void AZoneNPCCharacter::OnRep_IsDead()
{
	if (bIsDead)
	{
		ApplyDeathState();
	}
}

void AZoneNPCCharacter::ApplyDeathState()
{
	if (!IsRunningDedicatedServer() && DeathSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, DeathSound, GetActorLocation());
	}
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->DisableMovement();
	}

	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}
