// Fill out your copyright notice in the Description page of Project Settings.


#include "FirearmWeaponItem.h"

#include "StalkerMP/GameModes/BasePlayerController.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerHandsAnimation.h"
#include "StalkerMP/Items/BaseStackableItem.h"
#include "StalkerMP/Items/InventoryComponent.h"
#include "StalkerMP/Items/WeaponFPPAnimation.h"
#include "StalkerMP/Items/WeaponTPPAnimation.h"

#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Public/TimerManager.h"
#include "Net/UnrealNetwork.h"


const int AFirearmWeaponItem::LINE_TRACE_LENGTH = 15000;
const int AFirearmWeaponItem::RECOIL_RECOVER = 5;
const int AFirearmWeaponItem::CAMERA_ROLL_SCALE = 25;
const float AFirearmWeaponItem::MIN_INACCURACY_TO_RESET = 0.05;
const float AFirearmWeaponItem::INACCURACY_UPDATE_SCALE = 0.1;


// ------------------------------------------------------------------------- Function Overrides --------------------------------------------------------------------------

AFirearmWeaponItem::AFirearmWeaponItem()
{
	FireRoundModes.Add(-1);
}

void AFirearmWeaponItem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AFirearmWeaponItem, HasScope);
	DOREPLIFETIME(AFirearmWeaponItem, HasSilencer);
	DOREPLIFETIME(AFirearmWeaponItem, HasLauncher);
	DOREPLIFETIME(AFirearmWeaponItem, IsReloading);
}

void AFirearmWeaponItem::BeginPlay()
{
	if (GetNetMode() != NM_DedicatedServer)
	{
		AmmoName = AmmoItemClass ? AmmoItemClass->GetDefaultObject<ABaseItem>()->GetItemName() : FText::GetEmpty();
	}

	Super::BeginPlay();

	FireRoundMode = FireRoundModes.Num() > 0 ? FireRoundModes[0] : -1;

	MaxBulletSpreadRad = UKismetMathLibrary::Acos((20000 - HundredMetersBulletSpread * HundredMetersBulletSpread) / 20000);
	StandingInaccuracyRad = UKismetMathLibrary::DegreesToRadians(StandingInaccuracyAngle);
	RunningInaccuracyRad = UKismetMathLibrary::DegreesToRadians(RunningInaccuracyAngle);

	if (GetNetMode() != NM_DedicatedServer)
	{
		OnRep_HasScope();
		OnRep_HasSilencer();
		OnRep_HasLauncher();
	}
}

void AFirearmWeaponItem::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	OnUnequipped();
	Super::EndPlay(EndPlayReason);
}

void AFirearmWeaponItem::Tick(float DeltaSeconds)
{
	if (GetNetMode() != NM_DedicatedServer && IsValid(PlayerController)
		&& IsEquippedByLivingPlayer() && PlayerCharacter->IsLocallyControlled())
	{
		UpdateRecoil(DeltaSeconds);
		UpdateInaccuracy(DeltaSeconds);
	}

	Super::Tick(DeltaSeconds);
}

void AFirearmWeaponItem::FillItemDetails()
{
	Super::FillItemDetails();

	FFormatNamedArguments Args;

	Args.Add("BulletSpeed", BulletSpeed / 100.0f);
	Args.Add("MaxDistance", BulletSpeed / 100.0f * BulletLifeSpanSec);
	Args.Add("SpreadAt100", HundredMetersBulletSpread);

	Args.Add("ShotsPerMinute", ShotsPerMinute);
	Args.Add("ShotsPerSecond", ShotsPerMinute / 60.0f);

	Args.Add("VerticalRecoil", VerticalRecoilStrength * 10);
	Args.Add("AimVerticalRecoil", AimVerticalRecoilStrength * 10);
	Args.Add("HorizontalRecoil", HorizontalRecoilStrength * 10);

	Args.Add("StandingInaccuracy", StandingInaccuracyAngle);
	Args.Add("RunningInaccuracy", StandingInaccuracyAngle + RunningInaccuracyAngle);
	Args.Add("CrouchInaccuracy", StandingInaccuracyAngle * CrouchInaccuracyScale);

	Args.Add("AmmoName", AmmoName);

	ItemDetails = FText::Format(ItemDetails, Args);
}

