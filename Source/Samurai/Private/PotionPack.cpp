// Copyright Epic Games, Inc. All Rights Reserved.

#include "PotionPack.h"
#include "BaseCharacter.h"
#include "PlayerCharacter.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "GameFramework/RotatingMovementComponent.h"
#include "Kismet/GameplayStatics.h"

APotionPack::APotionPack()
{
	PrimaryActorTick.bCanEverTick = false;

	SphereCollision = CreateDefaultSubobject<USphereComponent>(TEXT("SphereCollision"));
	SphereCollision->InitSphereRadius(120.f);
	SphereCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SphereCollision->SetCollisionObjectType(ECC_WorldDynamic);
	SphereCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	SphereCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	SphereCollision->SetGenerateOverlapEvents(true);
	RootComponent = SphereCollision;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(SphereCollision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	RotatingMovement = CreateDefaultSubobject<URotatingMovementComponent>(TEXT("RotatingMovement"));
	RotatingMovement->RotationRate = FRotator(0.f, 90.f, 0.f);
}

void APotionPack::BeginPlay()
{
	Super::BeginPlay();
	if (SphereCollision)
	{
		SphereCollision->OnComponentBeginOverlap.AddDynamic(this, &APotionPack::OnSphereBeginOverlap);
	}
}

void APotionPack::OnSphereBeginOverlap(UPrimitiveComponent* /*OverlappedComp*/, AActor* OtherActor, UPrimitiveComponent* /*OtherComp*/, int32 /*OtherBodyIndex*/, bool /*bFromSweep*/, const FHitResult& /*SweepResult*/)
{
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 1.5f, FColor::Yellow,
			FString::Printf(TEXT("Potion overlap with %s"), OtherActor ? *OtherActor->GetName() : TEXT("<null>")));
	}
	// Only the player can pick up potions.
	APlayerCharacter* Character = Cast<APlayerCharacter>(OtherActor);
	if (!Character || !Character->IsAlive())
	{
		return;
	}

	const float Healed = Character->Heal(HealAmount);

	if (GEngine)
	{
		const FString Msg = FString::Printf(TEXT("Picked up potion: +%.1f HP"), Healed);
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Cyan, Msg);
	}

	if (PickupSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, PickupSound, GetActorLocation());
	}
	if (PickupVFX)
	{
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), PickupVFX, GetActorLocation(), GetActorRotation());
	}

	// Disable further pickups and hide the actor immediately so it visibly disappears.
	if (SphereCollision)
	{
		SphereCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SphereCollision->OnComponentBeginOverlap.RemoveAll(this);
	}
	if (Mesh)
	{
		Mesh->SetVisibility(false, true);
	}
	if (RotatingMovement)
	{
		RotatingMovement->SetActive(false);
	}

	// Short lifespan keeps audio/VFX alive briefly, then destroys the actor.
	SetLifeSpan(0.5f);
}
