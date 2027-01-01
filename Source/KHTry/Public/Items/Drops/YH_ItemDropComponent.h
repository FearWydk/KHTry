// Josh Brooks Copyright 2026
// Elemental Action RPG — The Resonance
// What an enemy leaves behind when it dies.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Templates/SubclassOf.h"
#include "YH_ItemDropComponent.generated.h"

class UItemDef;

// One possible drop. Each entry is rolled on its own.
USTRUCT(BlueprintType)
struct FYH_ItemDrop
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drops")
	TSubclassOf<UItemDef> ItemDef;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drops", meta = (ClampMin = "1"))
	int32 StackCount = 1;

	// From 0 (never) to 1 (always).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drops", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Chance = 1.0f;
};

/**
 * Add this to an enemy Blueprint and list its drops. UYH_GA_Death calls SpawnDrops when the enemy dies.
 */
UCLASS(ClassGroup = (YH), meta = (BlueprintSpawnableComponent))
class KHTRY_API UYH_ItemDropComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UYH_ItemDropComponent();

	// Rolls every entry and leaves the winning items at the owner's feet.
	UFUNCTION(BlueprintCallable, Category = "Drops")
	void SpawnDrops();

protected:
	// The pickup spawned for every drop. Its Blueprint must implement the YH_DropPickup interface.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Drops", meta = (MustImplement = "/Script/KHTry.YH_DropPickup"))
	TSubclassOf<AActor> PickupClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drops")
	TArray<FYH_ItemDrop> Drops;
};