void AFirearmWeaponItem::SetPlayerCharacter(APlayerCharacter* ThePlayerCharacter)
{
	Super::SetPlayerCharacter(ThePlayerCharacter);

	if (ThePlayerCharacter && HasAuthority())
	{
		Client_UpdateAmmo(Ammo);
	}
}

void AFirearmWeaponItem::OnUnequipped()
{
	Super::OnUnequipped();
	ResetReload();
	ShootsLeftInFireRound = 0;

	if (GetNetMode() != NM_DedicatedServer && IsValid(PlayerController)
		&& PlayerController->IsLocalController() && CurrentHorizontalRecoil != 0.0f)
	{
		FRotator ControlRotation = PlayerController->GetControlRotation();
		ControlRotation.Roll = 0.0f;
		PlayerController->SetControlRotation(ControlRotation);
	}

	CurrentRecoilScale = 0.0f;
	RecoilFrameRemaining = 0.0f;
	CurrentVerticalRecoil = 0.0f;
	CurrentHorizontalRecoil = 0.0f;
}

void AFirearmWeaponItem::OnPossess()
{
	Client_UpdateAmmo(Ammo);
}


// ------------------------------------------------------------------------- Parts --------------------------------------------------------------------------

void AFirearmWeaponItem::OnRep_HasScope()
{
	if (HasScope)
	{
		SkeletalMeshComponent->UnHideBoneByName(ScopeSocketName);
		FPPMeshComponent->UnHideBoneByName(ScopeSocketName);
	}
	else
	{
		SkeletalMeshComponent->HideBoneByName(ScopeSocketName, PBO_None);
		FPPMeshComponent->HideBoneByName(ScopeSocketName, PBO_None);
	}
}

void AFirearmWeaponItem::OnRep_HasSilencer()
{
	if (HasSilencer)
	{
		SkeletalMeshComponent->UnHideBoneByName(SilencerSocketName);
		FPPMeshComponent->UnHideBoneByName(SilencerSocketName);
	}
	else
	{
		SkeletalMeshComponent->HideBoneByName(SilencerSocketName, PBO_None);
		FPPMeshComponent->HideBoneByName(SilencerSocketName, PBO_None);
	}
}

void AFirearmWeaponItem::OnRep_HasLauncher()
{
	if (HasLauncher)
	{
		SkeletalMeshComponent->UnHideBoneByName(LauncherSocketName);
		FPPMeshComponent->UnHideBoneByName(LauncherSocketName);
	}
	else
	{
		SkeletalMeshComponent->HideBoneByName(LauncherSocketName, PBO_None);
		FPPMeshComponent->HideBoneByName(LauncherSocketName, PBO_None);
	}
}

FName AFirearmWeaponItem::GetFireEffectSocketName()
{
	if (HasSilencer)
	{
		return MuzzleSilencerSocketName;
	}
	else
	{
		return MuzzleSocketName;
	}
}

FVector AFirearmWeaponItem::GetMuzzleLocation()
{
	if (PlayerCharacter->IsLocallyControlled())
	{
		return FPPMeshComponent->GetSocketLocation(GetFireEffectSocketName());
	}
	else
	{
		return SkeletalMeshComponent->GetSocketLocation(GetFireEffectSocketName());
	}
}


// ------------------------------------------------------------------------- Firing --------------------------------------------------------------------------

bool AFirearmWeaponItem::CanFire()
{
	return
		Super::CanFire()
		&& Ammo > 0
		&& !IsReloading;
}

void AFirearmWeaponItem::StartFiring()
{
	if (ShootsLeftInFireRound > 0)
	{
		return;
	}

	if (!CanFire())
	{
		if (Ammo <= 0 && GetNetMode() != NM_DedicatedServer)
		{
			UGameplayStatics::SpawnSoundAttached(EmptySound, FPPMeshComponent);
		}
		return;
	}

	IsFiring = true;

	if (!IsInDelay)
	{
		ShootsLeftInFireRound = FireRoundMode;
		IsInDelay = true;
		GetWorld()->GetTimerManager().SetTimer(ShootTimerHandle, this, &ABaseWeaponItem::FireOnce, ShootDelay, true, 0.0);
	}
}

