// Josh Brooks Copyright 2026
// Elemental Action RPG — The Resonance
// Interface for the pickup actor an enemy leaves behind.

#pragma once

#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"
#include "UObject/Interface.h"
#include "YH_DropPickup.generated.h"

class UItemDef;

UINTERFACE(Blueprintable)
class KHTRY_API UYH_DropPickup : public UInterface
{
	GENERATED_BODY()
};

/**
 * Add this to the pickup Blueprint used for drops. It tells the pickup what it holds.
 */
class KHTRY_API IYH_DropPickup
{
	GENERATED_BODY()

public:
	// Called before the pickup's construction script, so the mesh can be set from the item as usual.
	// The item's stats come from its Item Def, so only the definition and the count are passed.
	UFUNCTION(BlueprintImplementableEvent, Category = "Drops")
	void SetDroppedItem(TSubclassOf<UItemDef> ItemDef, int32 StackCount);
};
