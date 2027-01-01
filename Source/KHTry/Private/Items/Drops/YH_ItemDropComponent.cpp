// Josh Brooks Copyright 2026
// Elemental Action RPG — The Resonance
// What an enemy leaves behind when it dies.

#include "Items/Drops/YH_ItemDropComponent.h"
#include "Items/Drops/YH_DropPickup.h"
#include "Items/ItemDef.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"

UYH_ItemDropComponent::UYH_ItemDropComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UYH_ItemDropComponent::SpawnDrops()
{
	const AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World || Drops.IsEmpty())
	{
		return;
	}

	if (!PickupClass || !PickupClass->ImplementsInterface(UYH_DropPickup::StaticClass()))
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemyDrop: %s has drops, but its Pickup Class is empty or doesn't implement YH_DropPickup"),
			*Owner->GetName());
		return;
	}

	// The actor's location is the middle of the capsule, so move down to the feet.
	FVector Feet = Owner->GetActorLocation();
	if (const ACharacter* Character = Cast<ACharacter>(Owner))
	{
		Feet.Z -= Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	}

	int32 NumSpawned = 0;
	for (const FYH_ItemDrop& Drop : Drops)
	{
		if (!Drop.ItemDef || FMath::FRand() >= Drop.Chance)
		{
			continue;
		}

		// The first drop lands at the feet and the rest spread around it, so they don't overlap.
		FVector Location = Feet;
		if (NumSpawned > 0)
		{
			Location += FRotator(0.f, NumSpawned * 72.f, 0.f).Vector() * 70.f;
		}

		// Deferred, so the pickup knows its item before its construction script runs.
		const FTransform SpawnTransform(Location);
		AActor* Pickup = World->SpawnActorDeferred<AActor>(
			PickupClass, SpawnTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Pickup)
		{
			continue;
		}

		IYH_DropPickup::Execute_SetDroppedItem(Pickup, Drop.ItemDef, Drop.StackCount);
		Pickup->FinishSpawning(SpawnTransform);
		++NumSpawned;

		UE_LOG(LogTemp, Log, TEXT("EnemyDrop: %s dropped %s x%d"),
			*Owner->GetName(), *GetNameSafe(Drop.ItemDef.Get()), Drop.StackCount);
	}
}
