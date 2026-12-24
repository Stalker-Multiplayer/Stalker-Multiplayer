// Fill out your copyright notice in the Description page of Project Settings.


#include "BaseBushActor.h"

#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Engine/StaticMeshActor.h"

// Sets default values
ABaseBushActor::ABaseBushActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;
}

// Called when the game starts or when spawned
void ABaseBushActor::BeginPlay()
{
	Super::BeginPlay();

	if (GetNetMode() != NM_DedicatedServer && BushTouchSound)
	{
		for (UActorComponent* Child : GetComponents())
		{
			BindMesh(Cast<UStaticMeshComponent>(Child));
		}

		for (AActor* LevelActor : LevelActors)
		{
			if (!IsValid(LevelActor) || !IsValid(LevelActor->GetRootComponent()))
			{
				continue;
			}
			if (AStaticMeshActor* MeshActor = Cast<AStaticMeshActor>(LevelActor))
			{
				BindMesh(MeshActor->GetStaticMeshComponent());
			}
			else
			{
				TArray<USceneComponent*> ChildComponents;
				LevelActor->GetRootComponent()->GetChildrenComponents(true, ChildComponents);
				for (USceneComponent* Child : ChildComponents)
				{
					BindMesh(Cast<UStaticMeshComponent>(Child));
				}
			}
		}
	}
}

void ABaseBushActor::BindMesh(UStaticMeshComponent* Mesh)
{
	if (IsValid(Mesh))
	{
		Mesh->OnComponentBeginOverlap.AddUniqueDynamic(this, &ABaseBushActor::OnBeginOverlap);
		Mesh->OnComponentEndOverlap.AddUniqueDynamic(this, &ABaseBushActor::OnEndOverlap);
		BoundMeshes.Add(Mesh);
	}
}

void ABaseBushActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GetNetMode() != NM_DedicatedServer)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(PlaySoundsTimerHandle);
		}
		Map_TouchedBushes.Empty();

		for (const TWeakObjectPtr<UStaticMeshComponent>& BoundMesh : BoundMeshes)
		{
			if (UStaticMeshComponent* Mesh = BoundMesh.Get())
			{
				Mesh->OnComponentBeginOverlap.RemoveAll(this);
				Mesh->OnComponentEndOverlap.RemoveAll(this);
			}
		}
		BoundMeshes.Empty();
	}

	Super::EndPlay(EndPlayReason);
}

void ABaseBushActor::OnBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (IsValid(OtherActor) && BushTouchSound)
	{
		Map_TouchedBushes.FindOrAdd(OtherActor).Array.AddUnique(OverlappedComponent);
		if (UWorld* World = GetWorld(); World && PlaySoundDelay > 0.f && !World->GetTimerManager().IsTimerActive(PlaySoundsTimerHandle))
		{
			World->GetTimerManager().SetTimer(PlaySoundsTimerHandle, this, &ABaseBushActor::PlaySounds, PlaySoundDelay, true);
		}
	}
}

void ABaseBushActor::OnEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (FBushArrayWrapper* Bushes = Map_TouchedBushes.Find(OtherActor))
	{
		Bushes->Array.Remove(OverlappedComponent);
		if (Bushes->Array.Num() == 0)
		{
			Map_TouchedBushes.Remove(OtherActor);
			if (Map_TouchedBushes.IsEmpty())
			{
				if (UWorld* World = GetWorld())
				{
					World->GetTimerManager().ClearTimer(PlaySoundsTimerHandle);
				}
			}
		}
	}
}

void ABaseBushActor::PlaySounds()
{
	constexpr float MinBushSoundSpeedSq = 100.f; // 10 cm/s

	for (auto It = Map_TouchedBushes.CreateIterator(); It; ++It)
	{
		AActor* OtherActor = It.Key();
		if (!IsValid(OtherActor) || It.Value().Array.Num() == 0)
		{
			It.RemoveCurrent();
			continue;
		}

		if (OtherActorSpeedForDefaultVolume > 0.f)
		{
			const float SpeedSq = OtherActor->GetVelocity().SizeSquared();
			if (SpeedSq >= MinBushSoundSpeedSq)
			{
				UGameplayStatics::SpawnSoundAtLocation(GetWorld(), BushTouchSound, OtherActor->GetActorLocation(), FRotator::ZeroRotator,
					FMath::Sqrt(SpeedSq) / OtherActorSpeedForDefaultVolume);
			}
		}
	}

	if (Map_TouchedBushes.IsEmpty())
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(PlaySoundsTimerHandle);
		}
	}
}
