// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

#include "StalkerMP/DataClasses/GlobalEnums.h"

#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "PlayerCharacter.generated.h"

class AArmorItem;
class ABasePlayerController;
class ABaseItem;
class ABaseStackableItem;
class ABaseWeaponItem;
class AFirearmWeaponItem;
class ADeadBodyBackpack;
class UAbilitySystemComponent;
class UZoneHealthSet;
class UHealthComponent;
class UInventoryComponent;
class UPlayerCharacterUI;
class UInventoryUI;

class UAudioComponent;
class UCameraComponent;
class UMaterialBillboardComponent;
class USphereComponent;
class USpotLightComponent;
class USoundBase;

DECLARE_DELEGATE(FActionDelegate);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FOnPlayerCharacterDiedDelegate, APlayerCharacter*, PlayerCharacter, AController*, Controller, AController*, InstigatedBy, AActor*, DamageCauser, ADeadBodyBackpack*, DeadBodyBackpack);

UCLASS()
class STALKERMP_API APlayerCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()



// ------------------------------------------------------------------------- Constants --------------------------------------------------------------------------

protected:

	static const int MAX_DAMAGE_FOR_MAX_PAIN = 50;
	static const int PAIN_DECREASE_SPEED = 1;




// ------------------------------------------------------------------------- Delegates --------------------------------------------------------------------------

public:

	static FOnPlayerCharacterDiedDelegate OnPlayerCharacterDiedDelegate;




// ------------------------------------------------------------------------- Function Overrides --------------------------------------------------------------------------

public:
	// Sets default values for this character's properties
	APlayerCharacter();

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	virtual void PossessedBy(AController* NewController) override;
	virtual void UnPossessed() override;
	virtual void OnRep_Controller() override;
	virtual void PawnClientRestart() override;

	virtual void AddControllerYawInput(float Val) override;
	virtual void AddControllerPitchInput(float Val) override;

	virtual void Landed(const FHitResult& Hit) override;




// ------------------------------------------------------------------------- Properties --------------------------------------------------------------------------

private:

	UPROPERTY(VisibleAnywhere, Category = "Status")
	TObjectPtr<UAbilitySystemComponent> AbilitySystem;

	UPROPERTY()
	TObjectPtr<UZoneHealthSet> HealthSet;

	UPROPERTY(VisibleAnywhere, Category = "Status")
	TObjectPtr<UHealthComponent> HealthComponent;

	friend class ABasePlayerController;
	TWeakObjectPtr<ABasePlayerController> PresentationController;
	bool bReadyForPresentation = false;

	// Movement

	UPROPERTY()
		bool bAimActionPressed = false;

	UPROPERTY()
		bool bWalkActionPressed = false;

	UPROPERTY()
		bool bSprintActionPressed = false;

	UPROPERTY()
		bool bMoveForwardPressed = false;

	UPROPERTY()
		float JustLandedSpeedScale = 1.0;


	// Transformation

	UPROPERTY()
		float StandCrouchCameraDiff = 30;

	UPROPERTY()
		float CameraCrouchLerp = 0;

	UPROPERTY()
		float TargetCameraCrouchLerp = 0;


	// Items

	UPROPERTY()
		FTimerHandle ItemLocationUpdateTimerHandle;

	bool bWeaponUpdatePending = false;


	// Etc

	UPROPERTY()
		FTimerHandle LongActionTimerHandle;

	UPROPERTY()
		bool DoingLongAction;

	bool bWaitingForLongAction = false;

	UPROPERTY()
		float PainStrength = 0.0F;

	UPROPERTY()
		FString PlayerName;


