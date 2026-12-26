#include "ZoneGameplayAbility_ThrowBolt.h"

#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "StalkerMP/GameplayTags/ZoneGameplayTags.h"
#include "StalkerMP/Hazards/ZoneBoltActor.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"

UZoneGameplayAbility_ThrowBolt::UZoneGameplayAbility_ThrowBolt()
{
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	SetAssetTags(FGameplayTagContainer(ZoneGameplayTags::Ability_ThrowBolt));
	ActivationBlockedTags.AddTag(ZoneGameplayTags::State_Dead);
	ActivationBlockedTags.AddTag(ZoneGameplayTags::State_UsingItem);

	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag = ZoneGameplayTags::Ability_ThrowBolt;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(TriggerData);
}

void UZoneGameplayAbility_ThrowBolt::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	if (!HasAuthority(&ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	APlayerCharacter* Character = Cast<APlayerCharacter>(ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr);
	UWorld* World = Character ? Character->GetWorld() : nullptr;
	TSubclassOf<AZoneBoltActor> BoltClass = Character ? Character->BoltActorClass : nullptr;

	if (!IsValid(Character) || Character->GetIsDead() || !World || !BoltClass)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	const double Now = World->GetTimeSeconds();
	if (Now - LastBoltThrowTime < Character->BoltThrowRecoveryTime * 0.9f)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	LastBoltThrowTime = Now;

	const float ThrowStrength = TriggerEventData ? FMath::Clamp(TriggerEventData->EventMagnitude, 0.f, 1.f) : 0.5f;

	const FRotator ViewRotation = Character->GetController() ? Character->GetControlRotation() : Character->LookRotator;
	const FRotationMatrix ViewMatrix(ViewRotation);
	const FVector Forward = ViewMatrix.GetUnitAxis(EAxis::X);
	const FVector Right = ViewMatrix.GetUnitAxis(EAxis::Y);
	const FVector Up = ViewMatrix.GetUnitAxis(EAxis::Z);

	const FVector ViewOrigin = Character->PlayerCamera
		? Character->PlayerCamera->GetComponentLocation()
		: Character->GetActorLocation() + FVector(0.f, 0.f, Character->BaseEyeHeight);

	// Spawn from right-hand position (matches BoltHandMesh offset) and aim toward crosshair convergence point
	const FVector SpawnLocation = ViewOrigin + Forward * 40.f + Right * 14.f - Up * 10.f;
	const FVector AimTarget = ViewOrigin + Forward * 1200.f + Up * 80.f;
	const FRotator ThrowRotation = (AimTarget - SpawnLocation).Rotation();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = Character;
	SpawnParams.Instigator = Character;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (AZoneBoltActor* Bolt = World->SpawnActor<AZoneBoltActor>(BoltClass, SpawnLocation, ThrowRotation, SpawnParams))
	{
		const float Speed = FMath::Lerp(Character->BoltThrowSpeedMin, Character->BoltThrowSpeedMax, ThrowStrength);
		Bolt->SetThrowSpeed(Speed);
		Bolt->ForceNetUpdate();
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
