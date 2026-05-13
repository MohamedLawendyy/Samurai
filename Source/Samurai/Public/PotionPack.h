// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PotionPack.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class URotatingMovementComponent;
class UPrimitiveComponent;
class USoundBase;
class UParticleSystem;

UCLASS(Blueprintable)
class SAMURAI_API APotionPack : public AActor
{
	GENERATED_BODY()

public:
	APotionPack();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> SphereCollision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<URotatingMovementComponent> RotatingMovement;

	/** Health restored when picked up. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Potion", meta = (ClampMin = "0.0"))
	float HealAmount = 25.f;

	/** Optional pickup sound. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Potion")
	TObjectPtr<USoundBase> PickupSound;

	/** Optional pickup VFX. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Potion")
	TObjectPtr<UParticleSystem> PickupVFX;
};
