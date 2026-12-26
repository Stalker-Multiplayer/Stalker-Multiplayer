#include "DeadBodyBackpack.h"

#include "ArmorItem.h"
#include "BaseItem.h"
#include "BaseWeaponItem.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"

ADeadBodyBackpack::ADeadBodyBackpack()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	BackpackItems.OnChanged = [this]() { HandleBackpackFastArrayChanged(); };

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

void ADeadBodyBackpack::PostInitProperties()
{
	Super::PostInitProperties();
	if (!HasAnyFlags(RF_ClassDefaultObject))
	{
		BackpackItems.OnChanged = [this]() { HandleBackpackFastArrayChanged(); };
	}
}

void ADeadBodyBackpack::BeginPlay()
{
	Super::BeginPlay();
	BackpackItems.OnChanged = [this]() { HandleBackpackFastArrayChanged(); };
	SyncCachedContents();
}

void ADeadBodyBackpack::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;

	DOREPLIFETIME_WITH_PARAMS_FAST(ADeadBodyBackpack, BackpackItems, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ADeadBodyBackpack, Armor, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ADeadBodyBackpack, Weapon1, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ADeadBodyBackpack, Weapon2, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ADeadBodyBackpack, BackpackSize, Params);
}

void ADeadBodyBackpack::OnRep_Equipment()
{
	SyncCachedContents();
	OnContentsChanged.Broadcast();
}

void ADeadBodyBackpack::HandleBackpackFastArrayChanged()
{
	SyncCachedContents();
	OnContentsChanged.Broadcast();
}

void ADeadBodyBackpack::SyncCachedContents()
{
	CachedContents.Backpack = BackpackItems.Items;
	CachedContents.Armor = Armor;
	CachedContents.Weapon1 = Weapon1;
	CachedContents.Weapon2 = Weapon2;
}

void ADeadBodyBackpack::SetBackpackSize(FIntPoint NewSize)
{
	if (BackpackSize != NewSize)
	{
		BackpackSize = NewSize;
		MARK_PROPERTY_DIRTY_FROM_NAME(ADeadBodyBackpack, BackpackSize, this);
	}
}

void ADeadBodyBackpack::ApplyContents(const FInventoryContents& Next)
{
	if (BackpackItems.SyncFrom(Next.Backpack))
	{
		MARK_PROPERTY_DIRTY_FROM_NAME(ADeadBodyBackpack, BackpackItems, this);
	}
	if (Armor != Next.Armor)
	{
		Armor = Next.Armor;
		MARK_PROPERTY_DIRTY_FROM_NAME(ADeadBodyBackpack, Armor, this);
	}
	if (Weapon1 != Next.Weapon1)
	{
		Weapon1 = Next.Weapon1;
		MARK_PROPERTY_DIRTY_FROM_NAME(ADeadBodyBackpack, Weapon1, this);
	}
	if (Weapon2 != Next.Weapon2)
	{
		Weapon2 = Next.Weapon2;
		MARK_PROPERTY_DIRTY_FROM_NAME(ADeadBodyBackpack, Weapon2, this);
	}
	SyncCachedContents();
}

bool ADeadBodyBackpack::RemoveItem(ABaseItem* Item)
{
	if (!Item)
	{
		return false;
	}

	bool bRemoved = false;
	if (Armor.Get() == Item)
	{
		Armor = nullptr;
		MARK_PROPERTY_DIRTY_FROM_NAME(ADeadBodyBackpack, Armor, this);
		bRemoved = true;
	}
	else if (Weapon1.Get() == Item)
	{
		Weapon1 = nullptr;
		MARK_PROPERTY_DIRTY_FROM_NAME(ADeadBodyBackpack, Weapon1, this);
		bRemoved = true;
	}
	else if (Weapon2.Get() == Item)
	{
		Weapon2 = nullptr;
		MARK_PROPERTY_DIRTY_FROM_NAME(ADeadBodyBackpack, Weapon2, this);
		bRemoved = true;
	}
	else if (BackpackItems.RemoveItem(Item))
	{
		MARK_PROPERTY_DIRTY_FROM_NAME(ADeadBodyBackpack, BackpackItems, this);
		bRemoved = true;
	}

	if (bRemoved)
	{
		SyncCachedContents();
	}
	return bRemoved;
}

void ADeadBodyBackpack::NotifyChanged()
{
	ForceNetUpdate();
	OnContentsChanged.Broadcast();
}

void ADeadBodyBackpack::OnItemDestroyed(AActor* Actor)
{
	if (!IsActorBeingDestroyed() && RemoveItem(Cast<ABaseItem>(Actor)))
	{
		NotifyChanged();
	}
}

void ADeadBodyBackpack::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HasAuthority() && EndPlayReason == EEndPlayReason::Destroyed)
	{
		for (ABaseItem* Item : CachedContents.GetItems())
		{
			if (Item->GetOwner() == this)
			{
				Item->Destroy();
			}
		}
	}
	Super::EndPlay(EndPlayReason);
}
