// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_PerformMeleeAttack.generated.h"

/** Calls PerformMeleeAttack on the controlled pawn (must derive from ABaseCharacter). */
UCLASS()
class SAMURAI_API UBTTask_PerformMeleeAttack : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTTask_PerformMeleeAttack();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};
