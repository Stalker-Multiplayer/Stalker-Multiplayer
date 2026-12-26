// Fill out your copyright notice in the Description page of Project Settings.


#include "FirearmWeaponItem.h"

#include "Perception/AISense_Hearing.h"

#include "GameFramework/PlayerController.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerHandsAnimation.h"
#include "StalkerMP/Items/BaseStackableItem.h"
#include "StalkerMP/Items/BulletProjectile.h"
#include "StalkerMP/Items/InventoryComponent.h"
#include "StalkerMP/Items/WeaponFPPAnimation.h"
#include "StalkerMP/Items/WeaponTPPAnimation.h"
#include "StalkerMP/Levels/TerrainPhysMaterialData.h"

#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"


const int AFirearmWeaponItem::LINE_TRACE_LENGTH = 15000;
const int AFirearmWeaponItem::RECOIL_RECOVER = 5;
const int AFirearmWeaponItem::CAMERA_ROLL_SCALE = 25;
const float AFirearmWeaponItem::MIN_INACCURACY_TO_RESET = 0.05f;
const float AFirearmWeaponItem::INACCURACY_UPDATE_SCALE = 0.1f;


// ------------------------------------------------------------------------- Function Overrides --------------------------------------------------------------------------

AFirearmWeaponItem::AFirearmWeaponItem()
{
	FireRoundModes.Add(-1);
}

