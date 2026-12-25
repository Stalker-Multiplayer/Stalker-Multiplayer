// Fill out your copyright notice in the Description page of Project Settings.

#include "Spectator.h"
#include "StalkerMP/Input/StalkerInputConfig.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"

#include "StalkerMP/GameModes/BasePlayerController.h"

#include "Engine/CollisionProfile.h"
#include "Components/InputComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/FloatingPawnMovement.h"

// Sets default values
ASpectator::ASpectator()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	//SetRemoteRoleForBackwardsCompat(ROLE_SimulatedProxy);
	bReplicates = true;
	NetPriority = 3.0f;

	BaseEyeHeight = 0.0f;
	bCollideWhenPlacing = false;
	SpawnCollisionHandlingMethod = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	CollisionComponent = CreateDefaultSubobject<USphereComponent>("SphereComponent");
	CollisionComponent->InitSphereRadius(35.0f);
	CollisionComponent->SetCollisionProfileName("Spectator");
	CollisionComponent->CanCharacterStepUpOn = ECB_No;
	CollisionComponent->SetShouldUpdatePhysicsVolume(true);
	CollisionComponent->SetCanEverAffectNavigation(false);
	CollisionComponent->bDynamicObstacle = true;
	RootComponent = CollisionComponent;

	FloatingPawnMovement = CreateDefaultSubobject<UFloatingPawnMovement>(TEXT("FloatingPawnMovement"));
	FloatingPawnMovement->UpdatedComponent = CollisionComponent;
}

// Called when the game starts or when spawned
void ASpectator::BeginPlay()
{
	Super::BeginPlay();

	// Movement
	if (HasAuthority())
	{
		FloatingPawnMovement->MaxSpeed = SprintingSpeed;
	}
	else
	{
		FloatingPawnMovement->MaxSpeed = RunningSpeed;
	}
}

// Called to bind functionality to input
void ASpectator::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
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
		EnhancedInput->BindAction(InputConfig->IA_MoveForward, ETriggerEvent::Triggered, this, &ASpectator::HandleMoveForwardTriggered);
	}
	if (InputConfig->IA_MoveBackward)
	{
		EnhancedInput->BindAction(InputConfig->IA_MoveBackward, ETriggerEvent::Triggered, this, &ASpectator::HandleMoveBackwardTriggered);
	}
	if (InputConfig->IA_StrafeLeft)
	{
		EnhancedInput->BindAction(InputConfig->IA_StrafeLeft, ETriggerEvent::Triggered, this, &ASpectator::HandleStrafeLeftTriggered);
	}
	if (InputConfig->IA_StrafeRight)
	{
		EnhancedInput->BindAction(InputConfig->IA_StrafeRight, ETriggerEvent::Triggered, this, &ASpectator::HandleStrafeRightTriggered);
	}
	if (InputConfig->IA_Jump)
	{
		EnhancedInput->BindAction(InputConfig->IA_Jump, ETriggerEvent::Triggered, this, &ASpectator::HandleMoveUpTriggered);
	}
	if (InputConfig->IA_Crouch)
	{
		EnhancedInput->BindAction(InputConfig->IA_Crouch, ETriggerEvent::Triggered, this, &ASpectator::HandleMoveDownTriggered);
	}
	if (InputConfig->IA_Look)
	{
		EnhancedInput->BindAction(InputConfig->IA_Look, ETriggerEvent::Triggered, this, &ASpectator::HandleLook);
	}
	if (InputConfig->IA_Walk)
	{
		EnhancedInput->BindAction(InputConfig->IA_Walk, ETriggerEvent::Started, this, &ASpectator::Walk);
		EnhancedInput->BindAction(InputConfig->IA_Walk, ETriggerEvent::Completed, this, &ASpectator::StopWalking);
		EnhancedInput->BindAction(InputConfig->IA_Walk, ETriggerEvent::Canceled, this, &ASpectator::StopWalking);
	}
	if (InputConfig->IA_Sprint)
	{
		EnhancedInput->BindAction(InputConfig->IA_Sprint, ETriggerEvent::Started, this, &ASpectator::Sprint);
		EnhancedInput->BindAction(InputConfig->IA_Sprint, ETriggerEvent::Completed, this, &ASpectator::StopSprinting);
		EnhancedInput->BindAction(InputConfig->IA_Sprint, ETriggerEvent::Canceled, this, &ASpectator::StopSprinting);
	}
}

void ASpectator::HandleLook(const FInputActionValue& Value)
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

void ASpectator::HandleMoveForwardTriggered()
{
	MoveForward(1.0f);
}

void ASpectator::HandleMoveBackwardTriggered()
{
	MoveForward(-1.0f);
}

void ASpectator::HandleStrafeLeftTriggered()
{
	MoveRight(-1.0f);
}

void ASpectator::HandleStrafeRightTriggered()
{
	MoveRight(1.0f);
}

void ASpectator::HandleMoveUpTriggered()
{
	MoveUp(1.0f);
}

void ASpectator::HandleMoveDownTriggered()
{
	MoveUp(-1.0f);
}

void ASpectator::AddControllerYawInput(float Val)
{
	if (ABasePlayerController* PlayerController = GetController<ABasePlayerController>())
	{
		Super::AddControllerYawInput(Val * PlayerController->GetHorizontalSensitivity());
	}
}

void ASpectator::AddControllerPitchInput(float Val)
{
	if (ABasePlayerController* PlayerController = GetController<ABasePlayerController>())
	{
		Super::AddControllerPitchInput(Val * PlayerController->GetVerticalSensitivity());
	}
}

void ASpectator::UpdateMovingMode()
{
	if (bWalkActionPressed)
	{
		FloatingPawnMovement->MaxSpeed = WalkingSpeed;
	}
	else if (bSprintActionPressed)
	{
		FloatingPawnMovement->MaxSpeed = SprintingSpeed;
	}
	else
	{
		FloatingPawnMovement->MaxSpeed = RunningSpeed;
	}
}

void ASpectator::MoveForward(float Value)
{
	if (Controller && (Value != 0.0f))
	{
		const FRotator Rotation = Controller->GetControlRotation();
		const FRotator ViewRotation(Rotation.Pitch, Rotation.Yaw, 0);

		const FVector Direction = FRotationMatrix(ViewRotation).GetUnitAxis(EAxis::X);
		AddMovementInput(Direction, Value);
	}
}

void ASpectator::MoveRight(float Value)
{
	if (Controller && (Value != 0.0f))
	{
		const FRotator Rotation = Controller->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		const FVector Direction = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
		AddMovementInput(Direction, Value);
	}
}

void ASpectator::MoveUp(float Value)
{
	if (Controller && (Value != 0.0f))
	{
		const FVector Direction = FRotationMatrix(FRotator(0, 0, 0)).GetUnitAxis(EAxis::Z);
		AddMovementInput(Direction, Value);
	}
}

void ASpectator::Walk()
{
	bWalkActionPressed = true;
	UpdateMovingMode();
}

void ASpectator::StopWalking()
{
	bWalkActionPressed = false;
	UpdateMovingMode();
}

void ASpectator::Sprint()
{
	bSprintActionPressed = true;
	UpdateMovingMode();
}

void ASpectator::StopSprinting()
{
	bSprintActionPressed = false;
	UpdateMovingMode();
}
