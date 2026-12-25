// Fill out your copyright notice in the Description page of Project Settings.

#include "PlayerCharacter.h"
#include "StalkerMP/Input/StalkerInputConfig.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"

#include "PlayerFlashlight.h"
#include "StalkerCharacterMovementComponent.h"
#include "StalkerMP/StalkerMP.h"
#include "StalkerMP/StalkerMPGameInstance.h"
#include "StalkerMP/DataClasses/GlobalEnums.h"
#include "StalkerMP/GameModes/BasePlayerController.h"
#include "StalkerMP/GameplayTags/ZoneGameplayTags.h"
#include "StalkerMP/Hazards/ZoneBoltActor.h"
#include "StalkerMP/Hazards/ZoneGeigerComponent.h"
#include "StalkerMP/Health/HealthComponent.h"
#include "StalkerMP/Health/ZoneHealthSet.h"
#include "StalkerMP/Pawns/ZoomableCameraManager.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacterUI.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacterAnimation.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerHandsAnimation.h"
#include "StalkerMP/Items/HUD/InventoryUI.h"
#include "StalkerMP/Items/DeadBodyBackpack.h"
#include "StalkerMP/Items/BaseItem.h"
#include "StalkerMP/Items/BaseStackableItem.h"
#include "StalkerMP/Items/ArmorItem.h"
#include "StalkerMP/Items/BaseWeaponItem.h"
#include "StalkerMP/Items/MeleeWeaponItem.h"
#include "StalkerMP/Items/FirearmWeaponItem.h"
#include "StalkerMP/Items/InventoryComponent.h"

#include "AbilitySystemComponent.h"
#include "Components/AudioComponent.h"
#include "Components/InputComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/MaterialBillboardComponent.h"
#include "Components/SphereComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Scene.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Sound/SoundBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Animation/AnimBlueprint.h"
#include "Net/UnrealNetwork.h"




// ------------------------------------------------------------------------- Engine override --------------------------------------------------------------------------

APlayerCharacter::APlayerCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UStalkerCharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;


	// Components

	SetNetCullDistanceSquared(2500000000.0f);

	AbilitySystem = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystem"));
	AbilitySystem->SetIsReplicated(true);
	AbilitySystem->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);
	HealthSet = CreateDefaultSubobject<UZoneHealthSet>(TEXT("HealthSet"));
	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
	GeigerComponent = CreateDefaultSubobject<UZoneGeigerComponent>(TEXT("GeigerComponent"));
	BoltActorClass = AZoneBoltActor::StaticClass();

	GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -90), FRotator(0, -90, 0));
	GetMesh()->bCastHiddenShadow = true;
	GetMesh()->SetOwnerNoSee(true);

	GetCapsuleComponent()->SetCapsuleRadius(40);

	PlayerCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("PlayerCamera"));
	PlayerCamera->PrimaryComponentTick.bCanEverTick = false;
	PlayerCamera->PrimaryComponentTick.bStartWithTickEnabled = false;
	PlayerCamera->SetRelativeLocationAndRotation(FVector(0, 0, 80), FRotator(0, 0, 0));
	PlayerCamera->bUsePawnControlRotation = true;
	PlayerCamera->SetupAttachment(GetCapsuleComponent());

	Flashlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("Flashlight"));
	Flashlight->SetupAttachment(PlayerCamera);
	FlashlightGlow = CreateDefaultSubobject<UMaterialBillboardComponent>(TEXT("FlashlightGlow"));
	PlayerFlashlight::Configure(*Flashlight, *FlashlightGlow);

	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("FirstPersonMesh"));
	FirstPersonMesh->SetOnlyOwnerSee(true);
	FirstPersonMesh->bCastDynamicShadow = false;
	FirstPersonMesh->CastShadow = true;
	FirstPersonMesh->bSelfShadowOnly = true;
	FirstPersonMesh->SetRelativeRotation(FRotator(0, 90, 0));
	FirstPersonMesh->SetRelativeLocation(FVector(0, 0, -20));
	FirstPersonMesh->SetupAttachment(PlayerCamera);

	BoltHandMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BoltHandMesh"));
	BoltHandMesh->SetupAttachment(FirstPersonMesh, TEXT("lead_gun"));
	BoltHandMesh->SetOnlyOwnerSee(true);
	BoltHandMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BoltHandMesh->SetCanEverAffectNavigation(false);
	BoltHandMesh->bCastDynamicShadow = false;
	BoltHandMesh->SetRelativeLocation(FVector::ZeroVector);
	BoltHandMesh->SetRelativeRotation(FRotator::ZeroRotator);
	BoltHandMesh->SetRelativeScale3D(FVector(1.0f));
	BoltHandMesh->SetVisibility(false);

	ActionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("PickupSphere"));
	ActionSphere->PrimaryComponentTick.bCanEverTick = false;
	ActionSphere->PrimaryComponentTick.bStartWithTickEnabled = false;
	ActionSphere->SetCollisionProfileName(TEXT("ActionSource"));
	ActionSphere->CanCharacterStepUpOn = ECB_No;
	ActionSphere->SetGenerateOverlapEvents(true);
	ActionSphere->SetCanEverAffectNavigation(false);
	ActionSphere->SetSphereRadius(180);
	ActionSphere->SetRelativeLocation(FVector(0, 0, 60));
	ActionSphere->SetupAttachment(GetCapsuleComponent());

	InventoryComponent = CreateDefaultSubobject<UInventoryComponent>(TEXT("Inventory"));
	InventoryComponent->PrimaryComponentTick.bCanEverTick = false;
	InventoryComponent->PrimaryComponentTick.bStartWithTickEnabled = false;
	InventoryComponent->SetupAttachment(RootComponent);


	// Movement

	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
	GetCharacterMovement()->bCanWalkOffLedgesWhenCrouching = true;
	GetCharacterMovement()->MaxAcceleration = 1024;
	GetCharacterMovement()->BrakingFrictionFactor = 1;
	GetCharacterMovement()->BrakingDecelerationWalking = 1024;
	GetCharacterMovement()->SetWalkableFloorAngle(60);
	GetCharacterMovement()->bMaintainHorizontalGroundVelocity = false;

	GetCapsuleComponent()->SetCapsuleHalfHeight(90.0);
	GetCharacterMovement()->SetCrouchedHalfHeight(60);
}

