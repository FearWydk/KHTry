// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "GameplayTagContainer.h"
#include "BTT_EnemyAttack.generated.h"

/**
 * Starts an enemy attack and stays active until the attack and its recovery are over.
 */
UCLASS()
class KHTRY_API UBTT_EnemyAttack : public UBTTaskNode
{
	GENERATED_BODY()
public:
	UBTT_EnemyAttack();
	
protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	// If the tree wants to move on mid-attack (the player left attack range, say), it waits for the
	// attack to end first, so the enemy doesn't slide after the player while swinging.
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	FGameplayTag AttackTag;
};