void AFirearmWeaponItem::StopFiring()
{
	if (!IsEquippedByLivingPlayer() || PlayerCharacter->GetWeaponHoldState() == EWeaponHoldState::Hiding)
	{
		OnUnequipped();
	}
	else if (ShootsLeftInFireRound <= 0)
	{
		Super::StopFiring();
	}
}

void AFirearmWeaponItem::SwitchFireRoundMode()
{
	if (IsFiring)
	{
		return;
	}

	for (int i = 0; i < FireRoundModes.Num(); i++)
	{
		if (FireRoundModes[i] == FireRoundMode)
		{
			i++;

			if (i >= FireRoundModes.Num())
			{
				i = 0;
			}

			FireRoundMode = FireRoundModes[i];

			break;
		}
	}
}

void AFirearmWeaponItem::FireOnce()
{
	if (!IsFiring || !CanFire() || ShootsLeftInFireRound == 0)
	{
		GetWorld()->GetTimerManager().ClearTimer(ShootTimerHandle);
		IsInDelay = false;
		IsFiring = false;
		ShootsLeftInFireRound = 0;
		return;
	}

	if (ShootsLeftInFireRound > 0)
	{
		ShootsLeftInFireRound--;
	}

	CreateProjectiles();
	AddRecoil();
	CreateAttackEffects(true);

	// On the host the server RPC already spent this round.
	if (GetNetMode() == NM_Client)
	{
		Ammo--;
	}
}

void AFirearmWeaponItem::CreateProjectiles()
{
	FHitResult HitResult = PlayerCharacter->LineTraceSingle(AttackCollisionChannel, LINE_TRACE_LENGTH, 0, false, false);
	FVector LineTraceEnd;
	if (HitResult.bBlockingHit)
	{
		LineTraceEnd = HitResult.Location;
	}
	else
	{
		LineTraceEnd = HitResult.TraceEnd;
	}

	FVector MuzzleLocation = GetMuzzleLocation();
	FRotator ProjectileLook = UKismetMathLibrary::FindLookAtRotation(MuzzleLocation, LineTraceEnd);
	FTransform BaseTransform = FTransform(ProjectileLook, MuzzleLocation, FVector(1, 1, 1));

	float Spread;
	float SpreadAngle;
	float VerticalSpread;
	float HorizontalSpread;

	float MovingSpread = UKismetMathLibrary::RadiansToDegrees(UKismetMathLibrary::RandomFloatInRange(0, CurrentInaccuracyRad));
	float MovingSpreadAngle = UKismetMathLibrary::DegreesToRadians(UKismetMathLibrary::RandomFloatInRange(0, 360));
	float MovingVerticalSpread = UKismetMathLibrary::Sin(MovingSpreadAngle) * MovingSpread;
	float MovingHorizontalSpread = UKismetMathLibrary::Cos(MovingSpreadAngle) * MovingSpread;
	FRotator MovingAimRotator = FRotator(MovingHorizontalSpread, MovingVerticalSpread, 0);

	TArray<FTransform> SpawnTransforms;
	TArray<int> attackIds;

	for (int i = 0; i < SingleShotBulletAmount; i++)
	{
		// Calculating bullet spread
		FTransform ProjectileTransform = BaseTransform;
		Spread = UKismetMathLibrary::RadiansToDegrees(UKismetMathLibrary::RandomFloatInRange(0, MaxBulletSpreadRad));
		SpreadAngle = UKismetMathLibrary::DegreesToRadians(UKismetMathLibrary::RandomFloatInRange(0, 360));
		VerticalSpread = UKismetMathLibrary::Sin(SpreadAngle) * Spread;
		HorizontalSpread = UKismetMathLibrary::Cos(SpreadAngle) * Spread;
		ProjectileTransform.SetRotation((ProjectileTransform.Rotator() + FRotator(HorizontalSpread, VerticalSpread, 0) + MovingAimRotator).Quaternion());

		currentAttackId++;
		attackIds.Add(currentAttackId);
		CreateProjectile(ProjectileTransform, currentAttackId);

		SpawnTransforms.Add(ProjectileTransform);
	}

	Server_OnAttack(SpawnTransforms, attackIds);
}

