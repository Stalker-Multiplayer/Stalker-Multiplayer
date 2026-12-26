// Fill out your copyright notice in the Description page of Project Settings.

#include "PlayerCharacterAnimation.h"

#include "StalkerMP/DataClasses/GlobalEnums.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"

#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/Skeleton.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "KismetAnimationLibrary.h"


void UPlayerCharacterAnimation::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	PlayerCharacter = Cast<APlayerCharacter>(TryGetPawnOwner());
	bHasValidCharacterSnapshot = false;
}

void UPlayerCharacterAnimation::NativeUninitializeAnimation()
{
	DynamicMontageCache.Reset();
	FireMontage = nullptr;
	bHasValidCharacterSnapshot = false;

	Super::NativeUninitializeAnimation();
}

void UPlayerCharacterAnimation::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	bHasValidCharacterSnapshot = IsValid(PlayerCharacter);
	if (!bHasValidCharacterSnapshot)
	{
		return;
	}

	SnapshotMovingMode = PlayerCharacter->GetMovingMode();
	SnapshotHorizontalVelocity = PlayerCharacter->GetHorizontalVelocity();
	SnapshotActorRotation = PlayerCharacter->GetActorRotation();
	SnapshotIsCrouching = PlayerCharacter->bIsCrouched;
	SnapshotIsFalling = PlayerCharacter->IsFalling();
	SnapshotWasJumping = PlayerCharacter->bWasJumping;
	SnapshotLookPitch = PlayerCharacter->GetLookRotator().Pitch;
	SnapshotWeaponHoldState = PlayerCharacter->GetWeaponHoldState();
	SnapshotIsDoingLongAction = PlayerCharacter->IsDoingLongAction();
}

void UPlayerCharacterAnimation::NativeThreadSafeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);

	if (!bHasValidCharacterSnapshot)
	{
		return;
	}

	MovingMode = SnapshotMovingMode;
	Speed = SnapshotHorizontalVelocity.Size();
	Rotation = UKismetAnimationLibrary::CalculateDirection(SnapshotHorizontalVelocity, SnapshotActorRotation);
	IsCrouching = SnapshotIsCrouching;
	IsInAir = SnapshotIsFalling;
	PlayerJumped = SnapshotWasJumping;
	AimRotation.Roll = (SnapshotLookPitch > 180.0f) ? (360.0f - SnapshotLookPitch) : (-1.0f * SnapshotLookPitch);
	WeaponHoldState = SnapshotWeaponHoldState;
	IsDoingLongAction = SnapshotIsDoingLongAction;
}

void UPlayerCharacterAnimation::OnStep()
{
	if (PlayerCharacter && PlayerCharacter->GetNetMode() != NM_DedicatedServer && !PlayerCharacter->IsFalling())
	{
		if (USoundBase* StepSound = GetStepSound())
		{
			UGameplayStatics::SpawnSoundAtLocation(GetWorld(), StepSound, GetStepSoundLocation(), FRotator::ZeroRotator, PlayerCharacter->GetMovingSpeedScale());
		}
	}
}

void UPlayerCharacterAnimation::OnLanded()
{
	if (PlayerCharacter && PlayerCharacter->GetNetMode() != NM_DedicatedServer)
	{
		if (USoundBase* StepSound = GetStepSound())
		{
			UGameplayStatics::SpawnSoundAtLocation(GetWorld(), StepSound, GetStepSoundLocation());
		}
	}
}

USoundBase* UPlayerCharacterAnimation::GetStepSound()
{
	bool IsOnGround = false;
	EPhysicalSurface PhysicalSurface = GetSurfaceType(IsOnGround);
	if (IsOnGround)
	{
		TObjectPtr<USoundBase>* StepSound = Map_StepSounds.Find(PhysicalSurface);
		if (!StepSound || !*StepSound)
		{
			return FallbackStepSound;
		}
		return *StepSound;
	}
	else
	{
		return nullptr;
	}
}

FVector UPlayerCharacterAnimation::GetStepSoundLocation()
{
	if (!PlayerCharacter)
	{
		return FVector::ZeroVector;
	}

	return PlayerCharacter->GetCapsuleComponent()->GetComponentLocation()
		- FVector(0, 0, PlayerCharacter->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

void UPlayerCharacterAnimation::SetWeaponTorso(ETorsoAnimation TorsoAnimation, float ReloadTime, float DrawTime, float HolsterTime)
{
	CurrentTorsoAnimation = TorsoAnimation;
	const auto GetRate = [TorsoAnimation](const TMap<ETorsoAnimation, float>& Lengths, float Time)
	{
		const float* Length = Lengths.Find(TorsoAnimation);
		return Length && *Length > KINDA_SMALL_NUMBER && Time > KINDA_SMALL_NUMBER ? *Length / Time : 1.0f;
	};

	ReloadAnimationRate = GetRate(Map_ReloadAnimationLength, ReloadTime);
	DrawAnimationRate = GetRate(Map_DrawAnimationLength, DrawTime);
	DrawCrouchedAnimationRate = GetRate(Map_DrawCrouchedAnimationLength, DrawTime);
	HolsterAnimationRate = GetRate(Map_HolsterAnimationLength, HolsterTime);
	HolsterCrouchedAnimationRate = GetRate(Map_HolsterCrouchedAnimationLength, HolsterTime);
}

void UPlayerCharacterAnimation::PlayAttackAnimation(bool PrimaryAnimation)
{
	if (!PlayerCharacter || PlayerCharacter->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	const auto& Animations = PrimaryAnimation ? Map_PrimaryFireAnimations : Map_SecondaryFireAnimations;
	const FFireAnimationStruct* Stances = Animations.Find(CurrentTorsoAnimation);
	if (!Stances)
	{
		return;
	}

	// Blend out the previous slot even if the stance changed between shots.
	StopAttackAnimation();
	const bool bAiming = PlayerCharacter->GetMovingMode() == EMovingMode::Aimimg;
	if (PlayerCharacter->bIsCrouched)
	{
		FireMontage = bAiming
			? PlayAttackAnimationForSlot(Stances->CrouchingAiming, FName("CrouchingAimingFireSlot"))
			: PlayAttackAnimationForSlot(Stances->Crouching, FName("CrouchingFireSlot"));
	}
	else
	{
		FireMontage = bAiming
			? PlayAttackAnimationForSlot(Stances->StandingAiming, FName("StandingAimingFireSlot"))
			: PlayAttackAnimationForSlot(Stances->Standing, FName("StandingFireSlot"));
	}
}

void UPlayerCharacterAnimation::StopAttackAnimation()
{
	if (FireMontage)
	{
		Montage_Stop(0.1f, FireMontage);
		FireMontage = nullptr;
	}
}

UAnimMontage* UPlayerCharacterAnimation::PlayAttackAnimationForSlot(UAnimSequenceBase* Asset, FName SlotNodeName)
{
	if (Asset && CurrentSkeleton && CurrentSkeleton == Asset->GetSkeleton())
	{
		return DynamicMontageCache.PlayCachedSlotAnimation(
			*this,
			Asset,
			SlotNodeName,
			0.1f,
			0.1f,
			1.0f,
			1,
			-1.0f,
			0.0f,
			/*bStopAllMontages=*/false);
	}

	return nullptr;
}
