#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ZoneBoltActor.generated.h"

class UProjectileMovementComponent;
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

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bolt")
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bolt")
	TObjectPtr<UStaticMeshComponent> BoltMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bolt")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;
};
