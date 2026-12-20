#pragma once

#include "CoreMinimal.h"
#include "Conditions/StateTreeAIConditionBase.h"
#include "Tasks/StateTreeAITask.h"
#include "ZoneNPCStateTreeTasks.generated.h"

class AZoneNPCController;

USTRUCT()
struct FZoneSTControllerInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AZoneNPCController> AIController = nullptr;
};

USTRUCT(meta = (DisplayName = "Is Blowout Active", Category = "Zone|AI"))
struct STALKERMP_API FZoneSTCondition_IsBlowoutActive : public FStateTreeAIConditionBase
{
	GENERATED_BODY()

	using FInstanceDataType = FZoneSTControllerInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

USTRUCT(meta = (DisplayName = "Has Active Threat", Category = "Zone|AI"))
struct STALKERMP_API FZoneSTCondition_HasThreat : public FStateTreeAIConditionBase
{
	GENERATED_BODY()

	using FInstanceDataType = FZoneSTControllerInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

USTRUCT(meta = (DisplayName = "Zone Seek Shelter", Category = "Zone|AI"))
struct STALKERMP_API FZoneSTTask_SeekShelter : public FStateTreeAIActionTaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FZoneSTControllerInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

USTRUCT(meta = (DisplayName = "Zone React To Threat", Category = "Zone|AI"))
struct STALKERMP_API FZoneSTTask_ReactToThreat : public FStateTreeAIActionTaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FZoneSTControllerInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
};

USTRUCT(meta = (DisplayName = "Zone Return Home", Category = "Zone|AI"))
struct STALKERMP_API FZoneSTTask_ReturnHome : public FStateTreeAIActionTaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FZoneSTControllerInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
};
