#include "BaseLevelDataActor.h"

#include "Components/SphereComponent.h"
#include "Engine/Level.h"
#include "Engine/LevelStreaming.h"

ABaseLevelDataActor::ABaseLevelDataActor()
{
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	EmptySphere = CreateDefaultSubobject<USphereComponent>(TEXT("EmptySphere"));
	EmptySphere->SetCollisionProfileName(TEXT("NoCollision"));
	EmptySphere->SetMobility(EComponentMobility::Static);
	EmptySphere->SetSphereRadius(0);
	SetRootComponent(EmptySphere);

#if WITH_EDITORONLY_DATA
	EmptySphere->bVisualizeComponent = true;
#endif
}

ABaseLevelDataActor* ABaseLevelDataActor::FindInLayer(const ULevelStreaming* Layer)
{
	const ULevel* Level = IsValid(Layer) && Layer->IsLevelVisible() ? Layer->GetLoadedLevel() : nullptr;
	if (!IsValid(Level))
	{
		return nullptr;
	}

	ABaseLevelDataActor* Result = nullptr;
	for (AActor* Actor : Level->Actors)
	{
		if (ABaseLevelDataActor* Data = Cast<ABaseLevelDataActor>(Actor); IsValid(Data))
		{
			if (Result)
			{
				return nullptr;
			}
			Result = Data;
		}
	}
	return Result;
}
