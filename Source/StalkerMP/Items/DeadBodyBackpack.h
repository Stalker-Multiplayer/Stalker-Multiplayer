#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InventoryContents.h"
#include "DeadBodyBackpack.generated.h"

class UBoxComponent;
class UInventoryComponent;
class UStaticMeshComponent;

UCLASS()
class STALKERMP_API ADeadBodyBackpack : public AActor
{
	GENERATED_BODY()

public:
	ADeadBodyBackpack();
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	const FInventoryContents& GetContents() const { return Contents; }
	FIntPoint GetBackpackSize() const { return BackpackSize; }

	DECLARE_MULTICAST_DELEGATE(FOnContentsChanged);
	FOnContentsChanged OnContentsChanged;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UStaticMeshComponent> StaticMeshComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UBoxComponent> ActionCollision;

private:
	friend class UInventoryComponent;

	UPROPERTY(ReplicatedUsing = OnRep_Contents)
	FInventoryContents Contents;

	UPROPERTY(ReplicatedUsing = OnRep_Contents)
	FIntPoint BackpackSize = FIntPoint::ZeroValue;

	UFUNCTION()
	void OnRep_Contents();

	UFUNCTION()
	void OnItemDestroyed(AActor* Actor);

	void NotifyChanged();
};
