// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SamuraiPlayerController.generated.h"

class UUserWidget;

UCLASS(Blueprintable)
class SAMURAI_API ASamuraiPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ASamuraiPlayerController();

	/** Pause menu widget class. Set in BP. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UUserWidget> PauseMenuWidgetClass;

	UFUNCTION(BlueprintCallable, Category = "UI")
	void TogglePauseMenu();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void ClosePauseMenu();

protected:
	virtual void SetupInputComponent() override;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> PauseMenuWidget;
};
