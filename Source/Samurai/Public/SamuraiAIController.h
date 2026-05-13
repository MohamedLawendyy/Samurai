// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "SamuraiAIController.generated.h"

class UBehaviorTree;
class UBlackboardData;

UCLASS()
class SAMURAI_API ASamuraiAIController : public AAIController
{
	GENERATED_BODY()

public:
	ASamuraiAIController();

	virtual void OnPossess(APawn* InPawn) override;

protected:
	/** Behavior Tree to run on possession. */
	UPROPERTY(EditDefaultsOnly, Category = "AI")
	TObjectPtr<UBehaviorTree> BehaviorTreeAsset;

	/** Name of the blackboard key that holds the chase/attack target (defaults to "TargetActor"). */
	UPROPERTY(EditDefaultsOnly, Category = "AI")
	FName TargetBlackboardKey;

	FTimerHandle TargetRefreshTimer;

	void RefreshTarget();
};
