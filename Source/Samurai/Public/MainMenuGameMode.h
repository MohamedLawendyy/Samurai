// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MainMenuGameMode.generated.h"

class UUserWidget;

UCLASS(Blueprintable)
class SAMURAI_API AMainMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMainMenuGameMode();

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> MainMenuWidgetClass;

	/** Short level name to load when 'New Game' is clicked. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	FName NewGameLevelName;

	UFUNCTION(BlueprintCallable, Category = "UI")
	void StartNewGame();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void QuitGame();

protected:
	virtual void BeginPlay() override;

	UPROPERTY()
	TObjectPtr<UUserWidget> MainMenuWidget;
};
