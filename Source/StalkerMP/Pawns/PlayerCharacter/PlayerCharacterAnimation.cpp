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
#include "Kismet/KismetMathLibrary.h"


void UPlayerCharacterAnimation::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	PlayerCharacter = Cast<APlayerCharacter>(TryGetPawnOwner());
}

void UPlayerCharacterAnimation::NativeUpdateAnimation(float DeltaTimeX)
{
	if (PlayerCharacter)
	{
		UpdateMovingMode();
		UpdateSpeed();
		UpdateRotation();
		UpdateCrouching();
		UpdateInAir();
		UpdateAimRotation();
		UpdateWeaponHoldState();
		UpdateIsDoingLongAction();
	}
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
		USoundBase** StepSound = Map_StepSounds.Find(PhysicalSurface);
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

void UPlayerCharacterAnimation::UpdateMovingMode()
{
	MovingMode = PlayerCharacter->GetMovingMode();
}

void UPlayerCharacterAnimation::UpdateSpeed()
{
	Speed = PlayerCharacter->GetHorizontalVelocity().Size();
}

void UPlayerCharacterAnimation::UpdateRotation()
{
	const FVector HorizontalVelocity = PlayerCharacter->GetHorizontalVelocity();
	const FRotator Rotator = PlayerCharacter->GetActorRotation();
	Rotation = UKismetAnimationLibrary::CalculateDirection(HorizontalVelocity, Rotator);
}

void UPlayerCharacterAnimation::UpdateCrouching()
{
	IsCrouching = PlayerCharacter->bIsCrouched;
}

void UPlayerCharacterAnimation::UpdateInAir()
{
	IsInAir = PlayerCharacter->IsFalling();
	PlayerJumped = PlayerCharacter->bWasJumping;
}

void UPlayerCharacterAnimation::UpdateAimRotation()
{
	float Roll = PlayerCharacter->GetLookRotator().Pitch;

	if (Roll > 180)
	{
		AimRotation.Roll = (360 - Roll);
	}
	else
	{
		AimRotation.Roll = -1 * Roll;
	}
}

void UPlayerCharacterAnimation::UpdateWeaponHoldState()
{
	WeaponHoldState = PlayerCharacter->GetWeaponHoldState();
}

void UPlayerCharacterAnimation::UpdateIsDoingLongAction()
{
	IsDoingLongAction = PlayerCharacter->IsDoingLongAction();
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
		// create asset using the information
		UAnimMontage* NewMontage = UAnimMontage::CreateSlotAnimationAsDynamicMontage(Asset, SlotNodeName, 0.1f, 0.1f, 1, 1, -1, 0);

		if (NewMontage)
		{
			// if playing is successful, return the montage to allow more control if needed
			float PlayTime = Montage_Play(NewMontage, 1, EMontagePlayReturnType::MontageLength, 0, false);
			return PlayTime > 0.0f ? NewMontage : nullptr;
		}
	}

	return nullptr;
}
