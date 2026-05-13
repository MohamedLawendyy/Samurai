// Copyright Epic Games, Inc. All Rights Reserved.

#include "PlayerCharacter.h"
#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequenceBase.h"
#include "BrainComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "TimerManager.h"

APlayerCharacter::APlayerCharacter()
{
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->TargetArmLength = 350.f;
	SpringArm->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->bOrientRotationToMovement = true;
		Move->RotationRate = FRotator(0.f, 540.f, 0.f);
		Move->MaxWalkSpeed = WalkSpeed;
	}
}

void APlayerCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->ClearAllMappings();
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}
}

void APlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (MoveAction)
		{
			EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Move);
		}
		if (LookAction)
		{
			EIC->BindAction(LookAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Look);
		}
		if (JumpAction)
		{
			EIC->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
			EIC->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		}
		if (AttackAction)
		{
			EIC->BindAction(AttackAction, ETriggerEvent::Started, this, &APlayerCharacter::Attack);
		}
		if (SprintAction)
		{
			EIC->BindAction(SprintAction, ETriggerEvent::Started,   this, &APlayerCharacter::SprintStart);
			EIC->BindAction(SprintAction, ETriggerEvent::Completed, this, &APlayerCharacter::SprintStop);
			EIC->BindAction(SprintAction, ETriggerEvent::Canceled,  this, &APlayerCharacter::SprintStop);
		}
	}
}

void APlayerCharacter::SprintStart(const FInputActionValue& /*Value*/)
{
	if (UCharacterMovementComponent* M = GetCharacterMovement())
	{
		M->MaxWalkSpeed = SprintSpeed;
	}
}

void APlayerCharacter::SprintStop(const FInputActionValue& /*Value*/)
{
	if (UCharacterMovementComponent* M = GetCharacterMovement())
	{
		M->MaxWalkSpeed = WalkSpeed;
	}
}

void APlayerCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	if (!Controller || Axis.IsNearlyZero())
	{
		return;
	}

	const FRotator YawRot(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FVector Forward = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
	const FVector Right   = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);

	AddMovementInput(Forward, Axis.X);
	AddMovementInput(Right,   Axis.Y);
}

void APlayerCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(-Axis.Y);
}

void APlayerCharacter::Attack(const FInputActionValue& /*Value*/)
{
	PlayAttackMontage();
}

void APlayerCharacter::OnDeath_Implementation()
{
	Super::OnDeath_Implementation();

	// Stop movement immediately so the body settles during the death anim.
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->StopMovementImmediately();
		Move->DisableMovement();
	}
	DisableWeaponCollision();

	// Flip bIsDead on AnimBP_Player so the AnimGraph blends to Two_Handed_Sword_Death.
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		if (UAnimInstance* AnimInst = MeshComp->GetAnimInstance())
		{
			if (FBoolProperty* DeadProp = FindFProperty<FBoolProperty>(AnimInst->GetClass(), TEXT("bIsDead")))
			{
				DeadProp->SetPropertyValue_InContainer(AnimInst, true);
			}
		}
	}

	// Freeze AI + disable input GameOverDelay seconds after the death animation finishes.
	const float AnimLength = DeathAnimation ? DeathAnimation->GetPlayLength() : 2.0f;
	GetWorldTimerManager().SetTimer(GameOverTimer, this, &APlayerCharacter::HandleGameOver, AnimLength + GameOverDelay, false);
}

void APlayerCharacter::HandleGameOver()
{
	// Disable player input.
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		DisableInput(PC);
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->ClearAllMappings();
		}
	}

	// Stop every AI brain in the world (freezes enemies in place).
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AAIController> It(World); It; ++It)
		{
			if (AAIController* AICon = *It)
			{
				if (UBrainComponent* Brain = AICon->BrainComponent)
				{
					Brain->StopLogic(TEXT("PlayerDeath"));
				}
				AICon->ClearFocus(EAIFocusPriority::Gameplay);
				if (APawn* AIPawn = AICon->GetPawn())
				{
					if (UCharacterMovementComponent* AIMove = AIPawn->FindComponentByClass<UCharacterMovementComponent>())
					{
						AIMove->StopMovementImmediately();
						AIMove->DisableMovement();
					}
				}
			}
		}
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red, TEXT("GAME OVER"));
	}
}
