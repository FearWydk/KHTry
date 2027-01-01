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
#include "EngineUtils.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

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

	const bool bIsPlayer = IsPlayerAvatar();

	// The player carries on without a montage, so a missing one can't leave them stuck at 0 health.
	if (!DeathMontage && !bIsPlayer)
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

	if (bIsPlayer)
	{
		BeginPlayerDefeat();
	}

	if (DeathMontage)
	{
		PlayMontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
			this,
			NAME_None,
			DeathMontage);

		if (PlayMontageTask)
		{
			PlayMontageTask->ReadyForActivation();
		}
	}

	if (bIsPlayer)
	{
		const float MontageLength = DeathMontage ? DeathMontage->GetPlayLength() : 0.f;
		WaitDelayTask = UAbilityTask_WaitDelay::WaitDelay(this, MontageLength + DefeatHoldTime);
		if (WaitDelayTask)
		{
			WaitDelayTask->OnFinish.AddDynamic(this, &UYH_GA_Death::OnDefeatHoldFinished);
			WaitDelayTask->ReadyForActivation();
		}
		return;
	}

	SpawnDrop();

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
	// EndAbility destroys the body. BodyLingerTime controls how long it stays.
	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), false, false);
}

void UYH_GA_Death::SpawnDrop()
{
	AActor* Avatar = GetAvatarActorFromActorInfo();
	UWorld* World = Avatar ? Avatar->GetWorld() : nullptr;
	if (!World || !DropClass || FMath::FRand() >= DropChance)
	{
		return;
	}

	// The actor's location is the middle of the capsule, so move down to the feet.
	FVector DropLocation = Avatar->GetActorLocation();
	if (const ACharacter* Character = Cast<ACharacter>(Avatar))
	{
		DropLocation.Z -= Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const AActor* Drop = World->SpawnActor<AActor>(DropClass, DropLocation, FRotator::ZeroRotator, SpawnParams);

	UE_LOG(LogTemp, Log, TEXT("EnemyDrop: %s dropped %s"), *Avatar->GetName(), *GetNameSafe(Drop));
}

void UYH_GA_Death::BeginPlayerDefeat()
{
	APawn* Pawn = Cast<APawn>(GetAvatarActorFromActorInfo());
	if (!Pawn)
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("PlayerDefeat: %s defeated"), *Pawn->GetName());

	if (APlayerController* PC = Cast<APlayerController>(Pawn->GetController()))
	{
		Pawn->DisableInput(PC);
	}

	// Catches anything input doesn't cover, such as a combo step already queued for the next frame.
	// Never unblocked: the level reload creates a fresh player.
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo())
	{
		FGameplayTagContainer BlockedTags;
		BlockedTags.AddTag(FGameplayTag::RequestGameplayTag(FName("YH.Combat")));
		BlockedTags.AddTag(FGameplayTag::RequestGameplayTag(FName("YH.Movement")));
		ASC->BlockAbilitiesWithTags(BlockedTags);
	}

	// Stop the enemies so they don't keep swinging at the body.
	for (TActorIterator<AAIController> It(Pawn->GetWorld()); It; ++It)
	{
		if (UBrainComponent* Brain = It->GetBrainComponent())
		{
			Brain->StopLogic(TEXT("Player defeated"));
		}
		It->StopMovement();
	}
}

void UYH_GA_Death::OnDefeatHoldFinished()
{
	const APawn* Pawn = Cast<APawn>(GetAvatarActorFromActorInfo());
	const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (PC && PC->PlayerCameraManager)
	{
		// Holds on black when finished, until the reload replaces the camera.
		PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, DefeatFadeTime, FLinearColor::Black, false, true);
	}

	WaitDelayTask = UAbilityTask_WaitDelay::WaitDelay(this, DefeatFadeTime);
	if (WaitDelayTask)
	{
		WaitDelayTask->OnFinish.AddDynamic(this, &UYH_GA_Death::OnDefeatFadeFinished);
		WaitDelayTask->ReadyForActivation();
	}
}

void UYH_GA_Death::OnDefeatFadeFinished()
{
	const AActor* Avatar = GetAvatarActorFromActorInfo();
	const UWorld* World = Avatar ? Avatar->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}

	// Full asset path, without the prefix that Play In Editor adds to the map name.
	const FString LevelPath = UWorld::RemovePIEPrefix(World->GetOutermost()->GetName());
	UE_LOG(LogTemp, Log, TEXT("PlayerDefeat: restarting %s"), *LevelPath);
	UGameplayStatics::OpenLevel(World, FName(*LevelPath));
}

bool UYH_GA_Death::IsPlayerAvatar() const
{
	const APawn* Pawn = Cast<APawn>(GetAvatarActorFromActorInfo());
	return Pawn && Pawn->IsPlayerControlled();
}
