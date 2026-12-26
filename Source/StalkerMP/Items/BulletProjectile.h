#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BulletProjectile.generated.h"

class AFirearmWeaponItem;
class ATerrainPhysMaterialData;
class UNiagaraComponent;
class UProjectileMovementComponent;
class USphereComponent;

/**
 * Lightweight client-side ballistic projectile driven by UProjectileMovementComponent.
 * Spawns surface-aware Niagara/Audio/Decal impact FX via UStalkerImpactFXConfig and
 * reports hits back to the owning local AFirearmWeaponItem for server damage validation.
 */
UCLASS()
class STALKERMP_API ABulletProjectile : public AActor
{
	GENERATED_BODY()

public:
	ABulletProjectile();

	void InitializeProjectile(
		AFirearmWeaponItem* InWeapon,
		int32 InAttackId,
		float InMuzzleSpeed,
		float InLifeSpan,
		ATerrainPhysMaterialData* InTerrainData = nullptr);

	USphereComponent* GetCollisionComponent() const { return CollisionComponent; }
	UProjectileMovementComponent* GetProjectileMovement() const { return ProjectileMovement; }
	UNiagaraComponent* GetTracerComponent() const { return TracerComponent; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<USphereComponent> CollisionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UNiagaraComponent> TracerComponent;

private:
	UFUNCTION()
	void OnProjectileStop(const FHitResult& ImpactResult);

	TWeakObjectPtr<AFirearmWeaponItem> OwningWeapon;
	TWeakObjectPtr<ATerrainPhysMaterialData> TerrainData;
	int32 AttackId = 0;
	bool bHasImpacted = false;
};
