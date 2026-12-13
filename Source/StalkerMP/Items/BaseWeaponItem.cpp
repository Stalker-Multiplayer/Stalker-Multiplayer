// Fill out your copyright notice in the Description page of Project Settings.

#include "BaseWeaponItem.h"

#include "StalkerMP/GameModes/BasePlayerController.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerHandsAnimation.h"
#include "StalkerMP/Items/ArmorItem.h"
#include "StalkerMP/Items/InventoryComponent.h"
#include "StalkerMP/Items/WeaponFPPAnimation.h"
#include "StalkerMP/Items/WeaponTPPAnimation.h"
#include "StalkerMP/DamageTypes/BulletDamageType.h"

#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Public/TimerManager.h"
#include "Net/UnrealNetwork.h"



const float ABaseWeaponItem::DRAW_TIME_SCALE = 0.75;
const float ABaseWeaponItem::HOLSTER_TIME_SCALE = 0.5;


// ------------------------------------------------------------------------- Function Overrides --------------------------------------------------------------------------

ABaseWeaponItem::ABaseWeaponItem()
{
	CanBeUsed = true;

	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	FPPMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("FPPMeshComponent"));
	FPPMeshComponent->PrimaryComponentTick.bStartWithTickEnabled = false;
	FPPMeshComponent->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	FPPMeshComponent->bRenderStatic = true;
	FPPMeshComponent->SetCollisionProfileName(TEXT("NoCollision"));
	FPPMeshComponent->bComponentUseFixedSkelBounds = true;
	FPPMeshComponent->CanCharacterStepUpOn = ECB_No;
	FPPMeshComponent->SetGenerateOverlapEvents(false);
	FPPMeshComponent->SetCanEverAffectNavigation(false);
	FPPMeshComponent->CastShadow = true;
	FPPMeshComponent->bSelfShadowOnly = true;
	FPPMeshComponent->bPerBoneMotionBlur = false;
	FPPMeshComponent->SetVisibility(false);
	FPPMeshComponent->SetupAttachment(RootComponent);
}

void ABaseWeaponItem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(ABaseWeaponItem, PlayerController, COND_OwnerOnly);
}

void ABaseWeaponItem::BeginPlay()
{
	Super::BeginPlay();

	if (GetNetMode() != NM_DedicatedServer)
	{
		FPPAnimation = Cast<UWeaponFPPAnimation>(FPPMeshComponent->GetAnimInstance());
		TPPAnimation = Cast<UWeaponTPPAnimation>(SkeletalMeshComponent->GetAnimInstance());
	}

	ShootDelay = 60.0f / FMath::Max(1, ShotsPerMinute);
	Handling = FMath::Max(Handling, KINDA_SMALL_NUMBER);
	DrawTime = DRAW_TIME_SCALE / Handling;
	HolsterTime = HOLSTER_TIME_SCALE / Handling;
}

void ABaseWeaponItem::FillItemDetails()
{
	Super::FillItemDetails();

	FFormatNamedArguments Args;

	Args.Add("HeadDamage", BaseDamage * HeadDamageScale);
	Args.Add("BodyDamage", BaseDamage);
	Args.Add("ArmDamage", BaseDamage * ArmDamageScale);
	Args.Add("LegDamage", BaseDamage * LegDamageScale);

	Args.Add("Handling", Handling);

	ItemDetails = FText::Format(ItemDetails, Args);
}

void ABaseWeaponItem::SetPlayerCharacter(APlayerCharacter* ThePlayerCharacter)
{
	if (!ThePlayerCharacter || (PlayerCharacter && PlayerCharacter != ThePlayerCharacter))
	{
		OnUnequipped();
	}
	Super::SetPlayerCharacter(ThePlayerCharacter);

	if (ThePlayerCharacter) {
		if (HasAuthority() || ThePlayerCharacter->IsLocallyControlled())
		{
			PlayerController = ThePlayerCharacter->GetController<ABasePlayerController>();
		}
		else
		{
			PlayerController = nullptr;
		}
	}
	else
	{
		PlayerController = nullptr;
	}
}

void ABaseWeaponItem::OnUnequipped()
{
	IsFiring = false;
	IsInDelay = false;
	server_attackIds.Reset();
	GetWorld()->GetTimerManager().ClearTimer(ShootTimerHandle);
}




