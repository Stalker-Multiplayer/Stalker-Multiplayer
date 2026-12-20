#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ZoneBoltActor.generated.h"

class UProjectileMovementComponent;
class USoundBase;
class USphereComponent;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class STALKERMP_API AZoneBoltActor : public AActor
{
	GENERATED_BODY()

public:
	AZoneBoltActor();

	USphereComponent* GetCollisionSphere() const { return CollisionSphere; }
	UProjectileMovementComponent* GetProjectileMovement() const { return ProjectileMovement; }

	void SetThrowSpeed(float Speed);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bolt")
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bolt")
	TObjectPtr<UStaticMeshComponent> BoltMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bolt")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bolt|Audio")
	TObjectPtr<USoundBase> ThrowSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bolt|Audio")
	TObjectPtr<USoundBase> ImpactSound;

	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleBounce(const FHitResult& ImpactResult, const FVector& ImpactVelocity);

private:
	double LastImpactSoundTime = -10.0;
};
