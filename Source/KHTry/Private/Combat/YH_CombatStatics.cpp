// Josh Brooks Copyright 2026	
// Elemental Action RPG — The Resonance
// Combat rule helpers implementation.


#include "Combat/YH_CombatStatics.h"
#include "Camera/CameraShakeBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

namespace
{
	// Which way the attacker's weapon hand moved over the last animation frame, flattened so it runs
	// across the target as the attacker sees it. Falls back to a random diagonal if the bone is
	// missing, barely moved, or moved straight at the target (a thrust).
	FVector GetSwingDirection(const AActor* Attacker, FName SwingBone, const FVector& ToAttacker)
	{
		const ACharacter* Character = Cast<ACharacter>(Attacker);
		const USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
		const int32 BoneIndex = Mesh ? Mesh->GetBoneIndex(SwingBone) : INDEX_NONE;
		if (BoneIndex != INDEX_NONE)
		{
			const TArray<FTransform>& Current = Mesh->GetComponentSpaceTransforms();
			const TArray<FTransform>& Previous = Mesh->GetPreviousComponentTransformsArray();
			if (Current.IsValidIndex(BoneIndex) && Previous.IsValidIndex(BoneIndex))
			{
				const FVector Moved = Mesh->GetComponentTransform().TransformVectorNoScale(
					Current[BoneIndex].GetLocation() - Previous[BoneIndex].GetLocation());
				const FVector Across = FVector::VectorPlaneProject(Moved, ToAttacker);

				constexpr float MinMoveCm = 0.5f;
				if (Across.SizeSquared() > FMath::Square(MinMoveCm))
				{
					return Across.GetSafeNormal();
				}
			}
		}

		const FVector Side = FVector::CrossProduct(FVector::UpVector, ToAttacker);
		const float Rise = FMath::FRandRange(0.3f, 0.7f) * (FMath::RandBool() ? 1.f : -1.f);
		return (Side + FVector::UpVector * Rise).GetSafeNormal();
	}
}



EYH_WeaponSubcategory UYH_CombatStatics::ResolveSubcategory(EYH_WeaponType Weapon, EYH_ElementType Element)
{
	switch (Element)
	{
	case EYH_ElementType::Earth:
		switch (Weapon)
		{
		case EYH_WeaponType::Sword:
			return EYH_WeaponSubcategory::Iron;
		case EYH_WeaponType::Gun:
			return EYH_WeaponSubcategory::Steel;
		case EYH_WeaponType::Lance:
			return EYH_WeaponSubcategory::Meteorite;
		default:
			break;
		}
		break;

	case EYH_ElementType::Lightning:
		switch (Weapon)
		{
		case EYH_WeaponType::Sword:
			return EYH_WeaponSubcategory::Thunderblade;
		case EYH_WeaponType::Gun:
			return EYH_WeaponSubcategory::ThunderGun;
		case EYH_WeaponType::Lance:
			return EYH_WeaponSubcategory::LightningBreath;

		default: break;
		}
		break;

	case EYH_ElementType::Fire:
		switch (Weapon)
		{
		case EYH_WeaponType::Sword:
			return EYH_WeaponSubcategory::Flameblade;
		case EYH_WeaponType::Gun:
			return EYH_WeaponSubcategory::Firearm;
		case EYH_WeaponType::Lance:
			return EYH_WeaponSubcategory::FireFang;

		default: break;
		}

		break;

	case EYH_ElementType::Water:
		switch (Weapon)
		{
		case EYH_WeaponType::Sword:
			return EYH_WeaponSubcategory::Tideblade;
		case EYH_WeaponType::Gun:
			return EYH_WeaponSubcategory::HydroShot;
		case EYH_WeaponType::Lance:
			return EYH_WeaponSubcategory::SharkBite;
		default: break;
		}

		break;

	case EYH_ElementType::Air:
		switch (Weapon)
		{
		case EYH_WeaponType::Sword:
			return EYH_WeaponSubcategory::GaleSword;
		case EYH_WeaponType::Gun:
			return EYH_WeaponSubcategory::AirShot;
		case EYH_WeaponType::Lance:
			return EYH_WeaponSubcategory::HarpyTornado;
		default: break;
		}

		break;

	case EYH_ElementType::Light:
		switch (Weapon)
		{
		case EYH_WeaponType::Sword:
			return EYH_WeaponSubcategory::ErasureBlade;
		case EYH_WeaponType::Gun:
			return EYH_WeaponSubcategory::WhiteOut;
		case EYH_WeaponType::Lance:
			return EYH_WeaponSubcategory::LanceRain;
		default: break;
		}
		break;
	case EYH_ElementType::Dark:
		switch (Weapon)
		{
		case EYH_WeaponType::Sword:
			return EYH_WeaponSubcategory::VoidSlash;
		case EYH_WeaponType::Gun:
			return EYH_WeaponSubcategory::DarkVortex;
		case EYH_WeaponType::Lance:
			return EYH_WeaponSubcategory::DarkRise;
		default: break;
		}
		break;

	default:
		break; // No valid subcategory if Element is None or unrecognized, even if Weapon is valid.
	}


	return EYH_WeaponSubcategory::None;
}


