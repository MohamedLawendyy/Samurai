// Copyright Epic Games, Inc. All Rights Reserved.

#include "WaveGameMode.h"
#include "BaseCharacter.h"
#include "Blueprint/UserWidget.h"
#include "EnemyCharacter.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "TimerManager.h"

AWaveGameMode::AWaveGameMode()
{
	EnemiesPerWave = { 3, 5, 7 };
	DelayBetweenWaves = 2.0f;
	DelayBetweenEnemies = 1.0f;
	CurrentWaveIndex = -1;
	AliveEnemyCount = 0;
	SpawnIndexInWave = 0;
	MainMenuLevelName = TEXT("MainMenu");
}

void AWaveGameMode::BeginPlay()
{
	Super::BeginPlay();

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);

	// Create HUD widget.
	if (PC && HUDWidgetClass)
	{
		HUDWidget = CreateWidget<UUserWidget>(PC, HUDWidgetClass);
		if (HUDWidget)
		{
			HUDWidget->AddToViewport();
		}
	}

	// Listen for player death.
	if (PC)
	{
		if (ABaseCharacter* PlayerChar = Cast<ABaseCharacter>(PC->GetPawn()))
		{
			PlayerChar->OnDied.AddDynamic(this, &AWaveGameMode::HandlePlayerDied);
		}
	}

	StartWave(0);
}

void AWaveGameMode::StartWave(int32 WaveIndex)
{
	if (!EnemiesPerWave.IsValidIndex(WaveIndex))
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green, TEXT("All waves complete!"));
		}
		OnAllWavesCleared.Broadcast();
		ShowEndScreen(WinScreenClass);
		return;
	}

	CurrentWaveIndex = WaveIndex;
	const int32 Count = EnemiesPerWave[WaveIndex];
	AliveEnemyCount = 0;

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Yellow,
			FString::Printf(TEXT("Starting Wave %d - Spawning %d enemies"), WaveIndex + 1, Count));
	}

	OnWaveStarted.Broadcast(GetCurrentWaveNumber());

	SpawnIndexInWave = 0;
	GetWorldTimerManager().ClearTimer(SpawnEnemyTimer);

	// Spawn first enemy immediately, then one per DelayBetweenEnemies until the wave is fully spawned.
	SpawnNextEnemyInWave();
	if (SpawnIndexInWave < Count && DelayBetweenEnemies > 0.f)
	{
		GetWorldTimerManager().SetTimer(SpawnEnemyTimer, this,
			&AWaveGameMode::SpawnNextEnemyInWave, DelayBetweenEnemies, true);
	}
}

void AWaveGameMode::SpawnNextEnemyInWave()
{
	if (!EnemiesPerWave.IsValidIndex(CurrentWaveIndex))
	{
		GetWorldTimerManager().ClearTimer(SpawnEnemyTimer);
		return;
	}

	const int32 Total = EnemiesPerWave[CurrentWaveIndex];
	if (SpawnIndexInWave >= Total)
	{
		GetWorldTimerManager().ClearTimer(SpawnEnemyTimer);
		return;
	}

	SpawnEnemy(GetSpawnTransformForIndex(SpawnIndexInWave, Total));
	++SpawnIndexInWave;

	if (SpawnIndexInWave >= Total)
	{
		GetWorldTimerManager().ClearTimer(SpawnEnemyTimer);
	}
}

FTransform AWaveGameMode::GetSpawnTransformForIndex(int32 EnemyIndex, int32 TotalInWave) const
{
	FTransform Xform = FTransform::Identity;
	if (SpawnPoints.Num() > 0)
	{
		Xform = SpawnPoints[EnemyIndex % SpawnPoints.Num()];
	}
	else
	{
		const float Angle = (2.f * PI * EnemyIndex) / FMath::Max(1, TotalInWave);
		Xform.SetLocation(FVector(FMath::Cos(Angle) * 400.f, FMath::Sin(Angle) * 400.f, 100.f));
	}
	return Xform;
}

void AWaveGameMode::SpawnEnemy(const FTransform& SpawnXform)
{
	UWorld* World = GetWorld();
	if (!World || !EnemyClass)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AEnemyCharacter* Enemy = World->SpawnActor<AEnemyCharacter>(EnemyClass, SpawnXform, Params);
	if (!Enemy)
	{
		return;
	}

	++AliveEnemyCount;
	Enemy->OnDestroyed.AddDynamic(this, &AWaveGameMode::HandleEnemyDestroyed);
}

void AWaveGameMode::HandleEnemyDestroyed(AActor* /*DestroyedActor*/)
{
	--AliveEnemyCount;

	// Wave is only over once every enemy that will ever spawn this wave is dead.
	const int32 TotalThisWave = EnemiesPerWave.IsValidIndex(CurrentWaveIndex) ? EnemiesPerWave[CurrentWaveIndex] : 0;
	const bool bAllSpawned = SpawnIndexInWave >= TotalThisWave;

	if (bAllSpawned && AliveEnemyCount <= 0)
	{
		AliveEnemyCount = 0;
		const int32 NextWave = CurrentWaveIndex + 1;
		if (DelayBetweenWaves > 0.f)
		{
			GetWorldTimerManager().SetTimer(NextWaveTimer,
				FTimerDelegate::CreateUObject(this, &AWaveGameMode::StartWave, NextWave),
				DelayBetweenWaves, false);
		}
		else
		{
			StartWave(NextWave);
		}
	}
}

void AWaveGameMode::HandlePlayerDied(ABaseCharacter* /*DeadCharacter*/)
{
	OnPlayerDied.Broadcast();
	ShowEndScreen(LoseScreenClass);
}

void AWaveGameMode::ShowEndScreen(TSubclassOf<UUserWidget> WidgetClass)
{
	if (EndScreenWidget) // already shown
	{
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !WidgetClass)
	{
		return;
	}

	EndScreenWidget = CreateWidget<UUserWidget>(PC, WidgetClass);
	if (!EndScreenWidget)
	{
		return;
	}

	EndScreenWidget->AddToViewport(100);

	if (HUDWidget)
	{
		HUDWidget->RemoveFromParent();
		HUDWidget = nullptr;
	}

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(EndScreenWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PC->SetInputMode(InputMode);
	PC->SetShowMouseCursor(true);
}

void AWaveGameMode::RestartCurrentLevel()
{
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
}

void AWaveGameMode::ReturnToMainMenu()
{
	if (!MainMenuLevelName.IsNone())
	{
		UGameplayStatics::OpenLevel(this, MainMenuLevelName);
	}
}

void AWaveGameMode::QuitGame()
{
	UKismetSystemLibrary::QuitGame(this, UGameplayStatics::GetPlayerController(this, 0), EQuitPreference::Quit, false);
}
