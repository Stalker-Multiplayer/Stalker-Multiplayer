#include "ZoneBoltActor.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Perception/AISense_Hearing.h"
#include "Sound/SoundBase.h"

AZoneBoltActor::AZoneBoltActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(true);
	NetPriority = 3.0f;
	SetNetUpdateFrequency(100.f);
	InitialLifeSpan = 10.f;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->InitSphereRadius(8.f);
	CollisionSphere->SetCollisionObjectType(ECC_PhysicsBody);
	CollisionSphere->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CollisionSphere->SetCollisionResponseToAllChannels(ECR_Block);
	CollisionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	CollisionSphere->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	CollisionSphere->SetGenerateOverlapEvents(true);
	CollisionSphere->SetCanEverAffectNavigation(false);
	SetRootComponent(CollisionSphere);

	BoltMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BoltMesh"));
	BoltMesh->SetupAttachment(CollisionSphere);
	BoltMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BoltMesh->SetCanEverAffectNavigation(false);

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->UpdatedComponent = CollisionSphere;
	ProjectileMovement->InitialSpeed = 1200.f;
	ProjectileMovement->MaxSpeed = 1600.f;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bShouldBounce = true;
	ProjectileMovement->Bounciness = 0.35f;
	ProjectileMovement->Friction = 0.6f;
	ProjectileMovement->ProjectileGravityScale = 1.0f;
	ProjectileMovement->OnProjectileBounce.AddDynamic(this, &AZoneBoltActor::HandleBounce);
}

void AZoneBoltActor::SetThrowSpeed(float Speed)
{
	if (!ProjectileMovement)
	{
		return;
	}
	const float ClampedSpeed = FMath::Max(100.f, Speed);
	ProjectileMovement->InitialSpeed = ClampedSpeed;
	ProjectileMovement->MaxSpeed = FMath::Max(ProjectileMovement->MaxSpeed, ClampedSpeed + 200.f);
	ProjectileMovement->Velocity = GetActorForwardVector() * ClampedSpeed;
}

void AZoneBoltActor::BeginPlay()
{
	Super::BeginPlay();

	if (!IsRunningDedicatedServer() && ThrowSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ThrowSound, GetActorLocation());
	}
}

void AZoneBoltActor::HandleBounce(const FHitResult& ImpactResult, const FVector& ImpactVelocity)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const double Now = World->GetTimeSeconds();
	if (Now - LastImpactSoundTime < 0.15)
	{
		return;
	}
	LastImpactSoundTime = Now;

	const FVector Location = ImpactResult.ImpactPoint.IsNearlyZero() ? GetActorLocation() : FVector(ImpactResult.ImpactPoint);

	if (!IsRunningDedicatedServer() && ImpactSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ImpactSound, Location);
	}

	if (HasAuthority())
	{
		UAISense_Hearing::ReportNoiseEvent(World, Location, 0.5f, this, 450.f, TEXT("BoltImpact"));
	}
}
