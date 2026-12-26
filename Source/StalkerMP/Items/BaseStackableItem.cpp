// Fill out your copyright notice in the Description page of Project Settings.

#include "BaseStackableItem.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"



void ABaseStackableItem::AddItemDetailArguments(FFormatNamedArguments& Args) const
{
	Super::AddItemDetailArguments(Args);
	Args.Add("MaxStackSize", MaxStackSize);
}

void ABaseStackableItem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABaseStackableItem, StackSize, Params);
}

int ABaseStackableItem::AddToStack(int AddAmount)
{
	if (!HasAuthority() || AddAmount <= 0 || StackSize >= MaxStackSize)
	{
		return 0;
	}

	const int CanAddAmount = FMath::Min(MaxStackSize - StackSize, AddAmount);
	StackSize += CanAddAmount;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABaseStackableItem, StackSize, this);

	return CanAddAmount;
}

int ABaseStackableItem::RemoveFromStack(int RemoveAmount)
{
	if (!HasAuthority() || RemoveAmount <= 0 || StackSize <= 0)
	{
		return 0;
	}

	const int CanRemoveAmount = FMath::Min(StackSize, RemoveAmount);
	StackSize -= CanRemoveAmount;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABaseStackableItem, StackSize, this);

	return CanRemoveAmount;
}
