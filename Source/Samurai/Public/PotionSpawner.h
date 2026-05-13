// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PotionSpawner.generated.h"

class APotionPack;
class UBillboardComponent;

UCLASS(Blueprintable)
class SAMURAI_API APotionSpawner : public AActor
{
	GENERATED_BODY()

public:
	APotionSpawner();

	/** Spawn a single potion at a random valid spot inside the bounds. Returns the spawned actor or nullptr. */
	UFUNCTION(BlueprintCallable, Category = "Spawner")
	APotionPack* SpawnOnePotion();

	/** Spawn N potions immediately. */
	UFUNCTION(BlueprintCallable, Category = "Spawner")
	void SpawnBatch(int32 Count);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void HandleSpawnTimer();

	/** The class to spawn (must be APotionPack or a child / Blueprint of it). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner")
	TSubclassOf<APotionPack> PotionClass;

	/** First corner of the rectangular spawn volume (world space, XY). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner|Bounds")
	FVector2D BoundsCornerA = FVector2D(-1216.402221, 365.91368);

	/** Opposite corner of the rectangular spawn volume (world space, XY). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner|Bounds")
	FVector2D BoundsCornerB = FVector2D(990.761268, -920.166172);

	/** If true, line-trace down to find ground Z. If false, always spawn at FallbackZ + HeightOffset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner|Bounds")
	bool bUseGroundTrace = true;

	/** Z used as the trace start for finding ground. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner|Bounds", meta = (EditCondition = "bUseGroundTrace"))
	float TraceStartZ = 5000.f;

	/** Trace distance downward from TraceStartZ when searching for ground. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner|Bounds", meta = (ClampMin = "100.0"))
	float TraceLength = 20000.f;

	/** If ground trace fails, spawn at this Z instead. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner|Bounds")
	float FallbackZ = 0.f;

	/** Vertical offset above ground/fallback at which the potion is placed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner|Bounds")
	float HeightOffset = 50.f;

	/** Number of potions to spawn at BeginPlay. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner", meta = (ClampMin = "0"))
	int32 InitialSpawnCount = 5;

	/** If > 0, spawn one potion every Interval seconds. 0 disables periodic spawning. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner", meta = (ClampMin = "0.0"))
	float SpawnInterval = 0.f;

	/** Maximum potions live at any time (only enforced when periodic spawning is on). 0 = unlimited. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner", meta = (ClampMin = "0"))
	int32 MaxAlive = 0;

	/** Visual marker in editor only. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBillboardComponent> Billboard;

private:
	FTimerHandle SpawnTimerHandle;

	/** Live potions tracked for MaxAlive enforcement. */
	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<APotionPack>> ActivePotions;
};
