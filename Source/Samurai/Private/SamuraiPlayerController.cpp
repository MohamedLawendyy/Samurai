// Copyright Epic Games, Inc. All Rights Reserved.

#include "SamuraiPlayerController.h"
#include "Blueprint/UserWidget.h"
#include "Components/InputComponent.h"
#include "GameFramework/InputSettings.h"
#include "Kismet/GameplayStatics.h"

ASamuraiPlayerController::ASamuraiPlayerController()
{
}

void ASamuraiPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (InputComponent)
	{
		// Bind Escape key directly (works even when game is paused).
		FInputKeyBinding KB(FInputChord(EKeys::Escape, false, false, false, false), IE_Pressed);
		KB.bExecuteWhenPaused = true;
		KB.bConsumeInput = true;
		KB.KeyDelegate.GetDelegateForManualSet().BindUObject(this, &ASamuraiPlayerController::TogglePauseMenu);
		InputComponent->KeyBindings.Add(KB);
	}
}

void ASamuraiPlayerController::TogglePauseMenu()
{
	if (PauseMenuWidget && PauseMenuWidget->IsInViewport())
	{
		ClosePauseMenu();
		return;
	}

	if (!PauseMenuWidgetClass)
	{
		return;
	}

	if (!PauseMenuWidget)
	{
		PauseMenuWidget = CreateWidget<UUserWidget>(this, PauseMenuWidgetClass);
	}
	if (!PauseMenuWidget)
	{
		return;
	}

	PauseMenuWidget->AddToViewport(50);
	UGameplayStatics::SetGamePaused(this, true);

	FInputModeGameAndUI Mode;
	Mode.SetWidgetToFocus(PauseMenuWidget->TakeWidget());
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);
	bShowMouseCursor = true;
}

void ASamuraiPlayerController::ClosePauseMenu()
{
	if (PauseMenuWidget)
	{
		PauseMenuWidget->RemoveFromParent();
	}
	UGameplayStatics::SetGamePaused(this, false);
	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
}
