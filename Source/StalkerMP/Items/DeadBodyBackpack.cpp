#include "DeadBodyBackpack.h"

#include "BaseItem.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Net/UnrealNetwork.h"

ADeadBodyBackpack::ADeadBodyBackpack()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	StaticMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMeshComponent"));
	StaticMeshComponent->SetCollisionProfileName(TEXT("PickableItem"));
	StaticMeshComponent->CanCharacterStepUpOn = ECB_No;
	StaticMeshComponent->SetGenerateOverlapEvents(false);
	StaticMeshComponent->SetCanEverAffectNavigation(false);
	StaticMeshComponent->bCastStaticShadow = false;
	RootComponent = StaticMeshComponent;

	ActionCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("ActionCollision"));
	ActionCollision->SetCollisionProfileName(TEXT("ActionReceiver"));
	ActionCollision->CanCharacterStepUpOn = ECB_No;
	ActionCollision->SetGenerateOverlapEvents(true);
	ActionCollision->SetCanEverAffectNavigation(false);
	ActionCollision->SetupAttachment(RootComponent);
}

void ADeadBodyBackpack::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ADeadBodyBackpack, Contents);
	DOREPLIFETIME(ADeadBodyBackpack, BackpackSize);
}

void ADeadBodyBackpack::OnRep_Contents()
{
	OnContentsChanged.Broadcast();
}

void ADeadBodyBackpack::NotifyChanged()
{
	ForceNetUpdate();
	OnContentsChanged.Broadcast();
}

void ADeadBodyBackpack::OnItemDestroyed(AActor* Actor)
{
	if (!IsActorBeingDestroyed() && Contents.Remove(Cast<ABaseItem>(Actor)))
	{
		NotifyChanged();
	}
}

void ADeadBodyBackpack::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HasAuthority() && EndPlayReason == EEndPlayReason::Destroyed)
	{
		for (ABaseItem* Item : Contents.GetItems())
		{
			if (Item->GetOwner() == this)
			{
				Item->Destroy();
			}
		}
	}
	Super::EndPlay(EndPlayReason);
}