void AFirearmWeaponItem::AddRecoil()
{
	CurrentRecoilScale = 1;
	RecoilFrameRemaining = 0.0f;

	CurrentHorizontalRecoil += UKismetMathLibrary::RandomFloatInRange(-HorizontalRecoilStrength, HorizontalRecoilStrength);
	if (CurrentHorizontalRecoil < -HorizontalRecoilStrength)
	{
		CurrentHorizontalRecoil = -HorizontalRecoilStrength;
	}
	else if (CurrentHorizontalRecoil > HorizontalRecoilStrength)
	{
		CurrentHorizontalRecoil = HorizontalRecoilStrength;
	}

	CurrentVerticalRecoil +=
		(PlayerCharacter->GetMovingMode() != EMovingMode::Aimimg ? -VerticalRecoilStrength : -AimVerticalRecoilStrength)
		* (PlayerCharacter->bIsCrouched ? CrouchInaccuracyScale : 1);

	if (PlayerCharacter->GetMovingMode() != EMovingMode::Aimimg)
	{
		CurrentInaccuracyRad += HorizontalRecoilStrength;
	}
}

void AFirearmWeaponItem::UpdateRecoil(float DeltaSeconds)
{
	if (CurrentRecoilScale <= 0.0f)
	{
		return;
	}

	// Integrate the original 60 Hz decay curve, including fractional frames.
	constexpr float ReferenceFPS = 60.0f;
	float Frames = DeltaSeconds * ReferenceFPS;
	float PitchInput = 0.0f;
	float YawInput = 0.0f;
	while (Frames > 0.0f && CurrentRecoilScale > 0.0f)
	{
		if (RecoilFrameRemaining <= 0.0f)
		{
			CurrentVerticalRecoil *= CurrentRecoilScale;
			CurrentHorizontalRecoil *= CurrentRecoilScale;
			RecoilFrameRemaining = 1.0f;
		}

		const float Step = FMath::Min(Frames, RecoilFrameRemaining);
		PitchInput += CurrentVerticalRecoil * Step;
		YawInput += CurrentHorizontalRecoil * Step;
		Frames -= Step;
		RecoilFrameRemaining -= Step;
		if (RecoilFrameRemaining <= 0.0f)
		{
			CurrentRecoilScale = FMath::Max(0.0f, CurrentRecoilScale - RECOIL_RECOVER / (ReferenceFPS * Handling));
		}
	}
	if (CurrentRecoilScale <= 0.0f)
	{
		CurrentVerticalRecoil = 0.0f;
		CurrentHorizontalRecoil = 0.0f;
	}

	PlayerController->AddPitchInput(PitchInput);
	PlayerController->AddYawInput(YawInput);

	FRotator ControlRotation = PlayerController->GetControlRotation();
	ControlRotation.Roll = CurrentHorizontalRecoil * CAMERA_ROLL_SCALE;
	PlayerController->SetControlRotation(ControlRotation);
}

void AFirearmWeaponItem::UpdateInaccuracy(float DeltaSeconds)
{
	if (PlayerCharacter->GetMovingMode() != EMovingMode::Aimimg)
	{
		TargetInaccuracyRad = StandingInaccuracyRad
			* ((PlayerCharacter->bIsCrouched) ? CrouchInaccuracyScale : 1);
		TargetInaccuracyRad += RunningInaccuracyRad
			* ((PlayerCharacter->bIsCrouched) ? CrouchInaccuracyScale : 1)
			* PlayerCharacter->GetMovingSpeedScale();
	}
	else
	{
		TargetInaccuracyRad = 0;
	}

	float Change = (TargetInaccuracyRad - CurrentInaccuracyRad) / (INACCURACY_UPDATE_SCALE / Handling) * DeltaSeconds;
	if (UKismetMathLibrary::Abs(Change) < UKismetMathLibrary::Abs(CurrentInaccuracyRad - TargetInaccuracyRad))
	{
		CurrentInaccuracyRad += Change;
	}
	else
	{
		CurrentInaccuracyRad = TargetInaccuracyRad;
	}
}