EYH_FinisherType UYH_CombatStatics::WeaponToFinisherType(EYH_WeaponType Weapon)
{
	switch (Weapon)
	{
	case EYH_WeaponType::Sword: 		return EYH_FinisherType::SwordFinisher;
	case EYH_WeaponType::Gun: 			return EYH_FinisherType::GunFinisher;
	case EYH_WeaponType::Lance: 		return EYH_FinisherType::LanceFinisher;
	default:							return EYH_FinisherType::None;
	}

}

FComboResult UYH_CombatStatics::EvaluateCombo(const TArray<FComboHistoryEntry>& ComboHistory)
{
	FComboResult Result; // Default values are all None, which is what we want for an empty or invalid combo.

	if (ComboHistory.Num() == 0)
	{
		return Result;
	}

	// For simplicity, this example implementation just looks at the most recent hit in the combo history to determine the finisher result.
	//
	// Phase 7 grows this out more:
	// - count distinct weapons in ComboHistory; if only one weapon used, finisher type = that weapon's finisher type, otherwise finisher type = "Mixed Finisher"
	// - tally elements for a real Dominant Element bonus (e.g. 3+ hits of the same element gives a bonus to the finisher, or even changes the finisher type entirely)
	const FComboHistoryEntry& DecidingHit = ComboHistory.Last();

	Result.FinisherType = WeaponToFinisherType(DecidingHit.Weapon);
	Result.DominantElement = DecidingHit.Element;
	Result.Subcategory = ResolveSubcategory(DecidingHit.Weapon, DecidingHit.Element);

	return Result;
}

void UYH_CombatStatics::ApplyHitstop(AActor* Attacker, AActor* Target, float Duration)
{
	UWorld* World = Attacker ? Attacker->GetWorld() : nullptr;
	if (!World || Duration <= 0.f)
	{
		return;
	}

	// Near zero, not zero, so nothing that divides by the frame time breaks.
	constexpr float FrozenTimeDilation = 0.01f;

	for (AActor* Actor : { Attacker, Target })
	{
		if (!Actor)
		{
			continue;
		}

		Actor->CustomTimeDilation = FrozenTimeDilation;

		// World timers ignore an actor's own time dilation, so this runs after Duration real seconds.
		// If two hitstops overlap, the first one to finish ends both.
		TWeakObjectPtr<AActor> WeakActor = Actor;
		FTimerHandle TimerHandle;
		World->GetTimerManager().SetTimer(
			TimerHandle,
			FTimerDelegate::CreateLambda([WeakActor]()
			{
				if (AActor* FrozenActor = WeakActor.Get())
				{
					FrozenActor->CustomTimeDilation = 1.f;
				}
			}),
			Duration,
			false);
	}
}

void UYH_CombatStatics::PlayHitEffects(AActor* Attacker, AActor* Target, const FYH_HitEffects& Effects)
{
	UWorld* World = Attacker ? Attacker->GetWorld() : nullptr;
	if (!World || !Target)
	{
		return;
	}

	// Not the sweep's impact point: the sweep starts as a wide sphere around the attacker, so at close
	// range it already overlaps the target and that point isn't on the target's body.
	FVector Location = Target->GetActorLocation();
	float BodyRadius = 0.f;
	if (const ACharacter* Character = Cast<ACharacter>(Target))
	{
		const UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
		BodyRadius = Capsule->GetScaledCapsuleRadius();

		const USkeletalMeshComponent* Mesh = Character->GetMesh();
		if (Mesh && Mesh->GetBoneIndex(Effects.HitBone) != INDEX_NONE)
		{
			Location = Mesh->GetSocketLocation(Effects.HitBone);
		}
		else
		{
			Location.Z += Capsule->GetScaledCapsuleHalfHeight() * 0.3f; // About chest height.
		}
	}

	// From the body, not the capsule, so the spark always ends up on the side the attacker hit.
	FVector ToAttacker = (Attacker->GetActorLocation() - Location).GetSafeNormal2D();
	if (ToAttacker.IsNearlyZero())
	{
		ToAttacker = -Attacker->GetActorForwardVector();
	}
	Location += ToAttacker * BodyRadius;

	if (Effects.Spark)
	{
		const FRotator Rotation = Effects.bSparkFollowsSwing
			? FRotationMatrix::MakeFromXZ(GetSwingDirection(Attacker, Effects.SwingBone, ToAttacker), ToAttacker).Rotator()
			: ToAttacker.Rotation();
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			World, Effects.Spark, Location, Rotation, FVector(Effects.SparkScale));
	}

	if (Effects.Sound)
	{
		const float Pitch = 1.f + FMath::FRandRange(-Effects.SoundPitchVariation, Effects.SoundPitchVariation);
		UGameplayStatics::PlaySoundAtLocation(World, Effects.Sound, Location, Effects.SoundVolume, Pitch);
	}

	if (Effects.CameraShake)
	{
		for (const AActor* Actor : { Attacker, Target })
		{
			const APawn* Pawn = Cast<APawn>(Actor);
			if (APlayerController* PlayerController = Pawn ? Pawn->GetController<APlayerController>() : nullptr)
			{
				PlayerController->ClientStartCameraShake(Effects.CameraShake, Effects.CameraShakeScale);
			}
		}
	}
}
