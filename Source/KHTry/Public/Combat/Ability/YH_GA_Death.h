// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GASO_AbilityBase.h"
#include "Combat/YH_CombatTypes.h"
#include "Combat/YH_CombatStatics.h"
#include "YH_GA_Death.generated.h"


class UAbilityTask_PlayMontageAndWait;
class UAbilityTask_WaitDelay;

/**
 * Death ability for GASO Character.
 * Activated by input tag YH.Combat.Ability.Death, which is fired once actors health is <= 0.
 *
 * Flow:
 * 1. Activated once AttributeSet detects Health less than or equal to 0.
 * 2. Plays death montage.
 * 3. Enemies: waits for the montage length plus BodyLingerTime.
 * 4. Ends ability, which destroys the enemy.
 *
 * The player is never destroyed here. Instead: controls stop, the death montage plays, the screen
 * fades to black, and the current level reloads so the fight restarts from the beginning.
 */
UCLASS()
class KHTRY_API UYH_GA_Death : public UGASO_AbilityBase
{
	GENERATED_BODY()

public:
	UYH_GA_Death();
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData
	) override;
	virtual void EndAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		bool bReplicateEndAbility,
		bool bWasCancelled) override;
protected:
	//Reference to the currently playing montage, so we can stop it when the ability ends.

	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitDelay> WaitDelayTask;
	
	UPROPERTY()
	TObjectPtr<UAbilityTask_PlayMontageAndWait> PlayMontageTask;

	

public:

	UPROPERTY(EditDefaultsOnly) UAnimMontage* DeathMontage;

	// Seconds an enemy's body stays after the death animation has played, before it is destroyed.
	UPROPERTY(EditDefaultsOnly, Category = "Death", meta = (ClampMin = "0.0"))
	float BodyLingerTime = 3.0f;

	// Enemies only: the pickup left behind on death, such as a child of BP_PickUpItem. Empty means no drop.
	UPROPERTY(EditDefaultsOnly, Category = "Death|Drop")
	TSubclassOf<AActor> DropClass;

	// Enemies only: chance of leaving the drop, from 0 (never) to 1 (always).
	UPROPERTY(EditDefaultsOnly, Category = "Death|Drop", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DropChance = 1.0f;

	// Player only: seconds between the end of the death animation and the start of the fade.
	UPROPERTY(EditDefaultsOnly, Category = "Death|Player", meta = (ClampMin = "0.0"))
	float DefeatHoldTime = 0.5f;

	// Player only: seconds the screen takes to fade to black before the fight restarts.
	UPROPERTY(EditDefaultsOnly, Category = "Death|Player", meta = (ClampMin = "0.0"))
	float DefeatFadeTime = 1.0f;

	UFUNCTION()
	void OnBodyLingerFinished();

	UFUNCTION()
	void OnDefeatHoldFinished();

	UFUNCTION()
	void OnDefeatFadeFinished();

protected:

	// True when this ability belongs to the player, who is never destroyed here.
	bool IsPlayerAvatar() const;

	// Leaves DropClass on the floor under the enemy, if DropChance allows it.
	void SpawnDrop();

	// Stops the player's controls and abilities, and every enemy's Behavior Tree.
	void BeginPlayerDefeat();
};
