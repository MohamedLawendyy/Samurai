// Copyright Epic Games, Inc. All Rights Reserved.

#include "BTTask_PerformMeleeAttack.h"
#include "AIController.h"
#include "BaseCharacter.h"

UBTTask_PerformMeleeAttack::UBTTask_PerformMeleeAttack()
{
	NodeName = TEXT("Perform Melee Attack");
}

EBTNodeResult::Type UBTTask_PerformMeleeAttack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* /*NodeMemory*/)
{
	AAIController* AICon = OwnerComp.GetAIOwner();
	if (!AICon)
	{
		return EBTNodeResult::Failed;
	}
	ABaseCharacter* Char = Cast<ABaseCharacter>(AICon->GetPawn());
	if (!Char)
	{
		return EBTNodeResult::Failed;
	}
	Char->PlayAttackMontage();
	return EBTNodeResult::Succeeded;
}