// ------------------------------------------------------------------------- Parts --------------------------------------------------------------------------


FName ABaseWeaponItem::GetFireEffectSocketName()
{
	return FName("");
}

void ABaseWeaponItem::SetAnimState(EWeaponAnimState TheAnimState)
{
	if (TheAnimState == EWeaponAnimState::OnGround)
	{
		OnUnequipped();
	}
	AnimState = TheAnimState;
}




// ------------------------------------------------------------------------- Firing --------------------------------------------------------------------------

bool ABaseWeaponItem::IsEquippedByLivingPlayer() const
{
	return IsValid(PlayerCharacter) && !PlayerCharacter->GetIsDead() && PlayerCharacter->GetWeaponItem() == this;
}

bool ABaseWeaponItem::CanFire()
{
	return IsEquippedByLivingPlayer() && PlayerCharacter->GetWeaponHoldState() != EWeaponHoldState::Hiding
		&& PlayerCharacter->GetMovingMode() != EMovingMode::Sprinting;
}

void ABaseWeaponItem::StartFiring()
{
	IsFiring = true;

	if (!IsInDelay)
	{
		IsInDelay = true;
		GetWorld()->GetTimerManager().SetTimer(ShootTimerHandle, this, &ABaseWeaponItem::FireOnce, ShootDelay, true, 0.0);
	}
}

void ABaseWeaponItem::StopFiring()
{
	IsFiring = false;
}

void ABaseWeaponItem::FireOnce()
{
	if (!IsFiring || !CanFire())
	{
		GetWorld()->GetTimerManager().ClearTimer(ShootTimerHandle);
		IsInDelay = false;
		IsFiring = false;
		return;
	}

	CreateAttackEffects(true);
	TArray<int> attackIds;
	currentAttackId++;
	attackIds.Add(currentAttackId);
	Server_OnAttack(TArray<FTransform>(), attackIds);
}

void ABaseWeaponItem::OnHit(const FHitResult& SweepResult, float DamageScale, int attackId)
{
	if (IsEquippedByLivingPlayer() && PlayerCharacter->IsLocallyControlled())
	{
		Server_OnHit(SweepResult, DamageScale, attackId);
	}
}

bool ABaseWeaponItem::RegisterAttack(const TArray<int>& AttackIds, int MaxCount)
{
	constexpr int MaxPendingAttacks = 64;
	if (!HasAuthority() || !IsEquippedByLivingPlayer() || GetOwner() != PlayerCharacter
		|| PlayerCharacter->GetWeaponHoldState() == EWeaponHoldState::Hiding
		|| AttackIds.Num() == 0 || AttackIds.Num() > MaxCount || AttackIds.Num() > MaxPendingAttacks)
	{
		return false;
	}

	for (int i = 0; i < AttackIds.Num(); ++i)
	{
		if (AttackIds[i] <= 0 || server_attackIds.Contains(AttackIds[i]) || AttackIds.Find(AttackIds[i]) != i)
		{
			return false;
		}
	}

	const int Excess = server_attackIds.Num() + AttackIds.Num() - MaxPendingAttacks;
	if (Excess > 0)
	{
		server_attackIds.RemoveAt(0, Excess, false);
	}
	server_attackIds.Append(AttackIds);
	return true;
}

void ABaseWeaponItem::Server_OnAttack_Implementation(const TArray<FTransform>& SpawnTransforms, const TArray<int>& attackIds)
{
	if (SpawnTransforms.Num() == 0 && RegisterAttack(attackIds, 1))
	{
		Multicast_OnAttack(SpawnTransforms);
	}
}

bool ABaseWeaponItem::Server_OnAttack_Validate(const TArray<FTransform>& SpawnTransforms, const TArray<int>& attackIds)
{
	return true;
}

void ABaseWeaponItem::Multicast_OnAttack_Implementation(const TArray<FTransform>& SpawnTransforms)
{
#if !UE_SERVER
	if (GetNetMode() != NM_DedicatedServer && IsValid(PlayerCharacter) && !PlayerCharacter->IsLocallyControlled())
	{
		CreateAttackEffects(true);
	}
#endif
}

