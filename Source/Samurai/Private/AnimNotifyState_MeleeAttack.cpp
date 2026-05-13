// Copyright Epic Games, Inc. All Rights Reserved.

#include "AnimNotifyState_MeleeAttack.h"
#include "BaseCharacter.h"
#include "Components/SkeletalMeshComponent.h"

void UAnimNotifyState_MeleeAttack::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	if (MeshComp)
	{
		if (ABaseCharacter* Owner = Cast<ABaseCharacter>(MeshComp->GetOwner()))
		{
			Owner->EnableWeaponCollision();
		}
	}
}

void UAnimNotifyState_MeleeAttack::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);
	if (MeshComp)
	{
		if (ABaseCharacter* Owner = Cast<ABaseCharacter>(MeshComp->GetOwner()))
		{
			Owner->DisableWeaponCollision();
		}
	}
}

FString UAnimNotifyState_MeleeAttack::GetNotifyName_Implementation() const
{
	return TEXT("MeleeAttackWindow");
}
