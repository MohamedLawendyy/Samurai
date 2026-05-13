// Copyright Epic Games, Inc. All Rights Reserved.

#include "AnimNotify_MeleeHit.h"
#include "BaseCharacter.h"
#include "Components/SkeletalMeshComponent.h"

void UAnimNotify_MeleeHit::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);
	if (!MeshComp)
	{
		return;
	}
	if (ABaseCharacter* Owner = Cast<ABaseCharacter>(MeshComp->GetOwner()))
	{
		Owner->PerformMeleeAttack();
	}
}

FString UAnimNotify_MeleeHit::GetNotifyName_Implementation() const
{
	return TEXT("MeleeHit");
}
