#include "BulletProjectile.h"

#include "StalkerMP/Items/FirearmWeaponItem.h"
#include "StalkerMP/Items/ImpactFXConfig.h"
#include "StalkerMP/Levels/TerrainPhysMaterialData.h"
#include "StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.h"

#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "NiagaraComponent.h"

ABulletProjectile::ABulletProjectile()
{
	bReplicates = false;
	PrimaryActorTick.bCanEverTick = false;

	CollisionComponent = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComponent"));
	CollisionComponent->InitSphereRadius(2.0f);
	CollisionComponent->SetCollisionProfileName(TEXT("Projectile"));
	CollisionComponent->bReturnMaterialOnMove = true;
	CollisionComponent->CanCharacterStepUpOn = ECB_No;
	CollisionComponent->SetCanEverAffectNavigation(false);
	CollisionComponent->SetGenerateOverlapEvents(false);
	RootComponent = CollisionComponent;

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->SetUpdatedComponent(CollisionComponent);
	ProjectileMovement->InitialSpeed = 5000.0f;
	ProjectileMovement->MaxSpeed = 0.0f;
	ProjectileMovement->bInitialVelocityInLocalSpace = false;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bShouldBounce = false;
	ProjectileMovement->ProjectileGravityScale = 1.0f;
	ProjectileMovement->OnProjectileStop.AddDynamic(this, &ABulletProjectile::OnProjectileStop);

	TracerComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("TracerComponent"));
	TracerComponent->bAutoActivate = false;
	TracerComponent->SetupAttachment(CollisionComponent);
}

void ABulletProjectile::InitializeProjectile(
	AFirearmWeaponItem* InWeapon,
	int32 InAttackId,
	float InMuzzleSpeed,
	float InLifeSpan,
	ATerrainPhysMaterialData* InTerrainData)
{
	OwningWeapon = InWeapon;
	AttackId = InAttackId;
	TerrainData = InTerrainData;

	if (InWeapon)
	{
		CollisionComponent->IgnoreActorWhenMoving(InWeapon, true);
		if (AActor* WeaponOwner = InWeapon->GetOwner())
		{
			CollisionComponent->IgnoreActorWhenMoving(WeaponOwner, true);
		}
	}
	if (APawn* ProjectileInstigator = GetInstigator())
	{
		CollisionComponent->IgnoreActorWhenMoving(ProjectileInstigator, true);
	}

	const float ClampedSpeed = FMath::Max(0.0f, InMuzzleSpeed);
	ProjectileMovement->InitialSpeed = ClampedSpeed;
	ProjectileMovement->Velocity = GetActorForwardVector() * ClampedSpeed;
	ProjectileMovement->UpdateComponentVelocity();

	if (InLifeSpan > 0.0f)
	{
		SetLifeSpan(InLifeSpan);
	}
}

void ABulletProjectile::OnProjectileStop(const FHitResult& ImpactResult)
{
	if (bHasImpacted)
	{
		return;
	}
	bHasImpacted = true;

	UStalkerImpactFXConfig::SpawnImpactFX(GetWorld(), ImpactResult, TerrainData.Get(), true);

	if (AFirearmWeaponItem* Weapon = OwningWeapon.Get(); Weapon && AttackId > 0)
	{
		const float RemainingLife = GetLifeSpan();
		Weapon->OnProjectileHit(RemainingLife > 0.0f ? RemainingLife : KINDA_SMALL_NUMBER, ImpactResult, AttackId);
	}

	Destroy();
}