void AFirearmWeaponItem::Server_OnAttack_Implementation(const TArray<FTransform>& SpawnTransforms, const TArray<int>& attackIds)
{
	if (Ammo <= 0 || IsReloading || SpawnTransforms.Num() != attackIds.Num()
		|| attackIds.Num() > SingleShotBulletAmount)
	{
		return;
	}

	for (const FTransform& Transform : SpawnTransforms)
	{
		if (!Transform.IsValid())
		{
			return;
		}
	}

	if (RegisterAttack(attackIds, SingleShotBulletAmount))
	{
		Ammo--;
		Multicast_OnAttack(SpawnTransforms);
	}
}

void AFirearmWeaponItem::Multicast_OnAttack_Implementation(const TArray<FTransform>& SpawnTransforms)
{
#if !UE_SERVER
	if (GetNetMode() != NM_DedicatedServer && IsValid(PlayerCharacter) && !PlayerCharacter->IsLocallyControlled())
	{
		CreateAttackEffects(true);

		for (FTransform ProjectileTransform : SpawnTransforms)
		{
			CreateProjectile(ProjectileTransform, 0);
		}
	}
#endif
}

void AFirearmWeaponItem::OnProjectileHit(float LifeSpan, const FHitResult& SweepResult, int attackId)
{
	if (BulletLifeSpanSec > 0.0f && IsEquippedByLivingPlayer() && PlayerCharacter->IsLocallyControlled())
	{
		OnHit(SweepResult, LifeSpan / BulletLifeSpanSec, attackId);
	}
}

void AFirearmWeaponItem::OnRep_IsReloading()
{
	if (!IsReloading)
	{
		ResetReload();
		return;
	}

	AnimState = EWeaponAnimState::Reloading;
	if (IsEquippedByLivingPlayer())
	{
		PlayerCharacter->SetIsReloading(true);
		PlayerCharacter->StopAttackAnimation();
		if (TPPAnimation)
		{
			TPPAnimation->StopAttackAnimation();
		}
		if (PlayerCharacter->IsLocallyControlled())
		{
			if (FPPAnimation)
			{
				FPPAnimation->StopAttackAnimation();
			}
			if (HandsAnimation)
			{
				HandsAnimation->StopAttackAnimation();
			}
		}
	}
}

bool AFirearmWeaponItem::CanReload() const
{
	return IsEquippedByLivingPlayer() && PlayerCharacter->GetWeaponHoldState() != EWeaponHoldState::Hiding
		&& IsValid(InventoryComponent) && AmmoItemClass && Ammo < MaxAmmo && ReloadTime > 0.0f
		&& InventoryComponent->Backpack_CountStackableItemsOfType(AmmoItemClass) > 0;
}

void AFirearmWeaponItem::Reload()
{
	if (IsReloading || !CanReload())
	{
		return;
	}

	// Predict the local animation only. The server owns the timer, including on a listen host.
	if (GetNetMode() == NM_Client)
	{
		BeginReload();
	}
	Server_StartReload();
}

void AFirearmWeaponItem::BeginReload()
{
	IsReloading = true;
	AnimState = EWeaponAnimState::Reloading;
	if (GetNetMode() != NM_DedicatedServer)
	{
		OnRep_IsReloading();
	}
	else
	{
		PlayerCharacter->SetIsReloading(true);
	}
}

void AFirearmWeaponItem::Server_StartReload_Implementation()
{
	if (!HasAuthority() || IsReloading)
	{
		return;
	}
	if (!CanReload() || GetOwner() != PlayerCharacter)
	{
		Client_CancelReload();
		return;
	}

	BeginReload();
	GetWorld()->GetTimerManager().SetTimer(ReloadTimerHandle, this, &AFirearmWeaponItem::OnReloadStep, ReloadTime, false);
}

