// Copyright Epic Games, Inc. All Rights Reserved.

#include "PotionSpawner.h"
#include "PotionPack.h"
#include "Components/BillboardComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

APotionSpawner::APotionSpawner()
{
	PrimaryActorTick.bCanEverTick = false;

	Billboard = CreateDefaultSubobject<UBillboardComponent>(TEXT("Billboard"));
	RootComponent = Billboard;

	PotionClass = APotionPack::StaticClass();
}

void APotionSpawner::BeginPlay()
{
	Super::BeginPlay();

	SpawnBatch(InitialSpawnCount);

	if (SpawnInterval > 0.f)
	{
		GetWorldTimerManager().SetTimer(SpawnTimerHandle, this, &APotionSpawner::HandleSpawnTimer, SpawnInterval, true);
	}
}

void APotionSpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(SpawnTimerHandle);
	Super::EndPlay(EndPlayReason);
}

void APotionSpawner::SpawnBatch(int32 Count)
{
	for (int32 i = 0; i < Count; ++i)
	{
		SpawnOnePotion();
	}
}

void APotionSpawner::HandleSpawnTimer()
{
	ActivePotions.RemoveAll([](const TWeakObjectPtr<APotionPack>& W) { return !W.IsValid(); });
	if (MaxAlive > 0 && ActivePotions.Num() >= MaxAlive)
	{
		return;
	}
	SpawnOnePotion();
}

APotionPack* APotionSpawner::SpawnOnePotion()
{
	UWorld* World = GetWorld();
	if (!World || !PotionClass)
	{
		return nullptr;
	}

	const float MinX = FMath::Min(BoundsCornerA.X, BoundsCornerB.X);
	const float MaxX = FMath::Max(BoundsCornerA.X, BoundsCornerB.X);
	const float MinY = FMath::Min(BoundsCornerA.Y, BoundsCornerB.Y);
	const float MaxY = FMath::Max(BoundsCornerA.Y, BoundsCornerB.Y);

	const float RandX = FMath::FRandRange(MinX, MaxX);
	const float RandY = FMath::FRandRange(MinY, MaxY);

	FVector SpawnLocation(RandX, RandY, FallbackZ + HeightOffset);

	if (bUseGroundTrace)
	{
		const FVector TraceStart(RandX, RandY, TraceStartZ);
		const FVector TraceEnd(RandX, RandY, TraceStartZ - TraceLength);

		FCollisionQueryParams Params(SCENE_QUERY_STAT(PotionSpawnerGroundTrace), false, this);
		Params.AddIgnoredActor(this);

		FHitResult Hit;
		if (World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, Params))
		{
			SpawnLocation = Hit.ImpactPoint + FVector(0.f, 0.f, HeightOffset);
		}
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	APotionPack* Potion = World->SpawnActor<APotionPack>(PotionClass, SpawnLocation, FRotator::ZeroRotator, SpawnParams);
	if (Potion)
	{
		ActivePotions.Add(Potion);
	}
	return Potion;
}