// Called to bind functionality to input
void APlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	check(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	const UStalkerInputConfig* InputConfig = UStalkerInputConfig::Get();
	if (!EnhancedInput || !InputConfig)
	{
		return;
	}

	if (InputConfig->IA_MoveForward)
	{
		EnhancedInput->BindAction(InputConfig->IA_MoveForward, ETriggerEvent::Triggered, this, &APlayerCharacter::HandleMoveForwardTriggered);
		EnhancedInput->BindAction(InputConfig->IA_MoveForward, ETriggerEvent::Completed, this, &APlayerCharacter::HandleMoveForwardCompleted);
		EnhancedInput->BindAction(InputConfig->IA_MoveForward, ETriggerEvent::Canceled, this, &APlayerCharacter::HandleMoveForwardCompleted);
	}
	if (InputConfig->IA_MoveBackward)
	{
		EnhancedInput->BindAction(InputConfig->IA_MoveBackward, ETriggerEvent::Triggered, this, &APlayerCharacter::HandleMoveBackwardTriggered);
	}
	if (InputConfig->IA_StrafeLeft)
	{
		EnhancedInput->BindAction(InputConfig->IA_StrafeLeft, ETriggerEvent::Triggered, this, &APlayerCharacter::HandleStrafeLeftTriggered);
	}
	if (InputConfig->IA_StrafeRight)
	{
		EnhancedInput->BindAction(InputConfig->IA_StrafeRight, ETriggerEvent::Triggered, this, &APlayerCharacter::HandleStrafeRightTriggered);
	}
	if (InputConfig->IA_Look)
	{
		EnhancedInput->BindAction(InputConfig->IA_Look, ETriggerEvent::Triggered, this, &APlayerCharacter::HandleLook);
	}

	if (InputConfig->IA_Jump)
	{
		EnhancedInput->BindAction(InputConfig->IA_Jump, ETriggerEvent::Started, this, &APlayerCharacter::CallJump);
		EnhancedInput->BindAction(InputConfig->IA_Jump, ETriggerEvent::Completed, this, &APlayerCharacter::CallStopJumping);
		EnhancedInput->BindAction(InputConfig->IA_Jump, ETriggerEvent::Canceled, this, &APlayerCharacter::CallStopJumping);
	}
	if (InputConfig->IA_Crouch)
	{
		EnhancedInput->BindAction(InputConfig->IA_Crouch, ETriggerEvent::Started, this, &APlayerCharacter::CallCrouch);
		EnhancedInput->BindAction(InputConfig->IA_Crouch, ETriggerEvent::Completed, this, &APlayerCharacter::CallUnCrouch);
		EnhancedInput->BindAction(InputConfig->IA_Crouch, ETriggerEvent::Canceled, this, &APlayerCharacter::CallUnCrouch);
	}
	if (InputConfig->IA_Walk)
	{
		EnhancedInput->BindAction(InputConfig->IA_Walk, ETriggerEvent::Started, this, &APlayerCharacter::Walk);
		EnhancedInput->BindAction(InputConfig->IA_Walk, ETriggerEvent::Completed, this, &APlayerCharacter::StopWalking);
		EnhancedInput->BindAction(InputConfig->IA_Walk, ETriggerEvent::Canceled, this, &APlayerCharacter::StopWalking);
	}
	if (InputConfig->IA_Sprint)
	{
		EnhancedInput->BindAction(InputConfig->IA_Sprint, ETriggerEvent::Started, this, &APlayerCharacter::Sprint);
		EnhancedInput->BindAction(InputConfig->IA_Sprint, ETriggerEvent::Completed, this, &APlayerCharacter::StopSprinting);
		EnhancedInput->BindAction(InputConfig->IA_Sprint, ETriggerEvent::Canceled, this, &APlayerCharacter::StopSprinting);
	}

	if (InputConfig->IA_Action)
	{
		EnhancedInput->BindAction(InputConfig->IA_Action, ETriggerEvent::Started, this, &APlayerCharacter::DoAction);
	}
	if (InputConfig->IA_ToggleFlashlight)
	{
		EnhancedInput->BindAction(InputConfig->IA_ToggleFlashlight, ETriggerEvent::Started, this, &APlayerCharacter::ToggleFlashlight);
	}
	if (InputConfig->IA_ThrowBolt)
	{
		EnhancedInput->BindAction(InputConfig->IA_ThrowBolt, ETriggerEvent::Started, this, &APlayerCharacter::ThrowBolt);
	}

	if (InputConfig->IA_FirePrimary)
	{
		EnhancedInput->BindAction(InputConfig->IA_FirePrimary, ETriggerEvent::Started, this, &APlayerCharacter::StartFiringPrimary);
		EnhancedInput->BindAction(InputConfig->IA_FirePrimary, ETriggerEvent::Completed, this, &APlayerCharacter::StopFiringPrimary);
		EnhancedInput->BindAction(InputConfig->IA_FirePrimary, ETriggerEvent::Canceled, this, &APlayerCharacter::StopFiringPrimary);
	}
	if (InputConfig->IA_FireSecondary)
	{
		EnhancedInput->BindAction(InputConfig->IA_FireSecondary, ETriggerEvent::Started, this, &APlayerCharacter::StartFiringSecondary);
		EnhancedInput->BindAction(InputConfig->IA_FireSecondary, ETriggerEvent::Completed, this, &APlayerCharacter::StopFiringSecondary);
		EnhancedInput->BindAction(InputConfig->IA_FireSecondary, ETriggerEvent::Canceled, this, &APlayerCharacter::StopFiringSecondary);
	}

	if (InputConfig->IA_PickWeapon1)
	{
		EnhancedInput->BindAction(InputConfig->IA_PickWeapon1, ETriggerEvent::Started, this, &APlayerCharacter::UseWeapon1);
	}
	if (InputConfig->IA_PickWeapon2)
	{
		EnhancedInput->BindAction(InputConfig->IA_PickWeapon2, ETriggerEvent::Started, this, &APlayerCharacter::UseWeapon2);
	}
	if (InputConfig->IA_PickWeapon3)
	{
		EnhancedInput->BindAction(InputConfig->IA_PickWeapon3, ETriggerEvent::Started, this, &APlayerCharacter::UseWeapon3);
	}

	if (InputConfig->IA_UseBandage)
	{
		EnhancedInput->BindAction(InputConfig->IA_UseBandage, ETriggerEvent::Started, this, &APlayerCharacter::UseBandage);
	}
	if (InputConfig->IA_UseFirstAidKit)
	{
		EnhancedInput->BindAction(InputConfig->IA_UseFirstAidKit, ETriggerEvent::Started, this, &APlayerCharacter::UseFirstAidKit);
	}

	if (InputConfig->IA_Reload)
	{
		EnhancedInput->BindAction(InputConfig->IA_Reload, ETriggerEvent::Started, this, &APlayerCharacter::ReloadWeapon);
	}
	if (InputConfig->IA_SwitchFireMode)
	{
		EnhancedInput->BindAction(InputConfig->IA_SwitchFireMode, ETriggerEvent::Started, this, &APlayerCharacter::SwitchWeaponFireMode);
	}

	if (InputConfig->IA_ToggleInventory)
	{
		EnhancedInput->BindAction(InputConfig->IA_ToggleInventory, ETriggerEvent::Started, this, &APlayerCharacter::ToggleInventory);
	}
}

void APlayerCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(APlayerCharacter, MovingMode, COND_SkipOwner);
	DOREPLIFETIME(APlayerCharacter, ArmorItem);
	DOREPLIFETIME(APlayerCharacter, WeaponItem);
	DOREPLIFETIME(APlayerCharacter, WeaponHoldState);
	DOREPLIFETIME(APlayerCharacter, LongAction);
	DOREPLIFETIME(APlayerCharacter, IsDead);
	DOREPLIFETIME(APlayerCharacter, bFlashlightOn);
	DOREPLIFETIME(APlayerCharacter, bBoltEquipped);
}

UAbilitySystemComponent* APlayerCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystem;
}

void APlayerCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	if (HasAuthority() && GetWorld() && GetWorld()->IsGameWorld())
	{
		HealthComponent->OnOutOfHealth.BindUObject(this, &APlayerCharacter::Die);
		HealthComponent->OnDamageApplied.AddUObject(this, &APlayerCharacter::HandleDamageApplied);
		HealthComponent->InitializeHealth(*AbilitySystem, *HealthSet, MaxHealth);
	}
}

void APlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (!ArmorItem || GetNetMode() == NM_DedicatedServer)
	{
		GetMesh()->SetSkeletalMesh(DefaultCharacterMesh, false);
		FirstPersonMesh->SetSkeletalMesh(DefaultHandsMesh, false);
	}

	StandCrouchCameraDiff = GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - GetCharacterMovement()->GetCrouchedHalfHeight();

	UpdateMovingMode();
	bReadyForPresentation = true;
	RefreshLocalPresentation();
}

void APlayerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	bReadyForPresentation = false;
	RefreshLocalPresentation();
	// Either the controller or its weak pawn reference may already have expired.
	DetachLocalPresentation();

	if (HasAuthority())
	{
		RemoveArmorPassiveEffect();
		AfterLongAction.Unbind();
		GetWorld()->GetTimerManager().ClearAllTimersForObject(this);
		if (EndPlayReason == EEndPlayReason::Destroyed && InventoryComponent)
		{
			InventoryComponent->DestroyAllItems();
		}
	}

	Super::EndPlay(EndPlayReason);
}

void APlayerCharacter::Tick(float DeltaSeconds)
{
	UpdateAngles(DeltaSeconds);

	if (JustLandedSpeedScale < 1)
	{
		JustLandedSpeedScale = SecondsToRestoreFromFullFallStop > KINDA_SMALL_NUMBER
			? FMath::Min(1.0f, JustLandedSpeedScale + DeltaSeconds / SecondsToRestoreFromFullFallStop)
			: 1.0f;
	}

	// GetBaseAimRotation reconstructs pitch from APawn::RemoteViewPitch on simulated proxies.
	LookRotator = Controller ? GetControlRotation() : GetBaseAimRotation();

	if (bFlashlightOn)
	{
		PlayerFlashlight::UpdateRemoteRotation(*Flashlight, *this, LookRotator);
	}

	if (HasAuthority() && (bWaitingForLongAction || IsDoingLongAction()) && ShouldCancelLongAction())
	{
		EndLongAction();
	}

	if (IsLocallyControlled())
	{
		UpdateBoltHandVisual(DeltaSeconds);

		if (!IsDead && IsValid(FirearmWeaponItem) && FirearmWeaponItem == WeaponItem)
		{
			FirearmWeaponItem->UpdateLocalEquipment(DeltaSeconds, *this);
		}

		if (OpenDeadBodyBackpack && (!IsValid(OpenDeadBodyBackpack) || !ActionSphere->IsOverlappingActor(OpenDeadBodyBackpack)))
		{
			OpenDeadBodyBackpack = nullptr;
			if (InventoryUI)
			{
				InventoryUI->SetDeadBodyBackpack(nullptr);
			}
		}

		if (PainStrength > 0)
		{
			PainStrength -= PAIN_DECREASE_SPEED * DeltaSeconds;

			if (PainStrength < 0) {
				PainStrength = 0;
			}
		}
	}

	Super::Tick(DeltaSeconds);
}

void APlayerCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	if (NewController && NewController->PlayerState)
	{
		PlayerName = NewController->PlayerState->GetPlayerName();
	}
	InventoryComponent->OnPossess();
	RefreshControllerState();
}

void APlayerCharacter::UnPossessed()
{
	SetFlashlightOn(false);
	EndLongAction();
	if (HasAuthority() && WeaponHoldState == EWeaponHoldState::Hiding)
	{
		DrawEquippedItem();
	}
	bAimActionPressed = bWalkActionPressed = bSprintActionPressed = bMoveForwardPressed = false;
	UpdateMovingMode();

	GetMovementComponent()->StopMovementImmediately();

	Super::UnPossessed();
	RefreshControllerState();
}

void APlayerCharacter::OnRep_Controller()
{
	Super::OnRep_Controller();
	RefreshControllerState();
}

void APlayerCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();
	RefreshControllerState();
}

void APlayerCharacter::RefreshControllerState()
{
	// The body and its attributes survive a controller change. Refresh only cached actor info.
	if (AbilitySystem && AbilitySystem->HasBeenInitialized())
	{
		AbilitySystem->RefreshAbilityActorInfo();
	}
	RefreshLocalPresentation();
}

