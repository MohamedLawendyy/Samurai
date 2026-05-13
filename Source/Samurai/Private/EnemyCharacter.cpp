// Copyright Epic Games, Inc. All Rights Reserved.

#include "EnemyCharacter.h"
#include "SamuraiAIController.h"
#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequenceBase.h"
#include "BrainComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

AEnemyCharacter::AEnemyCharacter()
{
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = ASamuraiAIController::StaticClass();
	AggroRange = 800.f;
	MaxHealth = 60.f;
	MeleeDamage = 10.f;
	DestroyDelayAfterDeath = 0.5f;
}

void AEnemyCharacter::OnDeath_Implementation()
{
	Super::OnDeath_Implementation();

	// Stop AI logic.
	if (AAIController* AICon = Cast<AAIController>(GetController()))
	{
		if (UBrainComponent* Brain = AICon->BrainComponent)
		{
			Brain->StopLogic(TEXT("Death"));
		}
		AICon->ClearFocus(EAIFocusPriority::Gameplay);
	}

	// Disable collisions and movement so the corpse stops being a hazard / pathing obstacle.
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->StopMovementImmediately();
		Move->DisableMovement();
	}
	DisableWeaponCollision();

	// Flip bIsDead on the AnimBP so it switches to the Sword_Death pose (BlendListByBool true path).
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

	// Lifespan = death anim length + extra delay. Falls back to 2s + delay if no anim assigned.
	const float AnimLength = DeathAnimation ? DeathAnimation->GetPlayLength() : 2.0f;
	SetLifeSpan(AnimLength + DestroyDelayAfterDeath);
}
