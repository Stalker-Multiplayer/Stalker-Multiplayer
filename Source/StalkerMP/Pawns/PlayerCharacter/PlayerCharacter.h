// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

#include "StalkerMP/DataClasses/GlobalEnums.h"

#include "AbilitySystemInterface.h"
#include "ActiveGameplayEffectHandle.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"
#include "PlayerCharacter.generated.h"

class AArmorItem;
class AZoneBoltActor;
class UZoneGeigerComponent;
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
struct FGameplayTag;
struct FInputActionValue;

// A joining observer needs the current action and its clock, never a replay of past starts.
USTRUCT()
struct FItemUseState
{
	GENERATED_BODY()

	UPROPERTY()
	double StartServerTime = 0.0;

	UPROPERTY()
	float Duration = 0.f;

	UPROPERTY()
	TObjectPtr<USoundBase> Sound;
};


UCLASS()
class STALKERMP_API APlayerCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()



// ------------------------------------------------------------------------- Constants --------------------------------------------------------------------------

protected:

	static const int MAX_DAMAGE_FOR_MAX_PAIN = 50;
	static const int PAIN_DECREASE_SPEED = 1;




// ------------------------------------------------------------------------- Function Overrides --------------------------------------------------------------------------

public:
	// Sets default values for this character's properties
	APlayerCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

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

	UPROPERTY(VisibleAnywhere, Category = "Status")
	TObjectPtr<UZoneGeigerComponent> GeigerComponent;

	friend class ABasePlayerController;
	friend class UInventoryComponent;
	friend class UStalkerCharacterMovementComponent;
	TWeakObjectPtr<ABasePlayerController> PresentationController;
	FDelegateHandle RadiationTagEventHandle;
	FActiveGameplayEffectHandle ArmorEffectHandle;
	bool bReadyForPresentation = false;

	void ApplyArmorPassiveEffect();
	void RemoveArmorPassiveEffect();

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


	FTimerHandle EquipmentTimer;
	FTimerHandle LongActionTimerHandle;

	UPROPERTY(ReplicatedUsing = OnRep_LongAction)
	FItemUseState LongAction;

	bool bWaitingForLongAction = false;
	// Server only. Moves sent before Client_StopSprint can still carry the held key.
	bool bAwaitingSprintRelease = false;

	UPROPERTY()
		float PainStrength = 0.0F;

	UPROPERTY()
		FString PlayerName;