bool AFirearmWeaponItem::Server_StartReload_Validate()
{
	return true;
}

void AFirearmWeaponItem::OnReloadStep()
{
	if (!HasAuthority() || !IsReloading)
	{
		return;
	}
	if (!CanReload() || GetOwner() != PlayerCharacter)
	{
		CancelReload();
		return;
	}

	const int Available = InventoryComponent->Backpack_CountStackableItemsOfType(AmmoItemClass);
	const int AmmoToAdd = ReloadType == EReloadType::Single ? 1 : FMath::Min(Available, MaxAmmo - Ammo);
	InventoryComponent->Backpack_Server_RemoveFromExistingStacks(AmmoItemClass, AmmoToAdd);
	Ammo += AmmoToAdd;
	Client_UpdateAmmo(Ammo);

	if (ReloadType == EReloadType::Single && CanReload())
	{
		GetWorld()->GetTimerManager().SetTimer(ReloadTimerHandle, this, &AFirearmWeaponItem::OnReloadStep, ReloadTime, false);
	}
	else
	{
		FinishReload();
	}
}

void AFirearmWeaponItem::FinishReload()
{
	// Explicitly finish the owning client's prediction even if the replicated flag never reached it.
	CancelReload();
}

void AFirearmWeaponItem::ResetReload()
{
	GetWorld()->GetTimerManager().ClearTimer(ReloadTimerHandle);
	GetWorld()->GetTimerManager().ClearTimer(ReloadSoundTimerHandle);
	if (IsValid(ReloadAudioComponent))
	{
		ReloadAudioComponent->Stop();
		ReloadAudioComponent = nullptr;
	}

	IsReloading = false;
	if (AnimState == EWeaponAnimState::Reloading)
	{
		AnimState = EWeaponAnimState::Hold;
		if (IsValid(PlayerCharacter) && PlayerCharacter->GetWeaponItem() == this)
		{
			PlayerCharacter->SetIsReloading(false);
		}
	}
}

void AFirearmWeaponItem::CancelReload()
{
	if (!IsReloading)
	{
		return;
	}

	ResetReload();
	if (HasAuthority())
	{
		if (IsValid(PlayerCharacter) && !PlayerCharacter->IsLocallyControlled())
		{
			Client_CancelReload();
		}
	}
	else if (IsValid(PlayerCharacter) && PlayerCharacter->IsLocallyControlled())
	{
		Server_CancelReload();
	}
}

void AFirearmWeaponItem::Client_CancelReload_Implementation()
{
	ResetReload();
}

void AFirearmWeaponItem::Server_CancelReload_Implementation()
{
	ResetReload();
}

bool AFirearmWeaponItem::Server_CancelReload_Validate()
{
	return true;
}

void AFirearmWeaponItem::Client_UpdateAmmo_Implementation(int NewAmmo)
{
	Ammo = NewAmmo;
}

float AFirearmWeaponItem::GetInaccuracyRad()
{
	return CurrentInaccuracyRad + MaxBulletSpreadRad;
}

void AFirearmWeaponItem::SetAmmo(int NewAmmo)
{
	Ammo = NewAmmo;
	Client_UpdateAmmo(NewAmmo);
}

// ------------------------------------------------------------------------- Effects --------------------------------------------------------------------------

void AFirearmWeaponItem::PlayReloadSound()
{
	if (GetNetMode() == NM_DedicatedServer || !IsReloading || !IsValid(PlayerCharacter))
	{
		return;
	}

	if (PlayerCharacter->IsLocallyControlled())
	{
		ReloadAudioComponent = UGameplayStatics::SpawnSoundAttached(ReloadSound, FPPMeshComponent);
	}
	else
	{
		ReloadAudioComponent = UGameplayStatics::SpawnSoundAttached(ReloadSound, SkeletalMeshComponent);
	}
}