void AFirearmWeaponItem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;

	DOREPLIFETIME_WITH_PARAMS_FAST(AFirearmWeaponItem, HasScope, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(AFirearmWeaponItem, HasSilencer, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(AFirearmWeaponItem, HasLauncher, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(AFirearmWeaponItem, IsReloading, Params);

	Params.Condition = COND_OwnerOnly;
	DOREPLIFETIME_WITH_PARAMS_FAST(AFirearmWeaponItem, Ammo, Params);
}

void AFirearmWeaponItem::BeginPlay()
{
	Super::BeginPlay();

	if (GetNetMode() != NM_DedicatedServer)
	{
		CachedTerrainData = Cast<ATerrainPhysMaterialData>(
			UGameplayStatics::GetActorOfClass(GetWorld(), ATerrainPhysMaterialData::StaticClass()));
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

void AFirearmWeaponItem::UpdateLocalEquipment(float DeltaSeconds, APlayerCharacter& Character)
{
	UpdateInaccuracy(DeltaSeconds, Character);
	if (APlayerController* LocalController = Character.GetController<APlayerController>())
	{
		UpdateRecoil(DeltaSeconds, *LocalController);
	}
}

void AFirearmWeaponItem::AddItemDetailArguments(FFormatNamedArguments& Args) const
{
	Super::AddItemDetailArguments(Args);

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

	Args.Add("AmmoName", AmmoItemClass ? AmmoItemClass->GetDefaultObject<ABaseItem>()->GetItemName() : FText::GetEmpty());
}

void AFirearmWeaponItem::SetPlayerCharacter(APlayerCharacter* ThePlayerCharacter)
{
	Super::SetPlayerCharacter(ThePlayerCharacter);
}

void AFirearmWeaponItem::OnUnequipped()
{
	Super::OnUnequipped();
	ResetReload();
	ShootsLeftInFireRound = 0;

	APlayerController* LocalController = IsValid(PlayerCharacter) ? PlayerCharacter->GetController<APlayerController>() : nullptr;
	if (IsValid(LocalController) && LocalController->IsLocalController() && CurrentHorizontalRecoil != 0.0f)
	{
		FRotator ControlRotation = LocalController->GetControlRotation();
		ControlRotation.Roll = 0.0f;
		LocalController->SetControlRotation(ControlRotation);
	}

	CurrentInaccuracyRad = 0.0f;
	CurrentRecoilScale = 0.0f;
	RecoilFrameRemaining = 0.0f;
	CurrentVerticalRecoil = 0.0f;
	CurrentHorizontalRecoil = 0.0f;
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
		ShootsLeftInFireRound = GetFireRoundMode();
		IsInDelay = true;
		GetWorld()->GetTimerManager().SetTimer(ShootTimerHandle, this, &ABaseWeaponItem::FireOnce, GetShootDelay(), true, 0.0);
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
	if (!IsFiring && FireRoundModes.Num() > 1)
	{
		FireRoundModeIndex = (FireRoundModeIndex + 1) % FireRoundModes.Num();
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
	FRotator ProjectileLook = FRotationMatrix::MakeFromX(LineTraceEnd - MuzzleLocation).Rotator();
	FTransform BaseTransform = FTransform(ProjectileLook, MuzzleLocation, FVector(1, 1, 1));

	float Spread;
	float SpreadAngle;
	float VerticalSpread;
	float HorizontalSpread;

	float MovingSpread = FMath::RadiansToDegrees(FMath::FRandRange(0.0f, CurrentInaccuracyRad));
	float MovingSpreadAngle = FMath::DegreesToRadians(FMath::FRandRange(0.0f, 360.0f));
	float MovingVerticalSpread = FMath::Sin(MovingSpreadAngle) * MovingSpread;
	float MovingHorizontalSpread = FMath::Cos(MovingSpreadAngle) * MovingSpread;
	FRotator MovingAimRotator = FRotator(MovingHorizontalSpread, MovingVerticalSpread, 0);

	TArray<FTransform> SpawnTransforms;
	TArray<int> attackIds;

	const float MaxBulletSpreadRad = GetMaxBulletSpreadRad();
	for (int i = 0; i < SingleShotBulletAmount; i++)
	{
		// Calculating bullet spread
		FTransform ProjectileTransform = BaseTransform;
		Spread = FMath::RadiansToDegrees(FMath::FRandRange(0.0f, MaxBulletSpreadRad));
		SpreadAngle = FMath::DegreesToRadians(FMath::FRandRange(0.0f, 360.0f));
		VerticalSpread = FMath::Sin(SpreadAngle) * Spread;
		HorizontalSpread = FMath::Cos(SpreadAngle) * Spread;
		ProjectileTransform.SetRotation((ProjectileTransform.Rotator() + FRotator(HorizontalSpread, VerticalSpread, 0) + MovingAimRotator).Quaternion());

		currentAttackId++;
		attackIds.Add(currentAttackId);
		CreateProjectile(ProjectileTransform, currentAttackId);

		SpawnTransforms.Add(ProjectileTransform);
	}

	Server_OnAttack(SpawnTransforms, attackIds);
}

void AFirearmWeaponItem::CreateProjectile(const FTransform& Transform, int32 AttackId)
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	if (!CachedTerrainData.IsValid())
	{
		CachedTerrainData = Cast<ATerrainPhysMaterialData>(
			UGameplayStatics::GetActorOfClass(World, ATerrainPhysMaterialData::StaticClass()));
	}

	ABulletProjectile* Projectile = World->SpawnActorDeferred<ABulletProjectile>(
		ABulletProjectile::StaticClass(),
		Transform,
		GetOwner(),
		PlayerCharacter,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

	if (Projectile)
	{
		Projectile->InitializeProjectile(this, AttackId, static_cast<float>(BulletSpeed), BulletLifeSpanSec, CachedTerrainData.Get());
		Projectile->FinishSpawning(Transform);
	}
}

void AFirearmWeaponItem::AddRecoil()
{
	CurrentRecoilScale = 1;
	RecoilFrameRemaining = 0.0f;

	CurrentHorizontalRecoil += FMath::FRandRange(-HorizontalRecoilStrength, HorizontalRecoilStrength);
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

void AFirearmWeaponItem::UpdateRecoil(float DeltaSeconds, APlayerController& LocalController)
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
			CurrentRecoilScale = FMath::Max(0.0f, CurrentRecoilScale - RECOIL_RECOVER / (ReferenceFPS * GetHandling()));
		}
	}
	if (CurrentRecoilScale <= 0.0f)
	{
		CurrentVerticalRecoil = 0.0f;
		CurrentHorizontalRecoil = 0.0f;
	}

	LocalController.AddPitchInput(PitchInput);
	LocalController.AddYawInput(YawInput);

	FRotator ControlRotation = LocalController.GetControlRotation();
	ControlRotation.Roll = CurrentHorizontalRecoil * CAMERA_ROLL_SCALE;
	LocalController.SetControlRotation(ControlRotation);
}

void AFirearmWeaponItem::UpdateInaccuracy(float DeltaSeconds, APlayerCharacter& Character)
{
	float TargetInaccuracyRad = 0.0f;
	if (Character.GetMovingMode() != EMovingMode::Aimimg)
	{
		const float Angle = StandingInaccuracyAngle + RunningInaccuracyAngle * Character.GetMovingSpeedScale();
		TargetInaccuracyRad = FMath::DegreesToRadians(Angle) * (Character.bIsCrouched ? CrouchInaccuracyScale : 1.0f);
	}

	float Change = (TargetInaccuracyRad - CurrentInaccuracyRad) / (INACCURACY_UPDATE_SCALE / GetHandling()) * DeltaSeconds;
	if (FMath::Abs(Change) < FMath::Abs(CurrentInaccuracyRad - TargetInaccuracyRad))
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
		MARK_PROPERTY_DIRTY_FROM_NAME(AFirearmWeaponItem, Ammo, this);
		if (UWorld* World = GetWorld(); World && SpawnTransforms.Num() > 0)
		{
			const float NoiseRange = HasSilencer ? 600.f : 2500.f;
			UAISense_Hearing::ReportNoiseEvent(World, SpawnTransforms[0].GetLocation(), 1.0f, PlayerCharacter, NoiseRange, TEXT("Gunshot"));
		}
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
		if (UWeaponTPPAnimation* TPPAnimation = GetTPPAnimation())
		{
			TPPAnimation->StopAttackAnimation();
		}
		if (PlayerCharacter->IsLocallyControlled())
		{
			if (UWeaponFPPAnimation* FPPAnimation = GetFPPAnimation())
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
	MARK_PROPERTY_DIRTY_FROM_NAME(AFirearmWeaponItem, IsReloading, this);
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
	InventoryComponent->RemoveFromStacks(AmmoItemClass, AmmoToAdd);
	Ammo += AmmoToAdd;
	MARK_PROPERTY_DIRTY_FROM_NAME(AFirearmWeaponItem, Ammo, this);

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
	if (IsValid(ReloadAudioComponent))
	{
		ReloadAudioComponent->Stop();
		ReloadAudioComponent = nullptr;
	}

	IsReloading = false;
	MARK_PROPERTY_DIRTY_FROM_NAME(AFirearmWeaponItem, IsReloading, this);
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

void AFirearmWeaponItem::OnRep_Ammo()
{
	Ammo = FMath::Max(0, Ammo);
}

float AFirearmWeaponItem::GetMaxBulletSpreadRad() const
{
	return FMath::Acos((20000 - HundredMetersBulletSpread * HundredMetersBulletSpread) / 20000);
}

float AFirearmWeaponItem::GetInaccuracyRad()
{
	return CurrentInaccuracyRad + GetMaxBulletSpreadRad();
}

void AFirearmWeaponItem::SetAmmo(int NewAmmo)
{
	Ammo = NewAmmo;
	MARK_PROPERTY_DIRTY_FROM_NAME(AFirearmWeaponItem, Ammo, this);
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