bool ABaseWeaponItem::IsValidHit(const FHitResult& SweepResult) const
{
	return IsEquippedByLivingPlayer() && GetOwner() == PlayerCharacter
		&& IsValid(SweepResult.GetActor()) && SweepResult.GetActor() != PlayerCharacter;
}

void ABaseWeaponItem::Server_OnHit_Implementation(const FHitResult& SweepResult, float DamageScale, int attackId)
{
	// Projectiles report the fraction of lifetime remaining. Body part multipliers are applied below.
	if (!HasAuthority() || !IsValidHit(SweepResult) || !FMath::IsFinite(DamageScale)
		|| DamageScale <= 0.0f || DamageScale > 1.0f || server_attackIds.RemoveSingle(attackId) == 0)
	{
		return;
	}

	APlayerCharacter* DamagedCharacter = Cast<APlayerCharacter>(SweepResult.GetActor());
	if (!DamagedCharacter || DamagedCharacter->GetIsDead())
	{
		return;
	}

	const EBodyPart BodyPart = DamagedCharacter->BoneToBodyPart(SweepResult.BoneName);
	float BodyPartScale = 1.0f;
	switch (BodyPart)
	{
	case EBodyPart::Head:
		BodyPartScale = HeadDamageScale;
		break;
	case EBodyPart::Arm:
		BodyPartScale = ArmDamageScale;
		break;
	case EBodyPart::Leg:
		BodyPartScale = LegDamageScale;
		break;
	default:
		break;
	}

	AArmorItem* Armor = DamagedCharacter->GetArmorItem();
	const float ArmorScale = Armor ? 1.0f - Armor->GetBulletDamageReduction(BodyPart) : 1.0f;
	DamagedCharacter->TakeDamage(BaseDamage * BodyPartScale * ArmorScale * DamageScale, FDamageEvent(UBulletDamageType::StaticClass()), PlayerCharacter->GetController(), PlayerCharacter);
}

bool ABaseWeaponItem::Server_OnHit_Validate(const FHitResult& SweepResult, float DamageScale, int attackId)
{
	return true;
}



// ------------------------------------------------------------------------- Effects --------------------------------------------------------------------------

void ABaseWeaponItem::CreateAttackEffects(bool PrimaryAttack)
{
	if (GetNetMode() == NM_DedicatedServer || !IsValid(PlayerCharacter))
	{
		return;
	}

	if (PlayerCharacter->IsLocallyControlled())
	{
		UGameplayStatics::SpawnEmitterAttached(FireEffect, FPPMeshComponent, GetFireEffectSocketName(),
			FVector(0, 0, 0), FRotator(0, 0, 0), FVector(1, 1, 1), EAttachLocation::KeepRelativeOffset, true, EPSCPoolMethod::None);
		UGameplayStatics::SpawnSoundAttached(FireSound, FPPMeshComponent, GetFireEffectSocketName(),
			FVector(0, 0, 0), EAttachLocation::KeepRelativeOffset, true, 1.f, 1.f, 0.f, nullptr, nullptr, true);
		if (FPPAnimation)
		{
			FPPAnimation->PlayAttackAnimation();
		}
		if (HandsAnimation)
		{
			HandsAnimation->PlayAttackAnimation(PrimaryAttack);
		}
		PlayerCharacter->PlayAttackAnimation(PrimaryAttack);
	}
	else
	{
		UGameplayStatics::SpawnEmitterAttached(FireEffect, SkeletalMeshComponent, GetFireEffectSocketName(),
			FVector(0, 0, 0), FRotator(0, 0, 0), FVector(1, 1, 1), EAttachLocation::KeepRelativeOffset, true, EPSCPoolMethod::None);
		UGameplayStatics::SpawnSoundAttached(FireSound, SkeletalMeshComponent, GetFireEffectSocketName(),
			FVector(0, 0, 0), EAttachLocation::KeepRelativeOffset, true, 1.f, 1.f, 0.f, nullptr, nullptr, true);
		if (TPPAnimation)
		{
			TPPAnimation->PlayAttackAnimation();
		}
		PlayerCharacter->PlayAttackAnimation(PrimaryAttack);
	}
}
