// Fill out your copyright notice in the Description page of Project Settings.


#include "Combat/Ability/YH_GA_Death.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimMontage.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Abilities/GameplayAbility.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "AIController.h"
#include "BrainComponent.h"

UYH_GA_Death::UYH_GA_Death()
{
	// This ability is instanced per execution.
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerExecution;

	//Ability tag - used to activate via TryActivAbilitesByTag
	FGameplayTagContainer NewTags;
	NewTags.AddTag(
		FGameplayTag::RequestGameplayTag(FName("YH.Combat.Ability.Death")));
	SetAssetTags(NewTags);

	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag = FGameplayTag::RequestGameplayTag(FName("YH.Combat.Event.Death"));
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(TriggerData);


}

void UYH_GA_Death::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle, 
	const FGameplayAbilityActorInfo* ActorInfo, 
	const FGameplayAbilityActivationInfo ActivationInfo, 
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo,  ActivationInfo, TriggerEventData);

	if (!DeathMontage)
	{
		EndAbility(GetCurrentAbilitySpecHandle(), ActorInfo, GetCurrentActivationInfo(), true, true);
		return;
	}

	AActor* AvatarActor = ActorInfo->AvatarActor.Get();
	if(AvatarActor)
	{

		AvatarActor->SetActorEnableCollision(false);
		
		
			ACharacter* Char = Cast<ACharacter>(AvatarActor);
			if(Char)
			{
				if (Char->GetCharacterMovement())
				{
					Char->GetCharacterMovement()->DisableMovement();
				}

				// AI-controlled (enemy): stop the Behavior Tree so it stays dead on the floor
				// instead of continuing to sense/attack from the corpse. No-op for the player,
				// whose Controller is a PlayerController, not an AIController.
				//
				// Deliberately NOT calling AICon->UnPossess() here: detaching the controller from
				// a pawn that's about to be destroyed (via EndAbility/SetLifeSpan) caused an
				// "Assertion failed: bRegistered" crash on PIE stop - StopLogic() alone already
				// stops all further BT activity, which is all this actually needed to fix. The
				// engine's own pawn-destruction teardown handles releasing the controller safely.
				if (AAIController* AICon = Cast<AAIController>(Char->GetController()))
				{
					if (UBrainComponent* Brain = AICon->GetBrainComponent())
					{
						Brain->StopLogic(TEXT("Dead"));
					}
				}
			}

	}

	PlayMontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
		this,
		NAME_None,
		DeathMontage);
	
	if (PlayMontageTask)
	{
		PlayMontageTask->ReadyForActivation();
	}

	// The player shares this ability but must stay in the world until there is a defeat/retry flow.
	if (IsPlayerAvatar())
	{
		return;
	}

	// Timed from the start of the death, not from the montage's end: AM_Death can hold its last
	// pose, and then the montage never reports that it finished.
	WaitDelayTask = UAbilityTask_WaitDelay::WaitDelay(this, DeathMontage->GetPlayLength() + BodyLingerTime);
	if (WaitDelayTask)
	{
		WaitDelayTask->OnFinish.AddDynamic(this, &UYH_GA_Death::OnBodyLingerFinished);
		WaitDelayTask->ReadyForActivation();
	}
}

void UYH_GA_Death::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

	AActor* A = GetAvatarActorFromActorInfo();
	if (A && !IsPlayerAvatar())
	{
		// This ability gets force-cancelled (EndAbility with bWasCancelled=true) if PIE is
		// stopped while the death montage is still playing. At that point the world is already
		// mid-teardown and has started unregistering every actor's components; calling Destroy()
		// here as well double-unregisters them and trips "Assertion failed: bRegistered" in
		// ActorComponent.cpp. The world's own teardown already handles cleaning up the actor.
		const UWorld* World = A->GetWorld();
		if (!World || !World->bIsTearingDown)
		{
			A->Destroy();
		}
	}

}

void UYH_GA_Death::OnBodyLingerFinished()
{
	WaitDelayTask = UAbilityTask_WaitDelay::WaitDelay(this, 10.f);
	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), false, true);
	
}

bool UYH_GA_Death::IsPlayerAvatar() const
{
	const APawn* Pawn = Cast<APawn>(GetAvatarActorFromActorInfo());
	return Pawn && Pawn->IsPlayerControlled();
}
