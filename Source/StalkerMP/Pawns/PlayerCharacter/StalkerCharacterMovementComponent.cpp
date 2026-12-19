#include "StalkerCharacterMovementComponent.h"

#include "PlayerCharacter.h"

namespace
{
	using FMove = FSavedMove_Character;
	constexpr uint8 WalkFlag = FMove::FLAG_Custom_0;
	constexpr uint8 SprintFlag = FMove::FLAG_Custom_1;
	constexpr uint8 ForwardFlag = FMove::FLAG_Custom_2;
	constexpr uint8 AimFlag = FMove::FLAG_Custom_3;

	class FStalkerSavedMove final : public FSavedMove_Character
	{
		uint8 RequestedFlags = 0;

	public:
		virtual void Clear() override
		{
			FSavedMove_Character::Clear();
			RequestedFlags = 0;
		}

		virtual void SetMoveFor(ACharacter* Character, float InDeltaTime, const FVector& NewAccel,
			FNetworkPredictionData_Client_Character& ClientData) override
		{
			FSavedMove_Character::SetMoveFor(Character, InDeltaTime, NewAccel, ClientData);
			RequestedFlags = CastChecked<UStalkerCharacterMovementComponent>(Character->GetCharacterMovement())->GetRequestedFlags();
		}

		virtual uint8 GetCompressedFlags() const override
		{
			return FSavedMove_Character::GetCompressedFlags() | RequestedFlags;
		}

		virtual bool CanCombineWith(const FSavedMovePtr& Other, ACharacter* Character, float MaxDelta) const override
		{
			return GetCompressedFlags() == Other->GetCompressedFlags()
				&& FSavedMove_Character::CanCombineWith(Other, Character, MaxDelta);
		}
	};

	class FStalkerClientPredictionData final : public FNetworkPredictionData_Client_Character
	{
	public:
		using FNetworkPredictionData_Client_Character::FNetworkPredictionData_Client_Character;

		virtual FSavedMovePtr AllocateNewMove() override
		{
			return FSavedMovePtr(new FStalkerSavedMove());
		}
	};
}

FNetworkPredictionData_Client* UStalkerCharacterMovementComponent::GetPredictionData_Client() const
{
	if (!ClientPredictionData)
	{
		auto* MutableThis = const_cast<UStalkerCharacterMovementComponent*>(this);
		MutableThis->ClientPredictionData = new FStalkerClientPredictionData(*this);
	}
	return ClientPredictionData;
}

uint8 UStalkerCharacterMovementComponent::GetRequestedFlags() const
{
	const auto* Body = Cast<APlayerCharacter>(CharacterOwner);
	if (!Body || Body->GetIsDead()) { return 0; }
	return (Body->bWalkActionPressed ? WalkFlag : 0)
		| (Body->bSprintActionPressed ? SprintFlag : 0)
		| (Body->bMoveForwardPressed ? ForwardFlag : 0)
		| (Body->bAimActionPressed ? AimFlag : 0);
}

void UStalkerCharacterMovementComponent::ApplyRequestedFlags(uint8 Flags)
{
	auto* Body = Cast<APlayerCharacter>(CharacterOwner);
	if (!Body || Body->GetIsDead()) { return; }
	Body->bWalkActionPressed = (Flags & WalkFlag) != 0;
	const bool bSprint = (Flags & SprintFlag) != 0;
	if (!bSprint)
	{
		Body->bAwaitingSprintRelease = false;
	}
	Body->bSprintActionPressed = bSprint && !Body->bAwaitingSprintRelease;
	Body->bMoveForwardPressed = (Flags & ForwardFlag) != 0;
	Body->bAimActionPressed = (Flags & AimFlag) != 0 && Body->CanAim();
	Body->UpdateMovingMode();
}

void UStalkerCharacterMovementComponent::UpdateFromCompressedFlags(uint8 Flags)
{
	Super::UpdateFromCompressedFlags(Flags);
	ApplyRequestedFlags(Flags);
}

bool UStalkerCharacterMovementComponent::ClientUpdatePositionAfterServerUpdate()
{
	// MoveAutonomous restores each historical move through UpdateFromCompressedFlags.
	// Keep input received since the last saved move for the next local prediction.
	const uint8 CurrentInput = GetRequestedFlags();
	const bool bReplayed = Super::ClientUpdatePositionAfterServerUpdate();
	if (bReplayed)
	{
		ApplyRequestedFlags(CurrentInput);
	}
	return bReplayed;
}

float UStalkerCharacterMovementComponent::GetMaxSpeed() const
{
	const auto* Body = Cast<APlayerCharacter>(CharacterOwner);
	if (!Body || (MovementMode != MOVE_Walking && MovementMode != MOVE_NavWalking && MovementMode != MOVE_Falling))
	{
		return Super::GetMaxSpeed();
	}

	const bool bCrouched = IsCrouching() && MovementMode != MOVE_Falling;
	float Speed = bCrouched ? Body->CrouchRunningSpeed : Body->RunningSpeed;
	switch (Body->MovingMode)
	{
	case EMovingMode::Aimimg:
		Speed = bCrouched ? Body->CrouchAimimgSpeed : Body->AimimgSpeed;
		break;
	case EMovingMode::Walking:
		Speed = bCrouched ? Body->CrouchWalkingSpeed : Body->WalkingSpeed;
		break;
	case EMovingMode::Sprinting:
		Speed = bCrouched ? Body->CrouchSprintingSpeed : Body->SprintingSpeed;
		break;
	default:
		break;
	}
	return Speed * Body->JustLandedSpeedScale;
}
