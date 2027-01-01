// Josh Brooks Copyright 2026
// Elemental Action RPG — The Resonance
// What the player sees and hears when a hit lands.

#pragma once

#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"
#include "YH_HitEffects.generated.h"

class UCameraShakeBase;
class UNiagaraSystem;
class USoundBase;

// Set per ability in Class Defaults. Anything left empty is skipped.
USTRUCT(BlueprintType)
struct FYH_HitEffects
{
	GENERATED_BODY()

	// Only shakes the camera of a player who gave or took the hit.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Effects")
	TSubclassOf<UCameraShakeBase> CameraShake;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Effects", meta = (ClampMin = "0.0"))
	float CameraShakeScale = 1.0f;

	// Use a burst that ends by itself. A looping system would never go away.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Effects")
	TObjectPtr<UNiagaraSystem> Spark;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Effects", meta = (ClampMin = "0.0"))
	float SparkScale = 1.0f;

	// Turns the spark so its X axis runs along the swing and its Z axis points at the attacker, for
	// slash effects whose sparks fly along the cut. Off: the X axis points at the attacker.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Effects")
	bool bSparkFollowsSwing = true;

	// Bone on the attacker whose movement gives the swing's direction. Usually the hand with the weapon.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Effects", meta = (EditCondition = "bSparkFollowsSwing"))
	FName SwingBone = FName("hand_r");

	// Bone on the target that the spark and sound are placed at, so they stay on the body while an
	// animation moves it away from its capsule. Without this bone, they use the capsule at chest height.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Effects")
	FName HitBone = FName("spine_03");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Effects")
	TObjectPtr<USoundBase> Sound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Effects", meta = (ClampMin = "0.0"))
	float SoundVolume = 1.0f;

	// Each hit's pitch moves up or down by as much as this, so repeated hits don't sound identical.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Effects", meta = (ClampMin = "0.0", ClampMax = "0.5"))
	float SoundPitchVariation = 0.05f;
};
