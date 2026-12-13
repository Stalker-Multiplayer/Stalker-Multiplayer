// Fill out your copyright notice in the Description page of Project Settings.

#include "BaseStackableItem.h"
#include "Net/UnrealNetwork.h"



void ABaseStackableItem::FillItemDetails()
{
	Super::FillItemDetails();

	FFormatNamedArguments Args;
	Args.Add("MaxStackSize", MaxStackSize);
	ItemDetails = FText::Format(ItemDetails, Args);
}

void ABaseStackableItem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(ABaseStackableItem, StackSize, COND_InitialOrOwner);
}

void ABaseStackableItem::Multicast_ForceUpdateStackSize_Implementation(int TheStackSize)
{
	StackSize = TheStackSize;
}

int ABaseStackableItem::AddToStack(int AddAmount)
{
	if (AddAmount <= 0 || StackSize >= MaxStackSize)
	{
		return 0;
	}

	const int CanAddAmount = FMath::Min(MaxStackSize - StackSize, AddAmount);
	StackSize += CanAddAmount;

	return CanAddAmount;
}

int ABaseStackableItem::RemoveFromStack(int RemoveAmount)
{
	if (RemoveAmount <= 0 || StackSize <= 0)
	{
		return 0;
	}

	const int CanRemoveAmount = FMath::Min(StackSize, RemoveAmount);
	StackSize -= CanRemoveAmount;

	return CanRemoveAmount;
}