protected:


	// HUD
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HUD")
		TSubclassOf<UPlayerCharacterUI> PlayerCharacterUIClass;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
		TObjectPtr<UPlayerCharacterUI> PlayerCharacterUI;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HUD")
		TSubclassOf<UInventoryUI> InventoryUIClass;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
		TObjectPtr<UInventoryUI> InventoryUI;


	// Components

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
		TObjectPtr<UCameraComponent> PlayerCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flashlight")
		TObjectPtr<USpotLightComponent> Flashlight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flashlight")
		TObjectPtr<UMaterialBillboardComponent> FlashlightGlow;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_FlashlightOn, Category = "Flashlight")
		bool bFlashlightOn = false;

	/** Pawn mesh: 1st person view (arms; seen only by self) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
		TObjectPtr<USkeletalMeshComponent> FirstPersonMesh;

	/** 1st person held bolt visual (slot 5; seen only by self until OMF hand anims are imported) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Items")
		TObjectPtr<UStaticMeshComponent> BoltHandMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
		TObjectPtr<USphereComponent> ActionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
		TObjectPtr<UInventoryComponent> InventoryComponent;

	UPROPERTY(BlueprintReadOnly)
		TObjectPtr<ADeadBodyBackpack> OpenDeadBodyBackpack;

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
		TArray<TObjectPtr<USoundBase>> DeathSounds;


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
		TObjectPtr<USkeletalMesh> DefaultCharacterMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Items")
		TObjectPtr<USkeletalMesh> DefaultHandsMesh;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_ArmorItem, Category = "Items")
		TObjectPtr<AArmorItem> ArmorItem;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Items")
		TSubclassOf<AZoneBoltActor> BoltActorClass;

	// Canonical timings from CoP dev_hand_bolt_hud_animation.omf (30 fps) and w_bolt.ltx
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Items|Bolt", meta = (ClampMin = "0.05"))
		float BoltDrawTime = 1.033f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Items|Bolt", meta = (ClampMin = "0.05"))
		float BoltHolsterTime = 0.533f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Items|Bolt", meta = (ClampMin = "0.05"))
		float BoltThrowBeginTime = 0.433f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Items|Bolt", meta = (ClampMin = "0.1"))
		float BoltThrowRecoveryTime = 0.633f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Items|Bolt", meta = (ClampMin = "100.0"))
		float BoltThrowSpeedMin = 1000.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Items|Bolt", meta = (ClampMin = "100.0"))
		float BoltThrowSpeedMax = 1650.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Items|Bolt")
		TObjectPtr<UAnimSequenceBase> BoltDrawAnim;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Items|Bolt")
		TObjectPtr<UAnimSequenceBase> BoltHolsterAnim;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Items|Bolt")
		TObjectPtr<UAnimSequenceBase> BoltIdleAnim;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Items|Bolt")
		TObjectPtr<UAnimSequenceBase> BoltMoveAnim;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Items|Bolt")
		TObjectPtr<UAnimSequenceBase> BoltSprintAnim;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Items|Bolt")
		TObjectPtr<UAnimSequenceBase> BoltThrowStartAnim;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Items|Bolt")
		TObjectPtr<UAnimSequenceBase> BoltThrowIdleAnim;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Items|Bolt")
		TObjectPtr<UAnimSequenceBase> BoltThrowEndAnim;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_BoltEquipped, Category = "Items")
		bool bBoltEquipped = false;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_WeaponItem, Category = "Items")
		TObjectPtr<ABaseWeaponItem> WeaponItem;

	UPROPERTY()
		TObjectPtr<AFirearmWeaponItem> FirearmWeaponItem;

	TWeakObjectPtr<ABaseWeaponItem> PresentedWeapon;

	TWeakObjectPtr<ABaseWeaponItem> AfterLongActionWeaponItem;

	UPROPERTY(ReplicatedUsing = OnRep_WeaponHoldState)
		EWeaponHoldState WeaponHoldState = EWeaponHoldState::Ready;


	// Etc

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
		TEnumAsByte<ECollisionChannel> ActionCollisionChannel = ECC_Visibility;

	FSimpleDelegate AfterLongAction;

	UPROPERTY()
		TObjectPtr<UAudioComponent> LongActionAudioComponent;



// ------------------------------------------------------------------------- Functions --------------------------------------------------------------------------

private:


	// Items

	// Only the authoritative inventory publishes equipment changes.
	void SetArmorItem(AArmorItem* TheArmorItem);
	void SetWeaponItem(ABaseWeaponItem* TheWeaponItem);
	void DrawEquippedItem();
	void FinishDraw();
	void HolsterForAction(const FTimerDelegate& Completion);
	void FinishSelection(TWeakObjectPtr<ABaseWeaponItem> Selection);
	void ReleaseFirstPersonView(ABaseWeaponItem* Item);

	UFUNCTION()
	void OnRep_WeaponHoldState();

	UFUNCTION()
		void UseWeapon1();

	UFUNCTION()
		void UseWeapon2();

	UFUNCTION()
		void UseWeapon3();

	UFUNCTION()
		void UseWeapon(ABaseWeaponItem* TheWeapon);

	UFUNCTION(Server, Reliable)
	void Server_UseWeapon(ABaseWeaponItem* TheWeapon);

	UFUNCTION()
		void UseStackableItem(TSubclassOf<ABaseStackableItem> ItemClass);

	UFUNCTION()
		void UseBandage();

	UFUNCTION()
		void UseFirstAidKit();


	// Movement

	void HandleLook(const FInputActionValue& Value);
	void HandleMoveForwardTriggered();
	void HandleMoveForwardCompleted();
	void HandleMoveBackwardTriggered();
	void HandleStrafeLeftTriggered();
	void HandleStrafeRightTriggered();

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

	UFUNCTION()
		void Sprint();

	UFUNCTION()
		void StopSprinting();

	UFUNCTION(Client, Reliable)
		void Client_StopSprint();

	UFUNCTION()
		bool ShouldCancelLongAction();

	UFUNCTION()
		void UpdateMovingMode();

	UFUNCTION()
		void UpdateAngles(float DeltaTime);


	// Status

	void HandleDamageApplied(float ActualDamage, AActor* DamageCauser, AController* InstigatedBy, FGameplayTag DamageTypeTag);

	UFUNCTION(Client, Reliable)
		void Client_OnDamageReceived(float Damage);

	UFUNCTION()
		void Die(AController* InstigatedBy, AActor* DamageCauser);

	void ApplyDeathState();

	UFUNCTION()
		void OnRep_IsDead();

	UFUNCTION(NetMulticast, Unreliable)
		void Multicast_PlayDeathSound();


	double LastBoltThrowTime = -100.0;
	double BoltRecoveryEndTime = -100.0;
	double BoltWindupStartTime = 0.0;
	bool bBoltWindupActive = false;
	TWeakObjectPtr<UAnimSequenceBase> CurrentBoltAnim;

	// Flashlight

	void ToggleFlashlight();
	void SetFlashlightOn(bool bEnabled);

	UFUNCTION(Server, Reliable)
		void Server_ToggleFlashlight();

	UFUNCTION()
		void OnRep_FlashlightOn();

	// Bolt (Slot 5)
	void ThrowBolt();
	void ExecuteLocalBoltThrow(float ThrowStrength);
	void UpdateBoltHandVisual(float DeltaSeconds);
	void PlayBoltHandsAnim(UAnimSequenceBase* Anim, bool bLooping, bool bForceRestart = false);

	UFUNCTION()
		void OnRep_BoltEquipped();

	UFUNCTION(Server, Reliable)
		void Server_EquipBolt();

	void FinishEquipBolt();

	UFUNCTION(Server, Reliable)
		void Server_ThrowBolt(float ThrowStrength);

	AZoneBoltActor* SpawnBoltFromView(float ThrowStrength = 0.5f);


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

	bool CanAim() const;

	UFUNCTION()
		void Aim();

	UFUNCTION()
		void StopAiming();


	// Etc

	void RefreshControllerState();
	void RefreshLocalPresentation();
	void AttachLocalPresentation(ABasePlayerController* PlayerController);
	void DetachLocalPresentation();
	void OnRadiationTagChanged(const FGameplayTag Tag, int32 NewCount);
	void UpdateRadiationScreenEffect(bool bActive);
	void StopLongActionAudio();

	UFUNCTION()
		void DoAction();

	void StartLongAction(float TimeInSeconds, USoundBase* UseSound, USoundBase* AfterUseSound);
	void FinishLongAction(USoundBase* AfterUseSound);
	void EndLongAction();
	void RefreshLongActionHUD();
	float GetLongActionElapsed() const;

	UFUNCTION()
	void OnRep_LongAction();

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
		bool GetIsDead() const { return IsDead; }

	UFUNCTION(BlueprintPure, Category = "Status")
		float GetMaxHealth();

	UFUNCTION(BlueprintPure, Category = "Status")
		float GetHealth();

	UFUNCTION(BlueprintPure, Category = "Status")
		float GetRadiation() const;

	UFUNCTION(BlueprintPure, Category = "Status")
		float GetRadiationResistance() const;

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

	UFUNCTION(BlueprintPure)
		AArmorItem* GetArmorItem() { return ArmorItem; }

	UFUNCTION()
		void OnRep_ArmorItem();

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

	// Etc

	UInventoryComponent* GetInventory() const { return InventoryComponent; }
	void DoLongAction(float TimeInSeconds, FSimpleDelegate Completion, USoundBase* UseSound, USoundBase* AfterUseSound);
	void CancelItemUse(const ABaseItem* Item);

	UFUNCTION(BlueprintPure)
		bool IsDoingLongAction() const { return LongAction.Duration > 0.f; }

	UFUNCTION(Client, Reliable, BlueprintCallable)
		void Client_PlaySound(USoundBase* Sound);

	UFUNCTION(NetMulticast, Unreliable, BlueprintCallable)
		void Multicast_PlaySound(USoundBase* Sound);

	UFUNCTION(NetMulticast, Unreliable, BlueprintCallable)
		void Multicast_PlaySoundAttached(USoundBase* Sound);

	UFUNCTION()
		FHitResult LineTraceSingle(ECollisionChannel Channel, int Length, float OffsetAngle, bool ReturnMaterial, bool DrawDebug);

	UFUNCTION()
		TArray<FHitResult> LineTraceMulti(ECollisionChannel Channel, int Length, float OffsetAngle, bool ReturnMaterial, bool DrawDebug);

	UFUNCTION()
		FString GetPlayerName() { return PlayerName; }

};