void APlayerCharacter::AddControllerYawInput(float Val)
{
	if (ABasePlayerController* PlayerController = GetController<ABasePlayerController>())
	{
		Super::AddControllerYawInput(Val * PlayerController->GetHorizontalSensitivity());
	}
}

void APlayerCharacter::AddControllerPitchInput(float Val)
{
	if (ABasePlayerController* PlayerController = GetController<ABasePlayerController>())
	{
		Super::AddControllerPitchInput(Val * PlayerController->GetVerticalSensitivity());
	}
}

void APlayerCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);

	const float VerticalVelocity = GetVelocity().Z
		+ MinVerticalVelocityToGetFallDamage
		+ (ArmorItem ? ArmorItem->GetFallVelocityReduction() : 0);

	if (HasAuthority())
	{
		if (VerticalVelocity < 0)
		{
			const float FallDamage = -VerticalVelocity / 10.0f;

			HealthComponent->TryApplyDamage(FallDamage, GetController(), this, ZoneGameplayTags::Damage_Type_Fall);

			if (FirearmWeaponItem && WeaponHoldState == EWeaponHoldState::Reloading)
			{
				FirearmWeaponItem->CancelReload();
			}
		}
	}

	if (VerticalVelocity < 0)
	{
		JustLandedSpeedScale = MinJustLandedSpeedScale;
	}
	else
	{
		JustLandedSpeedScale = MinVerticalVelocityToGetFallDamage > 0
			? FMath::Min(1.0f, VerticalVelocity / MinVerticalVelocityToGetFallDamage)
			: 1.0f;
	}

	if (UPlayerCharacterAnimation* Animation = Cast<UPlayerCharacterAnimation>(GetMesh()->GetAnimInstance()))
	{
		Animation->OnLanded();
	}
}



// ------------------------------------------------------------------------- Movement --------------------------------------------------------------------------

bool APlayerCharacter::ShouldCancelLongAction()
{
	return bSprintActionPressed && GetVelocity().Size() >= (bIsCrouched ? CrouchCancelLongActionSpeedThreshold : CancelLongActionSpeedThreshold);
}

void APlayerCharacter::UpdateMovingMode()
{
	// Simulated proxies receive the mode, but do not have the owner's input flags.
	if (!HasAuthority() && !IsLocallyControlled())
	{
		return;
	}

	const bool bUsingItem = IsDoingLongAction();
	const bool bCanSprint = bSprintActionPressed && ArmorAllowsRunning()
		&& (bUsingItem || WeaponHoldState != EWeaponHoldState::Reloading);
	if (!bUsingItem && bAimActionPressed)
	{
		MovingMode = EMovingMode::Aimimg;
	}
	else if (bUsingItem ? !bCanSprint : bWalkActionPressed)
	{
		MovingMode = EMovingMode::Walking;
	}
	else if (bCanSprint)
	{
		MovingMode = bMoveForwardPressed ? EMovingMode::Sprinting : EMovingMode::SprintingToSide;
	}
	else
	{
		MovingMode = EMovingMode::Running;
	}

	const bool bOrientToMovement = MovingMode == EMovingMode::Sprinting;
	bUseControllerRotationYaw = !bOrientToMovement;
	GetCharacterMovement()->bOrientRotationToMovement = bOrientToMovement;
}

void APlayerCharacter::UpdateAngles(float DeltaTime)
{
	// UnCrouch can be deferred by an obstruction until a later movement update.
	TargetCameraCrouchLerp = bIsCrouched ? 1.0f : 0.0f;
	if (CameraCrouchLerp == TargetCameraCrouchLerp)
	{
		return;
	}

	CameraCrouchLerp = SecondsToCrouch > KINDA_SMALL_NUMBER
		? FMath::FInterpConstantTo(CameraCrouchLerp, TargetCameraCrouchLerp, DeltaTime, 1.0f / SecondsToCrouch)
		: TargetCameraCrouchLerp;

	FVector CameraLocationOffset = UKismetMathLibrary::VLerp(StandingCameraOffset, CrouchingCameraOffset, CameraCrouchLerp);
	CameraLocationOffset.X = 0;
	CameraLocationOffset.Z += StandCrouchCameraDiff * (TargetCameraCrouchLerp - CameraCrouchLerp);
	PlayerCamera->SetRelativeLocation(CameraLocationOffset);
}

void APlayerCharacter::HandleLook(const FInputActionValue& Value)
{
	const FVector2D LookAxis = Value.Get<FVector2D>();
	if (LookAxis.X != 0.0f)
	{
		AddControllerYawInput(LookAxis.X);
	}
	if (LookAxis.Y != 0.0f)
	{
		AddControllerPitchInput(LookAxis.Y);
	}
}

void APlayerCharacter::HandleMoveForwardTriggered()
{
	MoveForward(1.0f);
}

void APlayerCharacter::HandleMoveForwardCompleted()
{
	MoveForward(0.0f);
}

void APlayerCharacter::HandleMoveBackwardTriggered()
{
	MoveAlongForwardAxis(-1.0f);
}

void APlayerCharacter::HandleStrafeLeftTriggered()
{
	MoveRight(-1.0f);
}

void APlayerCharacter::HandleStrafeRightTriggered()
{
	MoveRight(1.0f);
}

void APlayerCharacter::MoveForward(float Value)
{
	if (!Controller || IsDead)
	{
		return;
	}

	// Only the forward binding owns this flag. The backward axis also sends zero every frame.
	const bool bPressed = Value > 0.0f;
	if (bMoveForwardPressed != bPressed)
	{
		bMoveForwardPressed = bPressed;
		UpdateMovingMode();
	}
	MoveAlongForwardAxis(Value);
}

void APlayerCharacter::MoveAlongForwardAxis(float Value)
{
	if (Controller && !IsDead && Value != 0.0f)
	{
		const FRotator YawRotation(0, Controller->GetControlRotation().Yaw, 0);
		AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X), Value);
	}
}

void APlayerCharacter::MoveRight(float Value)
{
	if (Controller && !IsDead)
	{
		if (Value != 0.0f)
		{
			// find out which way is right
			const FRotator Rotation = Controller->GetControlRotation();
			const FRotator YawRotation(0, Rotation.Yaw, 0);

			// get right vector 
			const FVector Direction = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
			// add movement in that direction
			AddMovementInput(Direction, Value);
		}
	}
}

void APlayerCharacter::CallJump()
{
	if (Controller && !IsDead)
	{
		Jump();
	}
}

void APlayerCharacter::CallStopJumping()
{
	StopJumping();
}

void APlayerCharacter::CallCrouch()
{
	if (IsDead)
	{
		return;
	}

	Crouch();
	UpdateMovingMode();
}

void APlayerCharacter::CallUnCrouch()
{
	if (IsDead)
	{
		return;
	}

	UnCrouch();
	UpdateMovingMode();
}

void APlayerCharacter::Walk()
{
	if (IsDead)
	{
		return;
	}

	bWalkActionPressed = true;
	UpdateMovingMode();
}

void APlayerCharacter::StopWalking()
{
	bWalkActionPressed = false;
	UpdateMovingMode();
}

void APlayerCharacter::Sprint()
{
	if (!IsDead)
	{
		bSprintActionPressed = true;
		UpdateMovingMode();
	}
}

void APlayerCharacter::StopSprinting()
{
	bSprintActionPressed = false;
	UpdateMovingMode();
}

void APlayerCharacter::Client_StopSprint_Implementation()
{
	StopSprinting();
}

bool APlayerCharacter::IsFalling()
{
	if (GetCharacterMovement())
	{
		return (GetCharacterMovement()->MovementMode == EMovementMode::MOVE_Falling);
	}

	return false;
}

float APlayerCharacter::GetMovingSpeedScale()
{
	return GetVelocity().Size() / RunningSpeed;
}

bool APlayerCharacter::ArmorAllowsRunning()
{
	if (ArmorItem)
	{
		return ArmorItem->GetCanRun();
	}

	return true;
}

void APlayerCharacter::PlayAttackAnimation(bool Primary)
{
	if (UPlayerCharacterAnimation* Animation = Cast<UPlayerCharacterAnimation>(GetMesh()->GetAnimInstance()))
	{
		Animation->PlayAttackAnimation(Primary);
	}
}

void APlayerCharacter::StopAttackAnimation()
{
	if (UPlayerCharacterAnimation* Animation = Cast<UPlayerCharacterAnimation>(GetMesh()->GetAnimInstance()))
	{
		Animation->StopAttackAnimation();
	}
}




// ------------------------------------------------------------------------- Status --------------------------------------------------------------------------

void APlayerCharacter::HandleDamageApplied(float ActualDamage, AActor* DamageCauser, AController* InstigatedBy, FGameplayTag DamageTypeTag)
{
	if (HasAuthority() && !IsDead && ActualDamage > 0.f)
	{
		Client_OnDamageReceived(ActualDamage);
	}
}

void APlayerCharacter::Client_OnDamageReceived_Implementation(float Damage)
{
	if (!IsDead && IsLocallyControlled())
	{
		PainStrength += Damage / MAX_DAMAGE_FOR_MAX_PAIN;
		if (PainStrength > 1)
		{
			PainStrength = 1;
		}
		if (PainStrength < 0.2)
		{
			PainStrength = 0.2f;
		}
	}
}