protected:


	// HUD
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HUD")
		TSubclassOf<UPlayerCharacterUI> PlayerCharacterUIClass;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
		UPlayerCharacterUI* PlayerCharacterUI;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HUD")
		TSubclassOf<UInventoryUI> InventoryUIClass;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
		UInventoryUI* InventoryUI;


	// Components

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
		UCameraComponent* PlayerCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flashlight")
		USpotLightComponent* Flashlight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flashlight")
		UMaterialBillboardComponent* FlashlightGlow;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_FlashlightOn, Category = "Flashlight")
		bool bFlashlightOn = false;

	/** Pawn mesh: 1st person view (arms; seen only by self) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
		USkeletalMeshComponent* FirstPersonMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
		USphereComponent* ActionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
		UInventoryComponent* InventoryComponent;

	UPROPERTY(BlueprintReadOnly)
		ADeadBodyBackpack* DeadBodyBackpack;

	UPROPERTY(BlueprintReadOnly)
		ADeadBodyBackpack* OpenDeadBodyBackpack;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TSubclassOf<ADeadBodyBackpack> DeadBodyBackpackClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FName WeaponSocketName = "weapon_socket";

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		FName MounthSocketName;


	// Movement

	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Movement")
		EMovingMode MovingMode = EMovingMode::Running;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
		float AimimgSpeed = 250;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
		float WalkingSpeed = 250;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
		float RunningSpeed = 500;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
		float SprintingSpeed = 750;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
		float CancelLongActionSpeedThreshold = 350;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
		float CrouchAimimgSpeed = 200;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
		float CrouchWalkingSpeed = 200;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
		float CrouchRunningSpeed = 350;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
		float CrouchSprintingSpeed = 500;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
		float CrouchCancelLongActionSpeedThreshold = 250;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
		int MinVerticalVelocityToGetFallDamage = 1250;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
		float MinJustLandedSpeedScale = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
		float SecondsToRestoreFromFullFallStop = 2;


	// Status

	// Authored starting value. Runtime health and its maximum live on HealthSet.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Status", meta = (ClampMin = "1"))
		int MaxHealth = 100;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_IsDead, Category = "Status")
		bool IsDead = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Status")
		TArray<USoundBase*> DeathSounds;


	// Transformation

	UPROPERTY(BlueprintReadOnly, Category = "Transformation")
		FRotator LookRotator = FRotator();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Transformation")
		FVector StandingCameraOffset = FVector(0, 0, 80);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Transformation")
		FVector CrouchingCameraOffset = FVector(0, 0, 40);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Transformation")
		float SecondsToCrouch = 0.3f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Transformation")
		float AimFieldOfViewScale = 1.0f;


	// Items

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TSubclassOf<ABaseStackableItem> BandageItemClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TSubclassOf<ABaseStackableItem> FirstAidKitItemClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Items")
		USkeletalMesh* DefaultCharacterMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Items")
		USkeletalMesh* DefaultHandsMesh;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_ArmorItem, Category = "Items")
		AArmorItem* ArmorItem;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_WeaponItem, Category = "Items")
		ABaseWeaponItem* WeaponItem;

	UPROPERTY()
		AFirearmWeaponItem* FirearmWeaponItem;

	UPROPERTY()
		ABaseWeaponItem* BeforeReplicateWeaponItem;

	UPROPERTY()
		ABaseWeaponItem* AfterLongActionWeaponItem;

	UPROPERTY(Replicated)
		EWeaponHoldState WeaponHoldState = EWeaponHoldState::Ready;


	// Etc

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TEnumAsByte<ECollisionChannel> ActionCollisionChannel = ECC_Visibility;

	//UPROPERTY()
	FActionDelegate AfterHolsterAction;
	//UPROPERTY()
	FActionDelegate BeforeLongAction;
	//UPROPERTY()
	FActionDelegate AfterLongAction;

	UPROPERTY()
		UAudioComponent* LongActionAudioComponent;



// ------------------------------------------------------------------------- Functions --------------------------------------------------------------------------

private:


	// Items

	void ApplyPendingWeaponChange();
	void ApplyWeaponState();

	UFUNCTION()
		void UseWeapon1();

	UFUNCTION()
		void UseWeapon2();

	UFUNCTION()
		void UseWeapon3();

	UFUNCTION()
		void UseWeapon(ABaseWeaponItem* TheWeapon);

	UFUNCTION(Server, Reliable, WithValidation)
		void Server_UseWeapon(ABaseWeaponItem* TheWeapon);

	//UFUNCTION()
		void DrawWeaponForAction(FActionDelegate const& Action);

	UFUNCTION()
		void UseItem(TSubclassOf<ABaseItem> ItemClass);

	UFUNCTION()
		void UseStackableItem(TSubclassOf<ABaseStackableItem> ItemClass);

	UFUNCTION()
		void UseBandage();

	UFUNCTION()
		void UseFirstAidKit();


	// Movement

	UFUNCTION()
		void MoveForward(float Value);

	void MoveAlongForwardAxis(float Value);

	UFUNCTION()
		void MoveRight(float Value);

	UFUNCTION()
		void CallJump();

	UFUNCTION()
		void CallStopJumping();

	UFUNCTION()
		void CallCrouch();

	UFUNCTION()
		void CallUnCrouch();

	UFUNCTION()
		void Walk();

	UFUNCTION()
		void StopWalking();

	UFUNCTION(Server, Reliable, WithValidation)
		void Server_WalkPressed(bool Pressed);

	UFUNCTION()
		void Sprint();

	UFUNCTION()
		void StopSprinting();

	UFUNCTION(Client, Reliable)
		void Client_SprintPressed(bool Pressed);

	UFUNCTION(Server, Reliable, WithValidation)
		void Server_SprintPressed(bool Pressed);

	UFUNCTION(Server, Reliable, WithValidation)
		void Server_MoveForwardPressed(bool Pressed);

	UFUNCTION()
		float GetFloorMovementScale();

	UFUNCTION()
		bool ShouldCancelLongAction();

	UFUNCTION()
		void VerifySprinting();

	UFUNCTION()
		void UpdateMovingMode();

	UFUNCTION()
		void ApplyMovement();

	UFUNCTION()
		void UpdateAngles(float DeltaTime);


	// Status

	UFUNCTION()
		void ReceiveDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser);

	UFUNCTION(Client, Reliable)
		void Client_OnDamageReceived(float Damage, const UDamageType* DamageType, AActor* DamageCauser);

	UFUNCTION()
		void Die(AController* InstigatedBy, AActor* DamageCauser);

	void ApplyDeathState();

	UFUNCTION()
		void OnRep_IsDead();

	UFUNCTION(NetMulticast, Unreliable)
		void Multicast_PlayDeathSound();


	// Flashlight

	void ToggleFlashlight();
	void SetFlashlightOn(bool bEnabled);

	UFUNCTION(Server, Reliable, WithValidation)
		void Server_ToggleFlashlight();

	UFUNCTION()
		void OnRep_FlashlightOn();


	// HUD

	UFUNCTION(BlueprintCallable, Category = "HUD")
		void ToggleInventory();

	UFUNCTION(BlueprintCallable, Category = "HUD")
		void OpenInventory();

	UFUNCTION(BlueprintCallable, Category = "HUD")
		void CloseInventory();

	UFUNCTION()
		bool IsInventoryUIVisible();


	// Weapons

	UFUNCTION()
		void StartFiringPrimary();

	UFUNCTION()
		void StopFiringPrimary();

	UFUNCTION()
		void StartFiringSecondary();

	UFUNCTION()
		void StopFiringSecondary();

	UFUNCTION()
		void Aim();

	UFUNCTION()
		void StopAiming();

	UFUNCTION(Server, Reliable, WithValidation)
		void Server_AimPressed(bool Pressed);


	// Etc

	void RefreshControllerState();
	void RefreshLocalPresentation();
	void AttachLocalPresentation(ABasePlayerController* PlayerController);
	void DetachLocalPresentation();
	void StopLongActionAudio();

	UFUNCTION()
		void DoAction();

	UFUNCTION()
		void StartLongAction(float TimeInSeconds, USoundBase* UseSound, USoundBase* AfterUseSound);

	UFUNCTION()
		void FinishLongAction(USoundBase* AfterUseSound);

	UFUNCTION()
		void CancelLongAction();

	UFUNCTION(NetMulticast, Reliable)
		void Multicast_SetLongActionStatus(float LongActionTime, bool TheIsDoingLongAction, USoundBase* UseSound);

	UFUNCTION(Server, Reliable, WithValidation)
		void Server_PickupItem(ABaseItem* Item);


public:

	// Movement

	UFUNCTION(Category = "Movement")
		float GetRunningSpeed() { return RunningSpeed; }

	UFUNCTION(BlueprintPure, Category = "Movement")
		EMovingMode GetMovingMode() { return MovingMode; }

	UFUNCTION(Category = "Movement")
		ETorsoAnimation GetTorsoAnimation();

	UFUNCTION(BlueprintPure, Category = "Movement")
		bool IsFalling();

	UFUNCTION(Category = "Movement")
		float GetMovingSpeedScale();

	UFUNCTION(Category = "Movement")
		bool ArmorAllowsRunning();

	UFUNCTION()
		void PlayAttackAnimation(bool Primary);

	UFUNCTION()
		void StopAttackAnimation();


	// Status

	UFUNCTION(BlueprintImplementableEvent)
		EBodyPart BoneToBodyPart(FName BoneName);

	UFUNCTION()
		bool GetIsDead() { return IsDead; };

	UFUNCTION(BlueprintPure, Category = "Status")
		float GetMaxHealth();

	UFUNCTION(BlueprintPure, Category = "Status")
		float GetHealth();

	UHealthComponent* GetHealthComponent() const { return HealthComponent; }

	UFUNCTION(BlueprintPure, Category = "Status")
		float GetPainStrength() { return PainStrength; }

	UFUNCTION(BlueprintCallable, Category = "Status")
		void Heal(int HealAmount);

	UFUNCTION()
		int GetCurrentFireMode();

	UFUNCTION()
		int GetWeaponAmmo();

	UFUNCTION()
		int GetWeaponAmmoInInventory();

	UFUNCTION()
		float GetWeaponInaccuracyRad();


	// Transformation

	UFUNCTION(BlueprintPure, Category="Transformation")
		FVector GetHorizontalVelocity();

	UFUNCTION(BlueprintPure, Category = "Transformation")
		FRotator GetLookRotator();

	UFUNCTION()
		FTransform GetCameraTransform();


	// HUD

	UFUNCTION()
		bool IsCustomUIVisible();

	UFUNCTION()
		void HideCustomUI();


	// Items

	UFUNCTION(BlueprintCallable, Category = "Items")
		void SetArmorItem(AArmorItem* TheArmorItem);

	UFUNCTION(BlueprintPure)
		AArmorItem* GetArmorItem() { return ArmorItem; }

	UFUNCTION()
		void OnRep_ArmorItem();

	UFUNCTION(BlueprintCallable, Category = "Items")
		void SetWeaponItem(ABaseWeaponItem* TheWeaponItem);

	UFUNCTION()
		ABaseWeaponItem* GetWeaponItem() { return WeaponItem; }

	UFUNCTION()
		void OnRep_WeaponItem();

	UFUNCTION()
		void ReloadWeapon();

	UFUNCTION()
		void SwitchWeaponFireMode();

	UFUNCTION()
		void SetIsReloading(bool IsReloading);

	UFUNCTION()
		EWeaponHoldState GetWeaponHoldState();

	UFUNCTION()
		void OnWeaponDrawFinished();

	UFUNCTION()
		void OnWeaponHolsterFinished();

	UFUNCTION()
		// We need this this keep items replication relevant when owner moves
		void UpdateItemsLocation();


	// Etc

	void DoLongAction(float TimeInSeconds, FActionDelegate const& FuncOnStart, FActionDelegate const& FuncOnFinish, USoundBase* UseSound, USoundBase* AfterUseSound);
	void CancelItemUse(const ABaseItem* Item);

	UFUNCTION(BlueprintPure)
		bool IsDoingLongAction();

	UFUNCTION(Client, Reliable, BlueprintCallable)
		void Client_PlaySound(USoundBase* Sound);

	UFUNCTION(NetMulticast, Reliable, BlueprintCallable)
		void Multicast_PlaySound(USoundBase* Sound);

	UFUNCTION(NetMulticast, Reliable, BlueprintCallable)
		void Multicast_PlaySoundAttached(USoundBase* Sound);

	UFUNCTION()
		FHitResult LineTraceSingle(ECollisionChannel Channel, int Length, float OffsetAngle, bool ReturnMaterial, bool DrawDebug);

	UFUNCTION()
		TArray<FHitResult> LineTraceMulti(ECollisionChannel Channel, int Length, float OffsetAngle, bool ReturnMaterial, bool DrawDebug);

	UFUNCTION()
		FString GetPlayerName() { return PlayerName; }

};
