// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "WaveGameMode.generated.h"

class AEnemyCharacter;
class ABaseCharacter;
class UUserWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWaveStartedSignature, int32, WaveNumber);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAllWavesClearedSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPlayerDiedSignature);

UCLASS(Blueprintable)
class SAMURAI_API AWaveGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AWaveGameMode();

	/** 1-based current wave number for UI display. */
	UFUNCTION(BlueprintPure, Category = "Waves")
	int32 GetCurrentWaveNumber() const { return CurrentWaveIndex + 1; }

	UFUNCTION(BlueprintPure, Category = "Waves")
	int32 GetTotalWaves() const { return EnemiesPerWave.Num(); }

	/** UI -> GM actions. */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void RestartCurrentLevel();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void ReturnToMainMenu();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void QuitGame();

	UPROPERTY(BlueprintAssignable, Category = "Waves")
	FWaveStartedSignature OnWaveStarted;

	UPROPERTY(BlueprintAssignable, Category = "Waves")
	FAllWavesClearedSignature OnAllWavesCleared;

	UPROPERTY(BlueprintAssignable, Category = "Waves")
	FPlayerDiedSignature OnPlayerDied;

protected:
	virtual void BeginPlay() override;

	/** Class to spawn for each enemy in a wave. */
	UPROPERTY(EditDefaultsOnly, Category = "Waves")
	TSubclassOf<AEnemyCharacter> EnemyClass;

	/** Counts per wave; size also defines total wave count. */
	UPROPERTY(EditDefaultsOnly, Category = "Waves")
	TArray<int32> EnemiesPerWave;

	/** Spawn points used (round-robin). If empty, enemies are spawned at the GameMode origin. */
	UPROPERTY(EditDefaultsOnly, Category = "Waves")
	TArray<FTransform> SpawnPoints;

	/** Delay between waves (after the previous one is fully cleared). */
	UPROPERTY(EditDefaultsOnly, Category = "Waves", meta = (ClampMin = "0.0"))
	float DelayBetweenWaves;

	/** Delay between individual enemy spawns within a wave. */
	UPROPERTY(EditDefaultsOnly, Category = "Waves", meta = (ClampMin = "0.0"))
	float DelayBetweenEnemies;

	/** Index of the next enemy to spawn within the current wave. */
	int32 SpawnIndexInWave;

	FTimerHandle SpawnEnemyTimer;

	void SpawnNextEnemyInWave();

	UPROPERTY(VisibleInstanceOnly, Category = "Waves")
	int32 CurrentWaveIndex;

	UPROPERTY(VisibleInstanceOnly, Category = "Waves")
	int32 AliveEnemyCount;

	/** In-game HUD widget shown on BeginPlay. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> HUDWidgetClass;

	/** Shown when the player dies. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> LoseScreenClass;

	/** Shown when all waves are cleared. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> WinScreenClass;

	/** Map name (short) to open when ReturnToMainMenu is called. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	FName MainMenuLevelName;

	UPROPERTY()
	TObjectPtr<UUserWidget> HUDWidget;

	UPROPERTY()
	TObjectPtr<UUserWidget> EndScreenWidget;

	void StartWave(int32 WaveIndex);
	FTransform GetSpawnTransformForIndex(int32 EnemyIndex, int32 TotalInWave) const;
	void SpawnEnemy(const FTransform& SpawnXform);

	UFUNCTION()
	void HandleEnemyDestroyed(AActor* DestroyedActor);

	UFUNCTION()
	void HandlePlayerDied(ABaseCharacter* DeadCharacter);

	void ShowEndScreen(TSubclassOf<UUserWidget> WidgetClass);

	FTimerHandle NextWaveTimer;
};