void APlayerCharacter::Die(class AController* InstigatedBy, AActor* DamageCauser)
{
	if (!HasAuthority() || IsDead || HealthSet->GetHealth() > 0.f)
	{
		return;
	}

	SetCanBeDamaged(false);
	RemoveArmorPassiveEffect();
	IsDead = true;
	if (GetNetMode() != NM_DedicatedServer)
	{
		OnRep_IsDead();
	}
	else
	{
		ApplyDeathState();
	}
	Multicast_PlayDeathSound();

	FVector SpawnLocation = GetActorLocation();
	SpawnLocation.Z -= GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

	FRotator SpawnRotation = GetActorRotation();
	SpawnRotation.Yaw += 90;

	FTransform SpawnTransform = FTransform();
	SpawnTransform.SetLocation(SpawnLocation);
	SpawnTransform.SetRotation(SpawnRotation.Quaternion());

	FActorSpawnParameters SpawnInfo = FActorSpawnParameters();
	SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ADeadBodyBackpack* Container = DeadBodyBackpackClass
		? GetWorld()->SpawnActor<ADeadBodyBackpack>(DeadBodyBackpackClass, SpawnTransform, SpawnInfo) : nullptr;
	if (Container)
	{
		InventoryComponent->FillDeadBodyBackpack(Container);
	}
	else
	{
		UE_LOG(LogStalkerPlayer, Warning, TEXT("Failed to create death container for %s"), *GetName());
	}

	ABasePlayerController* Victim = GetController<ABasePlayerController>();
	if (IsValid(Victim))
	{
		Victim->NotifyPlayerDeath(*this, InstigatedBy);
	}
	if (ABasePlayerController* Killer = Cast<ABasePlayerController>(InstigatedBy); IsValid(Killer) && Killer != Victim)
	{
		Killer->NotifyPlayerDeath(*this, InstigatedBy);
	}
}

void APlayerCharacter::OnRep_IsDead()
{
	ApplyDeathState();

	ReleaseFirstPersonView(WeaponItem);
}

void APlayerCharacter::Multicast_PlayDeathSound_Implementation()
{
	// A late observer receives the corpse state without replaying the old sound.
	if (GetNetMode() != NM_DedicatedServer && DeathSounds.Num() > 0)
	{
		if (USoundBase* DeathSound = DeathSounds[UKismetMathLibrary::RandomInteger(DeathSounds.Num())])
		{
			UGameplayStatics::SpawnSoundAttached(DeathSound, GetMesh(), MounthSocketName,
				FVector(0, 0, 0), EAttachLocation::KeepRelativeOffset, true, 1.f, 1.f, 0.f, nullptr, nullptr, true);
		}
	}
}

void APlayerCharacter::ApplyDeathState()
{
	PainStrength = 0.f;
	bAimActionPressed = false;
	if (ABasePlayerController* PC = PresentationController.Get())
	{
		CloseInventory();
		if (AZoomableCameraManager* Camera = Cast<AZoomableCameraManager>(PC->PlayerCameraManager))
		{
			Camera->SetZoomScale(1.f);
		}
	}
	SetFlashlightOn(false);
	bBoltEquipped = false;
	bBoltWindupActive = false;
	CurrentBoltAnim = nullptr;
	if (BoltHandMesh)
	{
		BoltHandMesh->SetVisibility(false);
	}
	SetActorTickEnabled(false);
	GetWorldTimerManager().ClearTimer(EquipmentTimer);
	EndLongAction();
	StopLongActionAudio();
	RefreshLongActionHUD();

	if (WeaponItem)
	{
		WeaponItem->StopFiring();
	}

	GetCapsuleComponent()->SetCollisionProfileName("Spectator");
	GetMesh()->SetCollisionProfileName("Ragdoll");
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
	GetMesh()->SetSimulatePhysics(true);
	GetMovementComponent()->StopMovementImmediately();

	if (FirearmWeaponItem) {
		FirearmWeaponItem->CancelReload();
	}
}

float APlayerCharacter::GetMaxHealth()
{
	return HealthSet->GetMaxHealth();
}

float APlayerCharacter::GetHealth()
{
	// The public death flag can arrive before the owner's final attribute update.
	return IsDead ? 0.f : HealthSet->GetHealth();
}

float APlayerCharacter::GetRadiation() const
{
	return IsDead || !HealthSet ? 0.f : HealthSet->GetRadiation();
}

float APlayerCharacter::GetRadiationResistance() const
{
	return IsDead || !HealthSet ? 0.f : HealthSet->GetRadiationResistance();
}

void APlayerCharacter::Heal(int HealAmount)
{
	HealthComponent->TryHeal(static_cast<float>(HealAmount));
}

ETorsoAnimation APlayerCharacter::GetTorsoAnimation()
{
	if (WeaponItem)
	{
		return WeaponItem->GetTorsoAnimation();
	}

	return ETorsoAnimation::Torso0;
}

int APlayerCharacter::GetCurrentFireMode()
{
	if (FirearmWeaponItem)
	{
		return FirearmWeaponItem->GetFireRoundMode();
	}

	return 0;
}

int APlayerCharacter::GetWeaponAmmo()
{
	if (FirearmWeaponItem)
	{
		return FirearmWeaponItem->GetAmmo();
	}

	return 0;
}

int APlayerCharacter::GetWeaponAmmoInInventory()
{
	if (WeaponItem)
	{
		if (FirearmWeaponItem)
		{
			return InventoryComponent->Backpack_CountStackableItemsOfType(FirearmWeaponItem->AmmoItemClass);
		}

		return -1;
	}

	return -2;
}

float APlayerCharacter::GetWeaponInaccuracyRad()
{
	if (FirearmWeaponItem)
	{
		return FirearmWeaponItem->GetInaccuracyRad();
	}
	else
	{
		return 0;
	}
}



// ------------------------------------------------------------------------- Transformatiom --------------------------------------------------------------------------

FTransform APlayerCharacter::GetCameraTransform()
{
	FTransform Transform = PlayerCamera->GetComponentTransform();
	FRotator Rotator = GetControlRotation();
	Transform.SetRotation(Rotator.Quaternion());
	return Transform;
}

FVector APlayerCharacter::GetHorizontalVelocity()
{
	const FVector Vector = GetVelocity();
	return FVector(Vector.X, Vector.Y, 0);
}

FRotator APlayerCharacter::GetLookRotator()
{
	if (IsLocallyControlled())
	{
		return GetControlRotation();
	}
	else
	{
		return LookRotator;
	}
}




// ------------------------------------------------------------------------- Flashlight --------------------------------------------------------------------------

void APlayerCharacter::ToggleFlashlight()
{
	ABasePlayerController* PlayerController = GetController<ABasePlayerController>();
	if (!IsDead && PlayerController && !PlayerController->IsAnyMenuVisible())
	{
		Server_ToggleFlashlight();
	}
}

void APlayerCharacter::Server_ToggleFlashlight_Implementation()
{
	if (Controller && !IsDead)
	{
		SetFlashlightOn(!bFlashlightOn);
	}
}

void APlayerCharacter::SetFlashlightOn(bool bEnabled)
{
	if (bFlashlightOn != bEnabled)
	{
		bFlashlightOn = bEnabled;
		OnRep_FlashlightOn();
	}
}

void APlayerCharacter::OnRep_FlashlightOn()
{
	UE_LOG(LogStalkerPlayer, Log, TEXT("Flashlight Character=%s On=%d Authority=%d Local=%d"),
		*GetName(), bFlashlightOn, HasAuthority(), IsLocallyControlled());
	PlayerFlashlight::SetVisible(*Flashlight, *this, bFlashlightOn && !IsDead);
}

void APlayerCharacter::ThrowBolt()
{
	if (IsDead || !IsLocallyControlled())
	{
		return;
	}

	if (!bBoltEquipped)
	{
		Server_EquipBolt();
	}
}

void APlayerCharacter::Server_EquipBolt_Implementation()
{
	if (IsDead || !HasAuthority())
	{
		return;
	}

	EndLongAction();
	if (bBoltEquipped)
	{
		if (WeaponHoldState == EWeaponHoldState::Hiding)
		{
			DrawEquippedItem();
		}
		return;
	}

	HolsterForAction(FTimerDelegate::CreateUObject(this, &APlayerCharacter::FinishEquipBolt));
}

void APlayerCharacter::FinishEquipBolt()
{
	if (!HasAuthority() || IsDead)
	{
		return;
	}

	if (IsValid(WeaponItem) && InventoryComponent)
	{
		InventoryComponent->SelectWeapon(nullptr);
	}

	bBoltEquipped = true;
	DrawEquippedItem();
	if (GetNetMode() != NM_DedicatedServer)
	{
		OnRep_BoltEquipped();
	}
	ForceNetUpdate();
}

void APlayerCharacter::OnRep_BoltEquipped()
{
	if (!bBoltEquipped)
	{
		bBoltWindupActive = false;
		CurrentBoltAnim = nullptr;
		if (IsLocallyControlled() && FirstPersonMesh && !WeaponItem)
		{
			FirstPersonMesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
			FirstPersonMesh->SetAnimInstanceClass(nullptr);
		}
	}
	if (BoltHandMesh)
	{
		const bool bShow = bBoltEquipped && !IsDead && IsLocallyControlled();
		BoltHandMesh->SetVisibility(bShow);
	}
}

void APlayerCharacter::PlayBoltHandsAnim(UAnimSequenceBase* Anim, bool bLooping, bool bForceRestart)
{
	if (!IsLocallyControlled() || !FirstPersonMesh || !Anim)
	{
		return;
	}
	if (!bForceRestart && CurrentBoltAnim.Get() == Anim && FirstPersonMesh->GetAnimationMode() == EAnimationMode::AnimationSingleNode)
	{
		return;
	}
	CurrentBoltAnim = Anim;
	FirstPersonMesh->PlayAnimation(Anim, bLooping);
}

