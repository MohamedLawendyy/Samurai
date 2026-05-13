// Copyright Epic Games, Inc. All Rights Reserved.

#include "WaveSpawner.h"
#include "EnemyCharacter.h"
#include "Components/BillboardComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "TimerManager.h"

AWaveSpawner::AWaveSpawner()
{
	PrimaryActorTick.bCanEverTick = false;

	Billboard = CreateDefaultSubobject<UBillboardComponent>(TEXT("Billboard"));
	RootComponent = Billboard;

	EnemiesPerWave = { 4, 6, 8 };
	DelayBetweenWaves = 2.0f;
	SpawnInterval = 2.0f;
	bAutoStart = true;
	CurrentWaveIndex = -1;
	AliveEnemyCount = 0;
	EnemiesSpawnedThisWave = 0;
}

void AWaveSpawner::BeginPlay()
{
	Super::BeginPlay();
	if (bAutoStart)
	{
		StartFirstWave();
	}
}

void AWaveSpawner::StartFirstWave()
{
	StartWave(0);
}

void AWaveSpawner::StartWave(int32 WaveIndex)
{
	if (!EnemiesPerWave.IsValidIndex(WaveIndex))
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green, TEXT("All waves complete!"));
		}
		return;
	}

	CurrentWaveIndex = WaveIndex;
	AliveEnemyCount = 0;
	EnemiesSpawnedThisWave = 0;

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Yellow,
			FString::Printf(TEXT("Starting Wave %d - Spawning %d enemies (1 every %.1fs)"),
				WaveIndex + 1, EnemiesPerWave[WaveIndex], SpawnInterval));
	}

	// Spawn the first enemy immediately, then schedule the rest.
	SpawnNextEnemyInWave();
}

void AWaveSpawner::SpawnNextEnemyInWave()
{
	if (!EnemiesPerWave.IsValidIndex(CurrentWaveIndex))
	{
		return;
	}
	const int32 Count = EnemiesPerWave[CurrentWaveIndex];
	if (EnemiesSpawnedThisWave >= Count)
	{
		return;
	}

	const int32 i = EnemiesSpawnedThisWave;
	FTransform Xform = FTransform::Identity;
	if (SpawnPoints.Num() > 0)
	{
		Xform = SpawnPoints[i % SpawnPoints.Num()];
	}
	else
	{
		const FVector Origin = GetActorLocation();
		const float Angle = (2.f * PI * i) / FMath::Max(1, Count);
		Xform.SetLocation(Origin + FVector(FMath::Cos(Angle) * 400.f, FMath::Sin(Angle) * 400.f, 0.f));
	}
	SpawnEnemy(Xform);
	++EnemiesSpawnedThisWave;

	if (EnemiesSpawnedThisWave < Count)
	{
		GetWorldTimerManager().SetTimer(SpawnIntervalTimer, this, &AWaveSpawner::SpawnNextEnemyInWave, SpawnInterval, false);
	}
}

void AWaveSpawner::SpawnEnemy(const FTransform& SpawnXform)
{
	UWorld* World = GetWorld();
	if (!World || !EnemyClass)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	Params.Owner = this;

	AEnemyCharacter* Enemy = World->SpawnActor<AEnemyCharacter>(EnemyClass, SpawnXform, Params);
	if (!Enemy)
	{
		return;
	}

	++AliveEnemyCount;
	Enemy->OnDestroyed.AddDynamic(this, &AWaveSpawner::HandleEnemyDestroyed);
}

void AWaveSpawner::HandleEnemyDestroyed(AActor* /*DestroyedActor*/)
{
	--AliveEnemyCount;
	if (AliveEnemyCount <= 0)
	{
		AliveEnemyCount = 0;
		const int32 NextWave = CurrentWaveIndex + 1;
		if (DelayBetweenWaves > 0.f)
		{
			GetWorldTimerManager().SetTimer(NextWaveTimer,
				FTimerDelegate::CreateUObject(this, &AWaveSpawner::StartWave, NextWave),
				DelayBetweenWaves, false);
		}
		else
		{
			StartWave(NextWave);
		}
	}
}
