// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WaveSpawner.generated.h"

class AEnemyCharacter;
class UBillboardComponent;

UCLASS(Blueprintable)
class SAMURAI_API AWaveSpawner : public AActor
{
	GENERATED_BODY()

public:
	AWaveSpawner();

protected:
	virtual void BeginPlay() override;

	/** Class to spawn for each enemy. */
	UPROPERTY(EditAnywhere, Category = "Waves")
	TSubclassOf<AEnemyCharacter> EnemyClass;

	/** Counts per wave; size also defines total wave count. */
	UPROPERTY(EditAnywhere, Category = "Waves")
	TArray<int32> EnemiesPerWave;

	/** World-space spawn points (round-robin). If empty, enemies spawn in a ring around this actor. */
	UPROPERTY(EditAnywhere, Category = "Waves")
	TArray<FTransform> SpawnPoints;

	/** Delay between waves (after the previous one is fully cleared). */
	UPROPERTY(EditAnywhere, Category = "Waves", meta = (ClampMin = "0.0"))
	float DelayBetweenWaves;

	/** Delay between each individual enemy spawn within the same wave. */
	UPROPERTY(EditAnywhere, Category = "Waves", meta = (ClampMin = "0.0"))
	float SpawnInterval;

	int32 EnemiesSpawnedThisWave;
	FTimerHandle SpawnIntervalTimer;

	void SpawnNextEnemyInWave();

	/** Auto-start wave 1 on BeginPlay. Disable to start manually via StartFirstWave(). */
	UPROPERTY(EditAnywhere, Category = "Waves")
	bool bAutoStart;

	UPROPERTY(VisibleInstanceOnly, Category = "Waves")
	int32 CurrentWaveIndex;

	UPROPERTY(VisibleInstanceOnly, Category = "Waves")
	int32 AliveEnemyCount;

	UPROPERTY(VisibleAnywhere, Category = "Waves")
	TObjectPtr<UBillboardComponent> Billboard;

public:
	UFUNCTION(BlueprintCallable, Category = "Waves")
	void StartFirstWave();

protected:
	void StartWave(int32 WaveIndex);
	void SpawnEnemy(const FTransform& SpawnXform);

	UFUNCTION()
	void HandleEnemyDestroyed(AActor* DestroyedActor);

	FTimerHandle NextWaveTimer;
};