void APlayerCharacter::ExecuteLocalBoltThrow(float ThrowStrength)
{
	if (IsDead || !bBoltEquipped || WeaponHoldState != EWeaponHoldState::Ready || !GetWorld())
	{
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < BoltRecoveryEndTime)
	{
		return;
	}

	bBoltWindupActive = false;
	BoltRecoveryEndTime = Now + BoltThrowRecoveryTime;
	if (BoltHandMesh)
	{
		BoltHandMesh->SetVisibility(false);
	}
	PlayBoltHandsAnim(BoltThrowEndAnim, false, true);

	Server_ThrowBolt(FMath::Clamp(ThrowStrength, 0.f, 1.f));
}

void APlayerCharacter::UpdateBoltHandVisual(float DeltaSeconds)
{
	if (!BoltHandMesh || !GetWorld())
	{
		return;
	}

	if (!bBoltEquipped || IsDead)
	{
		if (BoltHandMesh->IsVisible())
		{
			BoltHandMesh->SetVisibility(false);
		}
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	if (WeaponHoldState == EWeaponHoldState::Showing)
	{
		BoltHandMesh->SetVisibility(true);
		PlayBoltHandsAnim(BoltDrawAnim, false);
		return;
	}
	if (WeaponHoldState == EWeaponHoldState::Hiding)
	{
		BoltHandMesh->SetVisibility(true);
		PlayBoltHandsAnim(BoltHolsterAnim, false);
		return;
	}

	if (Now < BoltRecoveryEndTime)
	{
		if (BoltHandMesh->IsVisible())
		{
			BoltHandMesh->SetVisibility(false);
		}
		return;
	}

	if (!BoltHandMesh->IsVisible())
	{
		BoltHandMesh->SetVisibility(true);
	}

	if (bBoltWindupActive)
	{
		if (Now - BoltWindupStartTime < BoltThrowBeginTime)
		{
			PlayBoltHandsAnim(BoltThrowStartAnim, false);
		}
		else
		{
			PlayBoltHandsAnim(BoltThrowIdleAnim, true);
		}
		return;
	}

	// Idle / Moving / Sprint hand animations
	const EMovingMode Mode = GetMovingMode();
	if (Mode == EMovingMode::Sprinting && BoltSprintAnim)
	{
		PlayBoltHandsAnim(BoltSprintAnim, true);
	}
	else if (GetVelocity().SizeSquared2D() > 100.f && BoltMoveAnim)
	{
		PlayBoltHandsAnim(BoltMoveAnim, true);
	}
	else
	{
		PlayBoltHandsAnim(BoltIdleAnim, true);
	}
}

void APlayerCharacter::Server_ThrowBolt_Implementation(float ThrowStrength)
{
	if (!bBoltEquipped || WeaponHoldState != EWeaponHoldState::Ready)
	{
		return;
	}
	SpawnBoltFromView(ThrowStrength);
}

AZoneBoltActor* APlayerCharacter::SpawnBoltFromView(float ThrowStrength)
{
	if (!HasAuthority() || IsDead || !BoltActorClass || !GetWorld())
	{
		return nullptr;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	if (Now - LastBoltThrowTime < BoltThrowRecoveryTime * 0.9f)
	{
		return nullptr;
	}
	LastBoltThrowTime = Now;

	const FRotator ViewRotation = Controller ? GetControlRotation() : LookRotator;
	const FRotationMatrix ViewMatrix(ViewRotation);
	const FVector Forward = ViewMatrix.GetUnitAxis(EAxis::X);
	const FVector Right = ViewMatrix.GetUnitAxis(EAxis::Y);
	const FVector Up = ViewMatrix.GetUnitAxis(EAxis::Z);

	const FVector ViewOrigin = PlayerCamera
		? PlayerCamera->GetComponentLocation()
		: GetActorLocation() + FVector(0.f, 0.f, BaseEyeHeight);

	// Spawn from right-hand position (matches BoltHandMesh offset) and aim toward crosshair convergence point
	const FVector SpawnLocation = ViewOrigin + Forward * 40.f + Right * 14.f - Up * 10.f;
	const FVector AimTarget = ViewOrigin + Forward * 1200.f + Up * 80.f;
	const FRotator ThrowRotation = (AimTarget - SpawnLocation).Rotation();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AZoneBoltActor* Bolt = GetWorld()->SpawnActor<AZoneBoltActor>(BoltActorClass, SpawnLocation, ThrowRotation, SpawnParams);
	if (Bolt)
	{
		const float Speed = FMath::Lerp(BoltThrowSpeedMin, BoltThrowSpeedMax, FMath::Clamp(ThrowStrength, 0.f, 1.f));
		Bolt->SetThrowSpeed(Speed);
		Bolt->ForceNetUpdate();
	}
	return Bolt;
}


// ------------------------------------------------------------------------- HUD --------------------------------------------------------------------------

void APlayerCharacter::ToggleInventory()
{
	if (IsDead)
	{
		return;
	}

	if (IsLocallyControlled())
	{
		if (IsInventoryUIVisible())
		{
			CloseInventory();
		}
		else
		{
			OpenInventory();
		}
	}
}

void APlayerCharacter::OpenInventory()
{
	ABasePlayerController* PlayerController = GetController<ABasePlayerController>();
	if (IsDead || !IsLocallyControlled() || !InventoryUI || !PlayerController || PlayerController->IsGameMenuVisible())
	{
		return;
	}

	PlayerController->HideAllUI(false);
	InventoryUI->SetVisibility(ESlateVisibility::Visible);
	PlayerController->UpdateMouseControl();
}

void APlayerCharacter::CloseInventory()
{
	OpenDeadBodyBackpack = nullptr;
	if (InventoryUI)
	{
		InventoryUI->SetDeadBodyBackpack(nullptr);
		InventoryUI->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (ABasePlayerController* PlayerController = GetController<ABasePlayerController>())
	{
		PlayerController->UpdateMouseControl();
	}
}

bool APlayerCharacter::IsInventoryUIVisible()
{
	return InventoryUI && InventoryUI->GetVisibility() == ESlateVisibility::Visible;
}

bool APlayerCharacter::IsCustomUIVisible()
{
	return IsInventoryUIVisible();
}

void APlayerCharacter::HideCustomUI()
{
	CloseInventory();
}





// ------------------------------------------------------------------------- Items --------------------------------------------------------------------------

void APlayerCharacter::SetArmorItem(AArmorItem* TheArmorItem)
{
	if (!HasAuthority() || ArmorItem == TheArmorItem)
	{
		return;
	}

	RemoveArmorPassiveEffect();
	ArmorItem = TheArmorItem;
	if (!IsDead)
	{
		ApplyArmorPassiveEffect();
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		OnRep_ArmorItem();
	}
	else
	{
		UpdateMovingMode();
	}
}

void APlayerCharacter::ApplyArmorPassiveEffect()
{
	if (!HasAuthority() || !IsValid(ArmorItem) || !IsValid(AbilitySystem))
	{
		return;
	}

	const TSubclassOf<UGameplayEffect> EffectClass = ArmorItem->GetPassiveEquipmentEffectClass();
	if (!EffectClass)
	{
		return;
	}

	FGameplayEffectContextHandle Context = AbilitySystem->MakeEffectContext();
	Context.AddSourceObject(ArmorItem);
	Context.AddInstigator(this, ArmorItem);

	const FGameplayEffectSpecHandle Spec = AbilitySystem->MakeOutgoingSpec(EffectClass, 1.f, Context);
	if (!Spec.IsValid())
	{
		return;
	}

	Spec.Data->SetSetByCallerMagnitude(ZoneGameplayTags::Data_RadiationResistance, ArmorItem->GetRadiationResistance());
	ArmorEffectHandle = AbilitySystem->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
}

void APlayerCharacter::RemoveArmorPassiveEffect()
{
	if (ArmorEffectHandle.IsValid() && IsValid(AbilitySystem))
	{
		AbilitySystem->RemoveActiveGameplayEffect(ArmorEffectHandle);
	}
	ArmorEffectHandle.Invalidate();
}

void APlayerCharacter::OnRep_ArmorItem()
{
	if (IsDead)
	{
		return;
	}
	USkeletalMesh* CharacterMesh = ArmorItem ? ArmorItem->GetCharacterMesh() : nullptr;
	if (!CharacterMesh)
	{
		CharacterMesh = DefaultCharacterMesh;
	}
	if (CharacterMesh)
	{
		GetMesh()->SetSkeletalMesh(CharacterMesh, false);
		const auto& Materials = CharacterMesh->GetMaterials();
		UMaterialInterface* Material = Materials.Num() > 0 ? Materials[0].MaterialInterface : nullptr;
		GetMesh()->SetPhysMaterialOverride(Material ? Material->GetPhysicalMaterial() : nullptr);
	}
	if (IsLocallyControlled())
	{
		USkeletalMesh* HandsMesh = ArmorItem ? ArmorItem->GetFirstPersonMesh() : nullptr;
		FirstPersonMesh->SetSkeletalMesh(HandsMesh ? HandsMesh : DefaultHandsMesh, false);
	}

	UpdateMovingMode();
}

void APlayerCharacter::SetWeaponItem(ABaseWeaponItem* TheWeaponItem)
{
	if (!HasAuthority() || WeaponItem == TheWeaponItem)
	{
		return;
	}

	if (bWaitingForLongAction)
	{
		EndLongAction();
	}
	if (IsValid(WeaponItem))
	{
		if (IsValid(FirearmWeaponItem))
		{
			FirearmWeaponItem->CancelReload();
		}
		WeaponItem->SetAnimState(EWeaponAnimState::OnGround);
		WeaponItem->SetActorHiddenInGame(true);
		WeaponItem->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		WeaponItem->ForceNetUpdate();
	}

	WeaponItem = TheWeaponItem;
	FirearmWeaponItem = Cast<AFirearmWeaponItem>(WeaponItem);
	if (IsValid(WeaponItem))
	{
		if (bBoltEquipped)
		{
			bBoltEquipped = false;
			if (GetNetMode() != NM_DedicatedServer)
			{
				OnRep_BoltEquipped();
			}
		}
		// UE replicates the world attachment with the item, including for late observers.
		WeaponItem->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetIncludingScale, WeaponSocketName);
		WeaponItem->SetActorHiddenInGame(false);
		WeaponItem->SetAnimState(EWeaponAnimState::Hold);
		WeaponItem->ForceNetUpdate();
	}
	DrawEquippedItem();
	if (GetNetMode() != NM_DedicatedServer)
	{
		OnRep_WeaponItem();
	}
	ForceNetUpdate();
}

void APlayerCharacter::DrawEquippedItem()
{
	GetWorldTimerManager().ClearTimer(EquipmentTimer);
	WeaponHoldState = EWeaponHoldState::Ready;
	if (!IsDead)
	{
		float Duration = 0.f;
		if (IsValid(WeaponItem))
		{
			Duration = WeaponItem->GetDrawTime();
		}
		else if (bBoltEquipped)
		{
			Duration = BoltDrawTime;
		}
		if (FMath::IsFinite(Duration) && Duration > 0.f)
		{
			WeaponHoldState = EWeaponHoldState::Showing;
			GetWorldTimerManager().SetTimer(EquipmentTimer, this, &APlayerCharacter::FinishDraw, Duration, false);
		}
	}
	UpdateMovingMode();
}

void APlayerCharacter::FinishDraw()
{
	if (HasAuthority() && !IsDead && WeaponHoldState == EWeaponHoldState::Showing)
	{
		WeaponHoldState = EWeaponHoldState::Ready;
		ForceNetUpdate();
	}
}

void APlayerCharacter::OnRep_WeaponHoldState()
{
	if (IsLocallyControlled() && WeaponHoldState != EWeaponHoldState::Ready)
	{
		StopAiming();
		return;
	}
	UpdateMovingMode();
}

void APlayerCharacter::ReleaseFirstPersonView(ABaseWeaponItem* Item)
{
	if (!IsValid(Item) || Item->GetFPPMesh()->GetAttachParent() != FirstPersonMesh)
	{
		return;
	}
	Item->SetHandsAnimation(nullptr);
	Item->GetMesh()->SetVisibility(true);
	Item->GetMesh()->bCastHiddenShadow = false;
	Item->GetFPPMesh()->SetVisibility(false);
	Item->GetFPPMesh()->SetComponentTickEnabled(false);
	Item->GetFPPMesh()->bRenderStatic = true;
	Item->GetFPPMesh()->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
}

void APlayerCharacter::OnRep_WeaponItem()
{
	FirearmWeaponItem = Cast<AFirearmWeaponItem>(WeaponItem);
	if (IsLocallyControlled() && (PresentedWeapon.Get() != WeaponItem || !CanAim()))
	{
		// The hold state can remain Ready when the item disappears. Movement replay
		// may already have cleared the input flag without updating the camera.
		StopAiming();
	}
	if (ABaseWeaponItem* Previous = PresentedWeapon.Get(); Previous && Previous != WeaponItem)
	{
		ReleaseFirstPersonView(Previous);
		if (!Previous->GetOwner() || Previous->GetOwner() == this)
		{
			Previous->SetAnimState(EWeaponAnimState::OnGround);
		}
	}
	PresentedWeapon = WeaponItem;
	if (IsDead)
	{
		ReleaseFirstPersonView(WeaponItem);
		return;
	}

	if (IsLocallyControlled())
	{
		FirstPersonMesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		FirstPersonMesh->SetAnimInstanceClass(WeaponItem ? WeaponItem->HandsAnimationClass.Get() : nullptr);
		if (WeaponItem)
		{
			WeaponItem->SetHandsAnimation(Cast<UPlayerHandsAnimation>(FirstPersonMesh->GetAnimInstance()));
			WeaponItem->GetMesh()->SetVisibility(false);
			WeaponItem->GetMesh()->bCastHiddenShadow = true;
			WeaponItem->GetFPPMesh()->SetComponentTickEnabled(true);
			WeaponItem->GetFPPMesh()->bRenderStatic = false;
			WeaponItem->GetFPPMesh()->AttachToComponent(FirstPersonMesh,
				FAttachmentTransformRules::SnapToTargetIncludingScale, WeaponSocketName);
			WeaponItem->GetFPPMesh()->SetVisibility(true);
		}
	}

	if (WeaponItem)
	{
		const bool bReloading = FirearmWeaponItem && FirearmWeaponItem->GetIsReloading();
		WeaponItem->SetAnimState(bReloading ? EWeaponAnimState::Reloading : EWeaponAnimState::Hold);
	}
	if (UPlayerCharacterAnimation* Animation = Cast<UPlayerCharacterAnimation>(GetMesh()->GetAnimInstance()))
	{
		Animation->SetWeaponTorso(GetTorsoAnimation(), FirearmWeaponItem ? FirearmWeaponItem->GetReloadTime() : 1.0f,
			WeaponItem ? WeaponItem->GetDrawTime() : 1.0f, WeaponItem ? WeaponItem->GetHolsterTime() : 1.0f);
	}
}

void APlayerCharacter::ReloadWeapon()
{
	if (IsDead)
	{
		return;
	}

	if (FirearmWeaponItem && GetVelocity().Z > -MinVerticalVelocityToGetFallDamage && WeaponHoldState == EWeaponHoldState::Ready)
	{
		FirearmWeaponItem->Reload();
	}
}

void APlayerCharacter::SwitchWeaponFireMode()
{
	if (IsDead)
	{
		return;
	}

	if (FirearmWeaponItem)
	{
		FirearmWeaponItem->SwitchFireRoundMode();
	}
}

void APlayerCharacter::SetIsReloading(bool IsReloading)
{
	if (IsReloading && IsLocallyControlled())
	{
		StopAiming();
	}
	// The item and the pawn have separate actor channels. A late item notification
	// must not overwrite a newer transition received on the pawn.
	if (!HasAuthority())
	{
		return;
	}
	if (IsReloading)
	{
		WeaponHoldState = EWeaponHoldState::Reloading;
	}
	else if (WeaponHoldState == EWeaponHoldState::Reloading)
	{
		WeaponHoldState = EWeaponHoldState::Ready;
	}

	UpdateMovingMode();
	ForceNetUpdate();
}

EWeaponHoldState APlayerCharacter::GetWeaponHoldState()
{
	return WeaponHoldState;
}

// ------------------------------------------------------------------------- Weapons --------------------------------------------------------------------------

void APlayerCharacter::StartFiringPrimary()
{
	if (IsDead)
	{
		return;
	}

	if (bBoltEquipped)
	{
		if (WeaponHoldState == EWeaponHoldState::Ready && GetWorld() && GetWorld()->GetTimeSeconds() >= BoltRecoveryEndTime)
		{
			if (GetMovingMode() == EMovingMode::Sprinting)
			{
				StopSprinting();
			}
			bBoltWindupActive = true;
			BoltWindupStartTime = GetWorld()->GetTimeSeconds();
			PlayBoltHandsAnim(BoltThrowStartAnim, false, true);
		}
		return;
	}

	if (WeaponItem)
	{
		if (WeaponHoldState == EWeaponHoldState::Ready)
		{
			if (GetMovingMode() == EMovingMode::Sprinting)
			{
				StopSprinting();
			}

			WeaponItem->StartFiring();
		}
	}
}

void APlayerCharacter::StopFiringPrimary()
{
	if (bBoltEquipped)
	{
		if (bBoltWindupActive && GetWorld())
		{
			const float Held = static_cast<float>(GetWorld()->GetTimeSeconds() - BoltWindupStartTime);
			const float Strength = FMath::Clamp(Held / FMath::Max(0.05f, BoltThrowBeginTime), 0.f, 1.f);
			ExecuteLocalBoltThrow(Strength);
		}
		return;
	}

	if (WeaponItem)
	{
		WeaponItem->StopFiring();
	}
}

void APlayerCharacter::StartFiringSecondary()
{
	if (IsDead)
	{
		return;
	}

	if (bBoltEquipped)
	{
		if (WeaponHoldState == EWeaponHoldState::Ready)
		{
			if (GetMovingMode() == EMovingMode::Sprinting)
			{
				StopSprinting();
			}
			ExecuteLocalBoltThrow(1.0f);
		}
		return;
	}

	Aim();
}

void APlayerCharacter::StopFiringSecondary()
{
	StopAiming();
}

bool APlayerCharacter::CanAim() const
{
	return !IsDead && IsValid(FirearmWeaponItem) && WeaponHoldState == EWeaponHoldState::Ready && !FirearmWeaponItem->GetIsReloading();
}

void APlayerCharacter::Aim()
{
	if (CanAim())
	{
		bAimActionPressed = true;
		UpdateMovingMode();

		APlayerController* PC = GetController<APlayerController>();
		AZoomableCameraManager* CameraManager = PC ? Cast<AZoomableCameraManager>(PC->PlayerCameraManager) : nullptr;
		if (CameraManager)
		{
			CameraManager->SetZoomScale(AimFieldOfViewScale);
		}
	}
}

void APlayerCharacter::StopAiming()
{
	bAimActionPressed = false;
	UpdateMovingMode();

	APlayerController* PC = GetController<APlayerController>();
	AZoomableCameraManager* CameraManager = PC ? Cast<AZoomableCameraManager>(PC->PlayerCameraManager) : nullptr;
	if (CameraManager)
	{
		CameraManager->SetZoomScale(1.0);
	}
}

void APlayerCharacter::UseWeapon1()
{
	if (IsDead)
	{
		return;
	}

	UseWeapon(InventoryComponent->GetWeapon1());
}

void APlayerCharacter::UseWeapon2()
{
	if (IsDead)
	{
		return;
	}

	UseWeapon(InventoryComponent->GetWeapon2());
}

void APlayerCharacter::UseWeapon3()
{
	if (IsDead)
	{
		return;
	}

	UseWeapon(InventoryComponent->GetWeapon3());
}

void APlayerCharacter::UseWeapon(ABaseWeaponItem* TheWeapon)
{
	if (!IsDead && IsValid(TheWeapon) && IsLocallyControlled())
	{
		Server_UseWeapon(TheWeapon);
	}
}

void APlayerCharacter::Server_UseWeapon_Implementation(ABaseWeaponItem* TheWeapon)
{
	if (!InventoryComponent->CanSelectWeapon(TheWeapon))
	{
		return;
	}
	if (IsDoingLongAction())
	{
		AfterLongActionWeaponItem = TheWeapon;
		EndLongAction();
		return;
	}
	EndLongAction();
	if (TheWeapon == WeaponItem)
	{
		if (WeaponHoldState == EWeaponHoldState::Hiding)
		{
			DrawEquippedItem();
		}
		return;
	}
	HolsterForAction(FTimerDelegate::CreateUObject(this, &APlayerCharacter::FinishSelection,
		TWeakObjectPtr<ABaseWeaponItem>(TheWeapon)));
}

void APlayerCharacter::FinishSelection(TWeakObjectPtr<ABaseWeaponItem> Selection)
{
	if (HasAuthority() && !IsDead && InventoryComponent->CanSelectWeapon(Selection.Get()))
	{
		if (bBoltEquipped)
		{
			bBoltEquipped = false;
			if (GetNetMode() != NM_DedicatedServer)
			{
				OnRep_BoltEquipped();
			}
		}
		InventoryComponent->SelectWeapon(Selection.Get());
	}
	else
	{
		// The requested item may have left its slot during the transition.
		DrawEquippedItem();
	}
}

void APlayerCharacter::HolsterForAction(const FTimerDelegate& Completion)
{
	check(HasAuthority());
	if (IsLocallyControlled())
	{
		StopAiming();
	}
	else
	{
		bAimActionPressed = false;
		UpdateMovingMode();
	}
	GetWorldTimerManager().ClearTimer(EquipmentTimer);
	if (IsValid(WeaponItem))
	{
		WeaponItem->StopFiring();
		if (FirearmWeaponItem)
		{
			FirearmWeaponItem->CancelReload();
		}
		const float Duration = WeaponItem->GetHolsterTime();
		if (FMath::IsFinite(Duration) && Duration > 0.f)
		{
			WeaponHoldState = EWeaponHoldState::Hiding;
			GetWorldTimerManager().SetTimer(EquipmentTimer, Completion, Duration, false);
			ForceNetUpdate();
			return;
		}
	}
	else if (bBoltEquipped)
	{
		const float Duration = BoltHolsterTime;
		if (FMath::IsFinite(Duration) && Duration > 0.f)
		{
			WeaponHoldState = EWeaponHoldState::Hiding;
			GetWorldTimerManager().SetTimer(EquipmentTimer, Completion, Duration, false);
			ForceNetUpdate();
			return;
		}
	}
	Completion.ExecuteIfBound();
}

void APlayerCharacter::UseStackableItem(TSubclassOf<ABaseStackableItem> ItemClass)
{
	TArray<ABaseStackableItem*> ItemsInInventory;
	InventoryComponent->Backpack_GetStackableItemsOfType(ItemClass, ItemsInInventory);
	if (ItemsInInventory.Num() > 0 && ItemsInInventory[0]->IsCanBeUsed())
	{
		ItemsInInventory[0]->Server_Use();
	}
}

void APlayerCharacter::DoLongAction(float TimeInSeconds, FSimpleDelegate Completion, USoundBase* UseSound, USoundBase* AfterUseSound)
{
	if (HasAuthority() && !IsDead && FMath::IsFinite(TimeInSeconds) && TimeInSeconds > 0.f && !bWaitingForLongAction
		&& !IsDoingLongAction() && WeaponHoldState != EWeaponHoldState::Hiding && Completion.IsBound())
	{
		const bool bRemotePlayer = !IsLocallyControlled() && GetController();
		bAwaitingSprintRelease = bRemotePlayer && bSprintActionPressed;
		StopSprinting();
		if (bRemotePlayer)
		{
			Client_StopSprint();
		}
		bWaitingForLongAction = true;
		AfterLongAction = MoveTemp(Completion);
		AfterLongActionWeaponItem = WeaponItem;
		HolsterForAction(FTimerDelegate::CreateUObject(this, &APlayerCharacter::StartLongAction,
			TimeInSeconds, UseSound, AfterUseSound));
	}
}

void APlayerCharacter::StartLongAction(float TimeInSeconds, USoundBase* UseSound, USoundBase* AfterUseSound)
{
	if (!HasAuthority() || !bWaitingForLongAction || IsDead)
	{
		return;
	}

	if (!AfterLongAction.IsBound() || ShouldCancelLongAction())
	{
		EndLongAction();
		return;
	}
	bWaitingForLongAction = false;
	InventoryComponent->SelectWeapon(nullptr);
	LongAction.StartServerTime = GetWorld()->GetTimeSeconds();
	LongAction.Duration = TimeInSeconds;
	LongAction.Sound = UseSound;
	GetWorldTimerManager().SetTimer(LongActionTimerHandle,
		FTimerDelegate::CreateUObject(this, &APlayerCharacter::FinishLongAction, AfterUseSound), TimeInSeconds, false);
	OnRep_LongAction();
	ForceNetUpdate();
}

void APlayerCharacter::FinishLongAction(USoundBase* AfterUseSound)
{
	if (!HasAuthority() || IsDead || !IsDoingLongAction())
	{
		return;
	}
	if (ShouldCancelLongAction() || !AfterLongAction.IsBound())
	{
		EndLongAction();
		return;
	}

	FSimpleDelegate Completion = MoveTemp(AfterLongAction);
	Completion.ExecuteIfBound();
	if (!IsDoingLongAction() || IsDead)
	{
		return;
	}
	EndLongAction();
	if (AfterUseSound)
	{
		Multicast_PlaySound(AfterUseSound);
	}
}

void APlayerCharacter::CancelItemUse(const ABaseItem* Item)
{
	if (HasAuthority() && AfterLongAction.IsBoundToObject(Item))
	{
		EndLongAction();
	}
}

void APlayerCharacter::EndLongAction()
{
	if (!HasAuthority())
	{
		return;
	}
	bAwaitingSprintRelease = false;
	AfterLongAction.Unbind();
	const TWeakObjectPtr<ABaseWeaponItem> Restore = AfterLongActionWeaponItem;
	AfterLongActionWeaponItem.Reset();
	if (bWaitingForLongAction)
	{
		bWaitingForLongAction = false;
		DrawEquippedItem();
	}
	if (IsDoingLongAction())
	{
		GetWorldTimerManager().ClearTimer(LongActionTimerHandle);
		LongAction = FItemUseState();
		OnRep_LongAction();
		if (!IsDead && Restore.IsValid())
		{
			InventoryComponent->SelectWeapon(Restore.Get());
		}
		ForceNetUpdate();
	}
}

void APlayerCharacter::StopLongActionAudio()
{
	if (IsValid(LongActionAudioComponent))
	{
		LongActionAudioComponent->Stop();
	}
	LongActionAudioComponent = nullptr;
}

float APlayerCharacter::GetLongActionElapsed() const
{
	const AGameStateBase* State = GetWorld()->GetGameState();
	const double Time = State ? State->GetServerWorldTimeSeconds() : LongAction.StartServerTime;
	return FMath::Clamp(static_cast<float>(Time - LongAction.StartServerTime), 0.f, LongAction.Duration);
}

void APlayerCharacter::RefreshLongActionHUD()
{
	if (PlayerCharacterUI)
	{
		PlayerCharacterUI->ShowItemUse(IsDead ? 0.f : LongAction.Duration, GetLongActionElapsed());
	}
}

void APlayerCharacter::OnRep_LongAction()
{
	UpdateMovingMode();
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	StopLongActionAudio();
	const float Elapsed = GetLongActionElapsed();
	if (!IsDead && LongAction.Sound && Elapsed < LongAction.Duration)
	{
		LongActionAudioComponent = UGameplayStatics::SpawnSoundAttached(LongAction.Sound, GetMesh(), NAME_None,
			FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, true, 1.f, 1.f, Elapsed);
	}
	RefreshLongActionHUD();
}

void APlayerCharacter::UseBandage()
{
	if (IsDead)
	{
		return;
	}

	UseStackableItem(BandageItemClass);
}

void APlayerCharacter::UseFirstAidKit()
{
	if (IsDead)
	{
		return;
	}

	UseStackableItem(FirstAidKitItemClass);
}

void APlayerCharacter::Client_PlaySound_Implementation(USoundBase* SoundToPlay)
{
	if (GetNetMode() != NM_DedicatedServer && SoundToPlay)
	{
		UGameplayStatics::SpawnSound2D(GetWorld(), SoundToPlay, 1);
	}
}

void APlayerCharacter::Multicast_PlaySound_Implementation(USoundBase* Sound)
{
	if (GetNetMode() != NM_DedicatedServer && Sound)
	{
		UGameplayStatics::SpawnSoundAtLocation(GetWorld(), Sound, GetActorLocation(), FRotator::ZeroRotator, 1.0, 1.0, 0.f, nullptr, nullptr, true);
	}
}

void APlayerCharacter::Multicast_PlaySoundAttached_Implementation(USoundBase* Sound)
{
	if (GetNetMode() != NM_DedicatedServer && Sound)
	{
		UGameplayStatics::SpawnSoundAttached(Sound, GetCapsuleComponent(), FName(""),
			FVector(0, 0, 0), EAttachLocation::KeepRelativeOffset, true, 1.f, 1.f, 0.f, nullptr, nullptr, true);
	}
}




// ------------------------------------------------------------------------- Etc --------------------------------------------------------------------------

void APlayerCharacter::RefreshLocalPresentation()
{
	ABasePlayerController* Current = GetController<ABasePlayerController>();
	if (ABasePlayerController* Previous = PresentationController.Get(); Previous && Previous != Current)
	{
		Previous->RefreshPawnPresentation();
	}
	if (IsValid(Current) && Current->IsLocalController())
	{
		Current->RefreshPawnPresentation();
	}
}

void APlayerCharacter::AttachLocalPresentation(ABasePlayerController* PlayerController)
{
	if (PresentationController.Get() != PlayerController)
	{
		DetachLocalPresentation();
	}
	PresentationController = PlayerController;

	// The body may have lost its previous equipment while under another controller.
	OnRep_ArmorItem();
	if (WeaponItem)
	{
		OnRep_WeaponItem();
	}

	if (!PlayerCharacterUI && PlayerCharacterUIClass)
	{
		PlayerCharacterUI = CreateWidget<UPlayerCharacterUI>(PlayerController, PlayerCharacterUIClass);
		if (PlayerCharacterUI)
		{
			PlayerCharacterUI->SetPlayerCharacter(this);
			PlayerCharacterUI->AddToViewport(ABasePlayerController::PLAYER_CHARACTER_UI_ZORDER);
			RefreshLongActionHUD();
		}
	}

	if (!InventoryUI && InventoryUIClass)
	{
		InventoryUI = CreateWidget<UInventoryUI>(PlayerController, InventoryUIClass);
		if (InventoryUI)
		{
			InventoryUI->SetInventoryComponent(InventoryComponent, ActionSphere);
			InventoryUI->AddToViewport(ABasePlayerController::PLAYER_CHARACTER_INVENTORY_ZORDER);
			InventoryUI->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (AbilitySystem && !RadiationTagEventHandle.IsValid())
	{
		RadiationTagEventHandle = AbilitySystem->RegisterGameplayTagEvent(
			ZoneGameplayTags::State_Hazard_Radiation,
			EGameplayTagEventType::NewOrRemoved)
			.AddUObject(this, &APlayerCharacter::OnRadiationTagChanged);
		UpdateRadiationScreenEffect(AbilitySystem->HasMatchingGameplayTag(ZoneGameplayTags::State_Hazard_Radiation));
	}
}

void APlayerCharacter::DetachLocalPresentation()
{
	if (!PlayerCharacterUI && !InventoryUI && PresentationController.IsExplicitlyNull() && !RadiationTagEventHandle.IsValid())
	{
		return;
	}

	if (AbilitySystem && RadiationTagEventHandle.IsValid())
	{
		AbilitySystem->UnregisterGameplayTagEvent(
			RadiationTagEventHandle,
			ZoneGameplayTags::State_Hazard_Radiation,
			EGameplayTagEventType::NewOrRemoved);
		RadiationTagEventHandle.Reset();
	}
	UpdateRadiationScreenEffect(false);

	PresentationController.Reset();
	StopLongActionAudio();
	PainStrength = 0.f;
	bAimActionPressed = bWalkActionPressed = bSprintActionPressed = bMoveForwardPressed = false;
	UpdateMovingMode();
	if (PlayerCharacterUI)
	{
		PlayerCharacterUI->SetPlayerCharacter(nullptr);
		PlayerCharacterUI->RemoveFromParent();
		PlayerCharacterUI = nullptr;
	}
	if (InventoryUI)
	{
		CloseInventory();
		InventoryUI->RemoveFromParent();
		InventoryUI = nullptr;
	}
	ReleaseFirstPersonView(PresentedWeapon.Get());
	FirstPersonMesh->SetAnimInstanceClass(nullptr);
}

void APlayerCharacter::OnRadiationTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	UpdateRadiationScreenEffect(NewCount > 0);
}

void APlayerCharacter::UpdateRadiationScreenEffect(bool bActive)
{
	if (!PlayerCamera)
	{
		return;
	}

	FPostProcessSettings& Settings = PlayerCamera->PostProcessSettings;
	if (bActive)
	{
		Settings.bOverride_SceneFringeIntensity = true;
		Settings.SceneFringeIntensity = 4.0f;
		Settings.bOverride_VignetteIntensity = true;
		Settings.VignetteIntensity = 0.75f;
		Settings.bOverride_FilmGrainIntensity = true;
		Settings.FilmGrainIntensity = 0.6f;
	}
	else
	{
		Settings.bOverride_SceneFringeIntensity = false;
		Settings.SceneFringeIntensity = 0.f;
		Settings.bOverride_VignetteIntensity = false;
		Settings.VignetteIntensity = 0.f;
		Settings.bOverride_FilmGrainIntensity = false;
		Settings.FilmGrainIntensity = 0.f;
	}
}

void APlayerCharacter::DoAction()
{
	if (IsDead)
	{
		return;
	}

	FHitResult HitResult = LineTraceSingle(ActionCollisionChannel, ActionSphere->GetScaledSphereRadius(), 0, false, false);

	if (ABaseItem* Item = Cast<ABaseItem>(HitResult.GetActor()))
	{
		if (InventoryComponent->CanPickupItem(Item))
		{
			InventoryComponent->Server_PickupItem(Item);
		}
	}
	else if (ADeadBodyBackpack* Backpack = Cast<ADeadBodyBackpack>(HitResult.GetActor()))
	{
		if (ActionSphere->IsOverlappingActor(Backpack))
		{
			if (OpenDeadBodyBackpack)
			{
				CloseInventory();
			}
			else
			{
				OpenInventory();
				if (IsInventoryUIVisible())
				{
					OpenDeadBodyBackpack = Backpack;
					InventoryUI->SetDeadBodyBackpack(Backpack);
				}
			}
		}
	}
}

FHitResult APlayerCharacter::LineTraceSingle(ECollisionChannel Channel, int Length, float OffsetAngle, bool ReturnMaterial, bool DrawDebug)
{
	FVector Start = PlayerCamera->GetComponentLocation();
	FVector End = PlayerCamera->GetComponentLocation() + PlayerCamera->GetForwardVector() * Length;
	if (OffsetAngle != 0)
	{
		End = FRotator(0, OffsetAngle, 0).RotateVector(End - Start) + Start;
	}

	FCollisionQueryParams CollisionQueryParams = FCollisionQueryParams();
	CollisionQueryParams.bReturnPhysicalMaterial = ReturnMaterial;
	FCollisionResponseParams CollisionResponseParams = FCollisionResponseParams();

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (DrawDebug)
	{
		const FName TraceTag("ActionTraceTag");
		GetWorld()->DebugDrawTraceTag = TraceTag;
		CollisionQueryParams.TraceTag = TraceTag;
	}
#endif

	FHitResult HitResult;

	GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, Channel, CollisionQueryParams, CollisionResponseParams);

	return HitResult;
}

TArray<FHitResult> APlayerCharacter::LineTraceMulti(ECollisionChannel Channel, int Length, float OffsetAngle, bool ReturnMaterial, bool DrawDebug)
{
	FVector Start = PlayerCamera->GetComponentLocation();
	FVector End = PlayerCamera->GetComponentLocation() + PlayerCamera->GetForwardVector() * Length;
	if (OffsetAngle != 0)
	{
		End = FRotator(0, OffsetAngle, 0).RotateVector(End - Start) + Start;
	}

	FCollisionQueryParams CollisionQueryParams = FCollisionQueryParams();
	CollisionQueryParams.bReturnPhysicalMaterial = ReturnMaterial;
	FCollisionResponseParams CollisionResponseParams = FCollisionResponseParams();

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (DrawDebug)
	{
		const FName TraceTag("ActionTraceTag");
		GetWorld()->DebugDrawTraceTag = TraceTag;
		CollisionQueryParams.TraceTag = TraceTag;
	}
#endif

	TArray<FHitResult> HitResults;

	GetWorld()->LineTraceMultiByChannel(HitResults, Start, End, Channel, CollisionQueryParams, CollisionResponseParams);

	return HitResults;
}
