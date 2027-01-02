// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/Tasks/BTT_EnemyAttack.h"
#include "AIController.h"
#include "GameFramework/Pawn.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "Combat/Ability/YH_GA_EnemyAttack.h"

namespace
{
	// True from the start of an enemy attack until its recovery is over.
	bool IsAttacking(const UBehaviorTreeComponent& OwnerComp)
	{
		const AAIController* AICon = OwnerComp.GetAIOwner();
		const UAbilitySystemComponent* ASC =
			UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(AICon ? AICon->GetPawn() : nullptr);
		if (!ASC)
		{
			return false;
		}

		for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
		{
			if (Spec.IsActive() && Spec.Ability->IsA<UYH_GA_EnemyAttack>())
			{
				return true;
			}
		}
		return false;
	}
}

UBTT_EnemyAttack::UBTT_EnemyAttack()
{
	NodeName = TEXT("Enemy Attack");
	bNotifyTick = true;
}

EBTNodeResult::Type UBTT_EnemyAttack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	// Get the AI controller and pawn
	AAIController* AICon = OwnerComp.GetAIOwner();
	APawn* Pawn = AICon ? AICon->GetPawn() : nullptr;
	UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Pawn);

	if (!Pawn || !ASC || !AttackTag.IsValid())
	{
		return EBTNodeResult::Failed;
	}

	// Fire the gameplay event - UYH_GA_EnemyAttack is triggered by YH.Combat.Event.EnemyAttack.* tags
	FGameplayEventData Payload;
	Payload.EventTag = AttackTag;
	Payload.Instigator = Pawn;
	Payload.Target = Pawn;

	const int32 TriggeredCount = ASC->HandleGameplayEvent(AttackTag, &Payload);

	if (TriggeredCount <= 0)
	{
		return EBTNodeResult::Failed;
	}

	return IsAttacking(OwnerComp) ? EBTNodeResult::InProgress : EBTNodeResult::Succeeded;
}

EBTNodeResult::Type UBTT_EnemyAttack::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	return IsAttacking(OwnerComp) ? EBTNodeResult::InProgress : EBTNodeResult::Aborted;
}

void UBTT_EnemyAttack::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	if (IsAttacking(OwnerComp))
	{
		return;
	}

	if (OwnerComp.GetTaskStatus(this) == EBTTaskStatus::Aborting)
	{
		FinishLatentAbort(OwnerComp);
	}
	else
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
	}
}
