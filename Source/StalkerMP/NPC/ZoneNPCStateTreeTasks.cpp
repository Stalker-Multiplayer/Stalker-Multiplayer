#include "ZoneNPCStateTreeTasks.h"

#include "StateTreeExecutionContext.h"
#include "StalkerMP/NPC/ZoneNPCController.h"

bool FZoneSTCondition_IsBlowoutActive::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	return IsValid(Data.AIController) && Data.AIController->IsBlowoutThreatActive();
}

bool FZoneSTCondition_HasThreat::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	return IsValid(Data.AIController) && Data.AIController->HasActiveThreat();
}

EStateTreeRunStatus FZoneSTTask_SeekShelter::EnterState(
	FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	if (!IsValid(Data.AIController))
	{
		return EStateTreeRunStatus::Failed;
	}

	Data.AIController->SeekShelter();
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FZoneSTTask_SeekShelter::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	if (!IsValid(Data.AIController))
	{
		return EStateTreeRunStatus::Failed;
	}

	if (!Data.AIController->IsBlowoutThreatActive() && !Data.AIController->bStayInShelterAfterBlowout)
	{
		return EStateTreeRunStatus::Succeeded;
	}

	return EStateTreeRunStatus::Running;
}

void FZoneSTTask_SeekShelter::ExitState(
	FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	if (IsValid(Data.AIController) && !Data.AIController->IsBlowoutThreatActive() && !Data.AIController->bStayInShelterAfterBlowout)
	{
		Data.AIController->ReleaseReservedShelter();
	}
}

EStateTreeRunStatus FZoneSTTask_ReactToThreat::EnterState(
	FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	if (!IsValid(Data.AIController) || !Data.AIController->HasActiveThreat())
	{
		return EStateTreeRunStatus::Failed;
	}

	Data.AIController->ReactToThreat();
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FZoneSTTask_ReactToThreat::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	if (!IsValid(Data.AIController))
	{
		return EStateTreeRunStatus::Failed;
	}

	if (Data.AIController->IsBlowoutThreatActive() || !Data.AIController->HasActiveThreat())
	{
		return EStateTreeRunStatus::Succeeded;
	}

	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FZoneSTTask_ReturnHome::EnterState(
	FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	if (!IsValid(Data.AIController))
	{
		return EStateTreeRunStatus::Failed;
	}

	Data.AIController->ReturnToHome();
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FZoneSTTask_ReturnHome::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	if (!IsValid(Data.AIController))
	{
		return EStateTreeRunStatus::Failed;
	}

	if (Data.AIController->GetNPCState() == EZoneNPCState::Roaming)
	{
		return EStateTreeRunStatus::Succeeded;
	}

	return EStateTreeRunStatus::Running;
}
